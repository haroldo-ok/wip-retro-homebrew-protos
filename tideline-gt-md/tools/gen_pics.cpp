// full-screen pictures (320x224 RGB) and the logo (ARGB).  original scenes, polygons only
#include "cars.h"
#include "world.h"
static void grad(vector<pair<float,int>> st,int y0,int y1){for(int y=y0*SS;y<y1*SS;y++){float t=(y-y0*SS)/float((y1-y0)*SS)*0+float(y)/(H*SS);int k=0;while(k+2<(int)st.size()&&t>st[k+1].first)k++;float f=clampf((t-st[k].first)/(st[k+1].first-st[k].first),0,1);int a=st[k].second,b=st[k+1].second;auto m=[&](int s){return (a>>s&255)+((b>>s&255)-(a>>s&255))*f;};int c=pack(m(16)/255,m(8)/255,m(0)/255);for(int x=0;x<BW;x++)if(!zb[y*BW+x])cb[y*BW+x]=c;}}
static void disc(float x,float y,float r,int c){for(int j=0;j<BH;j++)for(int i=0;i<BW;i++)if(!zb[j*BW+i]&&hypotf(i/(float)SS-x,j/(float)SS-y)<r)cb[j*BW+i]=c;}
static void save(const char*n,bool major=false){auto p=down(0,major);FILE*f=fopen(n,"wb");fwrite(p.data(),4,p.size(),f);fclose(f);}
static void strip(float z0,float z1,float xa,float xb,float xc,float xd,int c,float bi){float o=BI;BI=bi;place(v3(0,0,0));quad({xa,0,z0},{xb,0,z0},{xd,0,z1},{xc,0,z1},C(c,0,1));BI=o;}
static void ridge(float z,float h,int seed,int cl,int cd,int snow,float base=-20){ // jagged far mountains
  place(v3(0,0,0));int n=9;for(int i=-n;i<=n;i++){unsigned x=(i*2654435761u+seed*40503u);x^=x>>13;x*=0x5bd1e995;x^=x>>15;float cx=i*z*.16f+(x&63),hh=h*(.55f+((x>>8)&255)/400.f),w=z*.15f;V t={cx,hh,z},l={cx-w,base,z},r={cx+w*1.2f,base,z},m={cx+w*.15f,base,z},k={cx+w*.05f,hh*.5f,z};
    poly({l,k,t},C(cl,0,1));poly({l,m,k},C(cl,0,1));poly({t,k,r},C(cd,0,1));poly({k,m,r},C(cd,0,1));if(snow){BI=1.002f;poly({t+(l-t)*.32f,t+(k-t)*.55f,t},C(snow,0,1));poly({t,t+(k-t)*.55f,t+(r-t)*.2f},C(snow,0,1));BI=1;}}}
static void title(){rinit(320,224);F=300;CX=160;CY=118;setcam(v3(0,1.75f,-7.2f),0,0);
  strip(-6,900,-900,-5.0f,-1400,-5.6f,0xf0d088,.96f);strip(-6,900,6.6f,900,1.2f,1400,0x1888c8,.95f);strip(-6,900,3.9f,6.2f,.0f,1.2f,0xf4e0a0,.97f);strip(-6,900,6.1f,6.9f,.9f,1.5f,0xffffff,.975f);
  for(int k=0;k<16;k++){float z=2+k*k*1.2f;for(int i=0;i<4;i++)strip(z+i*.5f,z+i*.5f+.16f+k*.05f,8+k+i*6+k*i,10.5f+k+i*6+k*i*1.2f,8+k+i*6+k*i,10.5f+k+i*6+k*i*1.2f,0x70c8e8,.976f);}
  strip(-6,900,-4.4f,3.6f,-3.8f,-.4f,0x606070,1);for(int k=0;k<30;k++){float z=-6+k*4.5f;auto X=[&](float x0,float x1,float zz){float t=(zz+6)/906;return x0+(x1-x0)*t;};
    strip(z,z+2.25f,X(-4.9f,-4.3f,z),X(-4.3f,-3.7f,z),X(-4.9f,-4.3f,z+2.25f),X(-4.3f,-3.7f,z+2.25f),0xe02818,1.01f);strip(z+2.25f,z+4.5f,X(-4.9f,-4.3f,z+2.25f),X(-4.3f,-3.7f,z+2.25f),X(-4.9f,-4.3f,z+4.5f),X(-4.3f,-3.7f,z+4.5f),0xffffff,1.01f);
    strip(z,z+2.25f,X(3.6f,-.4f,z),X(4.2f,.2f,z),X(3.6f,-.4f,z+2.25f),X(4.2f,.2f,z+2.25f),0xe02818,1.01f);strip(z+2.25f,z+4.5f,X(3.6f,-.4f,z+2.25f),X(4.2f,.2f,z+2.25f),X(3.6f,-.4f,z+4.5f),X(4.2f,.2f,z+4.5f),0xffffff,1.01f);
    strip(z,z+2.2f,X(-1.9f,-2.5f,z),X(-1.75f,-2.4f,z),X(-1.9f,-2.5f,z+2.2f),X(-1.75f,-2.4f,z+2.2f),0xf0f0f0,1.01f);strip(z,z+2.2f,X(1.2f,-1.4f,z),X(1.35f,-1.3f,z),X(1.2f,-1.4f,z+2.2f),X(1.35f,-1.3f,z+2.2f),0xf0f0f0,1.01f);}
  // headland on the left, islands on the right
  place(v3(-190,-4,300));for(int k=0;k<5;k++)at(-60+k*38,0,k*14,[&]{sink=0;blob(52-k*6,70-k*11,12,6,C(k&1?0x3a8838:0x2f7a40),.18f,k+3);});
  place(v3(170,-2,620));blob(70,54,12,6,C(0x5898a8,0,.4f),.2f,8);place(v3(300,-2,700));blob(100,40,12,6,C(0x68a8b8,0,.5f),.2f,5);
  place(v3(26,0,120),.2f,1.2f);boat(0);place(v3(58,0,190),0,1.2f);boat(1);
  for(int k=4;k>=0;k--){float z=3.5f+k*9.f;place(v3(-7.6f-k*.35f-(k==0?.6f:0),0,z),.4f*k,k==0?.78f:1.f);palm(k&1);}
  place(v3(-13.5f,0,24),0,1);hut(0);place(v3(-17,0,52),0,1);hut(1);
  // sky
  grad({{0,0x1868d0},{.25f,0x3898e8},{.42f,0x88d0f0},{.53f,0xf8e8c0},{1,0xf8e8c0}},0,122);disc(236,74,17,0xfffbe0);
  for(auto q:vector<vector<float>>{{40,80,26,7},{66,76,18,8},{92,82,24,6},{180,98,34,5},{205,94,20,6},{290,58,28,7},{312,54,20,8},{262,62,18,5}})for(int j=0;j<BH;j++)for(int i=0;i<BW;i++){float x=i/(float)SS,y=j/(float)SS;float e=(x-q[0])*(x-q[0])/(q[2]*q[2])+(y-q[1])*(y-q[1])/(q[3]*q[3]);if(e<1&&y<q[1]+q[3]*.45f&&!zb[j*BW+i])cb[j*BW+i]=y<q[1]-q[3]*.1f?0xffffff:0xd8ecf8;}
  save("gen/title_bg.raw");
  // the car goes on its own layer so it keeps exact sprite colours
  rinit(320,224);F=300;CX=160;CY=118;setcam(v3(0,1.75f,-7.2f),0,0);place(v3(.35f,0,-.1f),.55f);SHDW=true;rl=0;hero(0,0);save("gen/title_car.raw",true);}
#include "../orig/font.inc"
static void glyphs(const char*t,float x,float y,float s,Mat*face,int nf,Mat side,Mat edge,float slant){for(;*t;t++,x+=5.9f*s){if(*t==' ')continue;for(int r=0;r<7;r++)for(int c=0;c<5;c++)if(GL[*t-'A'][r]>>(4-c)&1){float X0=x+c*s+(6-r)*slant*s,Y0=y-r*s;Mat f=face[r*nf/7];
    auto q=[&](float e,float zz,const Mat&m){quad({X0-e+slant*s*.5f,Y0+e,zz},{X0+s+e+slant*s*.5f,Y0+e,zz},{X0+s+e-slant*s*.5f,Y0-s-e,zz},{X0-e-slant*s*.5f,Y0-s-e,zz},m);};
    q(.32f*s,1.0f,edge);q(.03f*s,0,f);for(int k=1;k<=7;k++){float o=.09f*s*k;X0+=o;Y0-=o;q(.03f*s,.1f*k,side);q(.30f*s,1.0f+.01f*k,edge);X0-=o;Y0+=o;}}}}
static void logo(){auto flat=[&](int i){ramps.push_back({cpc(i)});return RAMP(ramps.size()-1);};Mat w=flat(5),y=flat(12),o=flat(13),r=flat(6),d=flat(7),k=flat(1),g=flat(9),b=flat(15),g2=flat(10);
  rinit(256,72);F=1000;CX=128;CY=36;setcam(v3(0,0,-1000),0,0);place(v3(0,0,0));BI=1;Mat f1[7]={w,w,y,y,y,o,o};glyphs("TIDELINE",-118,31,4.6f,f1,7,r,k,.16f);Mat f2[7]={w,w,g,g,g2,g2,g2};glyphs("GT",60,-4,4.6f,f2,7,b,k,.16f);
  for(int i=0;i<3;i++){float yy=-12-i*6.5f;quad({-108.f+i*9,yy,.5f},{46.f-i*3,yy,.5f},{44.f-i*3,yy-3.6f,.5f},{-109.f+i*9,yy-3.6f,.5f},i==0?y:i==1?o:r);quad({-109.f+i*9,yy+1.4f,.9f},{47.5f-i*3,yy+1.4f,.9f},{45.f-i*3,yy-5.2f,.9f},{-110.8f+i*9,yy-5.2f,.9f},k);}
  save("gen/logo.raw",true);}
static void endA(){rinit(320,224);F=240;CX=160;CY=118;setcam(v3(-1.5f,5.0f,-19),0,-.03f); // the pass under the aurora
  ridge(900,250,3,0x4858a8,0x202868,0xd8ecff);ridge(700,130,8,0x5870b8,0x303c80,0xf0f8ff);
  place(v3(0,-7,0));strip(46,650,-900,900,-900,900,0x283878,.9f);place(v3(0,-7,0));quad({-30,0,70},{90,0,70},{220,0,420},{-160,0,420},C(0x3868b0,0,1));quad({-10,.1f,80},{40,.1f,80},{100,.1f,300},{-20,.1f,300},C(0x58a0c8,0,1));
  strip(-40,40,-90,90,-90,90,0xd0e4fc,1);place(v3(0,0,0));quad({-90,0,40},{90,0,40},{90,-7,46},{-90,-7,46},C(0x90a8d8));strip(-40,26,-4,4,-4,4,0x404860,1.01f);strip(22,34,-9,9,-9,9,0x404860,1.012f);for(int k=0;k<10;k++)strip(-18+k*4,-16+k*4,-.12f,.12f,-.12f,.12f,0xf0f0f8,1.02f);
  for(int i=-4;i<=4;i++){place(v3(i*2.1f,0,35));box(-.18f,.18f,0,1.1f,-.18f,.18f,C(0xc83028));}place(v3(0,0,34.8f));box(-8.6f,8.6f,.65f,.9f,-.05f,.05f,C(0xf8f8ff));
  float px_[]={-9,-13,-19,10,14.5f,21,-28,29,-11,16,-36,38},pz_[]={20,9,26,18,6,27,16,14,-4,34,30,32};for(int i=0;i<12;i++){place(v3(px_[i],0,pz_[i]),i,.95f+.1f*(i%3));pine(i&1,true);}place(v3(-6.4f,0,3));crystal(0);place(v3(7.6f,0,-3),0,.8f);crystal(1);
  grad({{0,0x080c30},{.3f,0x101c58},{.5f,0x284088},{1,0x284088}},0,130);
  for(int i=0;i<170;i++){unsigned h=(i+7)*2654435761u;h^=h>>13;int x=(h>>3)%320,y=(h>>14)%105;for(int a=0;a<3;a++)for(int b=0;b<3;b++){int q=(y*SS+a)*BW+x*SS+b;if(!zb[q]&&(i%4))cb[q]=0xffffff;}}
  for(int j=0;j<118*SS;j++)for(int i=0;i<BW;i++)if(!zb[j*BW+i]){float x=i/(float)SS,y=j/(float)SS;float best=0;int bk=0;for(int k=0;k<3;k++){float c=34+k*17+15*sinf(x*.021f+k*1.9f)+7*sinf(x*.053f+k),t=(c-y)/(26+8*sinf(x*.04f+k*2));if(y<c&&t<1){float a=(1-t)*(.75f+.25f*sinf(x*.35f+sinf(x*.07f)*4));if(a>best)best=a,bk=k;}}
    if(best>.12f){static const int cc[3]={0x30f0a0,0x40d8e8,0xb060f0};int c=cb[j*BW+i],m=cc[bk];float a=min(1.f,best*.95f);auto X=[&](int s){return ((c>>s&255)*(1-a)+(m>>s&255)*a)/255;};cb[j*BW+i]=pack(X(16),X(8),X(0));}}
  save("gen/endA.raw");}
static void endB(){rinit(320,224);F=240;CX=160;CY=112;setcam(v3(2.4f,4.4f,-17),-.05f,-.02f);
  place(v3(0,0,0));for(int i=0;i<26;i++){unsigned h=(i+3)*2654435761u;h^=h>>11;float x=-640+i*50,w=20+h%16,hh=60+(h>>6)%150;place(v3(x,-10,800));box(-w,w,0,hh,0,40,C(i&1?0x382868:0x2c2458,0,.6f));BI=1.001f;for(int r=0;r<(int)(hh/11)-1;r++)for(int c=0;c<4;c++){unsigned q=(r*31+c*17+i*7)*2654435761u;if((q>>28)>7)pan(-w*.8f+c*w*.42f,-w*.8f+c*w*.42f+w*.25f,14+r*11,19+r*11,-.5f,C((q>>27)&1?0xffc850:0x60c8e8,0,1));}BI=1;}
  place(v3(0,-3,0));strip(-40,800,-1200,1200,-1200,1200,0x181850,.9f);place(v3(0,-3,0));for(int i=0;i<60;i++){unsigned h=(i+9)*2654435761u;h^=h>>12;float z=30+(h%260),x=-z*.75f+(h>>9)%(int)(z*1.5f);float w=1.5f+z*.02f;if(fabsf(x)<7)continue;quad({x-w,.02f,z},{x+w,.02f,z},{x+w,.02f,z+.7f+z*.012f},{x-w,.02f,z+.7f+z*.012f},C((h>>20)&1?0xe08838:0x5048a0,0,1));}
  place(v3(0,0,0));strip(-40,60,-4.8f,4.8f,-4.8f,4.8f,0x584c78,1);for(int k=0;k<14;k++)strip(-20+k*6,-17+k*6,-.13f,.13f,-.13f,.13f,0xf0e0ff,1.01f);for(int s=-1;s<=1;s+=2){place(v3(s*5.0f,0,0));box(-.25f,.25f,-3,.95f,-20,60,C(0xb0a0d0));}
  for(int k=0;k<6;k++)for(int s=-1;s<=1;s+=2){place(v3(s*6.6f,0,-6+k*11),0,.95f);lantern(k&1);}
  grad({{0,0x100838},{.2f,0x301058},{.36f,0x702068},{.46f,0xd84860},{.52f,0xf89048},{1,0xf89048}},0,130);
  for(int i=0;i<90;i++){unsigned h=(i+77)*2654435761u;h^=h>>13;int x=(h>>3)%320,y=(h>>14)%50;for(int a=0;a<3;a++)for(int b=0;b<3;b++){int q=(y*SS+a)*BW+x*SS+b;if(!zb[q])cb[q]=0xffffff;}}
  save("gen/endB.raw");}
static void mapp(){rinit(320,224);F=250;CX=160;CY=118;setcam(v3(0,26,-22.5f),0,-.86f);Mat SEA=C(0x2080c0);place(v3(0,-1,0));quad({-90,0,-30},{90,0,-30},{90,0,60},{-90,0,60},C(0x1868b0,0,1));
  BI=1.0005f;for(int i=0;i<44;i++){unsigned h=(i+5)*2654435761u;h^=h>>12;float x=-26+(h%520)*.1f,z=-13+((h>>10)%300)*.1f;quad({x,.02f,z},{x+1.6f,.02f,z},{x+1.4f,.02f,z+.28f},{x+.2f,.02f,z+.28f},C(0x48a8e0,0,1));}BI=1;
  static float nx[]={-12.2f,-4.2f,-4.2f,4.2f,4.2f,12.2f,12.2f},nz[]={0,4.6f,-4.6f,4.6f,-4.6f,4.6f,-4.6f};static int top[]={0xf0d890,0x58a848,0xf0d0e8,0xf4ecd8,0xe07038,0xe8f4ff,0x7058a8},sid[]={0xb88848,0x7a5a38,0xa878a0,0x5878a8,0x903820,0x7098c8,0x342858};
  static int ln[][2]={{0,1},{0,2},{1,3},{1,4},{2,3},{2,4},{3,5},{3,6},{4,5},{4,6}};for(auto&l:ln){float dx=nx[l[1]]-nx[l[0]],dz=nz[l[1]]-nz[l[0]],L=hypotf(dx,dz),ox=-dz/L*.38f,oz=dx/L*.38f;place(v3(nx[l[0]],.3f,nz[l[0]]));quad({ox,0,oz},{dx+ox,0,dz+oz},{dx-ox,0,dz-oz},{-ox,0,-oz},C(0x505868));BI=1.001f;for(int k=0;k<9;k++){float t=(k+.3f)/9,u=(k+.7f)/9;quad({dx*t+ox*.15f,0,dz*t+oz*.15f},{dx*u+ox*.15f,0,dz*u+oz*.15f},{dx*u-ox*.15f,0,dz*u-oz*.15f},{dx*t-ox*.15f,0,dz*t-oz*.15f},C(0xffffff,0,1));}BI=1;}
  FILE*h=fopen("gen/map.inc","w");for(int i=0;i<7;i++){vector<V> t,b;place(v3(nx[i],0,nz[i]));int n=14;for(int j=0;j<n;j++){float a=6.2832f*j/n+i*.4f,r=2.75f+.32f*sinf(j*2.3f+i)+.2f*sinf(j*4.1f);t.push_back({r*cosf(a),.9f,r*sinf(a)});b.push_back({r*1.15f*cosf(a),-1,r*1.15f*sinf(a)});}poly(t,C(top[i]));for(int j=0;j<n;j++)quad(t[j],t[(j+1)%n],b[(j+1)%n],b[j],C(sid[i]));
    auto put=[&](float x,float z,float s,function<void()> f){place(v3(nx[i]+x,.9f,nz[i]+z),0,s);f();};
    switch(i){case 0:put(-1.4f,1.2f,.32f,[]{palm(0);});put(.9f,1.5f,.28f,[]{palm(1);});put(1.5f,.4f,.24f,[]{hut(0);});break;case 1:put(-1.5f,1.0f,.26f,[]{pine(0,false);});put(-.4f,1.7f,.3f,[]{pine(1,false);});put(.9f,1.3f,.28f,[]{pine(0,false);});put(1.7f,.5f,.22f,[]{pine(1,false);});break;
     case 2:put(-.9f,1.2f,.17f,[]{turbine(0);});put(1.0f,1.4f,.15f,[]{turbine(1);});break;case 3:put(-1.1f,1.0f,.23f,[]{house(0);});put(1.1f,1.4f,.2f,[]{house(1);});break;case 4:put(-1.0f,1.2f,.2f,[]{spire(0);});put(1.0f,1.0f,.16f,[]{spire(1);});put(.1f,.4f,.24f,[]{cactus(0);});break;
     case 5:put(-1.2f,1.2f,.28f,[]{pine(0,true);});put(1.2f,1.0f,.26f,[]{pine(1,true);});put(.1f,1.0f,.34f,[]{crystal(0);});break;case 6:put(-1.0f,1.4f,.15f,[]{tower_city(1);});put(.3f,1.6f,.13f,[]{tower_city(2);});put(1.4f,1.0f,.14f,[]{tower_city(0);});break;}
    V c=toview(v3(nx[i],.9f,nz[i]-1.1f));fprintf(h,"%d,%d,",(int)(CX+F*c.x/c.z),(int)(CY-F*c.y/c.z));}fclose(h);save("gen/map.raw");}
int main(){cars_init();title();logo();endA();endB();mapp();}
