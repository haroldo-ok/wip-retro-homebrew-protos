/* Picture engine. The CPU unpacks the next circuit frame into RAM while the vertical interrupt streams finished tiles into the
   hidden tile bank; once everything has arrived the page, sprites and sky scroll all change inside one blank. */
#include "video.h"
#include "scene.h"
#include "gfx.h"
#include "scene_res.h"
extern u16 dec_frame(const u8*,u32*,u16*,u32,const void*,const void*,const u16*,const void*);
extern u16 dec_frame_m(const u8*,u32*,u16*,u32,const void*,const void*,const u16*,const void*);
extern u32*volatile dec_ready; extern u16*volatile dec_nt;
static u32 tbuf[BANK_TILES*8];
static u16 nt[VIEW_ROWS*40];
static u16 solid[32]; static u16 baseattr=0x8000; u16 pal[64];
static u16 satb[2][80*4]; static u16 vsb[2][40];
typedef struct{const void*src;u16 dst,words;}job_t;
#define NJ 40
static job_t jq[2][NJ]; static u16 jn[2];
static u16 bb;                                       /* buffer being built */
static u16 sn;
/* hand-over to the interrupt */
static volatile u16 act,ddone,ntdone; static volatile u16 minvb; static u8*volatile tsent; static volatile u16 jpos,ibuf; static u16 bank,tbase;
u16 vhist[8];volatile u16 vbl,vticks,pics; s16 shake;
u16 v_tb,v_mir,v_len;
static const u16 lens[3]=TRK_LENS,bases[3]=TRK_BASE; static const u32*foff; static const u8*sideb; static const void*pairs;
static u16 ntc[4][VIEW_ROWS][7];                     /* ready-made VDP words for the 22 name-table rows: [mirrored*2+page] */
#define CTL ((vu32*)0xC00004)
#define CTW ((vu16*)0xC00004)
void dma(const void*src,u16 vram,u16 words){DMA_doDma(DMA_VRAM,(void*)src,vram,words,2);}
#ifdef PROF
/* scanlines since boot */
u32 vclock(void){u16 t,v;do{t=vticks;v=GET_VCOUNTER;}while(t!=vticks);return (u32)t*262+(v>=224?v-224:v+38);}
u32 prof[8];
#endif
static void nt_words(void){u16 m,p,r;
  for(m=0;m<2;m++)for(p=0;p<2;p++)for(r=0;r<VIEW_ROWS;r++){
    u32 a=((u32)&nt[(m?VIEW_ROWS-1-r:r)*40])>>1; u32 v=V_A+(p?0x1000:0)+r*128; u32 c=VDP_DMA_VRAM_ADDR(v); u16*q=ntc[m*2+p][r];
    q[0]=0x9328;q[1]=0x9400;q[2]=0x9500|(a&255);q[3]=0x9600|((a>>8)&255);q[4]=0x9700|((a>>16)&0x7F);q[5]=c>>16;q[6]=c;}}
static void nt_send(u16 page,u16 r0,u16 r1){const u16*q=ntc[(v_mir?2:0)+page][r0];u16 r;*CTW=0x8F02;
  for(r=r0;r<r1;r++){*CTL=*(const u32*)q;q+=2;*CTL=*(const u32*)q;q+=2;*CTW=*q++;*CTW=*q++;*CTW=*q++;}}
#define ROWCOST 64
#define BUDGET 3100
volatile u16 klatch;
static void vint(void){
  s16 bud=BUDGET;u16 n;
  vbl++;vticks++;JOY_update();klatch|=JOY_readJoypad(JOY_1);
  if(!act)return;
  Z80_enableBusProtection();
  { u8*r=(u8*)dec_ready; u16 av=(r-tsent)>>1; n=av>bud?bud:av; n&=~15; if(n){dma(tsent,tbase+(u16)(tsent-(u8*)tbuf),n);tsent+=(u32)n<<1;bud-=n+20;} }
  while(jpos<jn[ibuf]){job_t*j=&jq[ibuf][jpos]; if(j->words+20>bud)goto out; dma(j->src,j->dst,j->words);bud-=j->words+20;jpos++;}
  if(ntdone<VIEW_ROWS){ u16 k=(v_mir?(u32)((u8*)&nt[VIEW_ROWS*40]-(u8*)dec_nt):(u32)((u8*)dec_nt-(u8*)nt))/80; if(ddone)k=VIEW_ROWS;
    n=ntdone;while(n<k&&bud>=ROWCOST){n++;bud-=ROWCOST;} if(n>ntdone){nt_send(bank,ntdone,n);ntdone=n;} }
  if(ddone&&tsent==(u8*)dec_ready&&ntdone==VIEW_ROWS){
    if(vbl>=minvb&&bud>=390){
      DMA_doDma(DMA_VSRAM,vsb[ibuf],0,40,2);dma(satb[ibuf],V_SAT,320);
      if(vbl<8)vhist[vbl]++;act=0;vbl=0;pics++;
    }
  }
out:
  Z80_disableBusProtection();
}
void job(const void*src,u16 vram,u16 words){u16 k=jn[bb];if(k<NJ){job_t*j=&jq[bb][k];j->src=src;j->dst=vram;j->words=words;jn[bb]=k+1;}}
void spr(s16 x,s16 y,u16 size,u16 attr){u16*s;if(sn>=79||x<=-32||x>=320||y<=-32||y>=224)return;s=&satb[bb][sn<<2];s[0]=y+128;s[1]=size<<8|(sn+1);s[2]=attr;s[3]=x+128;sn++;}
u16 sprites_left(void){return 79-sn;}
void pic_begin(void){bb^=1;sn=0;jn[bb]=0;}
void pic_flush(void){while(act);}
const side_t*side_at(u16 p){return(const side_t*)(sideb+(u32)p*SIDE_SZ);}
static void sky_scroll(const side_t*s){
  u16*v=vsb[bb];s32 y=((s32)s->hy<<4)-(s32)s->hs*10;s16 st=s->hs;s16 i;u16 a=(bank?256:0)+shake;s16 lo,hi,ba;
  if(s->fl&32){lo=-160;hi=176;ba=8;}else{lo=0;hi=336;ba=504;}
  if(v_mir){y+=(s32)st*19;st=-st;}
  for(i=0;i<20;i++){s32 k=y>>4;s16 q=k<lo?lo:k>hi?hi:(s16)k;*v++=a;*v++=(ba-q)&511;y+=st;}
}
void pic_show(u16 pos,u16 minv){
  u16*s;
  if(!sn){s=satb[bb];s[0]=0;s[1]=0;s[2]=0;s[3]=0;}else satb[bb][((sn-1)<<2)+1]&=0xFF00;
  pic_flush();
  bank^=1;tbase=(bank?T_BANK1:T_BANK0)*32;sky_scroll(side_at(pos));
  dec_ready=tbuf;dec_nt=v_mir?&nt[VIEW_ROWS*40]:nt;tsent=(u8*)tbuf;jpos=0;ibuf=bb;ddone=0;ntdone=0;minvb=minv;act=1;
#ifdef PROF
  u32 a=vclock();
#endif
  (v_mir?dec_frame_m:dec_frame)(b_stream+foff[pos],tbuf,nt,baseattr|(bank?T_BANK1:T_BANK0),pairs,b_dict,solid,b_lib+(u32)v_tb*LIB_TILES*32);
  ddone=1;
#ifdef PROF
  prof[0]+=vclock()-a;prof[1]++;
#endif
}
void video_scene(u16 t){
  v_mir=t>=3;v_tb=v_mir?t-3:t;v_len=lens[v_tb];foff=(const u32*)b_foff+bases[v_tb];sideb=b_side+(u32)bases[v_tb]*SIDE_SZ;pairs=b_pairs+(u32)v_tb*4096;
  memcpy(pal,b_scenepal+t*64,64);
}
void sky_plane(void){u16 r,c;static u16 row[40];for(r=0;r<64;r++){u16 a=TILE_ATTR_FULL(PAL1,0,0,0,T_SKY+b_skymap[r]);for(c=0;c<40;c++)row[c]=a;DMA_doDma(DMA_VRAM,row,V_B+r*128,40,2);}}
/* dim: scenery loses its priority bit, so shadow mode halves it while text and cars stay bright */
void video_dim(u16 on){u16 i;pic_flush();baseattr=on?0:0x8000;for(i=0;i<32;i++)solid[i]=(i&15)?baseattr|TILE_ATTR_FULL(i>>4,0,0,0,T_SOLID+(i&15)):baseattr;VDP_setHilightShadow(on);}
static void pal_put(u16 lv){u16 i;static u16 q[64];for(i=0;i<64;i++){u16 c=pal[i],r=(c>>1)&7,g=(c>>5)&7,b=(c>>9)&7;r=(r*lv)>>3;g=(g*lv)>>3;b=(b*lv)>>3;q[i]=b<<9|g<<5|r<<1;}
  i=vticks;while(i==vticks);SYS_disableInts();DMA_doDma(DMA_CRAM,q,0,64,2);SYS_enableInts();}
void fade_in(void){u16 l;for(l=1;l<=8;l++){pal_put(l);u16 t=vticks;while(t==vticks);}}
void fade_out(void){u16 l;pic_flush();for(l=8;l--;){pal_put(l);u16 t=vticks;while(t==vticks);}}
/* safe upload outside the picture pipeline (menus, loading) */
void load(const void*src,u16 tile,u16 n){u16 t=vticks;const u8*p=src;while(n){u16 k=n>180?180:n;while(t==vticks);t=vticks;SYS_disableInts();Z80_enableBusProtection();dma(p,tile*32,k*16);Z80_disableBusProtection();SYS_enableInts();p+=k*32;tile+=k;n-=k;}}
void video_init(void){
  u16 i;static u32 t[8];
  SYS_disableInts();
  VDP_setEnable(FALSE);
  VDP_setScreenWidth320();VDP_setPlaneSize(64,64,FALSE);
  VDP_setBGAAddress(V_A);VDP_setBGBAddress(V_B);VDP_setWindowAddress(V_WIN);VDP_setSpriteListAddress(V_SAT);VDP_setHScrollTableAddress(V_HS);
  VDP_setScrollingMode(HSCROLL_PLANE,VSCROLL_COLUMN);VDP_setBackgroundColor(0);
  DMA_doVRamFill(0,0,0,1);VDP_waitDMACompletion();VDP_setAutoInc(2);
  for(i=0;i<16;i++){u16 k;for(k=0;k<8;k++)t[k]=i*0x11111111UL;dma(t,(T_SOLID+i)*32,16);}
  video_dim(0);
  dma(b_sky,T_SKY*32,SKY_TILES*16);sky_plane();
  VDP_setWindowOnBottom(6);
  nt_words();
  SYS_setVIntCallback(vint);SYS_enableInts();
}
