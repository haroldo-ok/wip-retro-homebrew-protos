/* Volta Gorge 32X shell. COMM map after boot:
   0 command to 68000 (0 = idle)  2 its argument     4 slave job (0 = idle)   6 sound effect to slave
   8 pad from 68000               10 vblank counter  12 engine pitch|volume   14 drum hit from 68000   (2,12,14 carry save data while parked) */
#include "../core/r32.h"
#define R16(a) (*(volatile u16*)(a))
#define R32(a) (*(volatile u32*)(a))
#define COMM(n) R16(0x20004020+(n))
#define DISPMODE R16(0x20004100)
#define FBCTL R16(0x2000410A)
#define CRAM ((volatile u16*)0x20004200)
#define FB ((volatile u16*)0x24000000)
#define PIX ((u8*)0x24000200)
#define UNC(v) (*(volatile __typeof__(v)*)((u32)&(v)|0x20000000))
#define RAM __attribute__((section(".sdata"),aligned(16),noinline))
#define BANDS 7
#ifdef BENCH                        /* uncapped: one tick per frame, no waiting for vblank */
#define WAITFLIP(x)
#define TICKDUE (i<1)
#else
#define WAITFLIP(x) while((FBCTL&1)!=(x))
#define TICKDUE ((u16)(COMM(10)-last)>=2)
#endif
static struct{const Poly*list;int n,fs,lo,hi;}job __attribute__((aligned(16)));
u32 stat_frames __attribute__((aligned(16)));u32 stat_ticks;
/* ---- slave: drawing + PWM */
#define NS 256
#define RATE 22050
extern const s8*const sfx_ptr[];extern const int sfx_len[];extern const s8 eng_loop[];extern const int eng_len;
static s32 sbuf[2][NS] __attribute__((aligned(16)));static int sbi;
typedef struct{const s8*p;u32 pos,end;int l,r;}Voice;static Voice vo[6];static u32 epos;static int evol;
static void voice(int k,int id,int l,int r){vo[k].p=sfx_ptr[id];vo[k].end=sfx_len[id];vo[k].pos=0;vo[k].l=l;vo[k].r=r;}
void slave_mix(void);
RAM void slave_mix(void){int i,k,c,es,ev;static s32 ml[NS/2],mr[NS/2];s32*o;static int nv;
 R32(0xFFFFFF9C)=0;R32(0xFFFFFF90)=(u32)sbuf[sbi]|0x20000000;R32(0xFFFFFF98)=NS;R32(0xFFFFFF9C)=0x18E5;sbi^=1;o=(s32*)((u32)sbuf[sbi]|0x20000000);
 c=COMM(6);if(c){COMM(6)=0;nv=nv==1?0:1;voice(nv,c&15,c&0x100?40:64,c&0x200?40:64);}
 c=COMM(14);if(c){COMM(14)=0; /* up to two drums: ids in the low byte, velocities in the high one */
  for(k=0;k<2;k++,c>>=4){static const u8 id[10]={0,10,11,12,15,16,17,18,19,20},sl[10]={0,2,3,4,4,5,3,3,3,3},gl[10]={0,50,44,18,20,30,34,46,42,30},gr[10]={0,50,44,30,30,26,38,30,42,46};int n=c&15,v=c>>8&15;if(n&&n<10)voice(sl[n],id[n],gl[n]*v>>4,gr[n]*v>>4);}}
 c=COMM(12);es=(c>>8)*2;ev=(c&255);
 for(i=0;i<NS/2;i++){int e;if(evol!=ev&&!(i&3))evol+=evol<ev?1:-1;e=(eng_loop[epos>>8]*evol)>>1;epos+=es<<1;if((int)(epos>>8)>=eng_len)epos-=(u32)eng_len<<8;ml[i]=mr[i]=e;}
 for(k=0;k<6;k++){Voice*v=&vo[k];const s8*p=v->p;u32 q=v->pos,e=v->end;int l=v->l,r=v->r;if(q>=e)continue;for(i=0;i<NS/2&&q<e;i++,q++){int s=p[q];ml[i]+=s*l;mr[i]+=s*r;}v->pos=q;}
 for(i=0;i<NS/2;i++){int l=(ml[i]>>5)+522,r=(mr[i]>>5)+522;if(l<4)l=4;if(l>1038)l=1038;if(r<4)r=4;if(r>1038)r=1038;{static int pl=522,pr=522;o[0]=((pl+l)>>1)<<16|((pr+r)>>1);o[1]=l<<16|r;pl=l;pr=r;}o+=2;}}
static void setsr(u32 v){__asm__ volatile("ldc %0,sr"::"r"(v));}
static void purge(void){*(volatile u8*)0xFFFFFE92=0x11;}
RAM static void park(void){COMM(6)=0x5AFE;while(COMM(4));}
void slave_main(void){int i,s;for(i=0;i<6;i++)vo[i].pos=vo[i].end=0;epos=0;evol=0;sbi=0;for(i=0;i<NS;i++)sbuf[0][i]=sbuf[1][i]=522<<16|522;
 R32(0xFFFFFFB0)=1;R32(0xFFFFFF9C)=0;R32(0xFFFFFF94)=0x20004034;*(volatile u8*)0xFFFFFE72=0;R32(0xFFFFFFA8)=66;R16(0xFFFFFEE2)=(R16(0xFFFFFEE2)&0xF0FF)|0x0400;
 R16(0x20004038)=1;R16(0x20004038)=1;R16(0x20004038)=1;R16(0x20004032)=1044;R16(0x20004030)=0x0185;
 for(s=1;s<522;s++)for(i=0;i<16;i++){while(R16(0x20004038)&0x8000);R16(0x20004038)=s;} /* ramp: no power-on click */
 slave_mix();setsr(0x20);
 for(;;){int c=COMM(4);if(!c)continue;
  if(c==1){purge();WAITFLIP((u16)UNC(job.fs));
   for(i=0;i<BANDS;i++){if(i>=UNC(job.hi))break;UNC(job.lo)=i+1;raster(UNC(job.list),UNC(job.n),PIX,SW,i*32,i*32+32);}COMM(4)=0;}
  else if(c==2){setsr(0xF0);R32(0xFFFFFF9C)=0;park();COMM(6)=0;slave_mix();setsr(0x20);}}}
/* ---- master */
static void cmd68(int c,int a){while(COMM(0));COMM(2)=a;COMM(0)=c;}
static void wait_slave(void){while(COMM(4));}
/* save RAM shares the cartridge bus: both SH-2s wait in SDRAM while the 68000 uses it */
RAM static void save_xfer(int c){COMM(0)=c;while(COMM(0));}
#define NSAVE 12
/* words: 'V2', six best laps, unlocks, survival record, class, spare, checksum. A first-edition save ('VG1', three laps) is converted. */
static void save(int write){int i,ok;u16 v[NSAVE],sum=0x5A32;wait_slave();while(COMM(0));COMM(12)=0;COMM(6)=0;COMM(4)=2;while(COMM(6)!=0x5AFE);
 if(write){v[0]=0x5632;for(i=0;i<6;i++)v[1+i]=G.best[i];v[7]=G.unlock;v[8]=G.survbest;v[9]=G.cls;v[10]=0;for(i=0;i<NSAVE-1;i++)sum=(sum<<1|sum>>15)^v[i];v[NSAVE-1]=sum;}
 for(i=0;i<NSAVE;i++){COMM(2)=i;COMM(12)=write?v[i]:0;save_xfer(write?4:3);if(!write)v[i]=COMM(12);}
 if(!write){for(i=0;i<NSAVE-1;i++)sum=(sum<<1|sum>>15)^v[i];
  if(v[0]==0x5632&&sum==v[NSAVE-1]){for(i=0;i<6;i++)G.best[i]=v[1+i]>9000?0:v[1+i];G.unlock=v[7]&31;G.survbest=v[8];G.cls=v[9]>2?1:v[9];}
  else if(v[0]==0x5647&&v[1]>>8=='1'){u16 b[3];b[0]=(v[1]&255)<<8|v[2]>>8;b[1]=(v[2]&255)<<8|v[3]>>8;b[2]=(v[3]&255)<<8|v[4]>>8;ok=1;for(i=0;i<3;i++)if(b[i]>9000)ok=0;for(i=0;i<3&&ok;i++)G.best[i]=b[i];}}
 COMM(12)=0;COMM(14)=0;COMM(4)=0;}
static u16 pal[256];
static void upload(const Course*c,int flash){int i;set_palette(pal,c);for(i=1;i<256;i++)if(flash){int r=(pal[i]&31)+20,g=pal[i]&0x3e0,b=pal[i]&0x7c00;pal[i]=(r>31?31:r)|((g*3>>2)&0x3e0)|((b*3>>2)&0x7c00);}
 while(!(FBCTL&0x8000));for(i=0;i<256;i++)CRAM[i]=pal[i]|0x8000;}
static void vinit(void){int f,i;while(!(R16(0x20004000)&0x8000));DISPMODE=1;for(f=0;f<2;f++){int s=FBCTL&1;volatile u32*p;for(i=0;i<256;i++)FB[i]=0x100+(i<224?i*160:0);p=(volatile u32*)PIX;for(i=0;i<SW*SH/4;i++)p[i]=0x0F0F0F0F;FBCTL=s^1;while((FBCTL&1)!=(s^1));}}
int main(void){int w=0,fs,oldpal=-1,oldfl=0,music=-1,lp=0,lf=0,i;u16 last;
 vinit();game_init();save(0);fs=FBCTL&1;UNC(job.lo)=BANDS;UNC(job.hi)=0;last=COMM(10);G.dirty=0;
 plist=plists[0];game_view();
 for(;;){int n;const Poly*lst=plist;
  /* list `lst` is ready, the last frame's flip is pending: the slave waits for it and starts at the top */
  n=npoly;UNC(job.list)=lst;UNC(job.n)=n;UNC(job.fs)=fs;UNC(job.lo)=0;UNC(job.hi)=BANDS;COMM(4)=1;lp=G.pal_track;lf=G.flash>0;
  /* meanwhile run the rules and transform the next view */
  
#ifndef BENCH
  while(!TICKDUE);
#endif
  for(i=0;i<4&&TICKDUE;i++){last+=2;game_tick(COMM(8));stat_ticks++;if(G.sfx)COMM(6)=G.sfx-1+0x10;if(G.music!=music){music=G.music;cmd68(1,music);}}
  if((u16)(COMM(10)-last)>=2)last=COMM(10);
  if(G.scene==SC_RACE&&!G.paused&&!G.dead){int p=20+(G.spd>>1)+(G.surge?22:0);COMM(12)=p<<8|(G.surge?40:26);}else COMM(12)=0x1800;
  view_half=(u16)(COMM(10)-last)>0;w^=1;plist=plists[w];game_view();
  /* then take bands from the bottom until the two CPUs meet */
  WAITFLIP(fs);if(lp!=oldpal||lf!=oldfl){upload(courses[lp],lf);oldpal=lp;oldfl=lf;}
  for(i=BANDS-1;i>=0;i--){if(i<UNC(job.lo))break;UNC(job.hi)=i;raster(lst,n,PIX,SW,i*32,i*32+32);}
  wait_slave();game_hud(PIX,SW);fs^=1;FBCTL=fs;stat_frames++;
  if(G.dirty&&G.scene!=SC_RACE&&G.t>6){save(1);G.dirty=0;}}}
void*memset(void*d,int c,unsigned long n);
void*memset(void*d,int c,unsigned long n){u8*p=d;while(n--)*p++=c;return d;}
unsigned long strlen(const char*s);
unsigned long strlen(const char*s){const char*p=s;while(*p)p++;return p-s;}
