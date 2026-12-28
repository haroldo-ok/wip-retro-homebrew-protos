#include <math.h>
/* Autopilot + recorder for Leviadrift. Reads RAM, touches only the joypad. */
static FILE* vid; static FILE* meta; static int bot_left;
static unsigned SY(const char*n){uint32_t a; if(!sym_lookup(n,&a)){printf("no %s\n",n);exit(3);} return a;}
#define B(n) ram[SY(n)&0x1FFF]
static int s16at(unsigned a){int v=ram[a&0x1FFF]|(ram[(a+1)&0x1FFF]<<8);return v>=32768?v-65536:v;}
static unsigned A_attr,A_map;
static int attr(int x,int y){ if(y<16||y>=192||x<0||x>=1792)return 0; return rom[A_attr+ram[(A_map+(x>>3)*22+(y>>3)-2)&0x1FFF]];}
static int solid(int px,int py){int xs[3]={3,12,20},ys[2]={4,12};for(int i=0;i<3;i++)for(int j=0;j<2;j++)if((attr(px+xs[i],py+ys[j])&15)==1)return 1;return 0;}
static int want_dir=1, committed=0, cool=0;
static void bot_step(void){
  A_attr=SY("tile_attr");A_map=SY("map");
  int px=s16at(SY("me")),py=ram[(SY("me")+2)&0x1FFF],face=B("face"),turn=B("turn"),vel=s16at(SY("vel")),cam=s16at(SY("cam")),gate=B("gate_open");
  int dir=face?-1:1; unsigned en=SY("en"),es=SY("eshots"),sp=SY("spore"); int inv=B("inv");
  /* goal */
  int best=9999,ty=96,tx=0,ahead=0,behind=0;
  if(gate){tx=194*8+4;ty=98;int d=(tx-px)*dir; if(d>-10)ahead=1; else behind=1;}
  else for(int c=0;c<224;c++)for(int r=0;r<22;r++){int a=rom[A_attr+ram[(A_map+c*22+r)&0x1FFF]]; if(a!=3&&a!=6&&a!=8)continue;
     int d=(c*8-px)*dir; if(d<36){behind++;continue;} ahead++; if(d<best){best=d;tx=c*8;ty=r*8+16;}}
  unsigned bo=SY("boss"),hb=SY("hb"),it=SY("item"); int nh=B("hbn"),bon=ram[(bo+3)&0x1FFF],bx=s16at(bo),by=ram[(bo+2)&0x1FFF];
  if(bon){ahead=0;behind=0;int d=(bx-px)*dir; if(d>0)ahead=1; else behind=1; ty=by+8; best=d; tx=bx;}
  if(!ahead&&behind&&!turn&&cool==0){want_dir=-dir;cool=60;} else if(ahead&&!turn&&cool==0)want_dir=dir;
  if(cool)cool--;
  /* opportunistic aim at enemies when no seal is close */
  int near=(!gate&&best<150)||bon;
  int ey=-1,ed=230; for(int i=0;i<5;i++){unsigned e=en+i*9; if(!ram[(e+6)&0x1FFF]||ram[(e+7)&0x1FFF])continue; int x=s16at(e),d=(x-px)*dir; if(d>50&&d<ed&&x>cam&&x<cam+250){ed=d;ey=ram[(e+2)&0x1FFF];}}
  if(!near&&ey>=0&&!(gate&&(tx-px)*dir<200))ty=ey;
  if(!near&&ey<0&&!gate){ /* pods for points */ int bd=170; for(int c=0;c<224;c++)for(int r=0;r<22;r++){int a=rom[A_attr+ram[(A_map+c*22+r)&0x1FFF]]; if(a==2){int d=(c*8-px)*dir; if(d>50&&d<bd){bd=d;ty=r*8+16;}}}}
  if(ram[(it+4)&0x1FFF]&&!(near&&best<60)){int d=(s16at(it)-px)*dir; if(d>-10&&d<110)ty=ram[(it+2)&0x1FFF];}
  static int hy[8],hn; float hv[8]; for(int i=0;i<8;i++){int y=ram[(hb+i*5+2)&0x1FFF]; hv[i]=(hn==nh&&abs(y-hy[i])<9)?y-hy[i]:0; hy[i]=y;} hn=nh;
  static float hs[8]; for(int i=0;i<8;i++)hs[i]=hs[i]*.8f+hv[i]*.2f;
  /* DP over y (2px grid), 3-frame steps, moves -6/0/+6 */
  enum{T=22,N=82}; static float cost[T+1][N]; static signed char mv[T+1][N]; 
  float sp16=vel/16.0f; if(want_dir!=dir)sp16*=.5f;
  for(int t=T;t>=0;t--)for(int k=0;k<N;k++){
    int y=k*2+16+0; if(y>174){cost[t][k]=1e7;continue;} float f=t*3; float x=px+dir*sp16*f+ (want_dir==dir&&vel<56?dir*f*f*.03f:0); float c=0;
    for(int q=0;q<3;q++) if(solid((int)(x+dir*sp16*q),y))c+=inv>f?30:4000;
    if(!solid((int)x,y)){ if(y>=18&&solid((int)x,y-4))c+=60; if(solid((int)x,y+4))c+=60; }
    for(int i=0;i<5;i++){unsigned e=en+i*9; if(!ram[(e+6)&0x1FFF]||ram[(e+7)&0x1FFF])continue; float ex=s16at(e)+(signed char)ram[(e+4)&0x1FFF]*f; int yy=ram[(e+2)&0x1FFF]; float dx=ex-x; if(dx>-20&&dx<30&&abs(yy-y)<18+f/6)c+=1500*(1-f/90);}
    for(int i=0;i<5;i++){unsigned e=es+i*6; if(!ram[(e+4)&0x1FFF])continue; float ex=s16at(e)+(signed char)ram[(e+3)&0x1FFF]*f; if(ex-x>-10&&ex-x<26&&abs((int)ram[(e+2)&0x1FFF]-y)<14)c+=2500;}
    if(ram[(sp+3)&0x1FFF]){float ex=s16at(sp),dx=ex-x; if(dx>-22&&dx<32&&abs((int)ram[(sp+2)&0x1FFF]-y)<22)c+=1500;}
    if(t<14)for(int i=0;i<nh;i++){unsigned e=hb+i*5; if(!ram[(e+4)&0x1FFF])continue; float dx=s16at(e)-x; if(B("level")==3)dx+=(dx>0?-7:7)*0; if(dx>-16&&dx<26&&fabsf(ram[(e+2)&0x1FFF]+hs[i]*f-y)<16+f*.15f)c+=1800;}
    if(B("level")==3&&B("quill_t")&&abs((int)B("quill_y")-y)<15&&f>=0)c+=700;
    if(bon){float dx=bx-x; if(dx>-32&&dx<28&&(by-y)<20&&(by-y)>-38)c+=2500; }
    c+=abs(y-ty)*.12f; 
    if(t<T){float b=1e9;int bm=0;for(int m=0;m<3;m++){int d=(m==0?0:m==1?-3:3);int nk=k+d; if(nk<0||nk>=N)continue; float v=cost[t+1][nk]+(d?.05f:0); if(v<b){b=v;bm=d;}} c+=b;mv[t][k]=bm;}
    cost[t][k]=c; }
  int k=(py-16)/2; if(k<0)k=0; if(k>=N)k=N-1; int m=mv[0][k]; uint32_t pad=0;
  if(abs(py-ty)<=2&&m&&cost[0][k]<200)m=0;
  if(m<0)pad|=1; if(m>0)pad|=2;
  pad|=want_dir>0?8:4;
  if(cost[0][k]>4000&&want_dir==dir&&vel>30)pad&=~12;    /* ease off when boxed in */
  int fire=0; for(int d=20;d<190;d+=8){int a=attr(px+(dir>0?20+d:-d),py+3)&15,b=attr(px+(dir>0?20+d:-d),py+12)&15; if(a==1||b==1)break; if(a==2||a==3||b==2||b==3)fire=1;}
  if(ey>=0&&abs(ey-py)<26)fire=1; if(bon&&(bx-px)*dir>0&&by-py<18&&by-py>-34)fire=1; if(fire)pad|=16;
  { int close=0; for(int i=0;i<5;i++){unsigned e=en+i*9; if(ram[(e+6)&0x1FFF]&&!ram[(e+7)&0x1FFF]){int x=s16at(e); if(abs(x-px)<70&&x>cam&&x<cam+250)close++;}} if(bon&&(bx-px)*dir>30&&(bx-px)*dir<180&&B("pulses")>1&&!inv)pad|=32; if(close>=3&&cost[0][k]>1500&&B("pulses")&&!inv)pad|=32; }
  set_pad(pad);
}
static void rec_frame(void){ if(vid){render_image(); fwrite(img,1,sizeof img,vid);}
  if(meta)fprintf(meta,"%lu,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",frame_no,B("state"),B("scene"),s16at(SY("me")),ram[(SY("me")+2)&0x1FFF],s16at(SY("cam")),B("lives"),B("seals"),B("pulses"),B("wave_live"),B("turn"),B("tick"));}
/* name whatever is touching the craft when a ship is lost */
static void death_cause(void){
  int px=s16at(SY("me")),py=ram[(SY("me")+2)&0x1FFF]; unsigned en=SY("en"),sp=SY("spore"),hb=SY("hb"),bo=SY("boss"); const char*c="shot";
  if(solid(px,py)||solid(px,py+1)||solid(px,py-1))c="horn";
  for(int i=0;i<5;i++){unsigned e=en+i*9;int x=s16at(e);if(!ram[(e+7)&0x1FFF]&&abs(x-px-4)<20&&abs(ram[(e+2)&0x1FFF]-py)<13&&x)c="enemy";}
  if(ram[(sp+3)&0x1FFF]&&abs(s16at(sp)-px-4)<18&&abs(ram[(sp+2)&0x1FFF]-py)<13)c="spore";
  for(int i=0;i<B("hbn");i++){unsigned e=hb+i*5;if(ram[(e+4)&0x1FFF]&&abs(s16at(e)-px-4)<20&&abs(ram[(e+2)&0x1FFF]-py)<13)c="hazard";}
  if(ram[(bo+3)&0x1FFF]&&abs(s16at(bo)-px+3)<26&&abs(ram[(bo+2)&0x1FFF]+7-py)<22)c="guardian";
  printf("DEATH %d %s inv%d face%d vel%d px%d py%d turn%d cam%d t%lu\n",B("level")+1,c,B("inv"),B("face"),s16at(SY("vel")),px,py,B("turn"),s16at(SY("cam")),frame_no);}
