/* HOLLOW MERIDIAN 32X - 68000 program: control pads, FM + PSG music, battery RAM. Runs entirely from work RAM so that it
   stays off the cartridge bus; only the music data is read from ROM.
   COMM0/2 command + argument from the master SH-2 (0 = done), COMM6 drum hits for the slave's mixer, COMM8 pad, COMM10 frames */
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned int u32;typedef volatile u8 vu8;typedef volatile u16 vu16;typedef volatile u32 vu32;
#define COMM(n) (*(vu16*)(0xA15120+(n)))
#define VDPC (*(vu16*)0xC00004)
#define VDPD (*(vu16*)0xC00000)
#define PSG (*(vu8*)0xC00011)
#define YM ((vu8*)0xA04000)
extern const u8 music[];
static const u8*mp,*mloop,*mstart;static u8 idle,playing,seq;static u8 pal,palc;
static void ym(u8 port,u8 r,u8 v){while(YM[0]&0x80);YM[port]=r;__asm__("nop\n\tnop");while(YM[0]&0x80);YM[port+1]=v;__asm__("nop\n\tnop");}
static void hush(void){u8 i;for(i=0;i<3;++i){ym(0,0x28,i);ym(0,0x28,i+4);}PSG=0x9F;PSG=0xBF;PSG=0xDF;PSG=0xFF;}
static void silence(void){u8 i,c;for(i=0;i<16;++i)if((i&3)!=3){ym(0,0x80+i,0xFF);ym(2,0x80+i,0xFF);ym(0,0x40+i,0x7F);ym(2,0x40+i,0x7F);}hush();for(c=0;c<3;++c){ym(0,0xB4+c,0xC0);ym(2,0xB4+c,0xC0);}}
static void tick(void){
  u8 h,n;const u8*p;
  if(!playing)return;
  if(pal&&++palc==5){palc=0;idle=idle?idle-1:0;}
  if(idle){--idle;return;}
  p=mp;h=*p++;
  if(h&0x80){idle=(h&0x7F)-1;mp=p;return;}
  if(!h){if(mloop)mp=mloop;else{playing=0;silence();}return;}
  if(h&1){n=*p++;while(n--){ym(2,p[0],p[1]);p+=2;}}
  if(h&2){n=*p++;while(n--){ym(0,p[0],p[1]);p+=2;}}
  if(h&4){n=*p++;while(n--)PSG=*p++;}
  if(h&8){n=*p++;seq+=16;COMM(6)=((u16)seq<<8)|n;}
  mp=p;
}
static void play(u8 t){const u8*e=music+((u16)t<<3);u32 o;long l;silence();o=*(const u32*)e;l=*(const long*)(e+4);mstart=mp=music+o;mloop=l<0?0:mp+l;idle=0;palc=0;playing=1;}
static u16 pad(void){           /* three and six button pads: SACBRLDU + MXYZ in bits 8-11 */
  vu8*d=(vu8*)0xA10003;u8 a,b,c,x;u16 r;
#define W __asm__("nop\n\tnop\n\tnop\n\tnop")
  *d=0x40;W;b=*d;*d=0;W;a=*d;*d=0x40;W;*d=0;W;*d=0x40;W;*d=0;W;c=*d;*d=0x40;W;x=*d;*d=0;W;*d=0x40;
  if((a&0x0C)!=0)return 0;      /* nothing plugged in */
  r=(u16)((~b)&0x3F);
  if(!(a&0x10))r|=0x40;
  if(!(a&0x20))r|=0x80;
  if((c&0x0F)==0)r|=(u16)((~x)&0x0F)<<8;
  return r;
}
static void sh2_hold(void){*(vu16*)0xA15102=3;while(COMM(0)!=0xA55A);while(COMM(4)!=0xA55A);*(vu8*)0xA15107|=1;}
static void sh2_go(void){*(vu8*)0xA15107&=~1;COMM(0)=0xFFFE;COMM(4)=0xFFFE;while(COMM(0)==0xFFFE);while(COMM(4)==0xFFFE);}
static void command(u16 c){
  u16 a=COMM(2);u8 v;
  switch(c>>8){
  case 1:sh2_hold();*(vu8*)0xA130F1=3;v=((vu8*)0x200001)[(u32)a<<1];*(vu8*)0xA130F1=2;sh2_go();COMM(2)=v;break;
  case 2:sh2_hold();*(vu8*)0xA130F1=1;((vu8*)0x200001)[(u32)a<<1]=(u8)c;*(vu8*)0xA130F1=2;sh2_go();break;
  case 3:play((u8)a);break;
  case 4:playing=0;silence();break;
  case 5:if(playing==1){playing=0;hush();palc|=0x80;}break;
  case 6:if(palc&0x80){palc=0;if(mp)playing=1;}break;
  }
  COMM(0)=0;
}
int main(void){
  u16 i,j;vu8*z=(vu8*)0xA00000;static const u16 regs[]={0x8004,0x8114,0x8230,0x832C,0x8407,0x8554,0x8700,0x8A00,0x8B00,0x8C81,0x8D2B,0x8F02,0x9001,0x9100,0x9200};
  *(vu8*)0xA10009=0x40;*(vu8*)0xA1000B=0x40;*(vu8*)0xA10003=0x40;*(vu8*)0xA10005=0x40;
  (void)VDPC;for(i=0;i<sizeof regs/2;++i)VDPC=regs[i];
  *(vu32*)0xC00004=0x40000000;for(i=0;i<0x8000;++i)VDPD=0;
  *(vu32*)0xC00004=0xC0000000;for(i=0;i<64;++i)VDPD=0;
  *(vu32*)0xC00004=0x40000010;for(i=0;i<40;++i)VDPD=0;
  /* the Z80 stays parked: the 68000 drives the sound chips itself */
  *(vu16*)0xA11100=0x100;*(vu16*)0xA11200=0;for(i=0;i<200;++i)__asm__("nop");*(vu16*)0xA11200=0x100;while(*(vu16*)0xA11100&0x100);(void)z;
  for(i=0;i<200;++i)__asm__("nop");
  ym(0,0x22,0);ym(0,0x27,0);ym(0,0x2B,0);silence();
  pal=*(vu8*)0xA10001>>6&1;
  *(vu16*)0xA15104=0;*(vu8*)0xA15107=0;
  while(*(vu32*)0xA15120!=0x4D5F4F4B);while(*(vu32*)0xA15124!=0x535F4F4B);
  VDPC=0x8154;
  { vu8*m=(vu8*)0xA15107;*m|=1;*(vu8*)0xA130F1=2;*m&=~1; }
  *(vu16*)0xA15100|=0x8000;*(vu32*)0xA15128=0;*(vu32*)0xA1512C=0;*(vu32*)0xA15120=0;
  for(j=0;;){
    u16 c=COMM(0);
    if(c)command(c);
    c=VDPC&8;
#ifdef PROF
    {static u8 f;static u8 pv;u8 v=*(vu8*)0xC00008;if(v<pv&&v<20)++f;pv=v;COMM(10)=((u16)f<<8)|v;}
#endif
    if(c&&!j){tick();COMM(8)=pad();
#ifndef PROF
++COMM(10);
#endif
}
    j=c;
  }
}
