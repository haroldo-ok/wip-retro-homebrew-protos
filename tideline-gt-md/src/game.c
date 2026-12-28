/* Tideline GT rules, carried over from the Master System source (same constants, 30 ticks a second).
   The picture runs at the full video rate and slides between ticks. */
#include "tg.h"
u8 mode,level=1,course,car,track,demo,demo_route,leg,finished,rwin,gm,gl,forks,route[4],timer,secs,hits,overs,close_calls,best_combo,stage;u32 score;u16 total_t,ta[8];
static u16 seed=0x1D67;u8 rnd(void){seed^=seed<<7;seed^=seed>>9;seed^=seed<<8;return seed>>8;}
static s16 iabs(s16 v){return v<0?-v:v;}
#ifdef AUTOSTAGE
#define AUTOP 1
#else
#define AUTOP 0
#endif
#define TN 6
typedef struct{s16 d,x;s16 d0,x0;u8 v,kind;s8 br;}Tr;static Tr tr[TN];static u8 cars;
/* state of one race */
u16 rpos;static u16 posf;u16 speed;static s16 carx;static s8 steer;static s16 pose;static u8 drift,offroad,boost,shake,combo,combo_t,drift_n,brake;static s8 side;static s16 lane;static u16 keys;static u8 timer_f;static u16 ticks;
static s16 fgap;static s32 rgap;static u16 rspd;static s16 rlane;static u8 rlt;
static u8 msg_t;static const char*msg_s;static u8 msg_big;
static const u8 c_top[3]={236,244,229};static const s8 lv_t0[3]={8,0,-2},lv_tx[3]={6,0,-1};static const u8 lv_v[3]={120,96,84},rv_base[3]={210,224,229};
#define T0 50
#define TX 36
#define TX3 37
static void say(const char*s,u8 t){msg_s=s;msg_t=t;msg_big=1;}
static void addscore(u16 n){score+=n;if(score>99999)score=99999;}
static char cm[]="CLOSE CALL X2";
static void chain(void){if(combo<9)combo++;combo_t=120;if(combo>best_combo)best_combo=combo;}
/* two or three mixes of traffic per course: hatch 0, van 1, truck 2, bus 3, motorbike 4; Marlow is 5 */
static const u8 mixes[8][4]={{0,1,4,0},{2,0,4,1},{1,4,0,2},{3,4,0,1},{2,4,1,0},{0,1,2,0},{3,4,0,1},{0,4,2,1}};
static void newcar(Tr*t,s16 d){u8 q=rnd()&63;t->d=t->d0=d;t->x=t->x0=q<21?-1330:q<42?0:1330;t->v=lv_v[gl]+(rnd()&63);t->kind=mixes[stage][rnd()&3];t->br=0;}
static void spawn(s16 d0,s16 dd){u8 i;for(i=0;i<TN;i++){if(i<cars&&!(i==0&&gm==M_DUEL))newcar(&tr[i],d0+i*dd);else if(!(i==0&&gm==M_DUEL))tr[i].d=0;}}
/* Marlow: holds a pace set by the level, eases off in bends and when far ahead, digs in when behind */
static void rival_drive(u8 v8,s8 k){Tr*t=&tr[0];u8 j,v=rspd>>8;s16 tv=rv_base[gl],dx;
  tv-=(u8)iabs(k)>>3;if(rgap>9600)tv-=22;else if(rgap<-12000)tv+=gl?25:20;else if(rgap<-3000)tv+=gl?18:12;if(tv>252)tv=252;
  if(v<tv)rspd+=v<90?545:v<160?390:v<215?215:120;else rspd-=150;
  if(!--rlt){j=rnd();rlt=50+(j&63);rlane=j<86?-1330:j<172?0:1330;if(gl==2&&rgap>2400&&rgap<7000&&(rnd()&1))rlane=carx<-660?-1330:carx>660?1330:0;}
  for(j=1;j<cars;j++){dx=tr[j].x-rlane;if(tr[j].d&&dx<700&&dx>-700&&tr[j].d>rgap&&tr[j].d<rgap+3600)rlane=rlane==0?1330:rlane>0?-1330:0;}
  dx=carx-t->x;if(rgap>-1500&&rgap<2100&&dx<950&&dx>-950){rlane=carx>0?-1330:1330;if(rgap<1600&&v>v8)rspd=(u16)v8<<8;}
  dx=rlane-t->x;t->x+=dx>44?44:dx<-44?-44:dx;t->v=rspd>>8;t->kind=5;}
static void sim(void){u8 i,v8,maxv;s16 dx,push,lim;s8 want=0,k;const Stage*C=S;
  ticks++;v8=speed>>8;{u16 q=rpos+4;k=C->k[q].k;if(C->fork&&q>=C->M&&side){s8 b=fork_k[q-C->M];k=side>0?b:-b;}}
  if(keys&BUTTON_LEFT)want=-16;else if(keys&BUTTON_RIGHT)want=16;
  if(demo||AUTOP){s16 goal=lane;u8 j,bad;
    if(C->fork&&!side&&rpos+90>C->M)goal=(demo_route>>leg)&1?1330:-1330;
    else for(j=0;j<3;j++){bad=0;for(i=0;i<cars;i++)if(iabs(tr[i].x-goal)<800&&tr[i].d>1300&&tr[i].d<8500&&tr[i].v<v8+20)bad=1;if(!bad)break;goal=goal==0?1330:goal>0?-1330:0;}
    lane=goal;dx=goal-carx+(s16)k*16;want=dx>200?16:dx<-200?-16:0;keys=BUTTON_B;}
  if(steer<want){steer+=4;if(steer>want)steer=want;}else if(steer>want){steer-=4;if(steer<want)steer=want;}
  maxv=boost?254:c_top[car];if(boost)boost--;brake=0;
  if(finished){if(speed>1500)speed-=420;else speed=0;brake=1;}
  else if(keys&(BUTTON_A|BUTTON_DOWN)){brake=1;speed=speed>900?speed-900:0;if(v8>140&&want&&!drift&&!offroad){drift=want>0?2:1;say("DRIFT!",20);}}
  else if((keys&(BUTTON_B|BUTTON_C|BUTTON_UP))&&timer){if(v8<maxv){u16 a=v8<90?560:v8<160?400:v8<215?210:boost?260:110;if(car==1)a-=a>>2;else if(car==2)a+=a>>2;if(speed>65279-a)speed=65279;else speed+=a;}else if(v8>maxv)speed-=80;}
  else speed=speed>240?speed-240:0;
  if(drift){if(v8<110||offroad||(drift==2&&want<=0)||(drift==1&&want>=0))drift=0;else{if(speed>20)speed-=36;addscore(combo?combo<<1:2);if(drift_n<200&&++drift_n==12)chain();if(combo)combo_t=120;}}else drift_n=0;
  if(combo_t&&!--combo_t)combo=0;
  v8=speed>>8;
  push=((s16)iabs(k)*(s16)(((u16)v8*v8)>>8))>>8;if(k<0)push=-push;push+=push>>1;if(car==1)push+=push>>3;else if(car==2)push-=push>>2;if(drift)push>>=1;
  dx=(s16)iabs(steer)*(v8>130?130:v8);if(steer<0)dx=-dx;dx>>=5;dx+=dx>>2;if(drift)dx+=dx>>2;
  carx+=dx-push;
  lim=2000;offroad=carx>lim||carx<-lim;if(offroad&&speed>26000)speed-=900;
  lim=2520;if(carx>lim)carx=lim;if(carx<-lim)carx=-lim;
  {s16 p=64+(drift?(drift==2?64:-64):steer*2);dx=(p-pose)/4;pose+=dx+(p>pose)-(p<pose);}
  if(shake)shake--;
  if(gm==M_DUEL)rival_drive(v8,k);
  for(i=0;i<cars;i++){Tr*t=&tr[i];s16 dv=(s16)v8-(s16)t->v,o=t->d;u8 rv=i==0&&gm==M_DUEL;t->d0=t->d;t->x0=t->x;
    if(rv){rgap-=dv+(dv>>3);if(rgap<640||rgap>19000){t->d=0;continue;}t->d=rgap;if(!o)t->d0=t->d;}
    else{u8 j;t->d-=dv+(dv>>3);
      if(t->d<640||t->d>30000){if(finished||(C->fork&&rpos+170>C->M))t->d=t->d0=30000;else newcar(t,20000+(s16)rnd()*30);continue;}
      if(((ticks+i)&3)==0)for(j=0;j<cars;j++)if(j!=i&&tr[j].x==t->x&&tr[j].d>t->d&&tr[j].d-t->d<1100&&t->v>tr[j].v)t->v=tr[j].v;}
    if(t->br&&side&&t->br!=side)continue;   /* it took the other road */
    dx=iabs(carx-t->x);
    if(o>1600&&t->d<=2050&&t->d>1250&&dx<(t->kind==4?520:700)){
      if(o>1950){speed=t->v>30?(u16)(t->v-30)<<8:0;t->d=2150;if(rv)rgap=2150;hits++;combo=0;combo_t=0;shake=10;boost=0;drift=0;sfx(FX_HIT);say("WATCH IT!",30);}
      else carx+=carx>t->x?160:-160;}
    else if(o>1600&&t->d<=1600&&dx<1250){close_calls++;boost=45;chain();addscore(combo*100);sfx(FX_CLOSE);cm[12]='0'+combo;say(combo>1?cm:"CLOSE CALL!",30);}
    else if(o>1600&&t->d<=1600){overs++;addscore(20);}}
  sfx_loop(finished&&speed>4000?FX_SKID:drift?FX_SKID:offroad&&speed>6000?FX_ROUGH:FX_N);
  if(speed)addscore(v8>>7);
  posf+=v8;if(posf>=256){posf-=256;rpos++;}
  if(C->fork&&!side&&rpos>=C->M){side=carx>0?1:-1;route[leg]=carx>0;forks=leg+1;}
  if(!finished&&!C->fork&&rpos>=C->M-64){finished=1;fgap=(rgap-1600)>>7;rwin=fgap<=0;if(gm!=M_TIME)addscore((u16)timer*50);say(gm!=M_DUEL?"FINISH!":rwin?"YOU BEAT MARLOW!":"MARLOW WINS",200);if(gm==M_DUEL&&rwin)addscore(1500);sfx(FX_CHECK);}}
static void clock2(void){ /* runs with every tick: 1/30 s */
  if(finished||(!speed&&!timer))return;total_t+=2;timer_f+=2;if(timer_f<60)return;timer_f-=60;
  if(gm==M_TIME){if(secs<99)secs++;return;}
  if(timer){timer--;if(timer&&timer<10)sfx(FX_TICK);if(!timer)say("OUT OF TIME",120);}}
/* ---- HUD, drawn into the window plane */
static void htext(u8 x,u8 y,const char*s,u8 yel){u16*d=&win[y][x];u16 b=AT(3,1,T_SM+(yel?N_CH:0));while(*s)*d++=b+char_ix[(u8)*s++];windirty|=1<<y;}
static void ttext(u8 x,u8 y,const char*s){u16*d=&win[y][x],*e=&win[y+1][x];while(*s){u16 t=AT(3,1,T_TALL)+char_ix[(u8)*s++]*2;*d++=t;*e++=t+1;}windirty|=3<<y;}
static void big(u8 x,u8 y,u8 n){u16 t=AT(3,1,T_HUD)+n*6;u8 r;for(r=0;r<3;r++){win[y+r][x]=t++;win[y+r][x+1]=t++;}windirty|=7<<y;}
static void hclear(u8 y,u8 n){while(n--){u8 i;u32*d=(u32*)win[y];for(i=0;i<20;i++)*d++=0;windirty|=1<<y;y++;}}
static u8 h_timer,h_combo,h_msg,h_leg,h_gear;static u16 h_speed,h_gap;static u32 h_score;
static void hud_init(void){hclear(0,8);h_timer=h_combo=h_leg=h_gear=255;h_msg=0;h_speed=h_gap=0xFFFF;h_score=~0UL;
  htext(1,0,gm==M_TIME?"BEST":"TIME",1);htext(gm==M_TIME?17:18,0,gm==M_TIME?"TIME":"SCORE",1);htext(34,0,"SPEED",1);htext(36,4,"KPH",0);
  if(gm==M_TIME){char b[8];extern void ttime(char*,u16);ttime(b,ta[stage]);ttext(1,1,b);}
  else{u8 i;for(i=0;i<4;i++)win[3][17+i*2]=AT(3,1,T_HUD+H_DOT);}}
static u8 gear(u8 v){return v<50?0:v<95?1:v<145?2:v<195?3:4;}
static void hud(u8 f){u16 v=speed>>8;static const u8 lo[6]={0,50,95,145,195,255};
  if(gm==M_TIME){if((f&3)==0){char b[8];extern void ttime(char*,u16);ttime(b,total_t);ttext(16,1,b);}}
  else{if(timer!=h_timer||(timer<10&&(f&7)==0)){h_timer=timer;if(timer<10&&(f&8)&&timer){u8 r;for(r=1;r<4;r++)win[r][1]=win[r][2]=win[r][3]=win[r][4]=0;windirty|=14;}else{big(1,1,timer/10);big(3,1,timer%10);}}
    if(score!=h_score&&(f&7)==1){h_score=score;ttext(18,1,num(score,5));}
    if(leg!=h_leg){u8 i;h_leg=leg;for(i=0;i<4;i++)win[3][17+i*2]=AT(3,1,T_HUD+H_DOT)+(i<leg?1:i==leg?2:0);windirty|=8;}
    if(gm==M_DUEL&&(f&7)==3){s16 g=finished?fgap:(s16)((rgap-1600)>>7);u16 m=g<0?-g:g;if(m>999)m=999;if(m!=h_gap){h_gap=m;htext(13,4,g>0?"2ND":"1ST",g<=0);htext(17,4,"GAP",1);htext(21,4,num(m,3),0);htext(24,4,"M",0);}}}
  if((f&3)==2){u16 k=v+(v>>3);if(k!=h_speed){u8 g=gear(v),i,q;h_speed=k;big(33,1,k/100);big(35,1,k/10%10);big(37,1,k%10);
      q=((v-lo[g])*36)/(lo[g+1]-lo[g])+4;if(!v)q=0;if(q>40)q=40;
      for(i=0;i<10;i++){u8 n=q>4?4:q;q-=n;win[5][29+i]=AT(3,1,T_HUD+H_REV)+n*3+(i>7?2:i>5?1:0);}windirty|=1<<5;
      if(g!=h_gear){h_gear=g;htext(29,4,"GEAR",1);htext(34,4,num(g+1,1),0);}}}
  if(combo!=h_combo){h_combo=combo;if(combo>1){char x[3]="X2";x[1]='0'+combo;htext(6,3,x,1);}else htext(6,3,"  ",0);}
  if(msg_big){msg_big=0;hclear(6,2);if(msg_t){ttext(20-(slen(msg_s)>>1),6,msg_s);h_msg=1;}}
  else if(h_msg&&!msg_t){h_msg=0;hclear(6,2);}}
/* ---- sprites */
static u16 hero_f=0xFFFF;static u8 hero_m;static const u8 paint_l[3][3]={{0,7,5},{5,2,6},{4,7,1}},paint_m[3][3]={{0,5,4},{4,1,5},{3,5,0}},paint_d[3][3]={{0,3,3},{2,0,3},{1,3,0}};
void paint(void){const u8*a=paint_l[car],*b=paint_m[car],*c=paint_d[car];u16 p[3];p[0]=a[2]<<9|a[1]<<5|a[0]<<1;p[1]=b[2]<<9|b[1]<<5|b[0]<<1;p[2]=c[2]<<9|c[1]<<5|c[0]<<1;set_pal(p,57,3);}
#define HZ 949   /* the player's car rides 8 m ahead of the camera */
static void draw_tr(const Tr*t,s16 d,s16 x){s32 z=(mul16(d-1600,233)>>8)+HZ+70;s16 sx,sy,u=((s32)x*5)>>4,uu;u16 P;s8 br=0;u16 at;u8 sc,view,flip;
  if(z<560||!road_seen(z>>8))return;if(S->fork){s32 n=((s32)rpos<<8)+posf+z;if(n>(s32)S->M<<8)br=t->br?t->br:side?side:x>=0?1:-1;}
  if(!road_point(z,u,br,&sx,&sy,&P))return;if(sx<-60||sx>380)return;
  sc=scale_of[P>>4];if(sc>18)return;at=t->kind*38;uu=sx-160;view=iabs(uu)*4>(s16)(P>>7)*3;flip=uu<0;
  cache_draw(traf_frames+at+(view?19:0),sc,sx,sy,AT(3,0,0),view&&flip);}
static void draw_world(s16 vx,s16 vpose,u8 half,u8 f,u8 full){u8 i,j,n=0;(void)full;const Tr*o[TN];s16 dd[TN],xx[TN];s16 hx,hy;u16 P;u8 hero_done=0;s8 br=0;
  for(i=0;i<cars;i++){const Tr*t=&tr[i];s16 d,x;if(!t->d||t->d>=29900||!t->d0)continue;d=t->d0+(mul16(t->d-t->d0,half)>>7);x=t->x0+(mul16(t->x-t->x0,half)>>7);for(j=n;j>0&&dd[j-1]>d;j--){dd[j]=dd[j-1];o[j]=o[j-1];xx[j]=xx[j-1];}dd[j]=d;o[j]=t;xx[j]=x;n++;}
  spr_begin();cache_begin();
  /* the player's car always gets its tiles first */
  {s16 p=(vpose+4)>>3;u16 fr;if(p<0)p=0;if(p>16)p=16;fr=hero_frames[car*34+(brake?17:0)+p];if(fr!=hero_f&&dmabytes<4800){hero_f=fr;dmaq(sprite_tiles+sprite_frames[fr].tiles,sprite_frames[fr].words<<1,(TREND-HERO_MAX)<<5);}if(fr==hero_f)hero_m=p>8;}
  if(S->fork&&side)br=side;
  road_point(HZ,((s32)vx*5)>>4,br,&hx,&hy,&P);if(offroad&&speed>4000&&(f&4))hy-=1;
  i=0;while(i<n&&dd[i]<1500){draw_tr(o[i],dd[i],xx[i]);i++;}
  if((drift||(offroad&&speed>8192))&&speed>4000){u8 q=f>>2&3;s16 o_=(vpose-64)>>3;draw_at(fx_frames[(q+1)&3],FXT+((q+1)&3)*4,hx-24-o_,hy-4,AT(3,0,0),0);draw_at(fx_frames[q],FXT+q*4,hx+24-o_,hy-6,AT(3,0,0),1);draw_at(fx_frames[(q+2)&3],FXT+((q+2)&3)*4,hx-(drift==2?34:-30)-o_,hy+2,AT(3,0,0),0);}
  if(boost&&(f&2)){s16 o_=(vpose-64)>>2;draw_at(fx_frames[4+((f>>2)&1)],FXT+16+((f>>2)&1)*2,hx-14-o_,hy-2,AT(3,0,0),0);draw_at(fx_frames[4+((f>>2)&1)],FXT+16+((f>>2)&1)*2,hx+14-o_,hy-2,AT(3,0,0),0);}
  if(stage==5){static s16 sx_[10],sy_[10];u8 q;u16*s=satp;u16 dy=1+(speed>>14);for(q=0;q<10;q++){s16 a=sx_[q],b=sy_[q]+dy+(q&3);if(b>224){b-=226;a=((u16)rnd()<<1)-96;}a+=(q&1)?1:0;sx_[q]=a;sy_[q]=b;*s++=b+128;*s++=++sprn;*s++=AT(3,1,FXT+20)+(q>6);*s++=(a&511)|128;}satp=s;}
  draw_at(hero_f,TREND-HERO_MAX,hx,hy,AT(3,0,0),hero_m);(void)hero_done;
  for(;i<n;i++)draw_tr(o[i],dd[i],xx[i]);}
/* ---- one race, start to finish */
static const char*const stn(void){return stages[stage].name;}
static s16 pcx,pose0;static u8 fademul;
static void begin_leg(u8 st){stage=st;VDP_setEnable(FALSE);engine_off();vid_race(0);road_load(st);
  vfill(HUDV*32,4096,0);vfill(MSGV*32,1280,0);
  {u8 i;for(i=0;i<6;i++){const Frame*F=&sprite_frames[fx_frames[i]];dma_now(sprite_tiles+F->tiles,F->words*2,(FXT+(i<4?i*4:16+(i-4)*2))*32);}for(i=0;i<2;i++)dma_now(sprite_tiles+sprite_frames[fx_frames[9+i]].tiles,32,(FXT+20+i)*32);}
  hud_reset();hero_f=0xFFFF;rpos=posf=0;side=0;hud_init();paint();fade_to(0);}
extern void route_map(void);
static s16 wx_,wp_;static u8 wh_;
u8 race(void){u8 i,run=1,res=0,cd=0,paused=0,f=0,phase=0,cut=0,ext=0;u16 last,pad=0,old=0xFFFF;u16 cdt=0;
  gm=demo?M_TOUR:mode;gl=demo||gm==M_TIME?1:level;cars=gm==M_TIME?0:gl==2||gm==M_DUEL?5:gl?4:3;leg=0;score=0;total_t=0;timer_f=0;secs=0;hits=overs=close_calls=best_combo=combo=combo_t=forks=finished=rwin=boost=shake=drift=offroad=drift_n=brake=0;speed=0;carx=0;steer=0;pose=pose0=64;pcx=0;msg_t=0;lane=0;ticks=0;
  timer=gm==M_TIME?99:T0+lv_t0[gl];rgap=2900;rspd=0;rlane=1330;rlt=90;
  begin_leg(gm==M_TIME?course:0);
  for(i=0;i<TN;i++)tr[i].d=0;
  spawn(7000,4500);if(gm==M_DUEL){tr[0].d=tr[0].d0=2900;tr[0].x=tr[0].x0=1330;tr[0].kind=5;tr[0].br=0;}
  vid_race(1);
  if(!demo){cd=4;cdt=0;say(stn(),90);}else say("DEMO - PRESS START",255);
  last=vbn;
  /* build two frames before showing anything */
  for(i=0;i<4;i++){road_step(0,0,0);draw_world(0,64,0,0,1);hud(i&1?2:0);frame_end();}
  VDP_setEnable(TRUE);music(demo?MUS_SALT:track<4?((const u8[]){MUS_SALT,MUS_LANT,MUS_SUN,MUS_RED})[track]:MUS_NONE);last=vbn;
  while(run){u16 e,press;u8 st,ticked=0;
    pad=pad_read();press=pad&~old;old=pad;
    if(demo&&(press&(BUTTON_START|BUTTON_A|BUTTON_B|BUTTON_C))){res=4;break;}
    if(paused){if(press&BUTTON_START){paused=0;snd_pause(0);msg_t=0;msg_big=1;}else if(press&BUTTON_A){snd_pause(0);res=3;break;}draw_world(wx_,wp_,wh_,0,1);hud(1);frame_end();last=vbn;continue;}
    if((press&BUTTON_START)&&!demo&&!cd&&!finished){paused=1;engine_off();sfx_loop(FX_N);say("PAUSED - A QUITS",255);snd_pause(1);continue;}
    keys=pad;
    e=vbn-last;last=vbn;if(e>1)missed+=e-1;if(e>4)e=4;
    st=IS_PAL_SYSTEM?6:5;
    while(e--){phase+=st;
      if(cd){cdt+=st;if(cdt>=200){cdt=0;cd--;if(cd){static const char*const n3[4]={"","1","2","3"};say(n3[cd],40);sfx(FX_COUNT);}else{say("GO!",30);sfx(FX_GO);}}}
      if(phase>=10){phase-=10;ticked=1;
        pcx=carx;pose0=pose;if(msg_t&&msg_t<255&&!--msg_t)msg_big=msg_big;
        for(i=0;i<cars;i++){tr[i].d0=tr[i].d;tr[i].x0=tr[i].x;}
        rnd();if(!cd){sim();clock2();}}}
    {s16 vx,vp;u8 hf;{u8 h=(phase*13);vx=pcx+(mul16(carx-pcx,h)>>7);vp=pose0+(mul16(pose-pose0,h)>>7);hf=h;}PROF(1) road_step(rpos,side,mul16(vx,18)>>10);PROF(2) draw_world(vx,vp,hf,f,!ticked);wx_=vx;wp_=vp;wh_=hf;PROF(3)}
    hud(f);PROF(4)
    if(ticked){engine(speed,gear(speed>>8),(demo||(pad&(BUTTON_B|BUTTON_C|BUTTON_UP)))&&timer?1:0);snd_frame();}PROF(5)
    if(cut){if(!--cut){ /* inside the tunnel: next leg */
        if(gm==M_TIME){finished=1;res=1;break;}
        {u8 b=(leg<<1)+1+(side>0);leg++;engine_off();sfx_loop(FX_N);frame_end();VDP_setEnable(FALSE);vid_race(0);stage=b;if(!demo)route_map();begin_leg(b);}
        timer+=(leg==3?TX3:TX)+lv_tx[gl];if(timer>99)timer=99;spawn(9000,4500);if(gm==M_DUEL&&rgap>2000){tr[0].d0=tr[0].d=rgap>19000?0:rgap;}
        pcx=carx;vid_race(1);for(i=0;i<4;i++){road_step(0,0,mul16(carx,18)>>10);draw_world(carx,64,0,0,1);hud(2);frame_end();}
        VDP_setEnable(TRUE);say(stn(),70);ext=1;sfx(FX_CHECK);last=vbn;old=0xFFFF;f=0;continue;}
      if((cut&1)==0)fade_step(0);}
    else{if((f&3)==0)fade_step(8);
      if(S->fork&&rpos>=S->M+FORKLEN-8)cut=16;}
    if(ext&&f==80){ext=0;say("TIME EXTENDED!",50);}
    if(!cut&&finished&&!speed){res=1;break;}
    if(!timer&&!speed&&!finished){res=2;break;}
    PROF(6) f++;frame_end();PROF(0)}
  engine_off();sfx_loop(FX_N);
  for(i=0;i<8;i++){fade_step(0);snd_frame();frame_end();frame_end();}
  VDP_setEnable(FALSE);vid_race(0);return res;}
