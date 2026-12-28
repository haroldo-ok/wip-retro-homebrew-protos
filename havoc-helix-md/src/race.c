/* the race: rules carried over from the Master System original (30 steps a second, same numbers), drawing rebuilt for the Mega Drive */
#include "game.h"
volatile u8 game_state; u8 trk,carsel,cup,cup_round,mode,level=1,demo; u16 demot;
u16 N,ppos,pfr,pvel; s16 plane_,plv; u8 pst,ptm,pdmg,pvolt,plap,pinv,finished,frank,pfall,paused; static u16 lapend;
u16 rpos[NR]; static u16 rfr[NR],rvel[NR]; static s16 rlane[NR]; static s8 rtgt[NR]; static u8 rdmg[NR],rst[NR],rtm[NR],rcd[NR];
u8 pts[NR+1]; static u8 rai,rank; u8 cd; static u8 cdt; static s8 meta_cv; static u8 meta_fl; u16 rnd=0xACE1; static u8 fc; u16 keys;
static u8 pboost,pair,pturbo,poil,plast,ptow,behind,vbig,ffx,shk; u8 ttauto; static char msg[24]; static u8 msgt; u8 up[3],cash; u8 eng_on; static u8 liv0;
static const u16 st_grip[3]={34,26,30}; static const u8 st_acc[3]={95,80,115}; static const u16 st_top[3]={26200,25200,26900}; static const u8 st_arm[3]={5,3,7};
static const s16 rv_top[5]={0,-250,-500,-100,450}; static const u8 rv_hull[5]={7,7,12,7,4};
static const u16 lv_top[3]={22900,25100,26200},lv_chase[3]={2000,2900,3700},lv_wait[3]={3600,1900,900};
/* ---- battery save ---- */
rec_t recs[6]; static u8 gbuf[2][GMAX*2]; static u8 *grec,*gplay; static u16 gn,gi,gplen,glast; static u8 gon,gtog,govf,ga; static s8 gl0,gl1; static u16 lapt,racet; u8 newrec;
static u8 sum8(const u8*p,u16 n){u8 c=0x5A;while(n--)c=(u8)(c<<1|c>>7)^*p++;return c;}
/* the save chip hides the upper half of the cartridge while it is on, so nothing else may run */
static void sv_put(u16 o,const u8*p,u16 n){SYS_disableInts();SRAM_enable();while(n--)SRAM_writeByte(o++,*p++);SRAM_disable();SYS_enableInts();}
static void sv_get(u16 o,u8*p,u16 n){SYS_disableInts();SRAM_enableRO();while(n--)*p++=SRAM_readByte(o++);SRAM_disable();SYS_enableInts();}
static const u8 mg[4]={'H','H','M','1'};
void recs_write(void){u16 i;for(i=0;i<6;i++)recs[i].sum=sum8((u8*)&recs[i],sizeof(rec_t)-1);sv_put(0,mg,4);sv_put(16,(u8*)recs,sizeof(recs));}
void recs_read(void){u16 i;u8 m[4];sv_get(0,m,4);sv_get(16,(u8*)recs,sizeof(recs));
  for(i=0;i<6;i++)if(memcmp(m,mg,4)||recs[i].sum!=sum8((u8*)&recs[i],sizeof(rec_t)-1)){recs[i].lap=recs[i].race=0xFFFF;recs[i].glen=0;recs[i].lcar=recs[i].rcar=0;}}
/* ---- messages and dashboard ---- */
static void say(const char*s,u8 t){tline(6,s,1);msg[0]=1;msgt=t;}
static void big(u16 x,u16 d){u16 i,j,t=TILE_ATTR_FULL(PAL2,1,0,0,T_DIG+d*6);if(wmap[2][x]==t)return;for(j=0;j<3;j++){for(i=0;i<2;i++)wmap[2+j][x+i]=t+j*2+i;wdirty(2+j);}}
static void bar(u16 y,u16 x,u16 v,u16 col){u16 i,ch=0;u16*d=&wmap[y][x];for(i=0;i<8;i++){u16 f=v>8?8:v;u16 a=TILE_ATTR_FULL(PAL2,1,0,0,T_BARS+col*9+f);if(*d!=a){*d=a;ch=1;}d++;v-=f;}if(ch)wdirty(y);}
static void hud(void){
  u16 v;
  switch(fc&3){
  case 0:if(mode==2)big(7,10);else{u16 i,r=1;for(i=0;i<NR;i++)if(rpos[i]>ppos||(rpos[i]==ppos&&rfr[i]>pfr))r++;if(!finished)rank=r;big(7,finished?frank:r);}
    v=plap+1;if(mode==2)v%=10;else if(v>LAPS)v=LAPS;big(12,v);break;
  case 1:wputs(22,1,ftime(mode==2?lapt:racet));break;
  case 2:v=((u16)(100-pdmg)*41)>>6;bar(3,22,v,v<20&&(fc&8)?0:v<20?0:1);bar(4,22,((u16)pvolt*41)>>6,2);break;
  case 3:v=pvel>>7;bar(5,31,v>>2,3);{u16 a=v/100,b=v/10%10;big(31,a?a:10);big(33,a||b?b:10);big(35,v%10);}break;
  }
}
/* ---- projection through the baked table ---- */
static side_t nr; static s16 px_,py_; static u8 psz,pvw;
static void fetch(void){u16 p=ppos,i;while(p>=N)p-=N;nr=*side_at(p);
  if(v_mir){near_t*e=nr.n;for(i=12;i;i--,e++){e->x=319-e->x;e->rx=-e->rx;if(e->view!=255)e->view=44-e->view;}nr.cv=-nr.cv;nr.itl=-nr.itl;}}
static const u8 offs[12]={0,1,2,3,4,6,8,11,15,20,26,34};
static const u8 kof[34]={0,1,2,3,4,4,5,5,6,6,6,7,7,7,7,8,8,8,8,8,9,9,9,9,9,9,10,10,10,10,10,10,10,10};
static const u8 span[11]={1,1,1,1,2,2,3,4,5,6,8};
static const u8 sizefor[64]=RV_SIZEFOR;
static s16 mu5(s16 a,s16 b){return (s16)((s32)a*b>>5);}
static void lateral(s16 l,s16 rx,s16 ry){px_+=mu5(rx,l);py_+=mu5(ry,l);}
static u8 project(s16 d,s16 lane){
  s16 rx,ry,t,m;const near_t*e;
  if(d<0){if(nr.n[0].view==255||nr.n[1].view==255)return 0;t=(-d)>>3;if(t>40)return 0;e=nr.n;px_=(e->x<<1)-(e->x+mu5(e[1].x-e->x,t));py_=((s16)e->y<<1)-(e->y+mu5((s16)e[1].y-e->y,t));rx=e->rx;ry=e->ry;rx+=rx>>2;pvw=e->view;}
  else{u16 w=(u16)d>>8;u16 k;if(w>=34)return 0;k=kof[w];e=nr.n+k;if(e->view==255||e[1].view==255)return 0;
    t=(((w-offs[k])<<8)|(d&255))/((u16)span[k]<<3);
    px_=e->x+mu5(e[1].x-e->x,t);py_=e->y+mu5((s16)e[1].y-e->y,t);rx=e->rx+mu5(e[1].rx-e->rx,t);ry=e->ry+mu5(e[1].ry-e->ry,t);pvw=t>15?e[1].view:e->view;}
  lateral(lane,rx,ry);if(rx<0)rx=-rx;if(ry<0)ry=-ry;m=(rx>ry?rx+(ry>>1):ry+(rx>>1))>>1;psz=sizefor[m>63?63:m];return 1;}
/* ---- ghost: distance and lane every second step ---- */
static void ghost_line(void){gn=0;govf=0;gtog=0;gi=0;gl0=gl1=(s8)(plane_>>8);glast=(ppos<<8)|(pfr>>8);ga=0;gon=gplen!=0;rpos[0]=gon?ppos:60000;rfr[0]=pfr;rlane[0]=plane_;}
static void ghost_step(void){u16 c;gtog^=1;
  if(!gtog){c=(ppos<<8)|(pfr>>8);if(gn<GMAX){u8*q=grec+(gn<<1);u8 a=(u8)((u16)(c-glast)>>1);q[0]=a;q[1]=(u8)(plane_>>8);glast+=(u16)a<<1;gn++;}else govf=1;}
  if(gon){if(gtog){if(gi>=gplen){gon=0;rpos[0]=60000;return;}{const u8*q=gplay+(gi<<1);ga=q[0];gl0=gl1;gl1=(s8)q[1];gi++;}rlane[0]=((gl0+gl1)>>1)*256;}else rlane[0]=(s16)gl1*256;
    c=(rfr[0]>>8)+ga;rfr[0]=c<<8;if(c>255)rpos[0]++;}}
/* ---- cars in VRAM: two buffers per car, pictures copied from ROM together with the frame that shows them ---- */
static const u16 rvofs[10]=RV_OFS,bmofs[10]=BM_OFS; static const u8 cel[10][2]=RV_CEL; static const u8 rvpal[6]=RV_PAL,plpal[3]=PL_PAL; static const u8 foot[10]={5,5,4,4,3,3,3,2,2,2};
static u16 ckey[4]; static u8 cbuf[4],rslot[3]; static s16 upb;
static u16 slot_tile(u16 s){return (s?T_CARS+84+(s-1)*70+(cbuf[s]?35:0):T_CARS+(cbuf[0]?42:0));}
static u8 want(u16 s,u16 key,const u8*src,u16 tiles){if(ckey[s]==key)return 1;if(upb<(s16)(tiles<<4)&&ckey[s]!=0xFFFF)return 0;if(upb<-300)return 0;upb-=tiles<<4;cbuf[s]^=1;ckey[s]=key;job(src,slot_tile(s)*32,tiles<<4);return 1;}
/* ---- race ---- */
static void race_init(void){
  u16 i;ppos=pfr=pvel=0;plane_=28<<8;plv=0;pst=ptm=pdmg=0;pvolt=30;plap=pinv=finished=frank=paused=0;cd=4;cdt=25;rank=6;pturbo=poil=plast=ptow=behind=0;pboost=pair=ffx=shk=0;lapt=racet=0;lapend=N;newrec=0;msg[0]=0;msgt=0;
  for(i=0;i<NR;i++){rpos[i]=3+(i<<1);rfr[i]=0;rvel[i]=0;rlane[i]=(i&1)?28<<8:-(28<<8);rtgt[i]=(i&1)?28:-28;rdmg[i]=rst[i]=rtm[i]=rcd[i]=0;}
  liv0=0;gon=0;
  if(mode==2&&!demo){for(i=0;i<NR;i++)rpos[i]=60000;plane_=0;liv0=5;grec=gbuf[0];gplay=gbuf[1];gplen=recs[trk].glen;if(gplen>GMAX)gplen=0;
    if(gplen){sv_get(256+trk*(GMAX*2),gplay,GMAX*2);if(sum8(gplay,gplen<<1)!=recs[trk].gsum)gplen=0;}ghost_line();}
  for(i=0;i<4;i++){ckey[i]=0xFFFF;cbuf[i]=0;}rslot[0]=rslot[1]=rslot[2]=255;
}
static void hurt(u8 d){u8 q=d-(u8)(((u16)d*st_arm[carsel])>>4);if(!q)q=1;if(carsel==1&&q>2)q-=q>>1;if(up[2]&&q>1){u8 c=(u8)(q*up[2])>>2;q-=c?c:1;}pdmg+=q;shk=6;
  if(pdmg>=100&&pst==0){pdmg=100;pst=2;ptm=65;pvel=0;SFX(boom,SOUND_PCM_CH2);shk=18;say("WRECKED! REBUILDING",15*2);}}
static void crash(const char*m){pst=1;ptm=40;pfall=0;SFX(boom,SOUND_PCM_CH2);say(m,20);}
static s16 rdl[NR]; static s8 rdn[NR];
static void rival_ai(u16 i){
  s32 t;u16 v;s16 l,d;u8 a,it;s8 c,pl=(s8)(plane_>>8);u16 p=rpos[i];const side_t*s;
  if(rst[i])return;while(p>=N)p-=N;s=side_at(p);c=s->cv;if(v_mir)c=-c;it=s->it;
  a=rand8()&15;d=rdn[i];l=rlane[i]>>8;t=(s32)lv_top[level]+rv_top[i]+(v_tb<<8)+(mode==1?(u16)cup_round*170:0);
  if(d>50)t-=3600;else if(d>18)t-=lv_wait[level];else if(d<-24)t+=lv_chase[level]+1800;else if(d<-5)t+=lv_chase[level];else t+=(u16)(rtgt[i]&15)<<6;
  if(it){s16 q=(v_mir?-s->itl:s->itl)-l;if(q<0)q=-q;if(q<18){if(it==1)rvel[i]=30500;else if(it==3&&!rcd[i]){rvel[i]-=rvel[i]>>2;rlane[i]+=(a&1)?2600:-2600;}}}
  switch(i){
  case 0:rtgt[i]=c>12?22:c<-12?-22:(a==0?(s8)((u8)rnd&31)-16:rtgt[i]);break;
  case 1:if(d>0&&d<10)rtgt[i]=pl;else if(a==0)rtgt[i]=(s8)((u8)rnd&63)-32;break;
  case 2:if(d>-4&&d<4){rtgt[i]=pl;t+=900;}else if(a==0)rtgt[i]=(s8)((u8)rnd&63)-32;break;
  case 3:if(d<-2&&d>-30){t+=1300;rtgt[i]=pl>0?-30:30;}else if(a==0)rtgt[i]=(s8)((u8)rnd&63)-32;break;
  default:if(a<3)rtgt[i]=(s8)((u8)rnd&63)-32;}
  a=c<0?-c:c;if(a>30)t-=(u16)a<<4;if(finished&&d>-60)t=16000;if(t>31000)t=31000;
  v=rvel[i];if(v+780<t)v+=780;else if(v>t+600)v-=600;else v=t;rvel[i]=v;
  l-=rtgt[i];a=(i==2);rdl[i]=l>2?(a?-230:-170):l<-2?(a?230:170):0;}
static void rivals_move(void){u16 i;for(i=0;i<NR;i++){if(rcd[i])rcd[i]--;
  if(rst[i]){if(!--rtm[i]){rst[i]=0;rdmg[i]=0;rvel[i]=16000;}}
  else{u16 a=rvel[i]<<1;rfr[i]+=a;if(rfr[i]<a)rpos[i]++;if(rdl[i]){s16 q=rlane[i]+rdl[i];if(q>12800)q=12800;else if(q<-12800)q=-12800;rlane[i]=q;}}}}
static void rivals_gap(void){u16 i;for(i=0;i<NR;i++){u16 a=rpos[i]-ppos+100;rdn[i]=a>200?(rpos[i]>ppos?100:-100):(s8)((s16)a-100);}}
static void clash(u16 i){
  s16 d,q,dl;u8 al;s8 e=rdn[i];if(e>6||e<-8)return;d=e;
  if(d<0){if(!rst[i]){u8 n=(u8)-d;if(!behind||n<vbig){vbig=n;behind=i+1;}}}
  else if(d>1&&d<7&&!rst[i]){dl=(rlane[i]-plane_)>>8;if(dl<13&&dl>-13)ptow=6;}
  if(d>1||d<-2)return;if(rst[i]||rcd[i]||pst||pinv)return;
  q=d*256+(s16)(rfr[i]>>8)-(s16)(pfr>>8);if(q>320||q<-320)return;
  dl=(rlane[i]-plane_)>>8;al=dl<0?-dl:dl;if(al>=19)return;
  rcd[i]=9;SFX(hit,SOUND_PCM_CH3);ffx=8;
  if((q>150||q<-150)&&al<14){
    if(q>0){u16 rel=pvel>rvel[i]?pvel-rvel[i]:0;rdmg[i]+=1+(u8)(rel>>11);rvel[i]=pvel+1500;pvel=pvel>5000?pvel-(pvel>>2):pvel;hurt(4);}
    else{rvel[i]-=rvel[i]>>2;pvel+=1200;hurt(5);}
  }else{s16 k=dl>0?700:-700;plv-=k;rlane[i]+=dl>0?2300:-2300;rtgt[i]=(s8)(rlane[i]>>8);hurt(3);rdmg[i]+=(carsel==1)?2:1;}
  pvolt+=6;if(pvolt>100)pvolt=100;
  if(rdmg[i]>=rv_hull[i]){rst[i]=1;rtm[i]=75;rvel[i]=0;SFX(boom,SOUND_PCM_CH2);pvolt+=25;if(pvolt>100)pvolt=100;say("RIVAL SCRAPPED!",22);}}
static void tick(void){
  u16 i,top;u32 t;s16 push;
  fc++;if(ffx)ffx--;if(shk)shk--;
  if(msgt&&!--msgt)msg[0]=0;
  if(cd){if(!--cdt){cd--;cdt=25;if(cd)SFX(beep,SOUND_PCM_CH2);else{SFX(go,SOUND_PCM_CH2);cdt=22;}}if(cd)return;}
  if(cdt)cdt--;
  if(!finished){lapt++;racet++;}
  if(mode!=2){if(++rai==NR)rai=0;rival_ai(rai);rivals_move();}
  meta_cv=nr.cv;meta_fl=nr.fl;if(pinv)pinv--;
  if(pst==0){
    u8 air=meta_fl&4;top=st_top[carsel]-((u16)pdmg<<5)+(u16)up[1]*380;
    if(pair&&!air){SFX(thud,SOUND_PCM_CH3);shk=7;ffx=5;}pair=air;
    if(finished||demo||ttauto){s16 l=(s8)(plane_>>8);keys=K1;l-=meta_cv>>2;l+=plv>>5;
      if(l>7)keys|=KL;else if(l<-7)keys|=KR;if(!finished&&pvolt>60&&meta_cv<12&&meta_cv>-12)keys|=K2;
      if((plane_>40<<8&&meta_cv<-20)||(plane_<-(40<<8)&&meta_cv>20))keys&=~K1;if(finished)top=17000;}
    if(pturbo){pturbo--;top+=5200;if(pvel<top)pvel+=700;}if(ptow)top+=1100;
    if(!air){
      i=nr.it;if(i&&!finished){s16 q=(plane_>>8)-nr.itl;if(q<0)q=-q;if(q>21)i=0;}
      if(i==1){if(!pturbo)SFX(boost,SOUND_PCM_CH2);pturbo=14;}
      else if(i==2){if(pdmg){pdmg=pdmg>6?pdmg-6:0;if(plast!=2)SFX(fix,SOUND_PCM_CH3);}}
      else if(i==3&&!poil&&!pinv&&!finished){poil=22;SFX(skid,SOUND_PCM_CH3);say("OIL! HOLD ON",14);}
      plast=i;
      if(poil){poil--;keys&=~(K1|K2|KD);plv+=(poil&8)?64:-64;pvel-=pvel>>6;}
      if((keys&K2)&&pvolt){if(!pboost)SFX(boost,SOUND_PCM_CH2);pboost=6;top+=5200;if(fc&1)pvolt--;if(pvel<top)pvel+=520;}
      if(keys&(K1|K2)){if(pvel<top)pvel+=(u16)(st_acc[carsel]+up[1]*9)<<1;else pvel-=pvel>>6;}else pvel-=pvel>>6;
      if(keys&KD)pvel-=pvel>>4;if(pvel>31400)pvel=31400;
      if(keys&KL){plv-=(st_grip[carsel]+up[0]*4)<<1;if(plv>0)plv-=plv>>2;}
      else if(keys&KR){plv+=(st_grip[carsel]+up[0]*4)<<1;if(plv<0)plv+=(-plv)>>2;}
      else plv-=plv>>2;
      if(pboost)pboost--;
      if(plv>420)plv=420;if(plv<-420)plv=-420;
      if(pvel>1500){i=(u8)(pvel>>8);plane_+=pvel>14000?plv<<1:plv;push=(s16)meta_cv*(s16)i;plane_-=(push>>4)+(push>>5);}
    }
    if(plane_>57<<8||plane_<-(57<<8)){
      if((meta_fl&1)&&!pinv&&!finished){crash("OVER THE EDGE");pfall=1;}
      else{plane_=plane_>0?57<<8:-(57<<8);plv=plane_>0?-90:90;pvel-=pvel>>5;ffx=4;if((fc&3)==0){hurt(2);if(!(fc&7))SFX(hit,SOUND_PCM_CH3);}}}
    if((meta_fl&2)&&(fc&3)==0&&pvolt<100){pvolt++;if(plane_<5120&&plane_>-5120&&pvolt<100)pvolt++;}
    if(air&&pvel<16500&&!pinv&&!finished){crash("TOO SLOW TO JUMP");pfall=1;}
  }else{
    if(ptm)ptm--;
    if(pst<3&&!ptm){if(pst==2)pdmg=0;else hurt(12);if(pst!=2||!pdmg){pst=3;ptm=35;plane_=0;plv=0;pvel=13500;}}
    else if(pst==3){pvel=13500;if(!ptm&&!(meta_fl&4)){pst=0;pinv=30;}}
    else pvel=0;}
  t=(u32)pfr+((u32)pvel<<1);
  if(t>65535){ppos++;
    if(ppos==lapend){lapend+=N;plap++;pdmg=pdmg>20?pdmg-20:0;pfr=t;
      if(mode==2&&!demo){char b[24];
        if(lapt<recs[trk].lap){u8*q=gplay;newrec=1;recs[trk].lap=lapt;recs[trk].lcar=carsel;SFX(lap,SOUND_PCM_CH3);
          recs[trk].glen=govf?0:gn;gplay=grec;grec=q;gplen=recs[trk].glen;recs[trk].gsum=sum8(gplay,gplen<<1);sv_put(256+trk*(GMAX*2),gplay,GMAX*2);recs_write();strcpy(b,"NEW BEST ");strcat(b,ftime(lapt));wputs(22,5,ftime(lapt));}
        else{SFX(ok,SOUND_PCM_CH3);strcpy(b,"LAP TIME ");strcat(b,ftime(lapt));}
        say(b,50);lapt=0;if(plap==99){ptm=1;finished=1;}ghost_line();}
      else if(plap==LAPS){finished=1;frank=rank;ptm=135;if(!demo)music(rank==1?4:5);say(rank==1?"YOU WIN THE RACE!":"FINISHED!",200);
        if(!demo){if(racet<recs[trk].race){recs[trk].race=racet;recs[trk].rcar=carsel;newrec=1;}}}
      else{SFX(lap,SOUND_PCM_CH3);say(plap==LAPS-1?"FINAL LAP":"LAP 2",22);lapt=0;}}
    /* keep the road data in step so two steps in one picture still see the right corner */
    fetch();}
  pfr=t;
  if(ptow)ptow--;behind=0;rivals_gap();
  if(mode!=2){for(i=0;i<NR;i++)clash(i);}else if(!demo)ghost_step();
}
static void fxs(s16 x,s16 y,u16 k,u16 f){spr(x-8,y-8,SPRITE_SIZE(2,2),TILE_ATTR_FULL(PAL2,1,0,f,T_FX+k*4));}
#define T_FXS (T_FX+44)
static const s8 pdir[10][2]={{40,-10},{-38,-16},{22,-30},{-20,-34},{52,14},{-54,10},{8,-40},{-46,-30},{46,-26},{-10,-22}};
static void draw(void){
  static s16 dd[NR]; static u8 vis[NR]; u8 pick[3],ok[4];s16 sx[4],sy[4];u16 satt[4];u8 sw[4],sh[4],sf[4],sfl[4];u16 i,k,s;s16 d;u16 pf=pfr>>8;
  upb=700;
  if(msg[0]&&!(msgt<8&&(msgt&1)))tcenter(6,30);
  if(cd&&cd<4){spr(144,cdt>20?52+cdt-20:52,SPRITE_SIZE(4,4),TILE_ATTR_FULL(PAL2,1,0,0,T_CNT+(3-cd)*16));}
  else if(!cd&&cdt)bspr(128,52,8,4,TILE_ATTR_FULL(PAL2,1,0,0,T_CNT+48),0);
  /* nearest three rivals */
  for(i=0;i<NR;i++){if(rdn[i]<-1||rdn[i]>33)vis[i]=0;else{d=rdn[i]*256+(rfr[i]>>8)-pf;dd[i]=d;vis[i]=d>-330;}}
  pick[0]=pick[1]=pick[2]=255;
  for(i=0;i<NR;i++){if(!vis[i])continue;d=dd[i];if(pick[0]==255||d<dd[pick[0]]){pick[2]=pick[1];pick[1]=pick[0];pick[0]=i;}else if(pick[1]==255||d<dd[pick[1]]){pick[2]=pick[1];pick[1]=i;}else if(pick[2]==255||d<dd[pick[2]])pick[2]=i;}
  for(k=0;k<3;k++)if(pick[k]!=255)vis[pick[k]]=2;
  for(s=0;s<3;s++){k=rslot[s];if(k!=255){if(vis[k]!=2){rslot[s]=255;ckey[s+1]=0xFFFF;}else vis[k]=3;}}
  for(k=0;k<3;k++){i=pick[k];if(i!=255&&vis[i]==2)for(s=0;s<3;s++)if(rslot[s]==255){rslot[s]=i;ckey[s+1]=0xFFFF;vis[i]=3;break;}}
  /* player */
  {near_t*e=nr.n;u16 fr=4,fl=0;s16 l=plane_>>8;
   ok[0]=1;if(e->view==255){px_=160;py_=165;lateral(l,60,0);}else{px_=e->x;py_=e->y;lateral(l,e->rx,e->ry);}sx[0]=px_;sy[0]=py_;
   if(pst==0||pst==3){s16 a=plv<0?-plv:plv;fr=a>330?0:a>220?1:a>120?2:a>45?3:4;fl=plv>0;if(poil&&pst==0){fr=0;fl=(poil>>2)&1;}
     if(meta_fl&4)sy[0]-=5;else if(pvel>9000&&(fc&2))sy[0]--;if((pst==3||pinv)&&(fc&2))ok[0]=0;}
   else{u16 q=((pst==2?65:40)-ptm);if(pfall&&q<16){fr=5+((q>>1)&7);sy[0]+=q*5;}else{q>>=pst==2?1:0;if(pfall)q-=16;q>>=1;if(q<6)fr=16+q;else ok[0]=0;}}
   if(ok[0]){if(fr>=16){want(0,fr,g_booms+(u32)(PBOOM_OFS+(fr-16)*42)*32,42);satt[0]=TILE_ATTR_FULL(PAL2,1,0,0,slot_tile(0));}else{want(0,fr,g_players+(u32)(carsel*13+fr)*42*32,42);satt[0]=TILE_ATTR_FULL(plpal[carsel],1,0,0,slot_tile(0));}
     sw[0]=7;sh[0]=6;sf[0]=6;sfl[0]=fr<5?fl:0;}
  }
  for(s=1;s<4;s++){ok[s]=0;i=rslot[s-1];if(i==255)continue;if(!project(dd[i],rlane[i]>>8))continue;
    {u16 key,sz=psz,fl=0,pl;const u8*src;u16 w=cel[sz][0],h=cel[sz][1];
     if(rst[i]){k=(75-rtm[i])>>1;if(k>5)continue;key=0x4000|sz<<8|k;src=g_booms+(u32)(bmofs[sz]+k*w*h)*32;pl=PAL2;}
     else{u16 lv=i?i:liv0;u16 v=pvw,r=0,y;while(v>=9){v-=9;r++;}y=v;if(y>4){y=8-y;r=4-r;fl=1;}k=sz<3?y:r*5+y;key=sz<<8|k;src=g_rivals+(u32)(lv*(u16)RV_TILES+rvofs[sz]+k*w*h)*32;pl=rvpal[lv];}
     /* the flip belongs to the picture, so it is remembered with it */
     key|=fl<<7;if(!want(s,key,src,w*h)){key=ckey[s];sz=(key>>8)&15;w=cel[sz][0];h=cel[sz][1];pl=(key&0x4000)?PAL2:rvpal[i?i:liv0];fl=(key>>7)&1;}
     if(ckey[s]==0xFFFF)continue;
     ok[s]=1;sx[s]=px_;sy[s]=py_;satt[s]=TILE_ATTR_FULL(pl,1,0,0,slot_tile(s));sw[s]=w;sh[s]=h;sf[s]=foot[sz];sfl[s]=fl;}}
  if(behind&&!finished&&!cd&&mode!=2&&(vbig>3||(fc&2))){px_=nr.n[0].x;lateral(rlane[behind-1]>>8,nr.n[0].rx,0);if(px_>8&&px_<312)fxs(px_,166,vbig>3?8:9,0);}
  if(ok[0]&&pst==0){
    if(ffx)fxs(sx[0]+(fc&1?14:-14)+(plane_>0?8:-8),sy[0]-14,fc&1,0);
    if((pturbo||pboost)&&!finished&&!cd){u16 f=5+(fc%3);if(carsel==2){fxs(sx[0]-13,sy[0]-4,f,0);fxs(sx[0]+13,sy[0]-4,f,0);}else{fxs(sx[0]-5,sy[0]-5,f,0);fxs(sx[0]+5,sy[0]-5,f,0);}}
    if(pdmg>60&&(fc&2))fxs(sx[0]+(fc&4?3:-3),sy[0]-36-(fc&7),2+((fc>>1)&3)%3,0);
    if(poil||((plv>300||plv<-300)&&pvel>15000)){fxs(sx[0]-16,sy[0]-2,2+(fc&1),0);fxs(sx[0]+16,sy[0]-2,3-(fc&1),0);}
  }
#define PUT(q) bspr(sx[q]-(sw[q]<<2),sy[q]-(sh[q]<<3)+sf[q],sw[q],sh[q],satt[q],sfl[q])
  {u16 b,done=0;for(b=0;b<3;b++){i=pick[b];if(i==255)break;if(!done&&dd[i]>=0){if(ok[0])PUT(0);done=1;}for(s=0;s<3;s++)if(rslot[s]==i&&ok[s+1])PUT(s+1);}if(!done&&ok[0])PUT(0);}
  /* map dots */
  {const side_t*q=&nr;s16 x=v_mir?39-q->mx:q->mx;if(fc&4)spr(x-1,175+q->my,0,TILE_ATTR_FULL(PAL2,1,0,0,T_FXS+3));
   for(i=0;i<NR;i++){u16 p=rpos[i];if(p==60000)continue;while(p>=N)p-=N;q=side_at(p);x=v_mir?39-q->mx:q->mx;spr(x-1,175+q->my,0,TILE_ATTR_FULL(PAL2,1,0,0,T_FXS+4));}}
  /* weather: snow on the glacier, dust in the canyon, streaming out of the vanishing point */
  if(v_tb!=1&&!(meta_fl&16)){static u16 ph;u16 w=v_tb==2?10:5;ph+=2+(pvel>>11);
    for(i=0;i<w;i++){u16 z=(ph+i*23)&127;s16 m=8+((z*z)>>6);spr(160+((pdir[i][0]*m)>>4),70+((pdir[i][1]*m)>>4)+(v_tb==2?(z>>2):40),0,TILE_ATTR_FULL(PAL2,1,0,0,T_FXS+(v_tb==2?(z<70):5)));}}
  sky_sprites(&nr);
}
#ifdef PROF
extern u32 vclock(void),prof[8];
#define PT(k) {u32 q=vclock();prof[k]+=q-pt;pt=q;}
#else
#define PT(k)
#endif
static void engine(void){static u8 on;if(eng_on&&!paused&&!finished&&!cd&&(pst==0||pst==3)){static u8 w;w=(w+5)&15;PSG_setTone(2,760-(pvel>>6)+w);PSG_setEnvelope(2,9);on=1;}else if(on){PSG_setEnvelope(2,15);on=0;}}
void race_assets(void){
  load(g_panel,T_PANEL,PANEL_TILES);load(g_digits,T_DIG,66);load(g_bars,T_BARS,36);load(g_fx,T_FX,FX_TILES);load(g_count,T_CNT,80);}
void race(void){
  u16 last,acc=0,kp=0xFFFF,k;
  fade_out();video_dim(0);video_scene(trk);N=v_len;race_init();fetch();rivals_gap();
  load(g_minimap+(u32)v_tb*960,T_MMAP,30);load(g_count,T_CNT,80);sky_load();win_race();if(mode==2){u16 b=TILE_ATTR_FULL(PAL2,1,0,0,T_DIG+60);wmap[4][9]=wmap[4][14]=b;wmap[4][10]=wmap[3][10];wmap[4][15]=wmap[3][15];}wputs(22,1,"0:00.00");wputs(22,5,ftime(recs[trk].lap));{u16 i;for(i=0;i<4;i++){fc=i;hud();}fc=0;}
  if(demo)say("DEMO",255);
  shake=0;pic_begin();draw();win_flush();pic_show(0,2);pic_begin();draw();win_flush();pic_show(0,2);pic_flush();
  music(1+v_tb);fade_in();last=vticks;readkeys();
  for(;;){
#ifdef PROF
    u32 pt=vclock();
#endif
    u16 n=vticks-last;last+=n;if(n>6)n=6;acc+=n;
    k=readkeys();keys=k;rnd^=0;
    if(demo&&demot){if((k&(KA|KB|KS))||!--demot)break;if(!msg[0]&&(fc&63)==0)say("DEMO",60);}
    if((k&~kp&KS)&&!demo&&!finished){paused^=1;if(paused){XGM2_pause();say("PAUSED  A+B TO QUIT",255);SFX(tick,SOUND_PCM_CH3);}else{XGM2_resume();msg[0]=0;}}
    if(paused){acc=0;msgt=255;if(k&~kp&KU){eng_on^=1;say(eng_on?"ENGINE SOUND ON":"ENGINE SOUND OFF",255);}
      if((k&(K1|K2))==(K1|K2)){paused=0;XGM2_resume();break;}}
    kp=k;
    while(acc>1){acc-=2;tick();if(finished&&pst==0&&!--ptm)goto end;keys=k;}
    PT(2) engine();hud();fetch(); PT(3)
    shake=shk?((fc&1)?(shk>>2)+1:-1):0;
    pic_begin();draw(); PT(4) win_flush();{u16 p=ppos;while(p>=N)p-=N;pic_show(p,2);}
  }
end:
  paused=0;PSG_setEnvelope(2,15);shake=0;msg[0]=0;if(newrec)recs_write();fade_out();
}
