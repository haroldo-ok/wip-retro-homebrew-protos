/* the course stream.  every 2.2 m of road is one picture, ground and roadside models drawn in 3D on the PC, stored as the tiles and
   map cells that differ from the one before and packed as bits.  the same projection that drew those pictures places the cars.
   reading ahead happens while the console waits for the video blank: road_work() does a little at a time */
#include "tg.h"
const Stage*S;u16 hs_tab[448];u8 hs_dirty;s16 vs_sky,road_hor,shearK;
#define CW 44
static u16 map[28][64];static u16 disp;static s8 dside;static const u32*set;static const u8*kind;static s16 skyx,lcu,lhor,lsky;
extern void lean_tab(u16*h,s32 x,s32 d,s16 sky);
extern struct{const u8*rec;u32*px;const u32*set;}mt;extern void make_tiles(u16 n);
extern u16 dec_count(void);extern u8*dec_tiles(u8*out,u16 n,const u8*kind,u16*slots);extern void dec_cells(u16 most);extern struct{u16*pair;const u16*at;const u16*news;u16 last;}dcs;extern u16 dec_slot;
extern const u8*bs_p;extern u32 bs_buf;extern s16 bs_cnt;extern u8 dec_end;extern const u8*dec_ctx;extern void cells(const u16*pairs,u16 n,u16*map);extern u16 reftab[64];
static inline s16 hi16(s32 v){__asm__("swap %0":"+d"(v)::"cc");return (s16)v;}
static inline u16 persp_z(u16 z){return z<4096?persp[z]:persp_far[z>>4];}
/* steps read ahead: a ring of four, as tile records then map offsets and words.  the first picture of a course takes the whole of it */
#define TBT 88
#define RSZ 2432
static u8 ring[4][RSZ] __attribute__((aligned(4)));static u16 rnews[4][TBT],rc[4];static u8 rn[4];static u16*rcell[4];static u16 cellat[28*CW];static u16 dstep;static u8 dphase;static u16 dleft;static u8*dout;   /* step being read; 0 not begun, 1 tiles, 2 cells */
/* tiles made ready for the next two steps, with the runs of slots they go to */
static u32 tb[2][TBT*8];static struct{u16 slot,at;}runs[2][TBT];static u8 nrun[2];static u16 ustep,ui,un;static s16 ulast;static u8 busy,loaded;
static u16 stepend(void){return S->fork?S->M+90:S->trunk;}
static void bits_at(u32 at){const u16*p=(const u16*)(stream+at);bs_buf=((u32)p[0]<<16)|p[1];bs_p=(const u8*)(p+2);bs_cnt=16;dec_ctx=huff+5*2048;}
/* a small piece of reading ahead.  FALSE: nothing to do */
bool road_work(void){u16 e;
  if(ustep<=disp+(busy?1:2)&&ustep<dstep){u8 b=ustep&1,r=ustep&3;if(ui==0xFFFF){ui=0;un=rn[r];mt.rec=ring[r];mt.px=tb[b];ulast=-9;nrun[b]=0;}
    if(ui<un){u16 n=un-ui>3?3:un-ui;const u16*q=&rnews[r][ui];make_tiles(n);do{s16 s=*q++&0x7FF;if(s!=ulast+1){runs[b][nrun[b]].slot=s;runs[b][nrun[b]++].at=ui;}ulast=s;ui++;}while(--n);}
    if(ui>=un){runs[b][nrun[b]].at=un;ustep++;ui=0xFFFF;}
    return TRUE;}
  if(dstep>disp+4)return FALSE;e=stepend();if(dstep>=e)return FALSE;
  switch(dphase){
  case 0:if(S->fork&&dstep==S->M){if(!dside)return FALSE;bits_at(S->clip[dside>0?2:0]);}dleft=rn[dstep&3]=dec_count();dout=ring[dstep&3];dphase=1;dec_slot=0xFFFF;break;
  case 1:if(dleft){u8 n=dleft>4?4:dleft;dout=dec_tiles(dout,n,kind,&rnews[dstep&3][rn[dstep&3]-dleft]);dleft-=n;}if(!dleft){rcell[dstep&3]=dcs.pair=(u16*)dout;dcs.at=cellat;dcs.news=rnews[dstep&3];dphase=2;dec_end=0;}break;
  case 2:dec_cells(16);if(dec_end){rc[dstep&3]=(dcs.pair-rcell[dstep&3])>>1;dphase=0;dstep++;}break;}
  return TRUE;}
static void tiles_out(void){u8 b=(disp+1)&1,i;for(i=0;i<nrun[b];i++){u16 at=runs[b][i].at;dmaq(tb[b]+(at<<3),(runs[b][i+1].at-at)<<5,runs[b][i].slot<<5);}loaded=busy=1;}
/* the map cells go out in one blank with the sprites that belong to them.  the map in RAM is laid out like the plane, so
   everything from the first changed row down is a single transfer */
static u16 row0,row1;
static void cells_in(void){const u16*q=rcell[disp&3];u16 n=rc[disp&3];if(n){u16 a=q[0]&~127,b=(q[(n-1)*2]&~127)+CW*2;if(a<row0)row0=a;if(b>row1)row1=b;cells(q,n,map[0]);}loaded=0;}
static inline s32 seps(u16 q){return (s32)fork_sep[q]<<16;}
/* the camera of the picture now showing: the projection the pictures were drawn with */
static s32 slope,ax,ycam;static u16 okmax;
static void project(void){u16 c=disp;const u32*X=S->x+c,*Y=S->y+c;s16 g;u16 lim=(S->fork?S->M+96:S->n-1)-c;
  slope=((s32)(X[8]-X[0]))>>3;ax=-(s32)X[0];g=((s32)(Y[8]-Y[0]))>>16;
  if(dside&&c>=S->M){u16 q=c-S->M;s32 a=seps(q),b=(seps(q+8)-a)>>3;if(dside>0){ax-=a;slope+=b;}else{ax+=a;slope-=b;}}
  road_hor=103+((g*18)>>8);if(road_hor>126)road_hor=126;if(road_hor<84)road_hor=84;vs_sky=120-road_hor;
  skyx=-(s16)(mul16(slope>>11,193)>>13);ycam=(s32)Y[0]+((s32)384<<16);okmax=lim>88?88:lim;}
void road_load(u8 st){u16 i;S=&stages[st];
  set=sets+((u16)st<<10);kind=kinds+((u16)st<<8);
  {u32*t=tb[0];for(i=0;i<16;i++){u16 j;for(j=0;j<8;j++)*t++=i*0x11111111UL;}dma_now(tb[0],512,0);}
  dma_now(S->gtiles,S->ntile*32,SKYT*32);vfill(VA,4096,0);dma_now(S->smap,22*128,VB);for(i=22;i<32;i++)dma_now(S->smap+21*64,128,VB+i*128);
  set_pal(stage_pal+st*48,0,48);set_pal(pal_cars,48,16);cache_init(SKYT+S->ntile,TREND-HERO_MAX);
  for(i=0;i<64;i++)reftab[i]=((i&0x30)<<7)|((i&8)?0x4000:0)|((i&7)<<8);memset(map,0,sizeof map);{u16*q=cellat,a=0;for(i=0;i<28;i++){u16 j;for(j=0;j<CW;j++){*q++=a;a+=2;}a+=128-CW*2;}}
  /* the first picture, with the screen dark: too big for the usual buffers, so its tiles go over in pieces */
  mt.set=set;disp=0;dside=0;loaded=busy=0;bits_at(S->clip[1]);
  {u16 n=dec_count(),at;u16*nw=(u16*)tb[1];n|=dec_count()<<8;dec_slot=0xFFFF;rcell[0]=dcs.pair=(u16*)dec_tiles(ring[0],n,kind,nw);dcs.at=cellat;dcs.news=nw;dec_end=0;while(!dec_end)dec_cells(200);rc[0]=(dcs.pair-rcell[0])>>1;
    mt.rec=ring[0];for(at=0;at<n;at++){mt.px=tb[0];make_tiles(1);dma_now(tb[0],32,(nw[at]&0x7FF)<<5);}}
  dstep=1;dphase=0;ustep=1;ui=0xFFFF;cells_in();project();dma_now(map,sizeof map,VA);lcu=lhor=lsky=999;hs_dirty=1;}
void road_step(u16 pos,s8 side,s16 cu){u8 n;busy=0;row0=0xFFFF;row1=0;if(S->fork&&!dside&&side)dside=side;
  /* one step a frame, or two when the picture has fallen behind */
  for(n=pos>disp+3?2:1;n;n--){u16 next=disp+1;if(next>=stepend()||(S->fork&&next==S->M&&!dside))break;
    if(pos>disp+2)while(ustep<=next)road_work();
    if(ustep<=next)break;
    if(!loaded)tiles_out();if(pos<=disp)break;disp=next;cells_in();if(n==1||pos<=disp)break;}
  if(row1){project();dmaq((u8*)map+row0,row1-row0,VA+row0);}
  /* lean: lines shift in proportion to how close their ground is, as if the camera moved sideways and tilted a little */
  cu&=~3;shearK=mul16(cu,171);
  if(cu!=lcu||road_hor!=lhor||skyx!=lsky){lcu=cu;lhor=road_hor;lsky=skyx;hs_dirty=1;lean_tab(hs_tab,(-16L<<16)+mul16(road_hor,shearK),shearK,skyx);}}
/* is the road in plain view that many nodes ahead?  worked out with the pictures */
bool road_seen(u16 k){u16 i=disp,b;if(S->fork&&i>=S->M&&dside>0)i+=90;b=k<3?0:((k-1)*13)>>6;if(b>15)b=15;return (S->seen[i]>>b)&1;}
/* one node: metres Q7 across and below the camera */
static inline void node(u16 k,s8 br,s16*x,s16*y){u16 i=disp+k;s32 X=(s32)S->x[i]+ax-(mul16(hi16(slope),k)<<16)-(s32)((u32)(u16)slope*(u16)k);s16 v=hi16(X);if(br&&i>S->M){s16 q=fork_sep[i-S->M];v+=br>0?q:-q;}*x=v;*y=hi16(ycam-(s32)S->y[i]);}
bool road_point(s32 z,s16 u,s8 br,s16*x,s16*y,u16*Pp){u16 k,P;s16 fr,ax_,ay,bx,by;if(z<300||z>(s32)(okmax-2)<<8)return FALSE;
  k=z>>8;fr=z&255;node(k,br,&ax_,&ay);if(k<14&&fr){node(k+1,br,&bx,&by);ax_+=mul16(bx-ax_,fr)>>8;ay+=mul16(by-ay,fr)>>8;}
  P=persp_z(z);*Pp=P;ax_+=u;{s16 d=hi16((mul16(ay,P)<<1)+0x8000);*y=road_hor+d;*x=160+hi16(mul16(ax_,P)<<1)-hi16(mul16(d,shearK));}return TRUE;}
