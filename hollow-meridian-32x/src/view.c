/* Frame set-up, palette, vertical blank, job hand-over to the slave SH-2. */
#include "32x.h"
#include "render.h"
#include "internal.h"
#include "sound.h"
View vw;u8*fb;u16 dl[DLWORDS+80] ALIGN16,*dlp=dl;s16 colx[320] ALIGN16;Seg segs[48] ALIGN16;FSeg fsegs[2][48] ALIGN16;Row rows[NROW] ALIGN16;u16 claim_[8] ALIGN16;u8 fxlut[1024] ALIGN16;
u8 ground[GROUND_SIZE] ALIGN16;u8 lutram[LUT_SIZE] ALIGN16;u8*matlut=lutram;s8 sunv[3];const u8*fxl;
static RowS rs[NROW];static s16 rs_h=-1;
vu32 vblanks;vu16 padlatch;vu32 mars_pwdt_ovf_count,mars_swdt_ovf_count;
const u8 circ[65]={255,255,255,255,255,255,255,254,254,253,253,252,251,251,250,249,248,247,246,244,243,242,240,239,237,236,234,232,230,228,226,224,222,219,217,214,212,209,206,203,200,197,193,190,186,182,178,174,169,165,160,155,149,143,137,131,124,116,108,99,89,77,63,45,0};
const u8 ink[5][16]={{0,1,2,2,2,2,3,3,4},{0,1,32,32,31,31,30,30,29},{0,1,26,26,26,25,25,24,24},{0,1,32,31,30,36,36,35,35},{0,1,4,4,4,4,4,4,4}};
void geom_begin(void);
static u16 palsrc[256];static u16 palout[256] ALIGN16;static vu16 palflag[8] ALIGN16;static u8 curb=255,curr=255;
#define PF (((vu16*)UNCACHED(palflag))[0])
static u16 scr;
/* ---- interrupts */
void pri_vbi_handler(void){
  static u16 prev;u16 p;++vblanks;
  if(PF){const u32*s=(const u32*)UNCACHED(palout);vu32*d=(vu32*)&MARS_CRAM;int i;for(i=32;i;--i){d[0]=s[0];d[1]=s[1];d[2]=s[2];d[3]=s[3];d+=4;s+=4;}PF=0;}
  p=MARS_SYS_COMM8;padlatch|=p&~prev;prev=p;
}
void pri_cmd_handler(void){}
void sec_cmd_handler(void){}
void vsync(void){u32 v=vblanks;while(vblanks==v);}
/* ---- palette */
void pal_load(const u8*raw){const u16*s=(const u16*)raw;int i;for(i=0;i<256;++i)palsrc[i]=s[i];curb=curr=255;}
void pal_set(u8 br,u8 red){
  int i;if(br==curb&&red==curr)return;while(PF);curb=br;curr=red;
  for(i=0;i<256;++i){u32 c=palsrc[i],r=c&31,g=(c>>5)&31,b=c>>10;
    if(red){r+=((31-r)*red)>>4;g-=(g*red)>>4;b-=(b*red)>>4;}
    if(br<32){r=(r*br)>>5;g=(g*br)>>5;b=(b*br)>>5;}
    ((vu16*)UNCACHED(palout))[i]=(b<<10)|(g<<5)|r;}
  PF=1;}
/* ---- set-up */
void render_init(void){
#ifdef PROF
  SH2_WDT_WTCSR_TCNT=0x5A00;SH2_WDT_WTCSR_TCNT=0xA53E;
#endif
  int i,j;while(!(MARS_SYS_INTMSK&MARS_SH2_ACCESS_VDP));
  MARS_VDP_DISPMODE=MARS_224_LINES|MARS_VDP_MODE_256;scr=MARS_VDP_FBCTL&1;
  for(j=0;j<2;++j){vu16*l=(vu16*)&MARS_FRAMEBUFFER;vu32*p=(vu32*)(0x24000200);
    for(i=0;i<256;++i)l[i]=(i<224?i:224)*160+0x100;
    for(i=0;i<225*80;++i)p[i]=0x01010101;
    scr^=1;MARS_VDP_FBCTL=scr;while((MARS_VDP_FBCTL&1)!=scr);}
  fb=(u8*)0x24000200;pal_set(0,0);
}
void load_arena(u8 l){
  const u32*s=(const u32*)(ground_px+(u32)l*GROUND_SIZE);u32*d=(u32*)ground;int i;
  for(i=GROUND_SIZE/4;i;--i)*d++=*s++;
  s=(const u32*)(mat_lut+(u32)l*LUT_SIZE);d=(u32*)lutram;for(i=LUT_SIZE/4;i;--i)*d++=*s++;
  s=(const u32*)(fx_lut+(u32)l*1024);d=(u32*)fxlut;for(i=256;i;--i)*d++=*s++;
  vw.pano=pano_px+(u32)l*(1280*112);vw.horcol=hor_col[l];pal_load(pal_level+(u32)l*512);
  for(i=0;i<3;++i)sunv[i]=sun_dir[l*3+i];rs_h=-1;
}
static void rows_static(void){       /* distance, texture step and texture level of every row below the horizon */
  int i,b;rs_h=vw.h;
  for(i=0;i<NROW;++i){s32 z=((s32)vw.h*FOCAL*2)/(2*i+1);const u8*t=ground;for(b=0;b<NBAND&&z>=band_z[b];++b)t+=(u32)band_n[b]*band_n[b];
    rs[i].z=z;rs[i].lat=((s32)vw.h<<16)/(2*i+1)*2;rs[i].band=b;rs[i].tex=b<NBAND?t:0;rs[i].k=b>=NBAND?0:band_n[b]==256?0:band_n[b]==128?1:band_n[b]==64?2:band_n[b]==32?3:4;}
}
static void view_tables(void){
  int i;s32 s=isin(vw.hd),c=icos(vw.hd);
  dlp=dl;geom_begin();if(vw.bg!=BG_WORLD)return;
  {int h=(((u32)vw.hd*1280)>>16)+1280;for(i=0;i<320;++i){int x=h+sky_x[i];while(x>=1280)x-=1280;colx[i]=x;}}
  if(rs_h!=vw.h)rows_static();
  /* lean: blocks of 8 columns shift vertically by whole pixels; collect the runs (block edges keep the inner loops fast) */
  {Seg*g=segs;s32 a=-156*vw.tilt+1024;int cur=vw.bob+(a>>11);g->x0=0;g->dy=cur;for(i=8;i<320;i+=8){int t;a+=vw.tilt*8;t=vw.bob+(a>>11);if(t!=cur){g->x1=i;++g;g->x0=i;g->dy=t;cur=t;}}g->x1=320;vw.nseg=g-segs+1;}
  {int k,lo=999,hi=-999,n=0;for(k=0;k<vw.nseg;++k){const Seg*g=&segs[k];int a=g->x0,b=g->x1;if(g->dy<lo)lo=g->dy;if(g->dy>hi)hi=g->dy;
    fsegs[0][k].n=(b-a)>>3;fsegs[0][k].off=-g->dy*(int)sizeof(Row);fsegs[0][k].x=a-160;if(a<16)a=16;if(b>304)b=304;if(a<b){fsegs[1][n].n=(b-a)>>3;fsegs[1][n].off=-g->dy*(int)sizeof(Row);fsegs[1][n++].x=a-160;}}
  vw.nseg1=n;for(k=0;k<NROW&&!rs[k].tex;++k);vw.lofast=hi+k;vw.hifast=NROW+lo;}
  for(i=0;i<NROW;++i){Row*r=&rows[i];const RowS*q=&rs[i];int k=q->k,sh;u32 X,Y;s32 dx,dy;
    r->tex=q->tex;if(!q->tex)continue;
    X=((u32)vw.cx<<4)+(((q->z>>2)*s)>>9);Y=((u32)vw.cy<<4)+(((q->z>>2)*c)>>9);      /* 1/16 units */
    dx=((q->lat>>8)*(c>>3))>>4;dy=-(((q->lat>>8)*(s>>3))>>4);                       /* 16.16 units per pixel */
    r->u=X<<(7-k);r->v=Y<<(15-2*k);r->du=dx>>(5+k);sh=3-2*k;r->dv=sh>=0?(u32)dy<<sh:(u32)(dy>>-sh);r->u+=(s32)r->du>>1;r->v+=(s32)r->dv>>1;
    r->mu=(256>>k)-1;r->mv=((256>>k)-1)<<(8-k);}
}
/* ---- slave jobs */
static u16 jobno;
#define PURGE() do{CacheControl(0);CacheControl(SH2_CCTL_CP|SH2_CCTL_CE);}while(0)       /* each processor has its own cache */
#define JOB(n) do{jobno+=16;MARS_SYS_COMM12=jobno|(n);}while(0)
static void jobwait(void){while((u16)MARS_SYS_COMM14!=(u16)MARS_SYS_COMM12);}
#define CL ((vu16*)UNCACHED(claim_))
#define SCR (*(vu16*)UNCACHED(&scr))
static void fbwait(void){while((MARS_VDP_FBCTL&1)!=SCR);}
/* the slave starts on the background as soon as the view is known (it waits for the page flip by itself) while the master
   composes the scene; then the master works on the queued models and the rows from the bottom, whoever is free helps the other */
void view_begin(void){view_tables();jobwait();CL[0]=vw.y0;CL[1]=vw.y1;geom_open();JOB(1);}
void draw_scene(void){
  *dlp=0;geom_jobs();PF_(1);
  geom_master();PF_(2);fbwait();PF_(3);bg_master();PF_(4);jobwait();poly_count+=geom_slave_polys();
  PURGE();JOB(2);fg_pass(0);PF_(5);jobwait();PF_(6);
}
void flip(void){fbwait();SCR^=1;MARS_VDP_FBCTL=SCR;}
int secondary(void){
  u16 last=0;MARS_SYS_COMM14=0;while(!(MARS_SYS_INTMSK&MARS_SH2_ACCESS_VDP));
  slave_sound_init();
  for(;;){u16 j=MARS_SYS_COMM12;int d;if(j==last){for(d=12;d;--d)__asm__ volatile("nop");continue;}last=j;
    PURGE();
    if((j&15)==1){fbwait();bg_slave();geom_slave();}else if((j&15)==2)fg_pass(1);
    MARS_SYS_COMM14=j;}
}

#ifdef PROF
u32 prof[8],pfl;u16 dbgv[2];
#endif
