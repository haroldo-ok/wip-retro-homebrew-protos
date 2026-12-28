/* HOLLOW MERIDIAN - Mega Drive version. Drawing, screens, input and sound; the rules live in game.c.
   Plane B: 360-degree panorama (streamed columns) + ground (128 px pattern, new picture every frame), tilted by column scroll.
   Plane A: cockpit and text. Everything that moves in the world is a prerendered multi-size sprite, drawn nearest first. */
#include "game.h"
#include "gfx.h"
#include "sound.h"
#define HOR 112
#define T_FONT 1
#define T_FONT2 (T_FONT+NCH)
#define T_GAUGE (T_FONT2+NCH)
#define T_CK (T_GAUGE+GAUGE_N)
#define T_FX (T_CK+CK_N)
#define T_GND (T_FX+FX_N)
#define T_PANO (T_GND+144)
#define PSLOT 48
#define T_SPR (T_PANO+PSLOT*10)
#define T_SPREND 1536
#define T_SKY 1664              /* 0xD000 */
#define T_HUD 1728              /* opaque HUD letters: A-Z white, 0-9 amber, then amber I X %, white % */
#define T_BIG 1984              /* 0xF800: headline, 16 characters of 4 tiles */
#define PB 0xE000
#define PA 0xC000
#define AT(pal,pr,t) (((pr)<<15)|((pal)<<13)|(t))
#define ROMD(b,o) ((void*)((b)+(o)))
u16 dbg_frames,dbg_ticks,dbg_ent,dbg_spr,dbg_skip,dbg_load;

#ifdef PROF
u32 prof[10],pfs[10];u16 phist[16],pover;static u16 pcur[10];static u16 pv;extern vu32 vtimer;static u32 pvt;
static u16 pline(void){u16 v=GET_VCOUNTER&0xFF;static u16 last;if(v>=0xE0&&last<0xE0){}last=v;return v>=0xE0?v-0xE0:v+38;}   /* lines since the blank began */
#define P0() pv=pline()
#define P(i) do{u16 n_=pline();{u16 q_=n_>=pv?n_-pv:n_+262-pv;prof[i]+=q_;pcur[i]=q_;}pv=n_;}while(0)
#else
#define P0()
#define P(i)
#endif
/* ------------------------------------------------ colours */
static u16 pal[64],palo[64];static u8 palmul=8;
static void pal_send(u8 red,TransferMethod tm){       /* palmul 0..8 = brightness, red 0..7 = damage tint */
  u16 i;const u16*s=pal;u16*d=palo;
  if(palmul==8&&!red){memcpy(palo,pal,128);}
  else for(i=64;i;--i){u16 c=*s++,r=(c>>1)&7,g=(c>>5)&7,b=(c>>9)&7;r=r*palmul>>3;g=g*palmul>>3;b=b*palmul>>3;if(red){r+=red;if(r>7)r=7;g-=g*red>>3;b-=b*red>>3;}*d++=(b<<9)|(g<<5)|(r<<1);}
  PAL_setColors(0,palo,64,tm);
}
static u16 palred[4][64];
static void pal_prep(void){u8 k;for(k=1;k<4;++k){pal_send(k,CPU);memcpy(palred[k],palo,128);}pal_send(0,CPU);}
static void vsync(void){SYS_doVBlankProcess();++dbg_frames;}
static void waitn(u16 n){while(n--)vsync();}
static void fade_out(void){for(palmul=8;palmul;--palmul){pal_send(0,DMA_QUEUE);waitn(2);}pal_send(0,DMA_QUEUE);vsync();}
static void fade_in(void){for(palmul=1;palmul<8;++palmul){pal_send(0,DMA_QUEUE);waitn(2);}palmul=8;pal_send(0,DMA_QUEUE);vsync();}
static void setpal(u8 line,const u16*p){memcpy(pal+line*16,p,32);}

/* ------------------------------------------------ text */
static u8 txpal=2;
static u8 chr(char c){if(c>='A'&&c<='Z')return c-64;if(c>='0'&&c<='9')return c-21;switch(c){case'-':return 37;case'.':return 38;case'!':return 39;case':':return 40;case'/':return 41;case'%':return 42;case'>':return 43;}return 0;}
static void cell(u16 x,u16 y,u16 t){VDP_setTileMapXY(BG_A,AT(txpal,1,t),x,y);}
static void text2(u16 x,u16 y,const char*s,u16 base){while(*s){u8 c=chr(*s++);cell(x++,y,c?base+c:0);}}
#define text(x,y,s) text2(x,y,s,T_FONT)
#define atext(x,y,s) text2(x,y,s,T_FONT2)
static void num(u16 x,u16 y,u32 v,u8 d,u16 base){char b[9];u8 i=d;b[d]=0;while(i){b[--i]=48+(v%10);v/=10;}text2(x,y,b,base);}
/* text on the instrument panels: opaque tiles, so the ground never shows through */
static void htext(u16 x,u16 y,const char*s,u8 amber){for(;*s;++s,++x){char c=*s;u16 t=T_GAUGE;
  if(c>='0'&&c<='9')t=T_HUD+26+c-'0';else if(amber&&c=='I')t=T_HUD+36;else if(amber&&c=='X')t=T_HUD+37;else if(c>='A'&&c<='Z')t=T_HUD+c-'A';cell(x,y,t);}}
static void hnum(u16 x,u16 y,u32 v,u8 d){char b[9];u8 i=d;b[d]=0;while(i){b[--i]=48+(v%10);v/=10;}htext(x,y,b,1);}
static void hud_font(void){
  static u32 buf[8];u8 i,j,k;
  for(i=0;i<38;++i){u16 g=i<26?1+i:i<36?NCH+27+i-26:i==36?NCH+9:NCH+24;const u32*f=(const u32*)(pics_bin+FONT_OFF+((u32)g<<5));
    for(j=0;j<8;++j){u32 v=f[j],m=0xF;for(k=0;k<8;++k,m<<=4)if(!(v&m))v|=m&0x11111111;buf[j]=v;}
    DMA_doDma(DMA_VRAM,buf,(T_HUD+i)<<5,16,2);}}
static u8 bigw;
static void bigline(const char*s,u8 y){       /* 16x16 headline on plane A */
  u8 n=strlen(s),i,x;if(n>16)n=16;x=20-n;bigw=n;
  for(i=0;i<n;++i){u16 t=T_BIG+i*4;DMA_queueDma(DMA_VRAM,ROMD(pics_bin,BIG_OFF+(u32)chr(s[i])*128),t*32,64,2);
    cell(x+i*2,y,t);cell(x+i*2,y+1,t+1);cell(x+i*2+1,y,t+2);cell(x+i*2+1,y+1,t+3);}
}
static void clear_rows(u8 a,u8 b){for(;a<b;++a)VDP_fillTileMapRect(BG_A,0,5,a,30,1);}
static void headline(const char*a,const char*b){clear_rows(4,9);if(a)bigline(a,4);if(b)atext((40-strlen(b))>>1,7,b);}

/* ------------------------------------------------ sprite list */
static VDPSprite*sp;static u16 nsp;
static void spr(s16 x,s16 y,u16 size,u16 attr){
  if(nsp>=78||x<=-32||x>=320||y<=-32||y>=224)return;
  sp->y=y+128;sp->size=size;sp->link=nsp+1;sp->attribut=attr;sp->x=x+128;++sp;++nsp;}
static void spr_begin(void){sp=vdpSpriteCache;nsp=0;}
static u16 spr_end(void){if(!nsp){sp->y=0;sp->link=0;sp->x=0;sp->size=0;sp->attribut=0;++sp;nsp=1;}(sp-1)->link=0;dbg_spr=nsp;DMA_queueDma(DMA_VRAM,vdpSpriteCache,VDP_SPRITE_TABLE,nsp*4,2);return nsp<<3;}
#define SZ(w,h) ((((w)-1)<<2)|((h)-1))

/* ------------------------------------------------ sprite art cache: frames live in ROM, recent ones in VRAM */
#define NBLK ((T_SPREND-T_SPR)>>2)
#define NENT 60
typedef struct{u16 f;u8 blk,nb,stamp,ready;u16 pad_;}Ent;
static Ent ent[NENT];static u8 entof[sizeof(frames_)/sizeof(frames_[0])];static u8 blk[(1536)>>2];
static u8 stampv;static u8 inflight;static s16 freeb;static u16 inpos;static s16 budget;
static void cache_reset(void){memset(ent,0,sizeof ent);memset(entof,0,sizeof entof);memset(blk,0,sizeof blk);inflight=0;stampv=1;freeb=NBLK;}
static void ent_free(Ent*e){u8 i,b=e->blk;freeb+=e->nb;for(i=e->nb;i;--i)blk[b++]=0;entof[e->f]=0;e->nb=0;}
static u8 alloc_blk(u8 n){         /* first fit; returns 255 if there is no hole */
  u16 i,run=0;for(i=0;i<NBLK;++i){if(blk[i])run=0;else if(++run==n)return i+1-n;}return 255;}
static Ent*ent_new(u16 f){
  u8 n=(frames_[f].n+3)>>2,i,b,tries=1;Ent*e,*fr;
  for(;;){
    Ent*old=0;u8 age=0;fr=0;
    if(!freeb||freeb<n)b=255;else b=alloc_blk(n);
    for(i=0,e=ent;i<NENT;++i,++e){if(!e->nb){fr=e;if(b!=255)break;continue;}if(e->stamp!=stampv&&i+1!=inflight){u8 a=stampv-e->stamp;if(a>=age){age=a;old=e;}}}
    if(b!=255&&fr)break;
    if(!old||!tries--)return 0;       /* the rest of the clearing-out carries on next frame */
    ent_free(old);
  }
  freeb-=n;fr->f=f;fr->blk=b;fr->nb=n;fr->stamp=stampv;fr->ready=0;for(i=0;i<n;++i)blk[b+i]=1;entof[f]=(fr-ent)+1;return fr;
}
static void pump(void){            /* continue the current upload as far as this frame's transfer budget goes */
  Ent*e=&ent[inflight-1];const Frame*f=&frames_[e->f];u16 left=f->n-inpos,n=budget>0?budget>>5:0;
  if(n>left)n=left;
  if(n<left&&n<8)return;
  if(n){DMA_queueDma(DMA_VRAM,ROMD(gfx_bin,f->off+((u32)inpos<<5)),(T_SPR+((u16)e->blk<<2)+inpos)<<5,n<<4,2);inpos+=n;budget-=n<<5;}
  if(inpos>=f->n){e->ready=1;inflight=0;}
}

/* ------------------------------------------------ world view */
static u32 scr;static u16 hpx_prev;static u32 plo,phi;      /* loaded panorama columns [plo,phi) */
static s16 hsB[28],vsB[20];static u16 colmap[4][10];static u8 colb;
static s16 tilt16,bob;static u16 gphase_shown;static u8 gskipped;static s16 dscr;
static u16 used;
static void load_col(u32 u,bool now){
  u16 slot=modu(u,PSLOT),p,t=T_PANO+slot*10,i,*m;p=modu(u,160);
  m=colmap[colb];colb=(colb+1)&3;for(i=0;i<10;++i)m[i]=AT(0,0,t+i);
  DMA_transfer(now?DMA:DMA_QUEUE,DMA_VRAM,ROMD(pano_bin,(u32)level*(1664*32)+(u32)p*320),t<<5,160,2);
  DMA_transfer(now?DMA:DMA_QUEUE,DMA_VRAM,m,PB+4*128+(((u16)u&63)<<1),10,128);
  used+=340;
}
static u16 hpix(void){return ((u32)hd*5)>>8;}
static void view_reset(void){u32 u;hpx_prev=hpix();scr=1280UL*200+hpx_prev-160;plo=(scr>>3)-2;phi=plo+PSLOT-2;for(u=plo;u<phi;++u)load_col(u,TRUE);tilt16=0;bob=0;gphase_shown=99;dscr=0;}
static u16 gphase(void){return travel>>6;}
static void view_scroll(void){
  u16 h=hpix(),i;s16 d=(s16)(h-hpx_prev),x,tl,sh=0;u32 a,b;static s16 bobf;
  if(d>640)d-=1280;else if(d<-640)d+=1280;
  hpx_prev=h;scr+=d;dscr=d;
  a=(scr>>3)-1;b=a+43;
  for(i=0;i<2;++i){ if(phi<b){load_col(phi,FALSE);++phi;if(phi-plo>PSLOT)++plo;} else if(plo>a){--plo;load_col(plo,FALSE);if(phi-plo>PSLOT)--phi;} }
  /* hull lean: turning, strafing and damage tilt the horizon */
  { s16 tg=-(turnv>>1)-(vs>>4);if(tg>150)tg=150;if(tg<-150)tg=-150;tilt16+=(tg-tilt16)>>3; }
  bobf=(isin(tick*700)>>14)+((vf>1300)?((tick&4)?1:0):0);
  if(shake)sh=((tick&2)?1:-1)*(shake>>2);
  bob=bobf+sh+(vf>>9);
  tl=tilt16>>4;x=((-(s16)scr)&15)-152;
  {s16 acc=-(bob<<7)-x*tl,st=tl<<4,*v=vsB;for(i=20;i;--i){*v++=acc>>7;acc-=st;}}
  { s16 s0=-(s16)(scr&511),s1=-(s16)(((u16)scr+(slide/14))&511);for(i=0;i<15;++i)hsB[i]=s0;for(;i<28;++i)hsB[i]=s1; }
  VDP_setHorizontalScrollTile(BG_B,0,hsB,28,DMA_QUEUE);VDP_setVerticalScrollTile(BG_B,0,vsB,20,DMA_QUEUE);used+=240;
}
#define YOFF(x) (bob+mulq((s16)((x)-160),(s16)(tilt16<<4)))
static void ground(void){          /* 4.6 KB a frame; gives way every other frame when machine art is waiting */
  u16 g=gphase();if(g==gphase_shown)return;
  DMA_queueDma(DMA_VRAM,ROMD(ground_bin,((u32)level*48+g)*4608),T_GND<<5,2304,2);gphase_shown=g;used+=4640;
}

/* ------------------------------------------------ small screen-space particles */
typedef struct{s16 x,y,vx,vy;u8 life,kind;}Part;
#define NPART 20
static Part part[NPART];static u8 pn;
static inline s16 sxof(u16 b){s32 v=(s16)(b-hd);v=(v<<2)+v;return (s16)(v>>8)+160;}
void fx_burst(u16 b,u16 d,u8 n,u8 kind){
  s16 x=sxof(b),y;u16 q=d>>5;u8 p;
  if(x<-40||x>360||q>1440)return;
  p=d_px[q];y=HOR+(p>>3);
  while(n--){Part*r=&part[pn];pn=pn==NPART-1?0:pn+1;r->x=x<<4;r->y=y<<4;r->vx=((s16)rnd()-128)*(8+(p>>1))>>8;r->vy=-(s16)((rnd()*(10+(p>>1)))>>8);r->life=(kind?10:22)+(rnd()&7);r->kind=kind;}
}
static void puff(s16 x,s16 y,u8 k){Part*r=&part[pn];pn=pn==NPART-1?0:pn+1;r->x=x<<4;r->y=y<<4;r->vx=0;r->vy=-3;r->life=18;r->kind=k;}
static void particles(void){
  u8 i;Part*r=part;s16 dx=dscr<<4;
  for(i=0;i<NPART;++i,++r){if(!r->life)continue;--r->life;r->x+=r->vx-dx;r->y+=r->vy;
    if(r->kind==2)spr((r->x>>4)-8,(r->y>>4)-8,SZ(2,2),AT(2,0,T_FX+(r->life>12?FX_SMOKE0:r->life>6?FX_SMOKE1:FX_SMOKE2)));
    else{r->vy+=2;spr((r->x>>4)-4,(r->y>>4)-4,0,AT(2,0,T_FX+FX_SPARK0+(r->life>14?0:r->life>9?1:r->life>4?2:3)));}}
}
/* drifting dust gives a sense of speed */
typedef struct{u16 b;s16 d;u8 h;}Mote;
#define NMOTE 6
static Mote mote[NMOTE];
static void motes(void){
  u8 i;Mote*m=mote;s16 st=(vf>>4)+6;
  for(i=0;i<NMOTE;++i,++m){s16 x,y;u8 p;m->d-=st;
    if(m->d<700||m->d>9000){m->b=hd+((s16)((rnd()<<8)|rnd())>>2);m->d=st>=0?3500+((u16)rnd()<<4):800+((u16)rnd()<<2);m->h=rnd()&63;}
    x=sxof(m->b);if(x<16||x>300)continue;p=d_px[m->d>>5];y=HOR+YOFF(x)+((mulu(p,(u16)(68-m->h)))>>8);
    if(y<176)spr(x-4,y-4,0,AT(2,0,T_FX+(p>80?FX_MOTE0:FX_MOTE1)));}
}

/* ------------------------------------------------ draw list */
typedef struct{u16 f,d;s16 x;u16*shown;u16 pal;u16 pad_[2];}Draw;
static Draw dl[20];static u8 ord[20];static u8 dn;
static void add(u16 f,u16 b,u16 d,u16*shown,u8 pal,u8 wh){
  s16 x=sxof(b);Draw*r;u8 i;if(x<-70||x>390||dn>=20)return;
  r=&dl[dn];r->f=f;r->d=d;r->x=x;r->shown=shown;r->pal=wh?0x6000:((u16)pal<<13);
  i=dn++;while(i&&dl[ord[i-1]].d>d){ord[i]=ord[i-1];--i;}ord[i]=dn-1;}
static void draw_frame(u16 f,Draw*r){
  const Frame*fr=&frames_[f];const s8*p=(const s8*)fparts+((u16)fr->part<<2);u8 n=fr->np;u16 base=r->pal|(T_SPR+((u16)ent[entof[f]-1].blk<<2));s16 x=r->x,y=HOR+YOFF(x)+d_base[r->d>>5];
  if(x>=96&&x<=192&&nsp+n<78){       /* wholly on screen: no clipping needed */
    VDPSprite*q=sp;u16 k=nsp;x+=128;y+=128;
    for(;n;--n,p+=4,++q){q->y=y+p[1];q->size=(u8)p[2];q->link=++k;q->attribut=base+(u8)p[3];q->x=x+p[0];}
    sp=q;nsp=k;return;}
  for(;n;--n,p+=4)spr(x+p[0],y+p[1],(u8)p[2],base+(u8)p[3]);
}
static u8 yawof(u16 rel,u8 n){return mulu((u16)(rel+(n==24?1365:2048)),n)>>16;}
static void world(void){
  u8 i,fresh=0;Unit*u;Draw*r;u16 wantbytes=0;bool want=FALSE;
  dn=0;
  for(i=0;i<NOBST;++i)if(ob[i].d<38000)add(m_base[9]+((((u16)level<<1)+ob[i].kind)<<4)+d_size[ob[i].d>>5],ob[i].b,ob[i].d,&ob[i].shown,3,0);
  for(i=0,u=un;i<NUNIT;++i,++u){if(!u->on)continue;
    {u8 s=d_size[u->d>>5];u16 f;
    if(u->on==2){ if(i==BOSS){f=m_base[7]+((u16)((u->mt>>2)%NBOOM)<<4)+(s>2?s-2:0);}else f=m_base[7]+((u16)(u->mt>>2)<<4)+s; }
    else if(i==BOSS){if(s<BSIZE0)s=BSIZE0;f=m_base[u->type]+(u16)yawof(u->h-u->b,16)*(NSIZE-BSIZE0)+s-BSIZE0;}
    else f=m_base[u->type]+((u16)yawof(u->h-u->b,u->type==4?16:24)<<4)+s;
    add(f,u->b,u->d,&u->shown,2,u->flash&2);}}
  for(i=0;i<NMIS;++i)if(ms[i].life)add(m_base[8]+((u16)(((u16)(ms[i].h-ms[i].b+4096))>>13)<<4)+d_size[ms[i].d>>5],ms[i].b,ms[i].d,&ms[i].shown,2,0);
  ++stampv;if(!stampv)stampv=1;
  /* protect what can be shown right now */
  for(i=0;i<dn;++i){u8 e;r=&dl[i];e=entof[r->f];if(e&&ent[e-1].ready)ent[e-1].stamp=stampv;else{want=TRUE;wantbytes+=(u16)frames_[r->f].n<<5;if(*r->shown!=0xFFFF&&(e=entof[*r->shown])&&ent[e-1].ready)ent[e-1].stamp=stampv;}}
  budget=6600-used;
  if(gphase()!=gphase_shown){ if(want&&!gskipped&&wantbytes>(u16)(budget-4640)&&wantbytes>1000){gskipped=1;++dbg_skip;}else{gskipped=0;ground();budget=6600-used;} }
  if(inflight)pump();
  if(freeb<44){Ent*q=ent,*old=0;u8 age=1;for(i=0;i<NENT;++i,++q)if(q->nb&&i+1!=inflight){u8 a=stampv-q->stamp;if(a>age){age=a;old=q;}}if(old)ent_free(old);}   /* keep some room ready */
  for(i=0;i<dn;++i){u8 e;r=&dl[ord[i]];
    if(want&&!entof[r->f]&&!inflight&&budget>256&&fresh<2){++fresh;Ent*n=ent_new(r->f);if(n){inflight=(n-ent)+1;inpos=0;pump();}}
    e=entof[r->f];
    if(e&&ent[e-1].ready){ent[e-1].stamp=stampv;*r->shown=r->f;}
    else if(*r->shown==0xFFFF||!(e=entof[*r->shown])||!ent[e-1].ready)continue;
    draw_frame(*r->shown,r);
  }
}

/* ------------------------------------------------ cockpit */
#define GA(n) AT(2,1,T_GAUGE+(n))
static void bar8(u16 x,u16 y,u16 v,u8 cells,u8 first){u8 i;for(i=0;i<cells;++i){u16 k=v>8?8:v;v-=k;VDP_setTileMapXY(BG_A,GA(first+k),x+i,y);}}
static void hud_full(void){
  htext(4,23,"SHIELD",0);htext(4,25,"THRUST",0);htext(25,23,"HOSTILES",0);htext(25,25,"MISSILES",0);
  htext(1,0,"SCORE",0);htext(16,0,"HI",0);htext(29,0,"TANKS",0);dirty=3;}
static void hud(void){             /* one part per frame */
  static u8 part;u8 i;part=part==2?0:part+1;--dirty;
  if(part==0){hnum(7,0,score,6);hnum(19,0,hiscore,6);hnum(35,0,lives,1);return;}
  if(part==1){  for(i=0;i<8;++i)VDP_setTileMapXY(BG_A,GA(i<shield?(shield<3?3:1):2),4+i,24);
  return;}
  for(i=0;i<9;++i)VDP_setTileMapXY(BG_A,GA(i<left_?22:i<9?23:0),25+i,24);
  if(left_>9){VDP_setTileMapXY(BG_A,AT(2,1,T_HUD+26+left_/10),34,24);VDP_setTileMapXY(BG_A,AT(2,1,T_HUD+26+left_%10),35,24);}else{VDP_setTileMapXY(BG_A,GA(0),34,24);VDP_setTileMapXY(BG_A,GA(0),35,24);}
  for(i=0;i<9;++i)VDP_setTileMapXY(BG_A,GA(i<missiles?24:25),25+i,26);
  {static const char*const w[3]={"I  ","II ","III"};htext(13,24,w[weapon],1);}
  if(chain>1){char c[3]="X2";c[1]='0'+chain;htext(13,26,c,1);}else htext(13,26,"  ",0);
}
static u16 thr_shown;
static void hud_live(void){
  u16 t=thrust>>4;if(t!=thr_shown){thr_shown=t;bar8(4,26,t,8,4);}
  if(un[BOSS].on==1){static u8 last;u8 v=divu(mulu(un[BOSS].hp,96),un[BOSS].hpmax);if(v!=last||!(tick&31)){last=v;bar8(14,2,v,12,13);}}
}
static void hud_sprites(void){
  u8 i;Unit*u=un;u16 best=65535;s8 side=0;
  for(i=0;i<NUNIT;++i,++u)if(u->on==1){u16 rel=u->b-hd;s16 r=d_radar[u->d>>5],x,y;
    x=160+mulq(isin(rel),r);y=200-mulq(icos(rel),r);
    if(i==BOSS)spr(x-2,y-2,0,AT(2,1,T_FX+FX_BLIPB));else if(i==COURIER){if(tick&8)spr(x-1,y-1,0,AT(2,1,T_FX+FX_BLIPC));}else spr(x-1,y-1,0,AT(2,1,T_FX+FX_BLIPE));
    if(i!=COURIER&&u->d<best){best=u->d;side=(s16)rel>7600?1:(s16)rel<-7600?-1:0;}}
  for(i=NPS;i<NSHOT;++i)if(sh[i].life&&sh[i].d<14000){u16 rel=sh[i].b-hd;s16 r=d_radar[sh[i].d>>5];spr(160+mulq(isin(rel),r),200-mulq(icos(rel),r),0,AT(2,1,T_FX+FX_BLIPS));}
  if(side&&(tick&16))spr(side>0?286:18,104,SZ(2,2),AT(2,1,T_FX+FX_ARROW)|(side<0?0x800:0));
  /* sight; the red bracket jumps onto a missile target */
  if(state==1||state==5){
    spr(144,HOR-12,SZ(4,4),AT(2,0,T_FX+FX_CROSS));
    if(lock_u<NUNIT&&missiles&&un[lock_u].on==1&&(lock_t>12||(tick&2))){s16 x=sxof(un[lock_u].b);u8 p=d_px[un[lock_u].d>>5];if(x>20&&x<300)spr(x-16,HOR+YOFF(x)+(p>>4)-16-(lock_u==BOSS?p>>2:0),SZ(4,4),AT(2,0,T_FX+FX_CROSSL));}
  }
  {u8 g=recoil>3?1:recoil?2:0;s16 y=152+(shake>>2);u16 t=AT(2,0,T_FX+FX_GUNS+g*32);spr(128,y,SZ(4,4),t);spr(160,y,SZ(4,4),t+16);}
}
static void draw_shots(void){
  u8 i;Shot*s=sh;
  for(i=0;i<NSHOT;++i,++s)if(s->life){s16 x=sxof(s->b),y;u16 q=s->d>>5;u8 p,k;if(x<0||x>320)continue;p=d_px[q];y=HOR+YOFF(x)+(mulu(p,29)>>8)-(s->boss?(p>>2):0);if(y>190)continue;
    k=(i<NPS?FX_SHOTP0:FX_SHOTE0);if(p>90)spr(x-8,y-8,SZ(2,2),AT(2,0,T_FX+k));else if(p>40)spr(x-8,y-8,SZ(2,2),AT(2,0,T_FX+k+4));else spr(x-4,y-4,0,AT(2,0,T_FX+k+(p>16?8:9)));}
}
static void present(void){
  u8 red=0;used=0;
  P0();view_scroll();P(1);
  spr_begin();
  hud_sprites();P(2);draw_shots();particles();P(3);
  world();P(4);motes();P(5);
  used+=spr_end();
  if(!(tick&3)){u8 i;for(i=0;i<NMIS;++i)if(ms[i].life&&ms[i].d>900){s16 x=sxof(ms[i].b);if(x>0&&x<320)puff(x,HOR+YOFF(x)+(d_px[ms[i].d>>5]>>4),2);}}
  if(dirty)hud();
  hud_live();
  if(flash){red=flash>>2;if(red>2)red=2;}
  {static u8 lr;if(red!=lr||flash==1){lr=red;PAL_setColors(0,red?palred[red]:pal,64,DMA_QUEUE);}}
  if(un[BOSS].on==2&&un[BOSS].mt>100){}
  P(6);
#ifdef PROF
  {u16 t_=0,i_;for(i_=0;i_<7;++i_)t_+=pcur[i_];++phist[t_>>5>15?15:t_>>5];if(t_>205){++pover;for(i_=0;i_<7;++i_)pfs[i_]+=pcur[i_];}}
#endif
  vsync();P(7);
}

/* ------------------------------------------------ input: latched in the vertical interrupt so quick taps are never lost */
static volatile u16 latch;static u16 prevj;
static void vint(void){latch|=JOY_readJoypad(JOY_1);}
static u16 joy(void){u16 j;SYS_disableInts();j=JOY_readJoypad(JOY_1);j|=latch&(BUTTON_A|BUTTON_B|BUTTON_C|BUTTON_START);latch=0;SYS_enableInts();return j;}
static u16 pressed(void){u16 j=joy(),p=j&~prevj;prevj=j;return p;}
static u16 keys(u16 j){u16 k=0;if(j&BUTTON_UP)k|=K_UP;if(j&BUTTON_DOWN)k|=K_DOWN;if(j&BUTTON_LEFT)k|=K_LEFT;if(j&BUTTON_RIGHT)k|=K_RIGHT;if(j&BUTTON_B)k|=K_FIRE;if(j&BUTTON_A)k|=K_BOOST;if(j&BUTTON_C)k|=K_MISSILE;if(j&BUTTON_X)k|=K_SL;if(j&BUTTON_Z)k|=K_SR;if(j&BUTTON_Y)k|=K_BOOST;return k;}

/* ------------------------------------------------ battery save: best score and options */
static void save(void){SRAM_enable();SRAM_writeByte(0,'H');SRAM_writeByte(1,'M');SRAM_writeByte(2,hiscore>>16);SRAM_writeByte(3,hiscore>>8);SRAM_writeByte(4,hiscore);SRAM_writeByte(5,diff);SRAM_writeByte(6,(u8)(hiscore>>16)^(u8)(hiscore>>8)^(u8)hiscore^diff^0x5A);SRAM_disable();}
static void load(void){u8 a,b,c,d;SRAM_enableRO();if(SRAM_readByte(0)=='H'&&SRAM_readByte(1)=='M'){a=SRAM_readByte(2);b=SRAM_readByte(3);c=SRAM_readByte(4);d=SRAM_readByte(5);if(d<3&&(u8)(a^b^c^d^0x5A)==SRAM_readByte(6)){hiscore=((u32)a<<16)|((u16)b<<8)|c;diff=d;}}SRAM_disable();}

/* ------------------------------------------------ screens */
static void dma(const u8*bin,u32 off,u16 tile,u16 n){DMA_doDma(DMA_VRAM,ROMD(bin,off),tile<<5,n<<4,2);}
static void screen_off(void){
  fade_out();VDP_setEnable(FALSE);spr_begin();spr_end();
  {u8 i;for(i=0;i<28;++i)hsB[i]=0;for(i=0;i<20;++i)vsB[i]=0;}
  VDP_setHorizontalScrollTile(BG_B,0,hsB,28,DMA_QUEUE);VDP_setVerticalScrollTile(BG_B,0,vsB,20,DMA_QUEUE);VDP_setHorizontalScrollTile(BG_A,0,hsB,28,DMA_QUEUE);VDP_setVerticalScrollTile(BG_A,0,vsB,20,DMA_QUEUE);
  vsync();DMA_doVRamFill(PA,0x1000,0,1);VDP_waitDMACompletion();DMA_doVRamFill(PB,0x1000,0,1);VDP_waitDMACompletion();DMA_doVRamFill(0,32,0,1);VDP_waitDMACompletion();}
static void picture(const u32*r,const u16*p){
  u8 y;dma(pics_bin,r[0],1,r[1]);
  for(y=0;y<r[4];++y)DMA_doDma(DMA_VRAM,ROMD(pics_bin,r[2]+(u32)y*(r[3]*2)),PB+y*128,r[3],2);
  memcpy(pal,p,64);
}
#define TP_FONT 1664            /* fonts for the picture screens go to 0xD000 */
static u16 fbase,fbase2;
static void ptext(u16 x,u16 y,const char*s,u8 amber){while(*s){u8 c=chr(*s++);VDP_setTileMapXY(BG_A,AT(3,1,c?(amber?fbase2:fbase)+c:0),x++,y);}}
static void pclear(u16 y){VDP_fillTileMapRect(BG_A,0,0,y,40,1);}
static void pnum(u16 x,u16 y,u32 v,u8 d,u8 am){char b[9];u8 i=d;b[d]=0;while(i){b[--i]=48+(v%10);v/=10;}ptext(x,y,b,am);}
static const char*const dname[3]={"EASY  ","NORMAL","HARD  "};
static u8 song;
static void music(u8 t){song=t;play_music(t);}
#define NTUNES 11
static const char*const tname[NTUNES]={"MERIDIAN         ","BASALT DRIVE     ","GLASS FLATS      ","FOUNDRY LINE     ","AMBER RUN        ","DROWNED NEON     ","THE AXIS TURNS   ","GUARDIAN         ","OPEN SKY         ","SECTOR CLEAR     ","LAST TANK        "};
static void menu_draw(u8 cur,u8 tune){
  ptext(12,20,"START MISSION",cur==0);ptext(12,21,"DIFFICULTY",cur==1);ptext(24,21,dname[diff],1);ptext(12,22,"HOW TO PLAY",cur==2);ptext(12,23,"MUSIC",cur==3);ptext(18,23,tname[tune],1);
  {u8 i;for(i=0;i<4;++i)ptext(10,20+i,i==cur?">":" ",1);}
}
static void help(void){
  u8 i;static const char*const h[]={"PAD          DRIVE AND TURN","B            CANNON","C            HOMING MISSILE","A - UP       THRUST","A - SIDE     STRAFE","X  Z         STRAFE - 6 BUTTON","START        PAUSE","","SHOOT THE SUPPLY SATELLITE FOR","SHIELD - MISSILES - BETTER GUNS","FAST KILLS RAISE THE MULTIPLIER"};
  for(i=0;i<28;++i)pclear(i);
  palmul=4;pal_send(0,DMA_QUEUE);  /* dim the picture, keep the text line bright */
  {u8 k;for(k=48;k<64;++k)palo[k]=pal[k];PAL_setColors(0,palo,64,DMA_QUEUE);}
  for(i=0;i<11;++i)ptext(5,5+i*2-(i>7?i-7:0),h[i],i>7);
  ptext(12,25,"PRESS START",1);
  do vsync();while(!(pressed()&(BUTTON_START|BUTTON_A|BUTTON_B|BUTTON_C)));
  palmul=8;pal_send(0,DMA_QUEUE);for(i=0;i<28;++i)pclear(i);
}
static void logo_put(void){u8 y;for(y=0;y<11;++y)DMA_queueDma(DMA_VRAM,ROMD(pics_bin,logo_ref[2]+(u32)y*80),PA+(1+y)*128,40,2);}
static void title(void){
  u16 t=0,idle=0,p;u8 cur=0,tune=0,i;s16 slidein;
  state=0;screen_off();demo=0;
  picture(title_ref,title_pal);dma(pics_bin,logo_ref[0],logo_ref[5],logo_ref[1]);dma(pics_bin,FONT_OFF,TP_FONT,NCH*2);fbase=TP_FONT;fbase2=TP_FONT+NCH;
  setpal(2,logo_pal);setpal(3,pal_veh);palmul=0;pal_send(0,DMA);logo_put();
  VDP_setEnable(TRUE);music(0);
  /* the two halves of the logo slide in */
  for(i=0;i<28;++i)hsB[i]=i<6?-320:320;
  VDP_setHorizontalScrollTile(BG_A,0,hsB,28,DMA_QUEUE);vsync();
  for(slidein=320;slidein>0;slidein-=slidein>64?10:(slidein>>3)+1){if(palmul<8&&!(t&3)){++palmul;pal_send(0,DMA_QUEUE);}++t;
    for(i=0;i<28;++i)hsB[i]=i<6?-slidein:i<12?slidein:0;
    VDP_setHorizontalScrollTile(BG_A,0,hsB,28,DMA_QUEUE);vsync();if(pressed()&BUTTON_START)break;}
  for(i=0;i<28;++i)hsB[i]=0;
  VDP_setHorizontalScrollTile(BG_A,0,hsB,28,DMA_QUEUE);palmul=8;pal_send(0,DMA_QUEUE);
  menu_draw(cur,tune);ptext(12,25,"HI SCORE",0);pnum(21,25,hiscore,6,1);
  for(t=0;;++t){
    vsync();rnd();++tick;p=pressed();if(p)idle=0;else ++idle;
    /* a highlight runs down the logo colours */
    {s16 k=(t>>2)%60;for(i=2;i<13;++i){u16 c=logo_pal[i];if(k-2==i)c=0xEEE;else if(k-1==i||k-3==i)c|=0x444;palo[32+i]=c;}if(!(t&3))PAL_setColors(32,palo+32,13,DMA_QUEUE);}
    if(p&BUTTON_DOWN){cur=(cur+1)&3;sfx(S_SELECT);menu_draw(cur,tune);}
    if(p&BUTTON_UP){cur=(cur+3)&3;sfx(S_SELECT);menu_draw(cur,tune);}
    if(p&(BUTTON_LEFT|BUTTON_RIGHT)){if(cur==1){diff=(diff+((p&BUTTON_RIGHT)?1:2))%3;}else if(cur==3)tune=(tune+((p&BUTTON_RIGHT)?1:NTUNES-1))%NTUNES;sfx(S_SELECT);menu_draw(cur,tune);}
    if(p&(BUTTON_START|BUTTON_A|BUTTON_B|BUTTON_C)){
      if(cur==1&&!(p&BUTTON_START)){diff=(diff+1)%3;sfx(S_SELECT);menu_draw(cur,tune);}
      else if(cur==2){sfx(S_SELECT);help();logo_put();menu_draw(cur,tune);ptext(12,25,"HI SCORE",0);pnum(21,25,hiscore,6,1);}
      else if(cur==3)music(tune);
      else break;}
    if(idle>1500){demo=1;break;}
#ifdef AUTOPLAY
    if(t>60){demo=2;break;}
#endif
  }
  save();stop_music();if(demo!=1){sfx(S_LAUNCH);waitn(20);}
}
static void level_screen(void){
  u16 i,j;screen_off();
  dma(pics_bin,FONT_OFF,T_FONT,NCH*2);dma(pics_bin,GAUGE_OFF,T_GAUGE,GAUGE_N);hud_font();dma(pics_bin,CK_OFF,T_CK,CK_N);dma(pics_bin,FX_OFF,T_FX,FX_N);
  dma(pano_bin,(u32)level*(1664*32)+1600*32,T_SKY,64);dma(ground_bin,(u32)level*48*4608,T_GND,144);
  for(i=0;i<28;++i)for(j=0;j<40;++j){u16 m=cock_map[i*40+j];VDP_setTileMapXY(BG_A,m+T_CK,j,i);}
  for(j=0;j<64;++j){
    for(i=0;i<4;++i)VDP_setTileMapXY(BG_B,AT(0,0,T_SKY+i*16+(j&15)),j,i);
    for(i=28;i<32;++i)VDP_setTileMapXY(BG_B,AT(0,0,T_SKY+(j&15)),j,i);
    for(i=0;i<9;++i)VDP_setTileMapXY(BG_B,AT(1,0,T_GND+i*16+(j&15)),j,14+i);
    for(i=23;i<28;++i)VDP_setTileMapXY(BG_B,AT(1,0,T_GND+128+(j&15)),j,i);}
  /* the see-through part of the cockpit must not cover the view */
  for(i=0;i<28;++i)for(j=0;j<40;++j)if((cock_map[i*40+j]&0x7FF)==(cock_map[10*40+20]&0x7FF))VDP_setTileMapXY(BG_A,0,j,i);
  setpal(0,pal_pano+level*16);setpal(1,pal_gnd+level*16);setpal(2,pal_veh);setpal(3,pal_obs+level*16);
  palmul=8;pal_prep();cache_reset();view_reset();
  for(i=0;i<NMOTE;++i){mote[i].d=0;}
  for(i=0;i<NPART;++i)part[i].life=0;
  thr_shown=999;txpal=2;hud_full();palmul=0;pal_send(0,DMA);VDP_setEnable(TRUE);
}
static void coast(u16 n){while(n--){game_tick(0);present();}}
static void paused(void){
  u16 p;pause_music();headline("PAUSED",0);
  spr_begin();spr_end();
  do{vsync();p=pressed();}while(!(p&BUTTON_START));
  resume_music();clear_rows(4,9);}
static void run_death(void){
  u8 i;state=3;snd(S_BIGBOOM);
  for(i=0;i<50;++i){flash=10;shake=14;++tick;if(!(i&7))fx_burst(hd+((s16)(rnd()-128)<<5),2600,6,0);{u8 s=shield;shield=1;present();shield=s;}}
  flash=1;if(lives)--lives;dirty=3;}
static char lnum[12]="SECTOR 1";
static u8 play(void){          /* returns 1 when the sector is cleared */
  u16 i,j,t0;u8 bosslv=level&1;
  level_new();level_screen();state=1;
  lnum[7]='1'+level;headline(lnum,lv_name[level]);
  music(1+level);
  for(i=1;i<=8;++i){palmul=i;pal_send(0,DMA_QUEUE);game_tick(0);present();}
  if(demo!=1)snd(V_READY);
  for(i=0;i<80;++i){if(demo==0&&(joy()&BUTTON_START))break;shield=SHIELD_MAX;game_tick(0);present();}
  clear_rows(4,9);t0=dbg_frames;prevj=0xFFFF;
  for(;;){
    j=joy();
    {u16 p=j&~prevj;prevj=j;
    if(demo==1){if(p&(BUTTON_START|BUTTON_A|BUTTON_B|BUTTON_C))return 0;if(dbg_frames-t0>1800)return 0;if(!(tick&31))text2(18,3,(tick&32)?"DEMO":"    ",T_FONT2);}
    else if(p&BUTTON_START)paused();}
    P0();game_tick(demo?pilot():keys(j));P(0);present();
    if(!shield){
      run_death();
      if(!lives){stop_music();headline("GAME OVER","ALL TANKS LOST");music(10);snd(V_OVER);for(i=0;i<330;++i){++tick;shake=0;flash=0;present();}save();return 0;}
      headline("TANK LOST","NEXT TANK ONLINE");life_new();
      for(i=0;i<MAXE;++i)if(un[i].on==1){un[i].x+=8000;un[i].y+=8000;un[i].cool=140;}
      for(i=0;i<70;++i){shield=SHIELD_MAX;game_tick(0);present();}
      clear_rows(4,9);state=un[BOSS].on?5:1;prevj=0xFFFF;}
    if(!left_&&bossphase==0){
      for(i=0,j=0;i<MAXE;++i)j|=un[i].on;
      if(!j){
        if(!bosslv)break;
        state=5;headline("WARNING!","GUARDIAN APPROACHING");stop_music();
        for(i=0;i<110;++i){if(!(i%36))snd(i?S_ALARM:V_WARNING);game_tick(0);present();}
        clear_rows(4,9);boss_start();music(7);atext(8,2,"GUARD");}}
    if(bossphase==3)break;
  }
  /* sector report */
  {u32 acc;u16 b;state=2;for(i=0;i<NES;++i)sh[NPS+i].life=0;for(i=0;i<MAXE;++i)if(un[i].on==1){un[i].on=2;un[i].mt=0;}
  VDP_fillTileMapRect(BG_A,0,8,2,20,1);
  stop_music();headline("SECTOR CLEAR",0);music(9);coast(50);snd(V_CLEAR);
  acc=shots_fired?(u32)shots_hit*100/shots_fired:0;if(acc>100)acc=100;
  text(12,8,"ACCURACY");num(24,8,acc,3,T_FONT2);text(27,8,"%");coast(24);snd(S_SELECT);
  text(12,10,"SHIELD");num(26,10,shield,1,T_FONT2);coast(24);snd(S_SELECT);
  b=500+(u16)acc*10+shield*100;text(12,12,"BONUS");num(23,12,b,4,T_FONT2);score+=b;if(score>hiscore&&demo==0)hiscore=score;dirty=3;snd(S_PICKUP);coast(150);
  save();}
  return 1;
}
static void ending(void){
  u16 i;screen_off();state=4;picture(ending_ref,ending_pal);dma(pics_bin,FONT_OFF,TP_FONT,NCH*2);fbase=TP_FONT;fbase2=TP_FONT+NCH;setpal(2,pal_veh);setpal(3,pal_veh);palmul=0;pal_send(0,DMA);
  txpal=3;
  VDP_setEnable(TRUE);music(8);
  bigline("OPEN MERIDIAN",2);fade_in();snd(V_WIN);waitn(60);
  ptext(8,5,"ALL SIX SECTORS ARE SECURE",0);waitn(60);ptext(5,20,"THE HOLLOW WORLD TURNS IN PEACE",0);waitn(60);
  ptext(11,23,"FINAL SCORE",0);pnum(23,23,score,6,1);
  if(score>=hiscore&&demo==0)ptext(13,25,"NEW HIGH SCORE",1);
  save();for(i=0;demo?i<600:1;++i){vsync();if(pressed()&(BUTTON_START|BUTTON_A|BUTTON_B|BUTTON_C))break;}
  txpal=2;stop_music();}
int main(bool hard){
  (void)hard;VDP_setEnable(FALSE);
  VDP_setScreenWidth320();VDP_setPlaneSize(64,32,FALSE);VDP_setBGBAddress(PB);VDP_setBGAAddress(PA);VDP_setWindowAddress(PA);VDP_setHScrollTableAddress(0xF000);VDP_setSpriteListAddress(0xF400);
  VDP_setWindowHPos(FALSE,0);VDP_setWindowVPos(FALSE,0);
  VDP_setScrollingMode(HSCROLL_TILE,VSCROLL_COLUMN);VDP_setBackgroundColor(0);VDP_setTextPriority(1);
  DMA_setIgnoreOverCapacity(FALSE);DMA_setMaxTransferSize(0);
  JOY_init();JOY_setSupport(PORT_1,JOY_SUPPORT_6BTN);SYS_setVIntCallback(vint);sound_init();load();palmul=1;
  for(;;){
    title();game_new();level=demo==1?rnd()%6:0;
#ifdef STARTLEVEL
    level=STARTLEVEL;
#endif
    for(;;){if(!play())break;if(demo==1)break;if(++level==6){ending();break;}}
    if(state==3||state==1||state==5)stop_music();
  }
  return 0;
}
