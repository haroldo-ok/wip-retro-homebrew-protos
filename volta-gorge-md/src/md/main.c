/* 68000 resident: pad, vblank clock, YM2612/PSG music, battery save. Runs from work RAM. */
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned int u32;
#define B(a) (*(volatile u8*)(a))
#define W(a) (*(volatile u16*)(a))
#define L(a) (*(volatile u32*)(a))
#define COMM(n) W(0xA15120+(n))
#define RAM __attribute__((section(".data"),noinline))
extern const u8*const songs[];
static const u8*sp,*s0;static u8 wait_;static u8 hold[8];static u16 vb;
RAM static void ym(int port,u8 r,u8 v){while(B(0xA04000)&0x80);B(0xA04000+port*2)=r;while(B(0xA04000)&0x80);B(0xA04001+port*2)=v;}
RAM static void quiet(void){int i;for(i=0;i<7;i++)if(i!=3)ym(0,0x28,i);for(i=0;i<4;i++){int c=0;for(c=0;c<3;c++){ym(0,0x40+i*4+c,127);ym(1,0x40+i*4+c,127);}}B(0xC00011)=0x9F;B(0xC00011)=0xBF;B(0xC00011)=0xDF;B(0xC00011)=0xFF;}
RAM static void music(void){int n;const u8*p=sp;if(!p)return;if(wait_){wait_--;return;}
 n=*p++;if(n==0xFF){p=s0+((p[0]<<8)|p[1]);n=*p++;}
 if(n&0x80){wait_=(n&0x7F)-1;sp=p;return;}
 while(n--){u8 t=*p++,r=*p++,v=*p++;if(t<2)ym(t,r,v);else if(t==2)B(0xC00011)=v;else COMM(14)=r<<8|v;}sp=p;}
RAM static u16 pad(void){u8 a,b;B(0xA10009)=0x40;B(0xA10003)=0x40;__asm__ volatile("nop\n nop\n nop\n nop");a=B(0xA10003);B(0xA10003)=0;__asm__ volatile("nop\n nop\n nop\n nop");b=B(0xA10003);B(0xA10003)=0x40;a=~a;b=~b;
 {u16 r=0,i;if(a&1)r|=1;if(a&2)r|=2;if(a&4)r|=4;if(a&8)r|=8;if(b&16)r|=16;if(a&32)r|=16;if(a&16)r|=32;if(b&32)r|=64; /* A,C fire  B surge  Start */
  for(i=0;i<8;i++){if(r&(1<<i)){if(hold[i]<255)hold[i]++;if(hold[i]<2)hold[i]=1;}else if(hold[i]){static u8 grace[8];if(hold[i]<5&&grace[i]<5){grace[i]++;r|=1<<i;}else hold[i]=grace[i]=0;}}return r;}} /* short taps survive a slow frame */
/* battery RAM as 16-bit words on odd bytes: COMM2 = index, COMM12 = value */
RAM static void sram(int write){volatile u8*s=(volatile u8*)0x200001+(COMM(2)&63)*4;u16 v=COMM(12);B(0xA15107)|=1;B(0xA130F1)=1;
 if(write){s[0]=v>>8;s[2]=v;}else v=s[0]<<8|s[2];B(0xA130F1)=0;B(0xA15107)&=~1;COMM(12)=v;}
RAM static void loop(void){for(;;){while(!(W(0xC00004)&8)){u16 c=COMM(0);
   if(c==1){u16 n=COMM(2);quiet();wait_=0;sp=s0=n?songs[n-1]:0;COMM(0)=0;}else if(c==3||c==4){sram(c==4);COMM(0)=0;}}
  COMM(8)=pad();COMM(10)=++vb;music();while(W(0xC00004)&8);}}
void md_main(void){int i;static const u16 vr[]={0x8004,0x8144,0x8230,0x832C,0x8407,0x8554,0x8600,0x8700,0x8800,0x8900,0x8A00,0x8B00,0x8C81,0x8D2B,0x8E00,0x8F02,0x9001,0x9100,0x9200};
 (void)W(0xC00004);for(i=0;i<19;i++)W(0xC00004)=vr[i];L(0xC00004)=0x40000000;for(i=0;i<0x4000;i++)L(0xC00000)=0;L(0xC00004)=0xC0000000;for(i=0;i<32;i++)L(0xC00000)=0;L(0xC00004)=0x40000010;for(i=0;i<20;i++)L(0xC00000)=0;
 W(0xA11200)=0;for(i=0;i<200;i++)__asm__ volatile("nop");W(0xA11100)=0x100;W(0xA11200)=0x100;while(W(0xA11100)&0x100);
 B(0xA10009)=0x40;ym(0,0x22,0x0B);ym(0,0x27,0);ym(0,0x2B,0);quiet();
 B(0xA15107)=0;W(0xA15100)|=0x8000;                /* grant the 32X VDP before the handshake */
 while(L(0xA15120)!=0x4D5F4F4B);while(L(0xA15124)!=0x535F4F4B);
 COMM(8)=0;COMM(10)=0;COMM(12)=0;COMM(14)=0;L(0xA15120)=0;L(0xA15124)=0;loop();}
