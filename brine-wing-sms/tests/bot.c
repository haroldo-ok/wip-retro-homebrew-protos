/* Headless recorder + bot: plays Brinewing with the pad only, writes raw video, audio and an event log. */
#define main smst_main
#include "smstest.c"
#undef main
#include <math.h>
static uint32_t A(const char*n){uint32_t a;if(!sym_lookup(n,&a)){fprintf(stderr,"no sym %s\n",n);exit(3);}return a;}
#define B(a) ram[(a)-0xC000]
#define W(a) (B(a)|B((a)+1)<<8)
static uint8_t pr[4096];static int np;static uint8_t P7(uint8_t p){return p;}
static void po(z80*z,uint8_t p,uint8_t v){ if(p>=0x40&&p<0x80&&np<4096)pr[np++]=v; port_out(z,p,v);}
static int per[3]={1,1,1},vol[4]={15,15,15,15},nz=4,lt=0;static unsigned lf=0x8000;static double ph[3],nph;static double lp=0;
static FILE*fv,*fa,*fl;static long fno;
static void audio(void){
  for(int i=0;i<np;i++){int c=pr[i];if(c&0x80){lt=(c>>4)&7;int ch=lt>>1;if(lt&1)vol[ch]=c&15;else if(ch==3){nz=c&7;lf=0x8000;}else per[ch]=(per[ch]&0x3F0)|(c&15);}
    else{int ch=lt>>1;if(lt&1)vol[ch]=c&15;else if(ch==3){nz=c&7;lf=0x8000;}else per[ch]=(per[ch]&15)|((c&63)<<4);}}
  np=0;double V[4];for(int c=0;c<4;c++)V[c]=vol[c]==15?0:pow(10,-vol[c]*0.1);
  int16_t o[735];const int OS=8;double k=3579545.0/32/(44100.0*OS);
  for(int i=0;i<735;i++){double s=0;for(int j=0;j<OS;j++){
      for(int c=0;c<3;c++){ph[c]+=k/(per[c]?per[c]:1);if(ph[c]>=1)ph[c]-=1;s+=(ph[c]<.5?1:-1)*V[c];}
      int np_=(nz&3)==3?per[2]:(16<<(nz&3));nph+=k/(np_?np_:1);if(nph>=1){nph-=1;unsigned fb=(nz&4)?((lf^(lf>>3))&1):(lf&1);lf=lf>>1|fb<<15;}
      s+=((lf&1)?1:-1)*V[3]*.8;}
    s/=OS;lp+=(s-lp)*.62;double q=lp*7600;o[i]=q>32767?32767:q<-32768?-32768:q;}
  fwrite(o,2,735,fa);}
static uint32_t a_state,a_stage,a_en,a_eb,a_pk,a_px,a_py,a_hull,a_sh,a_pul,a_boss,a_open,a_fs,a_pearl,a_bow,a_bl,a_st,a_sl,a_pod,a_hm,a_sm,a_rec,a_fin,a_mag,a_dsl,a_score,a_pinv,a_pod_hp,a_cool,a_core,a_bm;static FILE*fc;
static int god=0;
static uint32_t a_shs,a_ob,a_bx,a_by,a_mon,a_mx,a_my,a_spd,a_gen,a_diff,a_en2,a_vis,a_sec,a_slow,a_loop;
static int CC(int v){int d=B(a_diff);if(d==1)v+=v>>2;else if(d==2)v+=v>>1;return v-v%5;}
static int DRW(void){static const int D[6]={0,8,12,17,23,30},S[6]={0,7,9,12,16,20},P[7]={0,5,6,7,4,8,9};return D[B(a_bl)]+(B(a_st)?S[B(a_sl)]:0)+P[B(a_pod)]+P[B(a_pod+1)];}
static void step(uint32_t pad){ set_pad(pad);run_frame();if(fv)fwrite(img_live,1,sizeof img_live,fv);audio();
  static int ls=-1,lg=-1,lb=-1,lo=-1,lh=-1;int s=B(a_state),g=B(a_stage),b=B(a_boss),o=B(a_open),h=B(a_hull);
  if(s!=ls||g!=lg||(s==3&&(b!=lb||o!=lo||h<lh)))fprintf(fl,"%ld state %d stage %d boss %d open %d hull %d shield %d pearls %d fs %d score %d gun %d/%d stern %d/%d pods %d %d gen %d vis %x sec %d slow %d bx %d by %d\n",fno,s,g+1,b,o,h,B(a_sh),W(a_pearl),W(a_fs),W(a_score),B(a_bow),B(a_bl),B(a_st),B(a_sl),B(a_pod),B(a_pod+1),B(a_gen),B(a_vis),B(a_sec),W(a_slow),(int8_t)B(a_bx),B(a_by));
  if(s==3){int e=0,q=0,x=0;for(int i=0;i<10;i++)e+=B(a_en+i*15+10)&&B(a_en+i*15+5)<176;for(int i=0;i<14;i++)q+=!!B(a_eb+i*10);for(int i=0;i<7;i++)x+=!!B(a_bm+i*8);
    int nsh=0;for(int i=0;i<18;i++)nsh+=!!B(a_shs+i*7);fprintf(fc,"%ld,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",fno,g,W(a_fs),b,o,e,q,x,h,W(a_slow),B(a_spd),B(a_mon),nsh);}
  if(s==3){static int pm,pmx,pmy,po_[8],pox[8],poy[8],pbx,pby,gg=-1;static int mj[7],oj[7],mxx[7],bj[7];int m=B(a_mon);if(g!=gg){gg=g;pm=0;memset(po_,0,sizeof po_);pbx=pby=0;}
    if(m&&pm){int d=abs(B(a_mx)-pmx);if(d>mj[g])mj[g]=d;if(B(a_mx)>mxx[g])mxx[g]=B(a_mx);}pm=m;pmx=B(a_mx);
    for(int i=0;i<8;i++){int on=B(a_ob+i*8),x=B(a_ob+i*8+3),y=B(a_ob+i*8+5);if(on&&po_[i]){int d=abs(x-pox[i]),e=abs(y-poy[i]);if(e>d)d=e;if(d>oj[g])oj[g]=d;}po_[i]=on;pox[i]=x;poy[i]=y;}
    if(b==2){int d=abs(B(a_by)-pby);if(d>bj[g])bj[g]=d;}pby=B(a_by);
    if(b==3&&lb!=3)fprintf(stderr,"sea %d max jump: mid %d (rightmost %d) balls %d boss-y %d\n",g+1,mj[g],mxx[g],oj[g],bj[g]);}
  ls=s;lg=g;lb=b;lo=o;lh=h;fno++;}
static void tap(uint32_t p,int gap){step(p);step(p);step(p);for(int i=0;i<gap;i++)step(0);}
/* ---------- dock ---------- */
static const int PR[3][6]={{60,80,120,150,180,0},{0,60,90,120,130,150},{0,80,110,140,130,170}},CO[5]={60,120,220,360,0};
static int cur;static void go(int t){while(cur!=t){int d=(t-cur+8)%8;tap(d<=4?2:1,9);cur=(cur+(d<=4?1:7))%8;}}
static void slot(int s,int item,int power){int k=s>2?2:s;uint32_t v[4]={a_bow,a_st,a_pod,a_pod+1};int rows=s==0?5+(B(a_sec)&1):s==1?6:6+(B(a_sec)>>1);int c=B(v[s]);
  go(s);tap(0x10,22);
  if(item>=0&&item!=c){while(c!=item){tap(item>c?2:1,8);c+=item>c?1:-1;}tap(0x10,20);}
  if(power){while(c<rows){tap(2,8);c++;}for(int i=0;i<power;i++)tap(0x10,20);}
  tap(0x20,18);}
static void sysb(int i){go(4);tap(0x10,22);for(int k=0;k<i;k++)tap(2,8);tap(0x10,20);tap(0x20,18);}
static int inv(int s){int k=s>2?2:s;uint32_t v[4]={a_bow,a_st,a_pod,a_pod+1};int x=CC(PR[k][B(v[s])]);int l=s==0?B(a_bl):s==1?B(a_sl):0;while(l>1)x+=CC(CO[--l-1]);return x;}
static int style=0;
static void dock(void){for(int i=0;i<50;i++)step(0);cur=0;
  #define PE ((int)W(a_pearl))
  int g=B(a_stage);
  static const int GB[7]={0,1,3,4,2,3,0},GS[7]={0,2,3,5,1,5,5};int dg=0,ds=0;   /* vary the loadout so the footage shows everything */
  for(int n=0;n<18;n++){int p=PE,bl=B(a_bl),hm=B(a_hm);
    if(g&&!dg&&B(a_bow)!=GB[g]){int need=CC(PR[0][GB[g]]);int k=0;for(;k<bl-1;k++)need+=CC(CO[k]);if(p+inv(0)>=need){dg=1;slot(0,GB[g],bl-1);continue;}}
    if(g>1&&!ds&&B(a_st)!=GS[g]){int sl=B(a_sl)?B(a_sl):1,need=CC(PR[1][GS[g]]);for(int k=0;k<sl-1;k++)need+=CC(CO[k]);if(p+inv(1)>=need){ds=1;slot(1,GS[g],sl-1);continue;}}
    if(B(a_hull)+1<hm&&p>=CC(40)){go(5);tap(0x10,18);continue;}
    {static const int G[6]={0,24,32,42,54,68};if(B(a_gen)<5&&DRW()>G[B(a_gen)]+1){if(p>=CC(90+60*(B(a_gen)-1))){sysb(0);continue;}if(n>3)break;}}
    if(!B(a_pod)&&p>=CC(80)){slot(2,1,0);continue;}
    if(!B(a_pod+1)&&p>=CC(80)){slot(3,1,0);continue;}
    if(bl<2&&p>=CC(CO[bl-1])){slot(0,-1,1);continue;}
    if(B(a_rec)<1&&p>=CC(120)){sysb(3);continue;}
    if(bl<3&&p>=CC(CO[bl-1])){slot(0,-1,1);continue;}
    if(B(a_sm)<5&&p>=CC(90+20*(B(a_sm)-3))){sysb(1);continue;}
    if(!B(a_st)&&p>=CC(90)){slot(1,2,0);continue;}
    if(B(a_pod)==1&&p>=CC(90)){slot(2,5,0);continue;}
    if(B(a_pod+1)==1&&p>=CC(90)){slot(3,5,0);continue;}
    if(hm<10&&p>=CC(110+50*((hm-6)/2))){sysb(2);continue;}
    if(bl<4&&bl>1&&p>=CC(CO[bl-1])){slot(0,-1,1);continue;}
    if(B(a_st)&&B(a_sl)<3&&p>=CC(CO[B(a_sl)-1])){slot(1,-1,1);continue;}
    if(B(a_rec)<3&&p>=CC(120+60*B(a_rec))){sysb(3);continue;}
    if(B(a_sm)<8&&p>=CC(90+20*(B(a_sm)-3))){sysb(1);continue;}
    if(B(a_pul)<4&&p>=CC(50)){go(6);tap(0x10,18);continue;}
    if(hm<12&&p>=CC(110+50*((hm-6)/2))){sysb(2);continue;}
    if(bl<5&&p>=CC(CO[bl-1])){slot(0,-1,1);continue;}
    break;}
  go(7);for(int i=0;i<25;i++)step(0);tap(0x10,5);}
/* ---------- flying ---------- */
static double HUM=0;static uint32_t fly(void){static uint32_t last;if(HUM>0){static int wt;static uint32_t hp;if(--wt>0)return hp&~0x20;wt=(int)(6+HUM*(rand()%10));last=0;uint32_t fly2(void);return hp=fly2();}uint32_t fly2(void);return fly2();}
uint32_t fly2(void){static uint32_t last;static int hold,lpul;int px=B(a_px),py=B(a_py),fin=B(a_fin);double sp=2+fin*.5;
  int bm=B(a_boss);double bx=1e18;uint32_t best=0;
  double tx=88,ty=146;                          /* where we would like to be */
  double bs=-1e9;int g=B(a_stage);
  for(int i=0;i<10;i++){uint32_t e=a_en+i*15;int t=B(e+10);if(!t)continue;int x=B(e+3),y=B(e+5);if(y>=192)y-=256;if(y>py-26)continue;double s=y*.5-abs(x-4-px)*.9;if(t==4)s-=20;if(s>bs){bs=s;tx=x-4;}}
  if(bm==2){if(B(a_open)==1)tx=84;else{static const int PX[7]={48,50,50,48,49,48,48};int l=B(a_pod_hp);tx=(l?PX[g]:192-PX[g])-12;}ty=148;tx+=(int8_t)B(a_bx)*8;}
  if(B(a_mon)&&bm!=2)tx=B(a_mx)+4;
  if(tx<0)tx=0;if(tx>168)tx=168;
  double pw=0;for(int i=0;i<8;i++){uint32_t p=a_pk+i*8;if(!B(p))continue;int x=B(p+3),y=B(p+5);if(y>=192||y<py-(B(a_spd)==2?130:70))continue;if(bs<-60||bm!=0||y>py-40){tx=x-8;pw=1;}}
  static const uint32_t MV[9]={0,1,2,4,8,5,6,9,10};
  double threat0=0;
  for(int m=0;m<9;m++){double c=0,x=px,y=py;double mx=(MV[m]&4?-sp:MV[m]&8?sp:0),my=(MV[m]&1?-sp:MV[m]&2?sp:0);
    for(int T=2;T<=30;T+=2){double k=T<13?T:12;double X=x+mx*k,Y=y+my*k;if(X<0)X=0;if(X>168)X=168;if(Y<9)Y=9;if(Y>172)Y=172;
      double w=60.0/(6+T);
      for(int i=0;i<14;i++){uint32_t b=a_eb+i*10;if(!B(b))continue;double vx=(int16_t)W(b+6)/256.,vy=(int16_t)W(b+8)/256.;
        double dx=B(b+3)+vx*T-X-9,dy=B(b+5)+vy*T-Y-3;double d=fmax(fabs(dx)/7.5,fabs(dy)/8.5);if(d<1)c+=w*40;else if(d<2)c+=w*4*(2-d);}
      for(int i=0;i<10;i++){uint32_t e=a_en+i*15;if(!B(e+10))continue;double vx=(int16_t)W(e+6)/256.,vy=(int16_t)W(e+8)/256.;double ey=B(e+5);if(ey>=192)ey-=256;
        double dx=B(e+3)+vx*T-X-4,dy=ey+vy*T-Y;double rx=15,ry=14;if(B(e+10)==11){rx=44;ry=40;}double d=fmax(fabs(dx)/rx,fabs(dy)/ry);if(d<1)c+=w*(B(e+10)==11?8:40);else if(d<1.7)c+=w*4*(1.7-d);}
      for(int i=0;i<8;i++){uint32_t b=a_ob+i*8;if(!B(b))continue;static uint8_t ox[8],oy[8],px_[8],py_[8];static long of=-1;
        if(of!=fno){for(int q=0;q<8;q++){px_[q]=ox[q];py_[q]=oy[q];ox[q]=B(a_ob+q*8+3);oy[q]=B(a_ob+q*8+5);}of=fno;}
        double vx=(ox[i]-px_[i]),vy=(oy[i]-py_[i]);if(fabs(vx)>12||fabs(vy)>12)vx=vy=0;double tt=T<14?T:14;double dx=ox[i]+vx*tt-X-8,dy=oy[i]+vy*tt-Y-3;double d=fmax(fabs(dx)/13,fabs(dy)/12);if(d<1)c+=w*40;else if(d<1.6)c+=w*6*(1.6-d);}
      if(B(a_mon)){double dx=B(a_mx)+12-X-8,dy=B(a_my)+12-Y-4;if(fabs(dx)<30&&fabs(dy)<28)c+=w*40;}
      if(!bm){int F=W(a_fs)+B(a_spd)*T;for(int e=-6;e<=6;e+=6){int n=(F+191-((int)Y+8))>>3,cx=((int)X+12+e)>>3;if(n>=0&&n<524&&cx>=0&&cx<24){int v=rom[(6+g*6)*16384+n*24+cx];if(v>=96&&v<100)c+=w*(e?14:60);}}}
      if(bm&&Y<82+B(a_by))c+=w*30;}
    if(m==0)threat0=c;
    double X=x+mx*10,Y=y+my*10;c+=fabs(X-tx)*1.1+fabs(Y-ty)*.8;if(X<14||X>154)c+=8;if(MV[m]!=last)c+=1.5;if(HUM>0)c*=1+HUM*.7*((rand()%2000)/1000.-1);
    if(c<bx){bx=c;best=MV[m];}}
  last=best;uint32_t pad=best|0x10;
  if(lpul)lpul--;if(bx>420&&threat0>420&&B(a_pul)&&!B(a_pinv)&&!lpul&&B(a_sh)<2){pad|=0x20;lpul=60;}
  return pad;}
int main(int c,char**v){ /* rom noi out-prefix maxframes [seedwait] [stage loadout...] */
  FILE*f=fopen(v[1],"rb");rom_size=fread(rom,1,MAX_ROM,f);fclose(f);rom_banks=rom_size/0x4000;for(int i=0;i<RAM_SIZE;i++)ram[i]=i*37;
  load_symbols(v[2]);z80_init(&cpu);cpu.read_byte=mem_read;cpu.write_byte=mem_write;cpu.port_in=port_in;cpu.port_out=po;live_render=1;
  char n[200];int novid=getenv("NOVID")!=0;sprintf(n,"ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 256x192 -r 60 -i - -c:v libx264rgb -preset ultrafast -qp 0 %s.mkv",v[3]);
  fv=novid?0:popen(n,"w");sprintf(n,"%s.s16",v[3]);fa=fopen(n,"wb");sprintf(n,"%s.log",v[3]);fl=fopen(n,"w");
  long mx=atol(v[4]);int wait=c>5?atoi(v[5]):150;
  #define S(x,y) x=A(#y)
  S(a_state,state);S(a_stage,stage);S(a_en,en);S(a_eb,eb);S(a_pk,pk);S(a_px,px);S(a_py,py);S(a_hull,hull);S(a_sh,shield);S(a_pul,pulses);S(a_boss,bossmode);S(a_open,boss_open);S(a_fs,fscroll);S(a_pearl,pearls);S(a_bow,bow);S(a_bl,bowlv);S(a_st,stern);S(a_sl,sternlv);S(a_pod,podt);S(a_hm,hullmax);S(a_sm,shieldmax);S(a_rec,rec);S(a_fin,fins);S(a_mag,magnet);S(a_dsl,dslot);S(a_score,score);S(a_pinv,pinv);S(a_pod_hp,podhp);S(a_cool,cool);S(a_core,corehp);S(a_bm,bm);S(a_ob,ob);S(a_shs,sh);S(a_bx,bx);S(a_by,by);S(a_mon,mon);S(a_mx,mx);S(a_my,my);S(a_spd,speed);S(a_gen,gen);S(a_diff,diff);S(a_vis,visited);S(a_sec,secrets);S(a_slow,slowframes);S(a_loop,loop);S(a_en2,energy);sprintf(n,"%s.csv",v[3]);fc=fopen(n,"w");
  int want=getenv("DIFF")?atoi(getenv("DIFF")):1,route=getenv("ROUTE")?atoi(getenv("ROUTE")):0,slow0=0,pst=-1;if(getenv("HUM"))HUM=atof(getenv("HUM"));srand(getenv("SEED")?atoi(getenv("SEED")):1);int deaths=0,quick=getenv("QUICK")!=0,t=0,ps=-1;
  while(fno<mx){int s=B(a_state);if(s!=ps){t=0;ps=s;}t++;
    if(s==1&&getenv("RUSH")){static int u;if(!u){B(A("unlocked"))=1;u=1;wait=60;ram[A("unlocked")-0xC000]=1;}if(t<20)step(0);else{B(A("unlocked"))=1;tap(0x20,2);if(t>30){extern int rs(void);rs();}}}
    else if(s==1){if(t<wait)step(0);else{if(B(a_diff)!=want){tap(2,8);tap(2,8);while(B(a_diff)!=want)tap(8,8);tap(1,8);tap(1,8);}tap(0x10,3);}}
    else if(s==9){for(int i=0;i<60;i++)step(0);if(route){tap(2,8);if(route>1)tap(2,8);}tap(0x10,5);}
    else if(s==7){if(quick&&t>40)tap(0x20,5);else if(t%420==419)tap(0x10,2);else step(0);}
    else if(s==4)dock();
    else if(s==2){if(t<(quick?30:170))step(0);else tap(0x10,3);}
    else if(s==3)step(B(a_hull)?fly():0);
    else if(s==5){deaths++;for(int i=0;i<60;i++)step(0);if(deaths>40)break;tap(0x10,10);}
    else if(s==8)step(0);
    else if(s==6){for(int i=0;i<240;i++)step(0);break;}
    else step(0);}
  fprintf(fl,"%ld end deaths %d\n",fno,deaths);printf("frames %ld deaths %d last state %d stage %d\n",fno,deaths,B(a_state),B(a_stage)+1);
  if(fv)pclose(fv);fclose(fa);fclose(fl);return 0;}

int rs(void){return 0;}
