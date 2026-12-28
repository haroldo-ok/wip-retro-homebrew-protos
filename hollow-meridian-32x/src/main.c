/* HOLLOW MERIDIAN 32X - scene building, instruments, screens and input (master SH-2). Rules live in game.c. */
#include "32x.h"
#include "render.h"
#include "game.h"
#include "sound.h"
#include <string.h>
volatile struct{u32 magic,frames,ticks;u16 state,level,wave,lives,shield,left,boss,polys;u32 score;u16 view,kills,dl,px,py,hd,on;u16 v1,v2,vm;u32 pf[8];}tele __attribute__((aligned(16)))={0x484D3332};
#define TELE ((volatile typeof(tele)*)UNCACHED(&tele))
static const u8 zero224[224];static u8 view,cover;static u32 lastv;static u8 palfrac,ispal;static u32 hiscore2;static u16 bestwave;
static const char*head1,*head2;static u8 bright=32;

/* ---------------------------------------------------------------- input */
static u16 held(void){u16 h=MARS_SYS_COMM8;return h;}
static u16 pressed(void){u16 p;int o=SetSH2SR(15);p=padlatch;padlatch=0;SetSH2SR(o);return p;}
#define B_ANY (SEGA_CTRL_START|SEGA_CTRL_A|SEGA_CTRL_B|SEGA_CTRL_C)
static u16 keys(u16 j){u16 k=0;if(j&SEGA_CTRL_UP)k|=K_UP;if(j&SEGA_CTRL_DOWN)k|=K_DOWN;if(j&SEGA_CTRL_LEFT)k|=K_LEFT;if(j&SEGA_CTRL_RIGHT)k|=K_RIGHT;if(j&SEGA_CTRL_B)k|=K_FIRE;if(j&(SEGA_CTRL_A|SEGA_CTRL_Y))k|=K_BOOST;if(j&SEGA_CTRL_C)k|=K_MISSILE;if(j&SEGA_CTRL_X)k|=K_SL;if(j&SEGA_CTRL_Z)k|=K_SR;return k;}
/* 60 Hz steps since the last call; five 50 Hz blanks count as six */
static u8 due(void){u32 v=vblanks;u16 n=v-lastv;lastv=v;if(ispal){palfrac+=n;if(palfrac>=5){palfrac-=5;++n;}}if(n<1){vsync();lastv=vblanks;n=1;}return n>6?6:n;}

/* ---------------------------------------------------------------- sound */
static const u8 vol0[NSND]={78,86,100,150,178,160,84,120,78,130,60,90,104,140,160,200,200,200,200,200,200,200};
static void sfx(u8 k){sfx_play(k,0,vol0[k]);}
void snd(u8 k){if(demo!=1)sfx(k);}
void snd_at(u8 k,u16 b,u16 d){s16 v=256-(d>>7);if(demo==1)return;if(v<70)v=70;sfx_play(k,isin(b-hd)>>7,(vol0[k]*v)>>8);}

/* ---------------------------------------------------------------- world-space particles */
typedef struct{u16 x,y;s16 z,vx,vy,vz;u8 life,kind;}Part;
#define NPART 64
static Part part[NPART];static u8 pn;
static Part*newp(u16 x,u16 y,s16 z,u8 life,u8 kind){Part*p=&part[pn];pn=(pn+1)&(NPART-1);p->x=x;p->y=y;p->z=z;p->life=life;p->kind=kind;p->vx=p->vy=p->vz=0;return p;}
void fx_burst(u16 b,u16 d,u8 n,u8 kind){
  u16 x=px+mulq(isin(b),d>32000?32000:d),y=py+mulq(icos(b),d>32000?32000:d);
  while(n--){Part*p=newp(x,y,480+((s16)rnd()-128),(kind?12:26)+(rnd()&15),kind);p->vx=((s16)rnd()-128)>>(kind?2:1);p->vy=((s16)rnd()-128)>>(kind?2:1);p->vz=(rnd()>>1)+(kind?0:24);}
}
typedef struct{u16 x,y;s16 r;}Scorch;
#define NSC 10
static Scorch sco[NSC];static u8 scn;static u16 upv[NUNIT];static s16 ubank[NUNIT];
void fx_kill(u8 i){Unit*u=&un[i];sco[scn].x=u->x;sco[scn].y=u->y;sco[scn].r=u->type>=5?2400:900;scn=(scn+1)%NSC;}
static void fx_reset(void){u8 i;for(i=0;i<NPART;++i)part[i].life=0;for(i=0;i<NSC;++i)sco[i].r=0;}
static void fx_tick(void){
  u8 i;Part*p=part;
  for(i=0;i<NPART;++i,++p){if(!p->life)continue;--p->life;p->x+=p->vx;p->y+=p->vy;p->z+=p->vz;if(p->kind<2){p->vz-=5;if(p->z<20){p->z=20;p->vz=-p->vz>>1;p->vx>>=1;p->vy>>=1;}}}
  for(i=0;i<NUNIT;++i){s16 t=(s16)(un[i].h-upv[i])>>1;upv[i]=un[i].h;if(t>110)t=110;if(t<-110)t=-110;ubank[i]+=(t-ubank[i])>>3;}
  if(!(tick&3)){for(i=0;i<NMIS;++i)if(ms[i].life&&ms[i].life<197)newp(ms[i].x,ms[i].y,430,20,2)->vz=3;
    for(i=0;i<NUNIT;++i)if(un[i].on==1&&i!=COURIER&&un[i].d<11000){Unit*u=&un[i];
      if(u->hp<=(u->hpmax>>1)&&u->hpmax>2)newp(u->x,u->y,i==BOSS?1700:700,24,2)->vz=9;                       /* damaged machines smoke */
      else if(un[i].type<3)newp(u->x-mulq(isin(u->h),560),u->y-mulq(icos(u->h),560),90,12,3)->vz=4;}}
}

/* ---------------------------------------------------------------- the scene */
typedef struct{s32 z;u8 k,i;}Obj;
static Obj ob_[190];static u8 oi[190];static u8 on_;
static s16 tilt16;
static void addo(u16 x,u16 y,u8 k,u8 i){
  s32 rx=(s16)(x-(u16)vw.cx),ry=(s16)(y-(u16)vw.cy),z=(rx*isin(vw.hd)+ry*icos(vw.hd))>>15;if(z<360||on_>=189)return;ob_[on_].z=z;ob_[on_].k=k;ob_[on_].i=i;++on_;}
static void sort(void){int g,i,j;for(i=0;i<on_;++i)oi[i]=i;for(g=on_>40?13:4;g>0;g=g==13?4:g==4?1:0)for(i=g;i<on_;++i){u8 t=oi[i];s32 z=ob_[t].z;for(j=i;j>=g&&ob_[oi[j-g]].z<z;j-=g)oi[j]=oi[j-g];oi[j]=t;}}
static void boom_at(const Proj*p,u8 f,s16 size){s16 w=scale_of(p->z,size)>>4,m=size>4000?190:132;if(w>m)w=m;if(f==1)f=2;if(f<12)dl_sprite(boom_px+(u32)f*9216,96,96,(p->sx>>4)-(w>>1),(p->sy>>4)-(w>>1),w,w,0);}
static const s16 hover[8]={0,40,0,330,260,0,0,120};
static void draw_unit(u8 i){
  Unit*u=&un[i];Proj p;s16 z=hover[u->type];u8 ph=i*37;
  if(u->type==1||u->type==3||u->type>=6||u->type==4)z+=isin((tick+ph)*600)>>(u->type>=6?8:9);
  if(u->on==1){draw_model(u->type,u->x,u->y,z,u->h,(u->type==1||u->type==3||u->type==7)?ubank[i]:ubank[i]>>2,(u->flash&2)?(i==BOSS?F_HOT:F_WHITE):F_FILL,0);return;}
  if(i==BOSS){
    if(u->mt<96)draw_model(u->type,u->x,u->y,z,u->h,(u->mt&4)?6:-6,(u->mt&6)==2?F_HOT:F_FILL,0);else if(u->mt<150)draw_model(u->type,u->x,u->y,z,u->h,0,F_BURST|F_FILL,u->mt-94);
    if(project_pt(u->x+((u->mt&16)?500:-500),u->y,1300,&p)){if(u->mt<100){boom_at(&p,(u->mt&15)*3>>2,2600);if(project_pt(u->x+((u->mt&32)?-900:700),u->y,900,&p))boom_at(&p,((u->mt+8)&15)*3>>2,2000);}
      else{if(u->mt<116){project_pt(u->x,u->y,1200,&p);dl_discl(p.sx,p.sy,scale_of(p.z,4200),L_GLOW);}project_pt(u->x,u->y,1300,&p);boom_at(&p,(u->mt-100)/5,6400);}}
    return;}
  if(u->mt<40)draw_model(u->type,u->x,u->y,z,u->h,0,F_BURST|F_FILL,u->mt+1);
  if(project_pt(u->x,u->y,z+480,&p)){if(u->mt<14)dl_discl(p.sx,p.sy,scale_of(p.z,1700-u->mt*60),L_GLOW);boom_at(&p,u->mt>>2,2250);}
}
static void draw_shot(u8 i){
  Shot*s=&sh[i];Proj p;s16 r;u8 own=i<NPS;if(!project_pt(s->x,s->y,s->boss?760:own?430:500,&p))return;
  r=scale_of(p.z,own?120:s->boss?190:140);if(r>200)r=200;if(!own||p.z>1500)dl_discl(p.sx,p.sy,r*2,L_GLOW);dl_disc(p.sx,p.sy,r,own?K_TEAL+4:K_RED+3);dl_disc(p.sx,p.sy,(r*5)>>3,own?K_TEAL+5:K_AMBER+4);dl_disc(p.sx,p.sy,r>>2,K_WHITE);}
static void draw_part(u8 i){
  Part*q=&part[i];Proj p;s16 r;if(!project_pt(q->x,q->y,q->z,&p))return;
  switch(q->kind){
  case 2:r=scale_of(p.z,60+(26-(q->life>26?26:q->life))*9);dl_discl(p.sx,p.sy,r,L_SMOKE);break;
  case 3:r=scale_of(p.z,60+(14-q->life)*12);dl_discl(p.sx,p.sy,r,L_SMOKE);break;
  default:{static const u8 c[5]={K_RED+2,K_RED+3,K_AMBER+2,K_AMBER+4,K_WHITE};r=scale_of(p.z,q->kind?26:44);dl_disc(p.sx,p.sy,r<9?9:r,c[q->life>31?4:q->life>>3]);}
  }}
/* small rocks, crystals and crates: one per 8 m cell, placed by a hash of the cell */
static u8 cx_[40],cy_[40];
static u16 cellh(u8 x,u8 y){u16 h=(x*0x6D2B)^(y*0x9E37)^(level*0x3A11);h^=h>>7;h*=0x2F35;return h^(h>>9);}
static void cellpos(u8 x,u8 y,u16*wx,u16*wy,u16 h){*wx=((u16)x<<12)+((h&0x3F)<<6);*wy=((u16)y<<12)+(((h>>6)&0x3F)<<6);}
static void scatter(void){
  s16 i,j;u8 n=0,bx=(u16)(vw.cx+mulq(isin(vw.hd),9000))>>12,by=(u16)(vw.cy+mulq(icos(vw.hd),9000))>>12;
  for(j=-3;j<=3;++j)for(i=-3;i<=3;++i){u8 x=(bx+i)&15,y=(by+j)&15;u16 h=cellh(x,y),wx,wy;if(!(h&0x7000)||n>=40)continue;cellpos(x,y,&wx,&wy,h);
    {s32 rx=(s16)(wx-(u16)vw.cx),ry=(s16)(wy-(u16)vw.cy),z=(rx*isin(vw.hd)+ry*icos(vw.hd))>>15,xx=(rx*icos(vw.hd)-ry*isin(vw.hd))>>15;if(z<700||z>17500||xx>z||xx<-z)continue;}
    cx_[n]=x;cy_[n]=y;addo(wx,wy,5,n);++n;}
}
static void weather(void){
  static const u8 col[6]={K_AMBER+3,K_WHITE,K_GREY,K_LIGHT,K_TEAL+3,K_RED+3};static const s8 fall[6]={-5,9,4,1,60,-7},side[6]={3,5,9,30,4,-3};
  u8 i;u16 t=tick;Proj p;
  for(i=0;i<34;++i){u16 h=i*0x9E35+0x1357,g=h*0x5A2D;s16 z=(s16)(((h>>4)-(u16)(t*(fall[level]+(i&3))))&2047)-60;u16 rx=((h*3+t*side[level]-(u16)vw.cx)&8191)-4096,ry=((g+t*(side[level]>>1)-(u16)vw.cy)&8191)-4096;
    if(!project_pt((u16)vw.cx+rx,(u16)vw.cy+ry,z,&p))continue;
    if(level==4)dl_rect(p.sx>>4,p.sy>>4,1,scale_of(p.z,150)>>4,col[4]);else{s16 r=p.z<1500?3:p.z<3000?2:1;dl_rect(p.sx>>4,p.sy>>4,r,r,(i&3)==3&&level!=1?K_GREY:col[level]);}}
}
static char dist_[8];
static void corner(s16 x,s16 y,s16 sx,s16 sy,s16 l,u8 c){dl_rect(sx>0?x:x-l+1,sy>0?y:y-1,l,2,c);dl_rect(sx>0?x:x-1,sy>0?y:y-l+1,2,l,c);}
static void sights(void){
  Proj p;u8 side=0;u16 best=65535;u8 i;
  if(state==1||state==5)dl_sprite(cross_px,32,32,144,vw.hor-16,32,32,0);
  if((state==1||state==5)&&lock_u<NUNIT&&un[lock_u].on==1&&missiles&&(lock_t>12||(tick&4))){Unit*u=&un[lock_u];if(project_pt(u->x,u->y,lock_u==BOSS?1400:hover[u->type]+480,&p)){
    s16 r=scale_of(p.z,lock_u==BOSS?1600:950)>>4,x=p.sx>>4,y=p.sy>>4,l,o=lock_t<16?(16-lock_t):0;u16 m;if(r<9)r=9;if(r>60)r=60;r+=o;l=(r>>1)+1;
    corner(x-r,y-r,1,1,l,K_RED+3);corner(x+r,y-r,-1,1,l,K_RED+3);corner(x-r,y+r,1,-1,l,K_RED+3);corner(x+r,y+r,-1,-1,l,K_RED+3);
    m=u->d>>9;dist_[0]=m>99?'0'+m/100:' ';dist_[1]=m>9?'0'+m/10%10:' ';dist_[2]='0'+m%10;dist_[3]='M';dist_[4]=0;dl_text(x-12,y+r+3,dist_,TX_RED);}}
  for(i=0;i<NUNIT;++i)if(un[i].on==1&&i!=COURIER&&un[i].d<best){s16 r=(s16)(un[i].b-hd);best=un[i].d;side=r>6400?2:r<-6400?1:0;}
  if(side&&(tick&16)&&state!=2)dl_sprite(arrow_px,16,16,side==2?282:22,vw.hor-8+(view?16:0),16,16,side==2?1:0);
}
static void gun(void){u8 g=recoil>3?1:recoil?2:0;dl_sprite(gun_px+(u32)g*6272,112,56,104-(turnv>>6),vw.hor+22+(shake>>2)+(vw.bob>>1),112,56,0);}

/* ---------------------------------------------------------------- instruments: drawn straight into each frame buffer when they change */
static void ptext(s16 x,s16 y,const char*s,const u8*k,u8 bg){
  for(;*s;++s,x+=8){u8 c=*s;const u8*g;int r,i;c=c>='A'&&c<='Z'?c-64:c>='0'&&c<='9'?c-21:c=='-'?37:0;g=font_px+c*64;for(r=0;r<8;++r){u8*d=fb+(y+r)*320+x;for(i=0;i<8;++i){u8 q=*g++;*d++=q?k[q]:bg;}}}}
extern const u8 ink[5][16];
static void prect(s16 x,s16 y,s16 w,s16 h,u8 c){for(;h;--h,++y){u8*d=fb+y*320+x;s16 n=w;while(n--)*d++=c;}}
static void pbar(s16 x,s16 y,s16 w,s16 v,u8 base,u8 n){u8 r;for(r=0;r<7;++r){u8 c=base+(r<n?n-1-(r>0?r-1:1):0);u8*d=fb+(y+r)*320+x;s16 i;for(i=0;i<w;++i)*d++=i<v?((i&7)==7?K_BLACK:c):K_METAL+((i+r)&1);}}
static void picon(s16 x,s16 y,u8 on){const u8*g=micon_px;u8 r,i;for(r=0;r<8;++r){u8*d=fb+(y+r)*320+x;for(i=0;i<8;++i){u8 q=*g++;*d++=q?(on?q:K_METAL+3):K_METAL;}}}
static char nb[10];
static char*num(u32 v,u8 d){char*b=nb+9;*b=0;while(d--){*--b=48+v%10;v/=10;}return b;}
static char*numsp(u32 v,u8 d){char*b=num(v,d),*c=b;while(*c=='0'&&c[1])*c++=' ';return b;}
static u32 last[2][12];static u8 bufno;
#define CH(i,v) (last[bufno][i]!=(u32)(v)?(last[bufno][i]=(v),1):0)
static void hud_invalidate(void){memset(last,255,sizeof last);cover=2;}
static void cockpit(void){
  s16 i;
  if(view){       /* outside view: only the score strip is fixed, the rest is drawn over the scene */
    if(cover){--cover;prect(0,0,320,11,K_METAL);prect(0,11,320,1,K_METAL+9);ptext(8,2,"SCORE",ink[0],K_METAL);ptext(120,2,mode?"BEST":"HI",ink[0],K_METAL);ptext(240,2,"TANKS",ink[0],K_METAL);}
    if(CH(0,score))ptext(56,2,num(score,6),ink[1],K_METAL);if(CH(1,mode?hiscore2:hiscore))ptext(160,2,num(mode?hiscore2:hiscore,6),ink[1],K_METAL);if(CH(2,lives))ptext(288,2,num(lives,1),ink[1],K_METAL);
    return;}
  if(cover){const u8*s=cock_px;s16 y;--cover;for(y=0;y<224;++y){u8*d=fb+y*320;for(i=0;i<320;++i){u8 c=*s++;if(c)*d=c;++d;}}
    ptext(8,2,"SCORE",ink[0],K_METAL+1);ptext(120,2,mode?"BEST":"HI",ink[0],K_METAL+1);ptext(240,2,"TANKS",ink[0],K_METAL+1);
    ptext(28,186,"SHIELD",ink[0],K_METAL);ptext(28,203,"THRUST",ink[0],K_METAL);ptext(196,186,mode?"WAVE":"HOSTILES",ink[0],K_METAL);ptext(196,203,"MISSILES",ink[0],K_METAL);}
  if(CH(0,score))ptext(56,2,num(score,6),ink[1],K_METAL+1);
  if(CH(1,mode?hiscore2:hiscore))ptext(160,2,num(mode?hiscore2:hiscore,6),ink[1],K_METAL+1);
  if(CH(2,lives))ptext(288,2,num(lives,1),ink[1],K_METAL+1);
  if(CH(3,shield))pbar(28,195,64,shield*8,shield<3?K_RED:K_TEAL,shield<3?4:6);
  if(CH(4,thrust>>4))pbar(28,212,64,thrust>>4,K_AMBER,6);
  if(CH(5,left_|wave<<8)){if(mode)ptext(236,186,num(wave,2),ink[1],K_METAL);
    for(i=0;i<10;++i){prect(196+i*8,195,8,7,K_METAL);prect(196+i*8,195,7,6,i<left_?K_RED+2:K_METAL+1);if(i<left_)prect(197+i*8,196,5,3,K_RED+3);}ptext(278,195,num(left_,2),ink[1],K_METAL);}
  if(CH(6,missiles))for(i=0;i<9;++i)picon(196+i*8,211,i<missiles);
  if(CH(7,weapon))ptext(100,186,weapon==0?"I  ":weapon==1?"II ":"III",ink[1],K_METAL);
  if(CH(8,chain>1?chain:0)){ptext(100,203,chain>1?"X":" ",ink[1],K_METAL);ptext(108,203,chain>1?num(chain,1):" ",ink[1],K_METAL);}
  /* radar */
  {const u32*s=(const u32*)(cock_px+178*320+136);u32*d=(u32*)(fb+178*320+136);for(i=0;i<44;++i){int k;for(k=0;k<12;++k)d[k]=s[k];d+=80;s+=80;}}
}
static void blip(s16 x,s16 y,u8 c,u8 n){if(view||0)dl_rect(x,y,n,n,c);else prect(x,y,n,n,c);}
static void radar(s16 cx,s16 cy){
  u8 i;u16 sw=tick*500;
  for(i=2;i<21;i+=1)blip(cx+mulq(isin(sw),i),cy-mulq(icos(sw),i),K_TEAL+3,1);
  for(i=0;i<NOBST;++i)if(ob[i].d<30000){u16 a=ob[i].b-hd;s16 r=d_radar[ob[i].d>>5];blip(cx+mulq(isin(a),r),cy-mulq(icos(a),r),K_TEAL+3,1);}
  for(i=0;i<NUNIT;++i)if(un[i].on==1){u16 a=un[i].b-hd;s16 r=d_radar[un[i].d>>5],x=cx+mulq(isin(a),r),y=cy-mulq(icos(a),r);
    if(i==BOSS){blip(x-2,y-2,K_RED+3,5);blip(x-1,y-1,K_AMBER+4,3);}else if(i==COURIER){if(tick&8)blip(x-1,y-1,K_GREEN+2,2);}else blip(x-1,y-1,K_RED+3,3);}
  for(i=NPS;i<NSHOT;++i)if(sh[i].life&&sh[i].d<20000){u16 a=sh[i].b-hd;s16 r=d_radar[sh[i].d>>5];blip(cx+mulq(isin(a),r),cy-mulq(icos(a),r),K_AMBER+4,1);}
  blip(cx,cy-1,K_WHITE,2);
}
static void bar_l(s16 x,s16 y,s16 w,s16 v,u8 c){dl_rectl(x-1,y-1,w+2,7,L_PANEL);if(v>0){dl_rect(x,y,v,5,c);dl_rect(x,y,v,1,c+1);}}
static void chase_hud(void){
  u8 i;dl_text(8,196,"SHIELD",TX_WHITE);bar_l(64,197,64,shield*8,shield<3?K_RED+2:K_TEAL+3);dl_text(8,208,"THRUST",TX_WHITE);bar_l(64,209,64,thrust>>4,K_AMBER+2);
  dl_text(204,196,"LEFT",TX_WHITE);dl_text(244,196,num(left_,2),TX_AMBER);if(mode){dl_text(204,184,"WAVE",TX_WHITE);dl_text(244,184,num(wave,2),TX_AMBER);}for(i=0;i<9;++i)if(i<missiles)dl_sprite(micon_px,8,8,204+i*9,207,8,8,0);
  dl_text(290,207,weapon==0?"I":weapon==1?"II":"III",TX_AMBER);if(chain>1){dl_text(290,196,"X",TX_AMBER);dl_text(298,196,num(chain,1),TX_AMBER);}
  dl_discl(292*16,40*16,24*16,L_PANEL);dl_discl(292*16,40*16,14*16,L_PANEL);radar(292,40);
}
static void overlay(void){
  s16 l;
  if(un[BOSS].on==1){s16 v=(u32)un[BOSS].hp*128/un[BOSS].hpmax;dl_text(48,vw.y0+4,"GUARDIAN",TX_RED);bar_l(116,vw.y0+5,128,v,K_RED+2);}
  if(head1){l=strlen(head1);dl_rectl(vw.bg==BG_WORLD?0:0,36,320,head2?34:24,L_DARK);dl_big(160-l*8,40,head1,TX_AMBER);if(head2){l=strlen(head2);dl_text(160-l*4,59,head2,TX_WHITE);}}
  if(demo==1&&(tick&32))dl_text(144,vw.y0+16,"DEMO",TX_AMBER);
}
static void (*extra)(void);
static void end_frame(void){
  u32 v;
  draw_scene();if(vw.bg==BG_WORLD){cockpit();if(!view)radar(160,199);}
  pal_set(bright,flash?(flash>>1)+1:0);v=vblanks;flip();bufno^=1;(void)v;
  TELE->frames++;TELE->state=state;TELE->level=level;TELE->wave=wave;TELE->lives=lives;TELE->shield=shield;TELE->left=left_;TELE->boss=un[BOSS].on?un[BOSS].hp:0;TELE->polys=poly_count;TELE->score=score;TELE->view=view;TELE->kills=kills;TELE->px=px;TELE->py=py;TELE->hd=hd;TELE->ticks=tick;PF_(7);
#ifdef PROF
  {extern u16 dbgv[2];u8 i;TELE->on=dbgv[0];TELE->v1=dbgv[1];for(i=0;i<8;++i)TELE->pf[i]=prof[i];}
#endif
}
static u8 shake_t,frozen;
static void present(void){
  s16 jolt=0,i;extern u16*dlp,dl[];
  {s16 tg=-(turnv>>1)-(vs>>4);if(tg>150)tg=150;if(tg<-150)tg=-150;tilt16+=(tg-tilt16)>>2;}
  if(shake)jolt=((++shake_t&1)?1:-1)*(shake>>2);
  vw.bg=BG_WORLD;vw.hd=hd;vw.tilt=view?tilt16>>1:tilt16;vw.bob=(isin(tick*700)>>14)+((vf>1300&&(tick&4))?1:0)+jolt+(view?0:vf>>9);
  if(view){vw.h=1640;vw.hor=86;vw.y0=12;vw.y1=224;vw.xl=zero224;vw.half=1;vw.cx=(u16)(px-mulq(isin(hd),3100));vw.cy=(u16)(py-mulq(icos(hd),3100));}
  else{vw.h=730;vw.hor=100;vw.y0=16;vw.y1=176;vw.xl=cock_w;vw.half=0;vw.cx=px;vw.cy=py;}
  view_begin();on_=0;
  for(i=0;i<NSC;++i)if(sco[i].r)draw_scorch(sco[i].x,sco[i].y,sco[i].r);
  for(i=0;i<NOBST;++i)if(ob[i].d<36000){draw_shadow(M_OB0A+level*2+ob[i].kind,ob[i].x,ob[i].y,i*9000,0);addo(ob[i].x,ob[i].y,0,i);}
  for(i=0;i<NUNIT;++i)if(un[i].on){if(un[i].on==1)draw_shadow(un[i].type,un[i].x,un[i].y,un[i].h,hover[un[i].type]);addo(un[i].x,un[i].y,1,i);}
  for(i=0;i<NMIS;++i)if(ms[i].life)addo(ms[i].x,ms[i].y,2,i);
  for(i=0;i<NSHOT;++i)if(sh[i].life)addo(sh[i].x,sh[i].y,3,i);
  for(i=0;i<NPART;++i)if(part[i].life)addo(part[i].x,part[i].y,4,i);
  scatter();
  if(view&&state!=3){draw_shadow(M_TALON,px,py,hd,60);addo(px,py,6,0);}
  sort();
  for(i=0;i<on_;++i){u8 k=ob_[oi[i]].k,n=ob_[oi[i]].i;
    switch(k){
    case 0:draw_model(M_OB0A+level*2+ob[n].kind,ob[n].x,ob[n].y,0,n*9000,0,0,0);break;
    case 1:draw_unit(n);break;
    case 2:draw_model(M_MISSILE,ms[n].x,ms[n].y,0,ms[n].h,0,0,0);break;
    case 3:draw_shot(n);break;
    case 4:draw_part(n);break;
    case 5:{u16 h=cellh(cx_[n],cy_[n]),x,y;cellpos(cx_[n],cy_[n],&x,&y,h);draw_model(M_SC0+level,x,y,0,h<<3,0,0,0);break;}
    case 6:draw_model(M_TALON,px,py,60+(isin(tick*500)>>10),hd+(turnv<<2),-(turnv>>2)-(vs>>6),flash&4?F_HOT:F_OWN,0);if(recoil>3){Proj p;if(project_pt(px+mulq(isin(hd),1000),py+mulq(icos(hd),1000),520,&p)){dl_discl(p.sx,p.sy,scale_of(p.z,360),L_GLOW);dl_disc(p.sx,p.sy,scale_of(p.z,150),K_AMBER+5);}}
    }}
  weather();if(state!=2&&state!=3&&!frozen)sights();
  if(!view)gun();
  if(view)chase_hud();
  overlay();if(extra)extra();
  TELE->dl=dlp-dl;
  end_frame();
}
/* one displayed frame: as many 60 Hz rule steps as real time asks for */
#ifndef FAST
#define FAST 1
#endif
static u8 advance(u16 k){u8 n=due(),i;n*=FAST;for(i=0;i<n;++i){game_tick(k);fx_tick();if(demo==2)k=pilot();}PF_(0);present();return n;}
static void idle(void){due();present();}
static void fade_out(void){for(;bright>0;bright-=4){pal_set(bright,0);vsync();vsync();}pal_set(0,0);vsync();vsync();}

/* ---------------------------------------------------------------- battery save */
static u8 sv[12];
static void save(void){u8 i,c=0xA7;static u8 old[12];sv[0]='H';sv[1]='X';sv[2]=hiscore>>16;sv[3]=hiscore>>8;sv[4]=hiscore;sv[5]=diff;sv[6]=hiscore2>>16;sv[7]=hiscore2>>8;sv[8]=hiscore2;sv[9]=bestwave;sv[10]=view;for(i=0;i<11;++i)c=(c<<1|c>>7)^sv[i];sv[11]=c;
  for(i=0;i<12;++i)if(sv[i]!=old[i]){sram_write(i,sv[i]);old[i]=sv[i];}}
static void load(void){u8 i,c=0xA7;for(i=0;i<12;++i)sv[i]=sram_read(i);for(i=0;i<11;++i)c=(c<<1|c>>7)^sv[i];if(sv[0]!='H'||sv[1]!='X'||sv[11]!=c||sv[5]>2||sv[10]>1)return;hiscore=((u32)sv[2]<<16)|((u16)sv[3]<<8)|sv[4];diff=sv[5];hiscore2=((u32)sv[6]<<16)|((u16)sv[7]<<8)|sv[8];bestwave=sv[9];view=sv[10];}

/* ---------------------------------------------------------------- picture screens */
static void pic(u8 n){extern u8 fxlut[1024];int i,j;vw.bg=BG_PIC;vw.pic=pic_px+(u32)n*71680;vw.y0=0;vw.y1=224;vw.xl=zero224;vw.tilt=vw.bob=0;for(j=0;j<4;++j)for(i=0;i<256;++i)fxlut[j*256+i]=pic_shade[n*256+i];pal_load(pal_pic+n*512);}
static void ctext(s16 y,const char*s,u8 k){dl_text(160-strlen(s)*4,y,s,k);}
static u8 pframe(void){u8 n;end_frame();n=due();if(bright<32)bright+=4;return n;}
static const char*const dname[3]={"EASY","NORMAL","HARD"};static const char*const vname[2]={"COCKPIT","CHASE"};
#define NTUNES 11
static const char*const tname[NTUNES]={"MERIDIAN","BASALT DRIVE","GLASS FLATS","FOUNDRY LINE","AMBER RUN","DROWNED NEON","THE AXIS TURNS","GUARDIAN","OPEN SKY","SECTOR CLEAR","LAST TANK"};
static void help(void){
  static const char*const h[]={"PAD         DRIVE AND TURN","B           CANNON","C           HOMING MISSILE","A - UP      THRUST","A - SIDE    STRAFE","X  Z        STRAFE - 6 BUTTON","MODE        CHANGE VIEW","START       PAUSE","","SHOOT THE SUPPLY SATELLITE FOR","SHIELD - MISSILES - BETTER GUNS","FAST KILLS RAISE THE MULTIPLIER"};u8 i;
  pressed();do{view_begin();dl_rectl(20,14,280,196,L_DARK);dl_big(72,20,"HOW TO PLAY",TX_AMBER);for(i=0;i<12;++i)dl_text(36,44+i*13-(i>8?8:0),h[i],i>8?TX_TEAL:TX_WHITE);ctext(198,"PRESS START",TX_AMBER);pframe();}while(!(pressed()&B_ANY));}
static void hangar(void){
  static const struct{u8 m;s16 s,z;const char*n,*a,*b;}T[10]={{M_TALON,256,60,"TALON","YOUR HOVER TANK","TWIN CANNON - TWO MISSILE RAILS"},{M_SCARAB,270,45,"SCARAB","ARMOURED CRAWLER","SLOW BUT NEVER ALONE"},{M_LANCER,270,110,"LANCER","FAST SKIMMER","FIRES MORE OFTEN THAN IT AIMS"},{M_BASTION,250,45,"BASTION","WALKING FORT","SIX HITS - DOUBLE SHOTS"},{M_MOTH,270,200,"MOTH","SUICIDE DRONE","SHOOT IT BEFORE IT ARRIVES"},{M_COURIER,250,120,"COURIER","SUPPLY SATELLITE","SHIELD - MISSILES - GUN UPGRADE"},{M_WARDEN,118,45,"WARDEN","SECTOR 2 GUARDIAN","SIEGE WALKER"},{M_TEMPEST,125,-60,"TEMPEST","SECTOR 4 GUARDIAN","TWIN ROTOR GUNSHIP"},{M_OCULUS,118,60,"OCULUS","SECTOR 6 GUARDIAN","THE EYE OF THE AXIS"},{M_MISSILE,420,-150,"MISSILE","SMART ENOUGH","LOCK WITH THE RED BRACKET"}};
  extern s16 model_scale;u8 i=0,n=1;u16 a=0x9000,p;static u8*ml;
  fade_out();ml=matlut;pic(2);matlut=(u8*)hang_lut;vw.hd=0;vw.cx=vw.cy=0;vw.h=973;vw.hor=92;sunv[0]=-52;sunv[1]=-72;sunv[2]=90;pressed();
  for(;;){
    view_begin();model_scale=T[i].s;draw_model(T[i].m,0,2970,T[i].z,a,0,F_FILL,0);
    dl_rectl(0,0,320,30,L_DARK);dl_big(160-strlen(T[i].n)*8,6,T[i].n,TX_AMBER);dl_rectl(0,190,320,34,L_DARK);ctext(195,T[i].a,TX_WHITE);ctext(207,T[i].b,TX_TEAL);dl_sprite(arrow_px,16,16,8,7,16,16,0);dl_sprite(arrow_px,16,16,296,7,16,16,1);
    n=pframe();a+=n*220;p=pressed();if(held()&SEGA_CTRL_UP)a+=n*300;if(held()&SEGA_CTRL_DOWN)a-=n*520;
    if(p&SEGA_CTRL_RIGHT){i=(i+1)%10;sfx(S_SELECT);}if(p&SEGA_CTRL_LEFT){i=(i+9)%10;sfx(S_SELECT);}if(p&B_ANY)break;}
  sfx(S_SELECT);fade_out();matlut=ml;model_scale=0;pic(0);
}
static void title(void){
  u8 cur=0,tune=0,n=1,i;s16 sl=320;u16 idlet=0,p;u16 t=0;
  state=0;fade_out();demo=0;flash=0;head1=head2=0;pic(0);play_music(0);pressed();
  for(;;){
    view_begin();dl_sprite(logo_px,320,44,-sl,8,320,44,0);dl_sprite(logo_px+320*44,320,44,sl,52,320,44,0);
    if(!sl){static const char*const m[7]={"START MISSION","LAST STAND","DIFFICULTY","VIEW","HANGAR","HOW TO PLAY","MUSIC"};
      dl_rectl(72,124,176,76,L_DARK);for(i=0;i<7;++i){s16 y=128+i*10;dl_text(92,y,m[i],i==cur?TX_AMBER:TX_WHITE);if(i==cur)dl_text(80,y,">",TX_RED);}
      dl_text(184,148,dname[diff],TX_TEAL);dl_text(184,158,vname[view],TX_TEAL);dl_text(140,188,tname[tune],TX_TEAL);
      dl_text(80,208,cur==1?"BEST":"HI SCORE",TX_WHITE);dl_text(152,208,num(cur==1?hiscore2:hiscore,6),TX_AMBER);if(cur==1&&bestwave){dl_text(208,208,"WAVE",TX_WHITE);dl_text(244,208,num(bestwave,2),TX_AMBER);}}
    n=pframe();rnd();tick+=n;idlet+=n;t+=n;
    for(i=0;i<n&&sl>0;++i)sl-=sl>64?10:(sl>>3)+1;if(sl<0)sl=0;
    p=pressed();if(p){idlet=0;if(sl){sl=0;if(p&SEGA_CTRL_START)continue;}}
    if(p&SEGA_CTRL_DOWN){cur=(cur+1)%7;sfx(S_SELECT);}if(p&SEGA_CTRL_UP){cur=(cur+6)%7;sfx(S_SELECT);}
    if(p&(SEGA_CTRL_LEFT|SEGA_CTRL_RIGHT)){u8 r=(p&SEGA_CTRL_RIGHT)!=0;if(cur==2)diff=(diff+(r?1:2))%3;else if(cur==3)view^=1;else if(cur==6)tune=(tune+(r?1:NTUNES-1))%NTUNES;sfx(S_SELECT);}
    if(p&B_ANY){
      if(cur==0||cur==1||(p&SEGA_CTRL_START&&cur<4)){mode=cur==1;break;}
      if(cur==2){diff=(diff+1)%3;sfx(S_SELECT);}else if(cur==3){view^=1;sfx(S_SELECT);}else if(cur==4)hangar();else if(cur==5){sfx(S_SELECT);help();}else play_music(tune);}
    if(idlet>1500){demo=1;mode=0;break;}
#ifdef AUTOPLAY
    if(t>90){demo=2;mode=AUTOPLAY-1;break;}
#endif
  }
  save();stop_music();if(demo!=1){sfx(S_LAUNCH);for(i=0;i<20;++i)vsync();}
}
static void ending(void){
  u16 t=0;state=4;fade_out();flash=0;pic(1);play_music(8);pressed();
  for(;;){view_begin();dl_rectl(0,6,320,40,L_DARK);dl_big(56,10,"OPEN MERIDIAN",TX_AMBER);if(t>60)ctext(32,"ALL SIX SECTORS ARE SECURE",TX_WHITE);
    if(t>120){dl_rectl(0,166,320,50,L_DARK);ctext(172,"THE HOLLOW WORLD TURNS IN PEACE",TX_WHITE);}if(t>180){dl_text(92,188,"FINAL SCORE",TX_WHITE);dl_text(188,188,num(score,6),TX_AMBER);if(score>=hiscore)ctext(202,"NEW HIGH SCORE",TX_TEAL);}
    {u16 o=t;t+=pframe();if(o<30&&t>=30)snd(V_WIN);}if(t>6000)t=6000;if(t>200&&((pressed()&B_ANY)||(demo&&t>900)))break;}
  save();stop_music();fade_out();}

/* ---------------------------------------------------------------- a sector or wave */
static u16 rp_acc,rp_bonus;static u8 rp_n;
static void report(void){dl_rectl(88,84,144,54,L_DARK);if(rp_n>0){dl_text(96,90,"ACCURACY",TX_WHITE);dl_text(192,90,numsp(rp_acc,3),TX_AMBER);dl_text(216,90,"%",TX_AMBER);}if(rp_n>1){dl_text(96,106,"SHIELD",TX_WHITE);dl_text(208,106,num(shield,1),TX_AMBER);}if(rp_n>2){dl_text(96,122,"BONUS",TX_WHITE);dl_text(184,122,numsp(rp_bonus,4),TX_AMBER);}}
static void pause_x(void){s16 y=vw.y0+74;dl_rectl(76,y-6,168,50,L_DARK);dl_text(88,y,"START",TX_AMBER);dl_text(152,y,"RESUME",TX_WHITE);dl_text(88,y+14,"C",TX_AMBER);dl_text(152,y+14,"CHANGE VIEW",TX_WHITE);dl_text(88,y+28,"A - B - C",TX_AMBER);dl_text(176,y+28,"QUIT",TX_WHITE);}
static void set_view(u8 v){view=v;hud_invalidate();}
static u8 paused(void){u16 p;pause_music();head1="PAUSED";head2=0;extra=pause_x;frozen=1;pressed();
  for(;;){idle();p=pressed();if((held()&0x70)==0x70){extra=0;head1=0;frozen=0;return 1;}if(p&SEGA_CTRL_C)set_view(view^1);if(p&SEGA_CTRL_START)break;}
  extra=0;head1=0;frozen=0;resume_music();due();return 0;}
static void wait_t(s16 t){while(t>0)t-=advance(0);}
static char lnum[12];
static void drawn_out(void){s16 t;u8 k=0;state=3;snd(S_BIGBOOM);fx_burst(hd,900,20,0);
  for(t=50;t>0;){u8 n=due();t-=n;flash=10;shake=14;tick+=n;while(n--)fx_tick();if(!(++k&3)){fx_burst(hd+((s16)(rnd()-128)<<5),2600,6,0);snd(S_BOOM);}present();}
  flash=0;shake=0;if(lives)--lives;}
static u8 play(void){
  u16 i,j,el=0;s16 t;u8 n;
  fade_out();level_new();load_arena(level);fx_reset();hud_invalidate();tilt16=0;state=1;
  if(mode){strcpy(lnum,"WAVE 00");lnum[5]='0'+wave/10;lnum[6]='0'+wave%10;}else{strcpy(lnum,"SECTOR 1");lnum[7]='1'+level;}
  head1=lnum;head2=lv_name[level];play_music(1+level);due();
  while(bright<32){bright+=4;advance(0);}
  if(demo!=1)snd(V_READY);pressed();
  for(t=80;t>0;){if(demo==0&&(pressed()&SEGA_CTRL_START))break;shield=SHIELD_MAX;t-=advance(0);}
  head1=head2=0;pressed();
  for(;;){
    u16 p=pressed();
    if(demo==1){if(p&B_ANY)return 0;if(el>1800)return 0;}
    else if(p&SEGA_CTRL_START){if(paused())return 0;}
    if(p&SEGA_CTRL_MODE)set_view(view^1);
    j=held()|(p&0x7F);n=advance(demo?pilot():keys(j));el+=n;
    if(!shield){
      drawn_out();
      if(!lives){stop_music();head1="GAME OVER";head2="ALL TANKS LOST";play_music(10);snd(V_OVER);for(t=330;t>0;){n=due();t-=n;tick+=n;while(n--)fx_tick();present();if(t<200&&(pressed()&B_ANY))break;}
        if(mode){if(score>hiscore2)hiscore2=score;if(wave>bestwave)bestwave=wave;}save();return 0;}
      head1="TANK LOST";head2="NEXT TANK ONLINE";life_new();
      for(i=0;i<MAXE;++i)if(un[i].on==1){un[i].x+=8000;un[i].y+=8000;un[i].cool=140;}
      state=un[BOSS].on?5:1;due();for(t=70;t>0;){shield=SHIELD_MAX;t-=advance(0);}
      head1=head2=0;pressed();}
    if(!left_&&bossphase==0){
      for(i=0,j=0;i<MAXE;++i)j|=un[i].on;
      if(!j){
        if(!boss_sector())break;
        state=5;head1="WARNING!";head2="GUARDIAN APPROACHING";stop_music();snd(V_WARNING);
        for(t=110;t>0;){s16 o=t;t-=advance(0);if(o/36!=t/36)snd(S_ALARM);}
        head1=head2=0;boss_start();play_music(7);}}
    if(bossphase==3)break;
  }
  {u32 acc;state=2;for(i=0;i<NES;++i)sh[NPS+i].life=0;for(i=0;i<MAXE;++i)if(un[i].on==1){un[i].on=2;un[i].mt=0;}
  stop_music();head1=mode?"WAVE CLEAR":"SECTOR CLEAR";play_music(9);wait_t(50);snd(V_CLEAR);
  acc=shots_fired?(u32)shots_hit*100/shots_fired:0;if(acc>100)acc=100;rp_acc=acc;rp_bonus=500+acc*10+shield*100;rp_n=0;extra=report;
  for(i=1;i<4;++i){rp_n=i;snd(i==3?S_PICKUP:S_SELECT);wait_t(24);}
  score+=rp_bonus;if(score>999999)score=999999;if(!mode&&score>hiscore&&demo==0)hiscore=score;wait_t(140);extra=0;head1=0;
  save();}
  return 1;
}
int main(void){
  render_init();ispal=!(MARS_VDP_DISPMODE&MARS_NTSC_FORMAT);load();
#ifdef STARTVIEW
  view=STARTVIEW;
#endif
  vw.xl=zero224;vw.y1=224;bright=0;
  for(;;){
    title();game_new();wave=1;level=demo==1?rnd()%6:0;
#ifdef STARTLEVEL
    level=STARTLEVEL;
#endif
    for(;;){
      if(!play())break;
      if(demo==1)break;
      if(mode){if(wave<99)++wave;level=(level+1)%6;if(missiles<9)++missiles;continue;}
      if(++level==6){level=5;ending();break;}
    }
    stop_music();
  }
  return 0;
}
