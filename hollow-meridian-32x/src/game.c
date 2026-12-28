#include "game.h"
Unit un[NUNIT];Shot sh[NSHOT];Missile ms[NMIS];Obst ob[NOBST];
u16 px,py,hd,rng=0x5A37,tick,thrust;s16 turnv,vf,vs;u16 travel;s16 slide;
u8 level,lives,shield,left_,spawned,flash,shake,dirty,recoil,missiles,weapon,chain,diff=1,lock_u,lock_t,bossphase,demo,muzzle;
u16 chain_t,shots_fired,shots_hit,kills,hurt_from;u32 score,hiscore=2500;
u8 state,mode,rank_;u16 wave=1,pj_b,pj_d;
static u32 fx_,fy_;static u8 fire_cd,mis_prev,low_t,mdeb;static u16 cour_t;static u32 nextlife;

/* types: 0 scarab, 1 lancer, 2 bastion, 3 moth, 4 courier, 5 warden, 6 oculus, 7 tempest */
static const u8 ty_spd[8]={52,88,34,104,41,30,38,62};
static const u16 ty_turn[8]={224,416,160,384,192,110,150,230};
static const u8 ty_hp[4]={2,2,6,2};
static const u16 ty_pts[8]={100,200,400,300,250,3000,5000,4000};
static const u8 waves[6][20]={
 {8, 0,0,0,1,0,1,0,1},
 {10,0,3,1,0,1,3,0,1,1,3},
 {12,2,0,1,3,2,0,1,0,3,1,2,0},
 {14,1,3,2,1,3,0,1,2,3,1,0,2,3,1},
 {16,2,1,3,1,2,3,1,2,3,0,1,3,2,1,3,2},
 {18,2,3,1,2,1,3,2,1,3,2,0,3,1,2,3,1,2,1}};
static const u8 maxact[3][6]={{1,2,2,3,3,3},{2,3,3,4,4,5},{3,3,4,5,5,6}};

/* what appears, how many at once and where the guardians are: campaign tables, or a rising curve for the last stand */
u16 sector_total(void){return mode?(wave>12?30:4+wave*2):waves[level][0];}
static u8 wave_type(u8 n){static const u8 w[16]={0,0,1,0,1,3,0,1,3,2,1,3,2,1,2,3};u8 r;if(!mode)return waves[level][n];r=(rnd()&7)+(wave>8?8:wave);return w[r&15];}
static u8 most(void){return mode?(wave>8?6:2+(wave>>1)-(diff==0&&wave>3)):maxact[diff][level];}
u8 boss_sector(void){return mode?wave%3==0:level&1;}
static u8 boss_type(void){static const u8 b[3]={5,7,6};return mode?b[(wave/3-1)%3]:b[level>>1];}
u8 rnd(void){u16 b=rng&1;rng>>=1;if(b)rng^=0xB400;return (u8)rng^(u8)(rng>>8);}
void vec(s16 dx,s16 dy){
  u16 a=dx<0?-dx:dx,b=dy<0?-dy:dy,r,t;
  if(a<=b){ if(!b){pj_b=0;pj_d=0;return;} r=divu(((u32)a<<8)<<3,b);t=atantab[r];pj_d=(mulu(b,sectab[r])<<1)>>16; }
  else { r=divu(((u32)b<<8)<<3,a);t=16384-atantab[r];pj_d=(mulu(a,sectab[r])<<1)>>16; }
  if(dy<0)t=32768-t;
  if(dx<0)t=-t;
  pj_b=t;
}
static u16 odist(u16 x0,u16 y0,u16 x1,u16 y1){s16 a=(s16)(x0-x1),b=(s16)(y0-y1);u16 p=a<0?-a:a,q=b<0?-b:b;return p>q?p+(q>>1):q+(p>>1);}
static u8 obh[NOBST*2];                          /* high bytes of the obstacle positions, packed for the quick test */
static u8 blocked(u16 x,u16 y,u16 rad){       /* coarse high-byte reject first */
  u8 l=(rad>>8)+1,l2=l<<1,xh=(x>>8)+l,yh=(y>>8)+l;const u8*p=obh;u16 i;
  for(i=0;i<NOBST;++i,p+=2){if((u8)(xh-p[0])>l2)continue;if((u8)(yh-p[1])>l2)continue;if(odist(x,y,ob[i].x,ob[i].y)<rad)return i+1;}
  return 0;}
#define mv(s,v) mulq(s,v)
static void place(Unit*u,u16 dist){u16 a=((u16)rnd()<<8)|rnd();u->x=px+mv(isin(a),dist);u->y=py+mv(icos(a),dist);}
void life_new(void){u8 i;rank_=mode?(wave>6?5:wave-1):level;shield=SHIELD_MAX;thrust=THRUST_MAX;turnv=vf=vs=0;flash=0;weapon=0;for(i=0;i<NSHOT;++i)sh[i].life=0;for(i=0;i<NMIS;++i)ms[i].life=0;if(missiles<3)missiles=3;dirty=3;}
void game_new(void){score=0;lives=diff==0?5:3;missiles=4;weapon=0;chain=0;chain_t=0;nextlife=20000;}
void level_new(void){
  u8 i,j,good;u16 r;
  px=py=0;fx_=fy_=0;hd=0;travel=0;slide=0;shots_fired=shots_hit=kills=0;bossphase=0;chain=0;chain_t=0;shake=0;recoil=0;lock_u=255;lock_t=0;
  r=rng;rng=0x1D2B+(u16)level*0x0777+(mode?wave*77:0);          /* fixed layout per sector */
  for(i=0;i<NOBST;++i){
    do{ob[i].x=((u16)rnd()<<8)|rnd();ob[i].y=((u16)rnd()<<8)|rnd();good=odist(ob[i].x,ob[i].y,0,0)>7000;
      for(j=0;j<i;++j)if(odist(ob[i].x,ob[i].y,ob[j].x,ob[j].y)<8000)good=0;}while(!good);
    ob[i].kind=i&1;obh[i*2]=ob[i].x>>8;obh[i*2+1]=ob[i].y>>8;ob[i].shown=0xFFFF;}
  rng=r^tick;if(!rng)rng=1;
  for(i=0;i<NUNIT;++i){un[i].on=0;un[i].shown=0xFFFF;un[i].cool=i*40;}
  for(i=0;i<NMIS;++i)ms[i].shown=0xFFFF;
  left_=sector_total();spawned=0;cour_t=900;{u8 w=weapon;life_new();weapon=w;}   /* guns are kept from sector to sector, lost with the tank */
}
static void shoot(u8 a,u8 b,u16 x,u16 y,u16 h,s16 v,u8 life,u8 boss){
  u8 i;Shot*s=&sh[a];for(i=a;i<b;++i,++s){if(s->life)continue;
    s->vx=mv(isin(h),v);s->vy=mv(icos(h),v);s->x=x+(s->vx<<1);s->y=y+(s->vy<<1);s->life=life;s->boss=boss;return;}
}
static void hurt(u8 n,u16 from){
  if(demo==2)n=0;
  flash=10;shake=16;snd(S_HIT);shield=shield>n?shield-n:0;dirty=3;hurt_from=from;
  if(shield&&shield<=2&&!low_t){snd(V_SHIELD);low_t=1;}
}
static void addscore(u16 p){score+=p;if(score>999999)score=999999;if(score>=nextlife){nextlife+=30000;if(lives<9)++lives;snd(S_PICKUP);}if(score>hiscore&&demo==0)hiscore=score;dirty=3;}
static void kill(Unit*u){u->on=2;u->mt=0;snd_at(u->type>=5?S_BIGBOOM:S_BOOM,u->b,u->d);fx_kill(u-un);fx_burst(u->b,u->d,u->type>=5?24:14,0);if(u->d<9000&&shake<8)shake=8;}
static void damage(u8 j,u8 n){
  Unit*u=&un[j];u->flash=4;++shots_hit;
  if(u->hp>n){u->hp-=n;snd_at(S_RICO,u->b,u->d);fx_burst(u->b,u->d,5,1);if(j<MAXE&&u->cool<20)u->cool+=16;return;}
  u->hp=0;
  if(j==COURIER){kill(u);cour_t=1300;shield=shield>SHIELD_MAX-3?SHIELD_MAX:shield+3;missiles=missiles>7?9:missiles+2;if(weapon<2)++weapon;low_t=0;addscore(250);snd(S_PICKUP);snd(V_MISSILE);return;}
  if(chain<4)++chain;
  chain_t=330;++kills;kill(u);addscore(ty_pts[u->type]*chain);
  if(j==BOSS)bossphase=2;else if(left_)--left_;
  dirty=3;
}
u16 pilot(void){     /* the demo driver only uses joypad inputs, like a player */
  u16 k=0,bd=65535;u8 i,n=255;s16 e;
  for(i=0;i<NUNIT;++i)if(un[i].on==1&&i!=COURIER&&un[i].d<bd){bd=un[i].d;n=i;}
  if(n==255||bd>14000){Unit*u=&un[COURIER];if(u->on==1&&u->d<16000){n=COURIER;bd=u->d;}}
  if(n==255)return (tick&128)?K_UP:K_UP|K_RIGHT;
  e=(s16)(un[n].b-hd);
  if(e>300)k=K_RIGHT;else if(e<-300)k=K_LEFT;
  if(e<900&&e>-900){if(turnv>130||turnv<-130)k&=~(K_LEFT|K_RIGHT);if(bd<23000)k|=K_FIRE;if(bd>9000)k|=K_UP;if((tick&255)==9&&missiles>2)k|=K_MISSILE;}
  if(bd<6500)k|=K_DOWN;
  if((tick&0xE0)==0x60&&thrust>300)k=K_BOOST|((tick&0x100)?K_LEFT:K_RIGHT)|(k&K_FIRE);
  return k;
}
static void drive(u16 k){
  s16 s=isin(hd),c=icos(hd),tf=0,ts=0,tt=0;u32 nx,ny;u16 qx,qy;u8 b,i,use=0,boost=(k&K_BOOST)&&thrust>16;
  if(k&K_BOOST){ if(k&K_LEFT){k&=~K_LEFT;k|=K_SL;} if(k&K_RIGHT){k&=~K_RIGHT;k|=K_SR;} }
  if(k&K_RIGHT)tt=224;else if(k&K_LEFT)tt=-224;
  if(!tt||(tt>0)!=(turnv>0))turnv=0;
  if(tt){turnv+=tt>0?16:-16;if(turnv>224)turnv=224;if(turnv<-224)turnv=-224;}
  hd+=turnv;
  if(k&K_UP){tf=boost?1856:1088;if(boost)use=1;}else if(k&K_DOWN)tf=-880;
  if((k&(K_SL|K_SR))&&thrust>16){ts=(k&K_SR)?1440:-1440;use=1;}
  vf+=(tf-vf)>>3;vs+=(ts-vs)>>3;if(!tf&&vf<8&&vf>-8)vf=0;if(!ts&&vs<8&&vs>-8)vs=0;
  if(use){thrust-=thrust>16?9:thrust;}else if(thrust<THRUST_MAX)thrust+=4;
  if(thrust>THRUST_MAX)thrust=THRUST_MAX;
  if(vf||vs){
    nx=fx_+((s32)(mv(s,vf)+mv(c,vs))<<12);ny=fy_+((s32)(mv(c,vf)-mv(s,vs))<<12);qx=nx>>16;qy=ny>>16;
    b=blocked(qx,qy,2900);
    if(b){--b;if(odist(qx,qy,ob[b].x,ob[b].y)>odist(px,py,ob[b].x,ob[b].y))b=0;else b=1;}
    for(i=0;i<NUNIT&&!b;++i)if(un[i].on==1&&i!=COURIER&&un[i].type!=3){u16 lim=i==BOSS?5600:3200,n=odist(qx,qy,un[i].x,un[i].y);if(n<lim&&n<odist(px,py,un[i].x,un[i].y))b=1;}
    if(!b){fx_=nx;fy_=ny;px=qx;py=qy;travel+=vf>>4;if((s16)travel<0)travel+=3072;else if(travel>=3072)travel-=3072;slide+=vs>>4;}
    else{ if(vf>900&&shake<6){shake=6;snd(S_RICO);} vf=-(vf>>2);vs=-(vs>>2); }
  }
  if(fire_cd)--fire_cd;
  if((k&K_FIRE)&&!fire_cd){
    if(weapon==0)shoot(0,NPS,px,py,hd,341,92,0);
    else{ s16 ox=mv(c,150),oy=mv(s,150);shoot(0,NPS,px+ox,py-oy,hd-40,365,92,0);shoot(0,NPS,px-ox,py+oy,hd+40,365,92,0);if(weapon>1){shoot(0,NPS,px,py,hd,390,92,0);++shots_fired;} ++shots_fired; }
    ++shots_fired;fire_cd=weapon>1?17:15;recoil=6;muzzle=5;snd(weapon?S_FIRE2:S_FIRE);}
  if((k&K_MISSILE)&&!mis_prev&&missiles&&lock_u<NUNIT){
    for(i=0;i<NMIS;++i)if(!ms[i].life){ms[i].x=px;ms[i].y=py;ms[i].h=hd+(i?1500:-1500);ms[i].v=170;ms[i].life=200;ms[i].tgt=lock_u;ms[i].shown=0xFFFF;--missiles;dirty=3;++shots_fired;snd(S_MISSILE);break;}}
  mis_prev=(k&K_MISSILE)!=0;
}
static void spawn(Unit*u,u8 t,u16 dist){
  u->type=t;u->hp=u->hpmax=ty_hp[t]+(diff==2);u->h=(u16)rnd()<<8;u->on=1;u->cool=100;u->mode=0;u->mt=80;u->off=0;u->shown=0xFFFF;u->flash=0;u->burst=0;
  place(u,dist);project(u->x,u->y);u->b=pj_b;u->d=pj_d;snd_at(S_PING,u->b,0);}
static void approach(Unit*u,s16 e,u16 r){if(e>(s16)r)u->h+=r;else if(e<-(s16)r)u->h-=r;else u->h+=e;}
static void efire(Unit*u,u16 a,u8 boss){shoot(NPS,NPS+(boss?NES:rank_<2?4:rank_<4?7:10),u->x,u->y,a,160+8*rank_+(diff==2?24:diff==0?-30:0),220,boss);}
static void boss_ai(Unit*u){
  u16 tb=u->b+32768;s16 e=(s16)(tb-u->h);u8 w=u->type>=6,hurtd=u->hp<(u->hpmax>>1);u16 a;s16 sp=ty_spd[u->type]+(hurtd?14:0);
  approach(u,e,ty_turn[u->type]);
  a=u->d>12500?tb:u->d<7600?u->b:tb+(u->mode?15000:-15000);      /* close in, back off or circle */
  u->x+=mv(isin(a),sp);u->y+=mv(icos(a),sp);
  if(!u->mt){u->mt=120+(rnd()&63);u->mode^=rnd()&1;} --u->mt;
  if(u->cool){--u->cool;return;}
  if(e>3000||e<-3000)return;
  if(u->burst){--u->burst;efire(u,tb+(s16)(((s16)(rnd()&31)-16)*40),1);snd_at(S_EFIRE,u->b,u->d);u->cool=hurtd?8:11;if(!u->burst)u->cool=hurtd?55:85;return;}
  switch(rnd()&3){
  case 0:u->burst=hurtd?7:5;u->cool=20;break;
  case 1:if(w||rank_>1){Unit*v=&un[rnd()&1];if(!v->on&&!v->cool){spawn(v,3,4000);v->x=u->x;v->y=u->y;v->h=u->h;v->mode=9;u->cool=90;break;}}  /* fall through */
  default:{s8 i,n=(hurtd||w)?2:1;for(i=-n;i<=n;++i)efire(u,tb+i*(w?1100:900),1);snd_at(S_EFIRE,u->b,u->d);u->cool=hurtd?60:80;}
  }
}
void boss_start(void){
  Unit*u=&un[BOSS];u8 i;static const u8 hp[8]={0,0,0,0,0,32,70,48};bossphase=1;for(i=0;i<MAXE;++i)un[i].cool=0;
  u->type=boss_type();{u16 q=hp[u->type]+(diff==2?14:0)-(diff==0?10:0);if(mode){q=30+wave*4;if(q>120)q=120;}u->hp=u->hpmax=q;}u->on=1;u->cool=120;u->mode=0;u->mt=60;u->burst=0;u->flash=0;u->shown=0xFFFF;
  u->x=px+mv(isin(hd),14000);u->y=py+mv(icos(hd),14000);u->h=hd+32768;snd(S_ROAR);}
static void enemies(void){
  u8 i,t;Unit*u=un;s16 e;u16 tb,nx,ny;u8 d;
  for(i=0;i<NUNIT;++i,++u){
    if(u->flash)--u->flash;
    if(u->on==2){++u->mt;if(i==BOSS){if(!(u->mt&15)&&u->mt<100){u->x+=(rnd()&255)*4-512;u->y+=(rnd()&255)*4-512;snd_at(S_BOOM,u->b,u->d);shake=14;fx_burst(u->b,u->d,12,0);}if(u->mt>=160){u->on=0;bossphase=3;}}
      else if(u->mt>=NBOOM*4){u->on=0;u->shown=0xFFFF;u->cool=60;}
      continue;}
    if(i==BOSS){if(u->on)boss_ai(u);continue;}
    if(i==COURIER){
      if(u->on){u->h+=192;u->x+=u->off;u->y+=20;if(!--cour_t){u->on=0;u->shown=0xFFFF;cour_t=1000;}}
      else if(!--cour_t){spawn(u,3,15000);u->type=4;u->hp=1;u->off=(rnd()&1)?18:-18;cour_t=1080;}
      continue;}
    if(!u->on){
      if(u->cool){--u->cool;continue;}
      if(bossphase==0&&i<most()&&spawned<sector_total()){++spawned;t=wave_type(spawned);spawn(u,t,t==3?22000:18500);}
      continue;}
    t=u->type;tb=u->b+32768;
    if(!u->mt){u->mt=40+(rnd()&127);
      if(t==3)u->off=0;
      else{u->off=((s16)(rnd()&(t==1?255:127))-(t==1?128:64))*64;u->mode=(rnd()&3)?0:1;if(t!=2&&u->d<3400){u->mode=1;u->off=16384;}}}
    --u->mt;
    if(t==3)u->off=isin(tick<<9)>>2;
    e=(s16)(((u->mode==0&&t!=3&&u->cool<36)?tb:(u16)(tb+u->off))-u->h);   /* straight while about to fire, otherwise weave */
    approach(u,e,ty_turn[t]);
    if(t==3||u->d>3000||u->mode){
      s16 v=ty_spd[t]+(diff==2?10:0);nx=u->x+mv(isin(u->h),v);ny=u->y+mv(icos(u->h),v);
      if(t!=3&&(d=blocked(nx,ny,1500))){--d;if(odist(nx,ny,ob[d].x,ob[d].y)<odist(u->x,u->y,ob[d].x,ob[d].y)){nx=u->x;ny=u->y;u->h+=2560;u->mode=1;u->off=12800;u->mt=60;}}
      u->x=nx;u->y=ny;}
    else{   /* ground machines keep out of each other's way */
      Unit*o=&un[(tick+i)%MAXE];if(o!=u&&o->on==1&&o->type!=3&&odist(u->x,u->y,o->x,o->y)<2300){s16 ax=(s16)(u->x-o->x),ay=(s16)(u->y-o->y);u->x+=ax>0?90:-90;u->y+=ay>0?90:-90;}}
    if(t==3){if(u->d<1500){hurt(diff==0?2:3,u->b);kill(u);if(u->mode!=9&&left_)--left_;dirty=3;}}
    else if(u->cool)--u->cool;
    else{e=(s16)(tb-u->h);
      if(e<900&&e>-900&&u->d<27500){efire(u,tb+((s16)(rnd()&15)-7)*64,0);if(t==2){efire(u,tb+700,0);}snd_at(S_EFIRE,u->b,u->d);u->cool=(t==1?88:128)-(rank_<<3)+(rnd()&63)+(diff==0?50:0);}}
  }
}
static void shots(void){
  u8 i,j;Shot*s=sh;Unit*u;
  for(i=0;i<NSHOT;++i,++s){if(!s->life)continue;--s->life;s->x+=s->vx;s->y+=s->vy;
    if(!((i^tick)&1)&&blocked(s->x,s->y,600)){if(i<NPS){project(s->x,s->y);fx_burst(pj_b,pj_d,5,1);snd_at(S_RICO,pj_b,pj_d);}s->life=0;continue;}
    if(i<NPS){for(j=0,u=un;j<NUNIT;++j,++u){u16 rad=j==BOSS?1700:850;u8 l=j==BOSS?7:4;
        if(u->on!=1)continue;
        if((u8)((s->x>>8)-(u->x>>8)+l)>2*l||(u8)((s->y>>8)-(u->y>>8)+l)>2*l)continue;
        if(odist(s->x,s->y,u->x,u->y)>=rad)continue;
        s->life=0;damage(j,1);break;}}
    else if(odist(s->x,s->y,px,py)<520){s->life=0;project(s->x-(s->vx<<3),s->y-(s->vy<<3));hurt((rank_<2||diff==0)&&diff!=2?1:2,pj_b);}
  }
}
static void homing(void){
  u8 i;Missile*m=ms;Unit*u;s16 e;
  for(i=0;i<NMIS;++i,++m){if(!m->life)continue;
    if(!--m->life){fx_burst(m->b,m->d,5,0);continue;}
    if(m->v<440)m->v+=6;
    u=&un[m->tgt];
    if(u->on==1){vec((s16)(u->x-m->x),(s16)(u->y-m->y));e=(s16)(pj_b-m->h);if(e>900)m->h+=900;else if(e<-900)m->h-=900;else m->h+=e;
      if(pj_d<(m->tgt==BOSS?1900:1000)){m->life=0;damage(m->tgt,m->tgt==BOSS?6:8);continue;}}
    m->x+=mv(isin(m->h),m->v);m->y+=mv(icos(m->h),m->v);
    if(m->life<180&&blocked(m->x,m->y,500)){m->life=0;project(m->x,m->y);fx_burst(pj_b,pj_d,8,0);snd_at(S_BOOM,pj_b,pj_d);}
  }
}
static void track(void){    /* bearings for drawing, radar, AI and the missile lock */
  u8 i,best=255;u16 bd=65535;Unit*u=un;
  for(i=0;i<NUNIT;++i,++u)if(u->on){project(u->x,u->y);u->b=pj_b;u->d=pj_d;
    if(u->on==1&&pj_d<30000){s16 e=(s16)(pj_b-hd);if(e<0)e=-e;if(e<2300&&(u16)(e*4+(pj_d>>3))<bd&&(i!=COURIER||e<700)){bd=e*4+(pj_d>>3);best=i;}}}
  if(best!=lock_u){lock_u=best;lock_t=0;if(best!=255&&missiles&&!mdeb){snd(S_LOCK);mdeb=30;}}else if(lock_t<255)++lock_t;
  if(mdeb)--mdeb;
  for(i=0;i<NSHOT;++i)if(sh[i].life){project(sh[i].x,sh[i].y);sh[i].b=pj_b;sh[i].d=pj_d;}
  for(i=0;i<NMIS;++i)if(ms[i].life){project(ms[i].x,ms[i].y);ms[i].b=pj_b;ms[i].d=pj_d;}
  for(i=tick&1;i<NOBST;i+=2){project(ob[i].x,ob[i].y);ob[i].b=pj_b;ob[i].d=pj_d;}
}
void game_tick(u16 k){
  ++tick;drive(k);enemies();shots();homing();track();
  if(chain_t&&!--chain_t){chain=0;dirty=3;}
  if(shield>2)low_t=0;else if(shield&&!(tick&127)&&demo==0)snd(S_ALARM);
  if(flash)--flash;if(shake)--shake;if(recoil)--recoil;if(muzzle)--muzzle;
}
