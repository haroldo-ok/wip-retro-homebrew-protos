/* Race rules, rivals and front end, retuned from the Master System original (30 Hz tick). */
#include "r32.h"
Game G;
static const struct{u8 top,hand,hull;const char*name,*blurb;}crafts[NCRAFT]={{94,40,10,"SKIMMER","BALANCED TWIN-POD RACER"},{90,46,7,"RAY","AGILE AND TOUGH"},{98,34,14,"THORN","FAST BUT FRAGILE"},
 {93,50,11,"MANTIS","RAZOR-SHARP TURNING"},{102,31,17,"COMET","PURE SPEED, PAPER SKIN"},{88,38,4,"BASTION","FLYING FORTRESS"}};
static const char*const how[3]={"PODIUM IN THE GORGE CUP","FLY 15 KM IN SURVIVAL","PODIUM IN THE FRONTIER CUP"};
static const char*const tname[NCOURSE]={"CINDER TRENCH","TIDAL WORKS","STORM SPIRE","GLACIER PASS","EMBER FOUNDRY","CROWN CITADEL"};
static const char*const tinfo[NCOURSE]={"DUSK RUN OVER THE LAVA BED","SLUICES OF THE SEA WALL","NIGHT DIVE UNDER THE COILS","SLIDING ICE GATES IN THE SNOW","CRUSHERS AMONG THE FURNACES","THE LONG RUN TO THE THRONE"};
static const char*const rname[6]={"RUSK","INDRA","MOSS","ODALYS","VESPER","YOU"};
static const char*const mname[NMODE]={"CUP","SINGLE RACE","TIME TRIAL","SURVIVAL"};
static const char*const minfo[NMODE]={"A SEASON OF RACES FOR POINTS","ANY COURSE, FIVE RIVALS","BEAT YOUR OWN GHOST","ONE HULL, RISING SPEED, NO FINISH"};
static const char*const cname[3]={"ROOKIE","PRO","ACE"};
static const char*const cupn[3]={"GORGE CUP","FRONTIER CUP","GRAND TOUR"};
static const char*const cupi[3]={"CINDER - TIDAL - STORM","GLACIER - FOUNDRY - CROWN","ALL SIX COURSES"};
static const u8 cup0[3]={0,3,0},cuplen[3]={3,3,6};
static const char*const iname[3]={"HULL REPAIRED","SHIELD UP","SALVO LOADED"};
static const u8 pts[6]={10,6,4,3,2,1};
const Course*const courses[NCOURSE]={&course0,&course1,&course2,&course3,&course4,&course5};
#define cs courses
static int craft_open(int c){return c<3||G.unlock>>(c-3)&1;}
static int cup_open(int c){return !c||G.unlock>>(c+2)&1;}
#define KD 896                       /* pilot flies 3.5 steps ahead of the camera */
static int oldpad;
/* time-trial ghost: position every 4 ticks for the lap in progress and the best lap this session */
#define NG 640
typedef struct{u16 s;s16 x,y;}Gp;static Gp gh[2][NG];static int ghw,ghn,ghlen,ghtrack=-1;
static int rnd(void){G.rs=G.rs*1664525u+1013904223u;return G.rs>>16&0x7fff;}
static int iabs(int a){return a<0?-a:a;}
static void sfx(int n){G.sfx=n;}
static void say(const char*m){G.msg=m;G.msgt=50;}
static void line_at(const Course*c,s32 s,int*x,int*y){int N=c->N,i=s>>8,t=s&255;const s16*a,*b;while(i>=N)i-=N;while(i<0)i+=N;a=c->line+i*2;b=c->line+(i+1==N?0:i+1)*2;*x=a[0]+(((b[0]-a[0])*t)>>8);*y=a[1]+(((b[1]-a[1])*t)>>8);}
static s32 wrapd(s32 d,int N){N<<=8;while(d>N/2)d-=N;while(d<-N/2)d+=N;return d;}
/* point against the live cross-section and every solid between the last and current position */
static int slider(const Course*c,s32 s0,s32 s,int x,int y);
static int solid(const Course*c,s32 s0,s32 s,int x,int y){int N=c->N,i=s>>8,k,in=0;const s16*p;while(i>=N)i-=N;p=c->prof+i*20;
 if(y>14*U)return !c->tun[i]?0:1;
 for(k=0;k<10;k++){const s16*a=p+k*2,*b=p+(k==9?0:k+1)*2;if((a[1]>y)!=(b[1]>y)&&x<(s32)(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0])in^=1;}
 if(!in&&!(y>12*U&&!c->tun[i]))return 1;
 {const s32*b=c->box;for(k=c->nbox;k;k--,b+=6){s32 d=wrapd(s-b[0],N),e=d-(s-s0),h=b[1]+90;if(d>-h&&e<h&&iabs(x-b[2])<b[4]+28&&iabs(y-b[3])<b[5]+22)return 1;}}
 return 0;}
static int slider(const Course*c,s32 s0,s32 s,int x,int y){const s32*m=c->mov;int k,mx,my;for(k=c->nmov;k;k--,m+=7){s32 d=wrapd(s-m[0],c->N);if(d>-150&&d-(s-s0)<150){mover_at(m,G.t,0,&mx,&my);if(iabs(x-mx)<m[3]+28&&iabs(y-my)<m[4]+22)return 1;}}return 0;}
static void boom(s32 s,int x,int y){int i=G.blast[0].kind?G.blast[1].kind?2:1:0;Fx*e=&G.blast[i];e->s=s;e->x=x;e->y=y;e->kind=3;e->t=0;}
static void hurt(int d){if(G.shield&&d>3){G.shield--;G.inv=22;sfx(SFX_HIT);say("SHIELD LOST");return;}G.hits++;d=d*(3+G.cls)/4;if(d<1)d=1;G.hull-=d;if(G.hull<0)G.hull=0;G.inv=22;G.flash=4;if(!G.hull){G.dead=50;boom(G.pos,G.px>>4,G.py>>4);boom(G.pos+40,(G.px>>4)+50,(G.py>>4)+30);sfx(SFX_BOOM);G.spd=0;say("CRAFT LOST");}else sfx(SFX_HIT);}
static void race_start(void){int i;const Course*c=cs[G.track];(void)c;G.scene=SC_RACE;G.t=0;G.nrv=G.mode==M_TRIAL?0:G.mode==M_SURV?4:5;
 for(i=0;i<5;i++){Rival*r=&G.rv[i];r->pos=(1+i+(i>2))*256+KD;r->spd=0;r->lane=(i&1)?150:-150;r->stun=0;r->roll=0;r->skill=91+(G.track%3)*2+(G.cls==0?-7:G.cls==1?3:12)+((i*7+G.track*3)%5)*3;line_at(c,r->pos,&(int){0},&(int){0});}
 G.pos=KD;G.spd=0;G.px=0;G.py=0;G.vx=G.vy=0;G.charge=32;G.hull=64;G.inv=G.dead=G.surge=G.cool=G.coilcd=0;G.place=1+G.nrv;G.lap=1;G.finished=G.started=G.fin=G.paused=0;G.time=G.lapt=0;G.hits=G.coils=G.kills=0;
 G.bolt.kind=G.spark.kind=0;for(i=0;i<3;i++)G.blast[i].kind=0;say(tname[G.track]);G.pal_track=G.track;G.music=0;
 G.shield=G.salvo=G.surv=G.dist=G.deltat=0;for(i=0;i<12;i++)G.taken[i]=0;ghn=0;if(ghtrack!=G.track){ghtrack=G.track;ghlen=0;}}
static void rivals(void){const Course*c=cs[G.track];int i,p=1;for(i=0;i<G.nrv;i++){Rival*r=&G.rv[i];int d=(r->pos-G.pos)>>8,t,x,y,ox=r->x,cv;if(r->pos>G.pos)p++;
  if(r->stun){r->stun--;t=30;}else{t=r->skill;if(d>30)t-=G.cls==2?14:34;else if(d>9)t-=G.cls==2?4:12;else if(d<-24)t+=30;else if(d<-5)t+=12;t+=G.surv;}
  if(!((G.t^i)&1)){if(r->spd<t)r->spd+=3;else if(r->spd>t)r->spd-=(r->spd-t)>8?8:1;}
  r->pos+=r->spd;line_at(c,r->pos,&x,&y);
  /* hold a lane where there is room, tuck onto the line near walls and hazards */
  if(r->lane&&!solid(c,r->pos-600,r->pos+900,x+r->lane+(r->lane>0?110:-110),y))x+=r->lane;
  r->x+=(x-r->x)>>3;r->y+=(y-r->y)>>2;cv=(r->x-ox)*6;if(cv>110)cv=110;if(cv<-110)cv=-110;r->roll+=(cv-r->roll)>>2;}
 if(!G.finished)G.place=p;}
static void player(int pad,int edge){const Course*c=cs[G.track];int N=c->N,ax=0,ay=0,h=crafts[G.craft].hand,t=crafts[G.craft].top+G.surv,x,y,i;s32 s0=G.pos;
 if(G.demo){pad=edge=0;if(G.charge>40||(G.surge&&G.charge>8))pad=B_SURGE;if(!(G.t&63))edge=B_FIRE;}
 if(G.dead||G.finished||G.demo){line_at(c,G.pos+G.spd*5,&x,&y);x-=G.px>>4;y-=G.py>>4;if(x>14)ax=1;else if(x<-14)ax=-1;if(y>12)ay=1;else if(y<-12)ay=-1;}
 else{if(pad&B_LEFT)ax=-1;else if(pad&B_RIGHT)ax=1;if(pad&B_UP)ay=1;else if(pad&B_DOWN)ay=-1;}
 if(ax)G.vx+=ax*h*3;else G.vx-=G.vx>>2;if(ay)G.vy+=ay*h*3;else G.vy-=G.vy>>2;
 i=h*13;if(G.vx>i)G.vx=i;if(G.vx<-i)G.vx=-i;i=h*10;if(G.vy>i)G.vy=i;if(G.vy<-i)G.vy=-i;
 G.px+=G.vx;G.py+=G.vy;
 if(G.started){i=G.pos>>8;while(i>=N)i-=N;G.px-=(c->node[i*13+12]*(G.spd>>3))>>6;} /* turns push you outward */
 if(G.px<-10*U*16){G.px=-10*U*16;G.vx=0;}if(G.px>10*U*16){G.px=10*U*16;G.vx=0;}if(G.py<-5*U*16){G.py=-5*U*16;G.vy=0;}if(G.py>7*U*16){G.py=7*U*16;G.vy=0;}
 if(!G.started)return;
 G.surge=0;if(G.dead){if(G.dead==2&&G.mode==M_SURV){if(!G.finished){G.finished=80;G.music=0;}return;}if(!--G.dead){G.hull=64;line_at(c,G.pos,&x,&y);G.px=x<<4;G.py=y<<4;G.vx=G.vy=0;G.inv=40;}t=0;}
 else if((pad&B_SURGE)&&G.charge&&!G.finished){G.surge=1;if(G.t&1)G.charge--;t+=38;if(edge&B_SURGE)sfx(SFX_SURGE);}
 if(G.spd<t){G.spd+=G.surge?4:2;if(G.spd>t)G.spd=t;}else if(G.spd>t)G.spd-=2;if(G.spd<0)G.spd=0;
 G.pos+=G.spd;if(!(G.t&15)&&G.charge<64)G.charge++;if(G.cool)G.cool--;if(G.dead)return;if(!G.finished)G.dist=(G.pos-KD)>>8;
 x=G.px>>4;y=G.py>>4;
 if(!G.inv&&!G.finished){if(solid(c,s0,G.pos,x,y)||slider(c,s0,G.pos,x,y)){int lx,ly;line_at(c,G.pos,&lx,&ly);G.spd=(G.spd>>1)+12;G.vx=(lx-x)*4;G.vy=(ly-y)*4;hurt(crafts[G.craft].hull+6);}
  else if(solid(c,s0,G.pos,x-90,y)){G.vx=h*6;G.px+=300;G.spd-=G.spd>>3;hurt(3);G.inv=6;}
  else if(solid(c,s0,G.pos,x+90,y)){G.vx=-h*6;G.px-=300;G.spd-=G.spd>>3;hurt(3);G.inv=6;}}
 if(G.coilcd)G.coilcd--;else{const s32*g=c->coil;for(i=c->ncoil;i;i--,g+=3){s32 d=wrapd(G.pos-g[0],N);if(d>=0&&d<=G.spd&&iabs(x-g[1])<200&&iabs(y-g[2])<190){G.charge+=26;if(G.charge>64)G.charge=64;sfx(SFX_COIL);G.spd=t+26;G.coilcd=8;G.coils++;}}}
 {const s32*g=c->pick;for(i=0;i<c->npick;i++,g+=4){if(G.taken[i]){if(!(G.t&3))G.taken[i]--;continue;}{s32 d=wrapd(G.pos-g[0],N);if(d>=0&&d<=G.spd+20&&iabs(x-g[1])<135&&iabs(y-g[2])<130&&!G.finished){G.taken[i]=120;if(g[3]==0){G.hull+=26;if(G.hull>64)G.hull=64;}else if(g[3]==1)G.shield=1;else G.salvo=3;say(iname[g[3]]);sfx(SFX_ITEM);}}}}
 if(G.inv)G.inv--;
 if((edge&B_FIRE)&&!G.bolt.kind&&!G.cool&&(G.salvo||G.charge>=6)&&!G.finished){if(G.salvo)G.salvo--;else G.charge-=6;G.bolt.kind=1;G.bolt.t=0;G.bolt.s=G.pos+100;G.bolt.x=x;G.bolt.y=y;G.cool=6;sfx(SFX_FIRE);}}
static void shots(void){const Course*c=cs[G.track];int i;
 if(G.bolt.kind){Fx*b=&G.bolt;int tx,ty,best=9999;b->s+=G.spd+130;line_at(c,b->s,&tx,&ty);for(i=0;i<G.nrv;i++){Rival*r=&G.rv[i];int d=r->pos-b->s;if(d>-200&&d<best&&d<1300){best=d;tx=r->x;ty=r->y;}if(iabs(d)<160&&iabs(r->x-b->x)<110&&iabs(r->y-b->y)<100){r->stun=45;r->spd>>=1;boom(r->pos,r->x,r->y);sfx(SFX_BOOM);b->kind=0;G.kills++;break;}}
  b->x+=(tx-b->x)>>2;b->y+=(ty-b->y)>>2;if(++b->t>26||(b->kind&&solid(c,b->s-200,b->s,b->x,b->y)))b->kind=0;}
 if(G.spark.kind){Fx*b=&G.spark;int d;b->x+=G.sdx;b->y+=G.sdy;b->s+=(G.pos-b->s)/(17-b->t)+G.spd*0;d=b->s-G.pos;if(++b->t>=16){b->kind=0;if(!G.inv&&!G.dead&&!G.finished&&iabs(d)<200&&iabs(b->x-(G.px>>4))<110&&iabs(b->y-(G.py>>4))<76){G.spd-=G.spd>>2;hurt(crafts[G.craft].hull+2);}}}
 else if(G.nrv&&!G.finished&&!(G.t&7)){i=rnd()&7;if(i<G.nrv){Rival*r=&G.rv[i];int d=(r->pos-G.pos)>>8;if(!r->stun&&(rnd()&7)<1+G.cls+G.track%3&&d>4&&d<12){Fx*b=&G.spark;b->kind=2;b->t=0;b->s=r->pos;b->x=r->x;b->y=r->y;G.sdx=((G.px>>4)+(rnd()&127)-64-b->x)/16;G.sdy=((G.py>>4)-b->y)/16;}}}
 for(i=0;i<3;i++)if(G.blast[i].kind){G.blast[i].s+=G.blast[i].t<4?G.spd/2:0;if(++G.blast[i].t>16)G.blast[i].kind=0;}}
static void finish_order(void){int a[6]={0},i,j;for(i=0;i<6;i++)G.order[i]=5;for(i=1;i<=G.nrv+1;i++){int b=-1;if(i==G.place){G.order[i-1]=5;continue;}for(j=0;j<G.nrv;j++)if(!a[j]&&(b<0||G.rv[j].pos>G.rv[b].pos))b=j;if(b>=0){a[b]=1;G.order[i-1]=b;}}}
static void race(int pad,int edge){int N=cs[G.track]->N;if((edge&B_START)&&!G.demo){G.paused^=1;return;}if(G.paused)return;G.t++;
 if(G.demo&&((pad&&G.demo==1)||(G.demo==1&&G.t>1500))){G.demo=0;G.scene=SC_TITLE;G.t=0;G.music=1;return;}
 if(!G.started){if(G.t==20||G.t==50||G.t==80){G.fin++;sfx(SFX_BEEP);}else if(G.t==110){G.fin=4;sfx(SFX_GO);G.started=1;G.music=2+G.track;}player(pad,edge);{int i;for(i=0;i<G.nrv;i++){Rival*r=&G.rv[i];int x,y;line_at(cs[G.track],r->pos,&x,&y);r->x=x+r->lane;r->y=y;}}return;}
 if(!G.finished){G.time++;G.lapt++;}player(pad,edge);rivals();shots();if(G.t==140)G.fin=0;if(G.msgt)G.msgt--;if(G.flash)G.flash--;
 if(G.mode==M_TRIAL&&!G.finished&&!(G.lapt&3)&&ghn<NG){Gp*g=&gh[ghw][ghn++];s32 r=G.pos-KD-((s32)(N*(G.lap-1))<<8);g->s=r>>2;g->x=G.px>>4;g->y=G.py>>4;}
 if(G.deltat)G.deltat--;
 if(!G.finished&&G.pos-KD>=(s32)(N*G.lap)<<8){int better=!G.best[G.track]||G.lapt<G.best[G.track];
  if(better&&G.demo!=1){G.best[G.track]=G.lapt;G.dirty=1;if(G.lap>1)say("BEST LAP");}
  if(G.mode==M_TRIAL){if(ghlen){G.delta=G.lapt-ghlen;G.deltat=75;}if(!ghlen||G.lapt<ghlen){ghlen=G.lapt;ghw^=1;}ghn=0;}
  G.lapt=0;G.lap++;
  if(G.mode==M_SURV){sfx(SFX_LAP);if(G.surv<54)G.surv+=6;say("SPEED UP");}
  else if(G.lap==4){G.finished=1;G.fin=0;G.music=0;sfx(SFX_GO);say(G.nrv&&G.place==1?"FINISH - WINNER":"FINISH");}else{sfx(SFX_LAP);if(G.lap==3)say("FINAL LAP");}}
 if(G.finished&&++G.finished>110){finish_order();G.scene=SC_RESULT;G.t=0;G.music=1;G.newun=0;
  if(G.mode==M_SURV&&G.demo!=1){if(G.dist>G.survbest){G.survbest=G.dist;G.dirty=1;}if(G.dist>=1500&&!(G.unlock&2)){G.unlock|=2;G.newun=2;G.dirty=1;}}
  if(G.mode==M_CUP){int i;for(i=0;i<6;i++)G.cup[G.order[i]]+=pts[i];}if(G.demo==1){G.demo=0;G.scene=SC_TITLE;}}}
static int cup_place(void){int i,p=1;for(i=0;i<5;i++)if(G.cup[i]>G.cup[5])p++;return p;}
/* podium at the end of a cup opens the next prizes */
static void cup_prize(void){int w=0;if(cup_place()<=3){if(G.cupid==0)w=1|8;else if(G.cupid==1)w=4|16;}w&=~G.unlock;G.newun=w;if(w){G.unlock|=w;G.dirty=1;}}
static void go(int s){G.scene=s;G.t=0;G.cur=s==SC_MODE?G.mode:0;}
void game_init(void){int i;for(i=0;i<(int)sizeof G;i++)((u8*)&G)[i]=0;G.rs=0xACE1;G.music=1;G.cls=1;ghtrack=-1;go(SC_TITLE);}
void game_tick(int pad){int edge=pad&~oldpad;const int ok=B_FIRE|B_START;oldpad=pad;G.sfx=0;G.rs+=pad+1;
 if(G.scene==SC_RACE){race(pad,edge);return;}
 G.t++;switch(G.scene){
  case SC_TITLE:G.pal_track=0;if(edge&ok){sfx(SFX_PICK);go(SC_MODE);}else if(G.t>600){G.demo=1;G.mode=M_RACE;G.track=rnd()%NCOURSE;G.craft=rnd()%NCRAFT;race_start();}break;
  case SC_MODE:if(!craft_open(G.craft))G.craft=0;if(edge&(B_UP|B_DOWN)){G.mode=(G.mode+(edge&B_UP?NMODE-1:1))%NMODE;sfx(SFX_MOVE);}if(edge&(B_LEFT|B_RIGHT)){G.cls=(G.cls+(edge&B_LEFT?2:1))%3;sfx(SFX_MOVE);G.dirty=1;}
   if(edge&ok){int i;sfx(SFX_PICK);for(i=0;i<6;i++)G.cup[i]=0;go(SC_CRAFT);}else if(edge&B_SURGE)go(SC_TITLE);break;
  case SC_CRAFT:if(edge&(B_LEFT|B_RIGHT)){G.craft=(G.craft+(edge&B_LEFT?NCRAFT-1:1))%NCRAFT;sfx(SFX_MOVE);}if(edge&ok){if(!craft_open(G.craft))sfx(SFX_HIT);else{sfx(SFX_PICK);if(G.mode==M_CUP)go(SC_CUPSEL);else go(SC_TRACK);}}else if(edge&B_SURGE)go(SC_MODE);break;
  case SC_CUPSEL:if(edge&(B_UP|B_DOWN)){G.cupid=(G.cupid+(edge&B_UP?2:1))%3;sfx(SFX_MOVE);}G.pal_track=G.cupid==2?5:cup0[G.cupid];if(edge&ok){if(!cup_open(G.cupid))sfx(SFX_HIT);else{sfx(SFX_PICK);G.round=0;G.track=cup0[G.cupid];go(SC_TRACK);}}else if(edge&B_SURGE)go(SC_CRAFT);break;
  case SC_TRACK:if(G.mode!=M_CUP){if(edge&(B_LEFT|B_RIGHT)){G.track=(G.track+(edge&B_LEFT?NCOURSE-1:1))%NCOURSE;sfx(SFX_MOVE);G.t=0;}if(edge&B_SURGE){go(SC_CRAFT);break;}}G.pal_track=G.track;if(edge&ok){sfx(SFX_PICK);race_start();}break;
  case SC_RESULT:if(edge&ok){sfx(SFX_PICK);if(G.mode==M_CUP){if(G.round+1==cuplen[G.cupid])cup_prize();go(SC_CUP);}else if(G.newun){sfx(SFX_FANFARE);go(SC_UNLOCK);}else go(SC_TRACK);}break;
  case SC_CUP:if(edge&ok){sfx(SFX_PICK);if(++G.round>=cuplen[G.cupid]){G.track=0;if(G.newun){sfx(SFX_FANFARE);go(SC_UNLOCK);}else go(SC_TITLE);}else{G.track=cup0[G.cupid]+G.round;go(SC_TRACK);}}break;
  case SC_UNLOCK:if(edge&ok){G.newun=0;go(SC_TITLE);}break;}}
int view_half;  /* 1 = half a tick has passed since the last one: draw things where they are now */
void game_view(void){static Scene s;const Course*c=cs[G.pal_track];int i,h=view_half&&!G.paused,ppx=G.px+(h?G.vx>>1:0),ppy=G.py+(h?G.vy>>1:0);s32 pp=G.pos+(h&&G.started?G.spd>>1:0);s.c=c;s.ncraft=0;s.nfx=0;s.tick=G.t;s.streak=0;s.half=h;s.taken=0;s.shield=0;
 if(G.scene==SC_RACE||G.scene==SC_RESULT||G.scene==SC_CUP){int b=-G.vx/6;s.taken=G.taken;s.cam_s=pp-KD;s.cx=((ppx>>4)*5)>>3;s.cy=77+(((ppy>>4)*5)>>3);
  for(i=0;i<G.nrv;i++){CraftI*k=&s.cr[s.ncraft++];Rival*r=&G.rv[i];s32 d=wrapd(r->pos+(h&&G.started?r->spd>>1:0)-pp,c->N);k->s=pp+d;k->on=d>-KD&&d<40*256;k->x=r->x;k->y=r->y;k->roll=r->roll+(r->stun?(r->stun*24&63):0);k->pitch=0;k->yaw=r->roll/3;k->model=G.track<3?i%3:(i+G.track)%6;k->liv=1+i;k->flame=r->stun?0:14+(G.t*5&7);}
  if(G.mode==M_TRIAL&&ghlen&&G.started&&!G.finished&&G.scene==SC_RACE){const Gp*g=gh[ghw^1];int j=G.lapt>>2,fr=(G.lapt&3)*2+h;if(j+1<(ghlen>>2)){CraftI*k=&s.cr[s.ncraft++];s32 r=((s32)g[j].s<<2)+((((s32)g[j+1].s-g[j].s)*fr)>>1)+KD,d=wrapd(r-pp,c->N);k->s=pp+d;k->on=d>-KD&&d<40*256;k->x=g[j].x+(((g[j+1].x-g[j].x)*fr)>>3);k->y=g[j].y+(((g[j+1].y-g[j].y)*fr)>>3);k->roll=(g[j+1].x-g[j].x)*-2;k->pitch=k->yaw=0;k->model=G.craft;k->liv=5;k->flame=0;}}
  if(b>120)b=120;if(b<-120)b=-120;
  if(!G.dead&&!(G.inv&2&&G.inv>6)&&G.scene==SC_RACE){CraftI*k=&s.cr[s.ncraft++];k->s=pp;k->on=1;k->x=ppx>>4;k->y=ppy>>4;k->roll=-b;k->pitch=-(G.vy/9);k->yaw=-b/2;s.shield=G.shield;k->model=G.craft;k->liv=0;k->flame=!G.started?6:G.surge?52+(G.t*9&15):16+(G.t*5&7);}
  if(G.bolt.kind){s.fx[s.nfx]=G.bolt;if(h)s.fx[s.nfx].s+=(G.spd+130)>>1;s.nfx++;}if(G.spark.kind)s.fx[s.nfx++]=G.spark;for(i=0;i<3;i++)if(G.blast[i].kind)s.fx[s.nfx++]=G.blast[i];s.streak=G.surge&&G.scene==SC_RACE;scene_build(&s);}
 else{int x,y;s.cam_s=(s32)G.t*50+(h?25:0)+(G.scene==SC_TITLE?20:40)*256;while(s.cam_s>c->N<<8)s.cam_s-=c->N<<8;line_at(c,s.cam_s+300,&x,&y);s.cx=x*3/4;s.cy=60+y/2;scene_build(&s);
  if(G.scene==SC_TITLE){show_craft(0,0,60+SIN(G.t*5)/400,-90,17*U,-200,-150);show_craft(1,2,-90,-70,26*U,420,-160);show_craft(2,1,-40,-60,32*U,120,-330);}
  if(G.scene==SC_CRAFT)show_craft(G.craft,craft_open(G.craft)?0:5,G.t*9,-70,15*U,0,0);
  if(G.scene==SC_UNLOCK){int k=G.newun&1?3:G.newun&2?4:G.newun&4?5:-1;if(k>=0)show_craft(k,0,G.t*9,-70,15*U,0,40);}}}
/* ---- overlays */
static char*put(char*b,const char*s){while(*s)*b++=*s++;*b=0;return b;}
static char*num(char*b,int v){char t[8];int n=0;do t[n++]='0'+v%10;while((v/=10)&&n<7);while(n)*b++=t[--n];*b=0;return b;}
static void tstr(char*b,int t){int s=t/30,d=(t%30)/3;*b++='0'+s/60%10;*b++=':';*b++='0'+s/10%6;*b++='0'+s%10;*b++='.';*b++='0'+d;*b=0;}
static void centre(u8*f,int p,int y,const char*s,int c,int k){int n=0;while(s[n])n++;text(f,p,(SW-n*6*k)/2,y,s,c,k);}
static void bar(u8*f,int p,int x,int y,int w,int v,int c){if(v<0)v=0;if(v>w)v=w;rect(f,p,x-1,y-1,w+2,7,P_DARK);rect(f,p,x,y,w,5,P_GREY);rect(f,p,x,y,v,5,c);}
static u16 mpx[96],mpy[96];static int mpn=-1,mpc;
static void map(u8*f,int p){const Course*c=cs[G.track];int i,j;if(mpn!=G.track){int x0=9999,x1=-9999,z0=9999,z1=-9999,k;mpn=G.track;mpc=c->N>>2;for(i=0;i<c->N;i+=4){int x=c->node[i*13]>>4,z=c->node[i*13+2]>>4;if(x<x0)x0=x;if(x>x1)x1=x;if(z<z0)z0=z;if(z>z1)z1=z;}k=x1-x0>z1-z0?x1-x0:z1-z0;for(i=0;i<mpc;i++){mpx[i]=8+256+(c->node[i*52]/16-x0)*44/k;mpy[i]=78-(c->node[i*52+2]/16-z0)*44/k;}}
 for(i=0;i<mpc;i++)rect(f,p,mpx[i],mpy[i],1,1,P_WHITE);for(i=0;i<G.nrv;i++){j=((G.rv[i].pos>>8)%c->N>>2)%mpc;rect(f,p,mpx[j]-1,mpy[j]-1,2,2,P_RED);}j=((G.pos>>8)%c->N>>2)%mpc;rect(f,p,mpx[j]-1,mpy[j]-1,3,3,P_YEL);}
void game_hud(u8*f,int p){char b[48],*q;int i;
 switch(G.scene){
  case SC_TITLE:centre(f,p,26,"VOLTA GORGE",P_YEL,4);centre(f,p,60,"32X",P_ORG,3);if(G.t&16)centre(f,p,196,"PRESS START",P_WHITE,2);break;
  case SC_MODE:centre(f,p,18,"VOLTA GORGE",P_YEL,3);rect(f,p,60,66,200,134,P_DARK);for(i=0;i<NMODE;i++)text(f,p,94,74+i*18,mname[i],i==G.mode?P_YEL:P_GREY,2);centre(f,p,150,minfo[G.mode],P_CYAN,1);
   q=put(b,"< CLASS ");q=put(q,cname[G.cls]);put(q," >");centre(f,p,168,b,P_WHITE,2);centre(f,p,188,"LEFT-RIGHT CHANGES CLASS",P_GREY,1);break;
  case SC_CUPSEL:centre(f,p,14,"SELECT CUP",P_WHITE,2);rect(f,p,50,60,220,116,P_DARK);for(i=0;i<3;i++){int o=cup_open(i);text(f,p,66,70+i*34,cupn[i],i==G.cupid?P_YEL:P_GREY,2);text(f,p,66,88+i*34,o?cupi[i]:i==1?"LOCKED: PODIUM IN THE GORGE CUP":"LOCKED: PODIUM IN FRONTIER CUP",o?P_WHITE:P_RED,1);}break;
  case SC_UNLOCK:centre(f,p,20,"UNLOCKED",P_YEL,4);{int y=160;rect(f,p,40,152,240,48,P_DARK);if(G.newun&7){q=put(b,"NEW CRAFT - ");put(q,crafts[G.newun&1?3:G.newun&2?4:5].name);centre(f,p,y,b,P_WHITE,2);y+=20;}if(G.newun&24)centre(f,p,y,G.newun&8?"FRONTIER CUP OPEN":"GRAND TOUR OPEN",P_CYAN,2);}break;
  case SC_CRAFT:centre(f,p,14,"SELECT CRAFT",P_WHITE,2);rect(f,p,40,150,240,64,P_DARK);text(f,p,50,156,crafts[G.craft].name,P_YEL,2);text(f,p,140,160,crafts[G.craft].blurb,P_WHITE,1);
   text(f,p,50,176,"SPEED",P_WHITE,1);bar(f,p,120,177,140,(crafts[G.craft].top-84)*7,P_CYAN);text(f,p,50,188,"HANDLING",P_WHITE,1);bar(f,p,120,189,140,(crafts[G.craft].hand-20)*5,P_GRN);text(f,p,50,200,"HULL",P_WHITE,1);bar(f,p,120,201,140,(20-crafts[G.craft].hull)*8,P_ORG);if(!craft_open(G.craft)){rect(f,p,60,40,200,32,P_DARK);centre(f,p,44,"LOCKED",P_RED,2);centre(f,p,60,how[G.craft-3],P_WHITE,1);}break;
  case SC_TRACK:rect(f,p,0,160,SW,64,P_DARK);if(G.mode==M_CUP){q=put(b,cupn[G.cupid]);*q++=' ';*q++='1'+G.round;*q++='/';*q++='0'+cuplen[G.cupid];*q=0;}else put(b,"< SELECT COURSE >");centre(f,p,14,b,P_WHITE,2);centre(f,p,168,tname[G.track],P_YEL,2);centre(f,p,188,tinfo[G.track],P_WHITE,1);if(G.best[G.track]){q=put(b,"BEST LAP ");tstr(q,G.best[G.track]);}else put(b,"BEST LAP -:--.-");centre(f,p,204,b,P_CYAN,1);break;
  case SC_RACE:if(G.mode==M_SURV){q=num(b,G.dist*10);put(q," M");text(f,p,10,8,b,P_YEL,2);q=put(b,"LAP ");num(q,G.lap);text(f,p,136,8,b,P_WHITE,2);}
   else if(G.mode==M_TRIAL){text(f,p,10,8,"TRIAL",P_YEL,2);q=put(b,"LAP ");*q++='0'+(G.lap>3?3:G.lap);put(q,"/3");text(f,p,126,8,b,P_WHITE,2);if(G.deltat){int d=iabs(G.delta);b[0]=G.delta<=0?'-':'+';tstr(b+1,d);centre(f,p,64,b,G.delta<=0?P_GRN:P_RED,2);}}
   else{q=put(b,"POS ");*q++='0'+G.place;*q++='/';*q++='1'+G.nrv;*q=0;text(f,p,10,8,b,P_YEL,2);q=put(b,"LAP ");*q++='0'+(G.lap>3?3:G.lap);put(q,"/3");text(f,p,126,8,b,P_WHITE,2);}
   if(G.shield)text(f,p,238,196,"SHIELD",P_CYAN,1);if(G.salvo){q=put(b,"SALVO ");*q++='0'+G.salvo;*q=0;text(f,p,138,196,b,P_ORG,1);}
   tstr(b,G.time);text(f,p,238,8,b,P_WHITE,2);
   text(f,p,10,208,"SPD",P_WHITE,1);bar(f,p,32,209,64,(G.spd>>1)-6,P_CYAN);text(f,p,116,208,"CHG",P_WHITE,1);bar(f,p,138,209,64,G.charge,P_YEL);text(f,p,222,208,"HP",P_WHITE,1);bar(f,p,238,209,64,G.hull,G.hull<20?P_RED:P_GRN);map(f,p);
   if(G.fin){static const char*const n[5]={"","3","2","1","GO"};centre(f,p,70,n[G.fin],P_YEL,6);}if(G.paused)centre(f,p,100,"PAUSED",P_WHITE,3);else if(G.msgt)centre(f,p,40,G.msg,P_WHITE,2);if(G.demo==1&&(G.t&32))centre(f,p,180,"DEMO - PRESS START",P_WHITE,1);break;
  case SC_RESULT:rect(f,p,50,20,220,180,P_DARK);centre(f,p,28,tname[G.track],P_YEL,2);if(G.mode==M_SURV){centre(f,p,60,"DISTANCE",P_WHITE,1);q=num(b,G.dist*10);put(q," M");centre(f,p,74,b,P_YEL,3);q=put(b,"RECORD ");q=num(q,G.survbest*10);put(q," M");centre(f,p,110,b,P_CYAN,1);if(G.dist>=G.survbest&&G.dist)centre(f,p,126,"NEW RECORD",P_ORG,2);}
   else if(G.nrv)for(i=0;i<6;i++){int r=G.order[i];b[0]='1'+i;b[1]=' ';q=put(b+2,rname[r]);text(f,p,80,56+i*14,b,r==5?P_YEL:P_WHITE,1);if(G.mode==M_CUP){b[0]='+';b[1]=pts[i]>9?'1':' ';b[2]='0'+pts[i]%10;b[3]=0;text(f,p,200,56+i*14,b,P_CYAN,1);}}else centre(f,p,70,"TIME TRIAL DONE",P_WHITE,1);
   q=put(b,"TIME ");tstr(q,G.time);text(f,p,80,148,b,P_WHITE,1);q=put(b,"BEST LAP ");if(G.best[G.track])tstr(q,G.best[G.track]);else put(q,"-:--.-");text(f,p,80,160,b,P_WHITE,1);if(G.nrv&&G.mode!=M_SURV)centre(f,p,180,G.place==1?"FIRST PLACE - SUPERB":G.place<4?"PODIUM FINISH":"BETTER LUCK NEXT TIME",P_ORG,1);break;
  case SC_CUP:{int used[6]={0},j,w=0;rect(f,p,50,20,220,180,P_DARK);centre(f,p,28,G.round+1==cuplen[G.cupid]?"FINAL STANDINGS":"CUP STANDINGS",P_YEL,2);for(i=0;i<6;i++){int k=-1;for(j=5;j>=0;j--)if(!used[j]&&(k<0||G.cup[j]>G.cup[k]))k=j;used[k]=1;if(!i)w=k;b[0]='1'+i;b[1]=' ';put(b+2,rname[k]);text(f,p,80,60+i*16,b,k==5?P_YEL:P_WHITE,1);b[0]='0'+G.cup[k]/10;b[1]='0'+G.cup[k]%10;b[2]=0;text(f,p,210,60+i*16,b,P_CYAN,1);}if(G.round+1==cuplen[G.cupid])centre(f,p,176,w==5?"YOU ARE THE GORGE CHAMPION":"THE CUP SLIPS AWAY THIS TIME",P_ORG,1);}break;}}
