// draws every camera step of a course in 3D, ground and roadside models together, as colour indices: gen/t<stage>.idx, 352x224 per frame.
// same projection as the game.  0-15: terrain palette, below; 16-31: the course's own palette for models (gen/opal<stage>.bin)
// gen/v<stage>.bin: for each step, which stretches of road ahead are in plain view, so that cars behind a bend or a tree stay hidden
// colours: 0 see-through (sky) 1 road 2 white 3 kerb 4 G0 5 G1 6 LF 7 LD 8 WA 9 A0 10 A1 11 TR 12 FARD 13 shaded A0/WH 14 shaded A1 15 black
#include "models.h"
#include "types.h"
#include <cstdio>
#include <unordered_map>
#include <map>
#include <array>
#define NG 4
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <vector>
#define PW 352   // 320 + room for the lean
#define PH 224
struct Pt{float d,h;int a,b;};struct Node{float X,Y;Pt s[2][5];};
static vector<Node> N;static int ML,n,fk,st;static float sep[150];static int fb[PW*PH];static float dep[PW*PH],dk;   // 0..15 terrain colour, or 1<<24 | rgb of a model; how many nodes away
static const int MAP[16]={15,2,0,0,12,12,4,5,1,3,6,7,11,8,9,10};
struct P2{float x,y;};
static void fill(const P2*p,int k,int c){float y0=1e9,y1=-1e9;for(int i=0;i<k;i++)y0=min(y0,p[i].y),y1=max(y1,p[i].y);int a=max(0,(int)ceilf(y0-.5f)),b=min(PH-1,(int)floorf(y1-.5f));
  for(int y=a;y<=b;y++){float yc=y+.5f,l=1e9,r=-1e9;for(int i=0;i<k;i++){P2 q=p[i],s=p[(i+1)%k];if((q.y<=yc)!=(s.y<=yc)){float x=q.x+(yc-q.y)*(s.x-q.x)/(s.y-q.y);l=min(l,x);r=max(r,x);}}
    int xa=max(0,(int)ceilf(l-.501f)),xb=min(PW-1,(int)floorf(r-.499f));for(int x=xa;x<=xb;x++)fb[y*PW+x]=c,dep[y*PW+x]=dk;}}
static float cx,cy,sl,hor;static int c0;
static P2 pr(float kz,float wx,float wy){float P=212/(2.2f*kz);return{PW/2+wx*P,hor+(cy-wy)*P};}
// quad between depth k0 (near) and k1: (x,y) world pairs near-a near-b far-b far-a
static void quad(float k0,float k1,float ax,float ay,float bx,float by,float cx_,float cy_,float dx,float dy,int c){if(k1<=.7f)return;if(k0<.7f){float t=(.7f-k0)/(k1-k0);ax+=(dx-ax)*t;ay+=(dy-ay)*t;bx+=(cx_-bx)*t;by+=(cy_-by)*t;k0=.7f;}
  P2 q[4]={pr(k0,ax,ay),pr(k0,bx,by),pr(k1,cx_,cy_),pr(k1,dx,dy)};fill(q,4,c);}
static float cenx(int i){return N[i].X-cx-sl*(i-c0);}
static void ribbon(int i,int e,int br,int side){ // nodes i..e; br -1/0/+1; side = camera's branch
  int k=i-c0;dk=k;const Node&a=N[i],&b=N[e];float sa=0,sb=0;if(br){sa=br*sep[i-ML];sb=br*sep[e-ML];}float xa=cenx(i)+sa,xb=cenx(e)+sb,ya=a.Y,yb=b.Y;bool far_=k>28;int band=(i%6)<3||far_;
  float la=1e9,lb=1e9;if(br){la=-sa*br;lb=-sb*br;} // inner limit, distance from this road's centre towards the middle: sep
  auto strip=[&](float u0,float h0,float u1,float h1,float v0,float g0,float v1,float g1,int m){if(br){ // cut at the middle line
      auto cl=[&](float u,float l){return br>0?max(u,l):min(u,l);};float A=-sa,B=-sb;u0=cl(u0,A);u1=cl(u1,A);v0=cl(v0,B);v1=cl(v1,B);if(fabsf(u1-u0)<.01f&&fabsf(v1-v0)<.01f)return;}
    quad(k,e-c0,xa+u0,ya+h0,xa+u1,ya+h1,xb+v1,yb+g1,xb+v0,yb+g0,m);};
  for(int s=0;s<2;s++){float g=s?1:-1;for(int j=4;j>=0;j--){const Pt&p=a.s[s][j],&q=b.s[s][j];float d0=j?a.s[s][j-1].d:0,h0=j?a.s[s][j-1].h:0,e0=j?b.s[s][j-1].d:0,f0=j?b.s[s][j-1].h:0;int m=MAP[band?p.a:p.b];
      bool steep=fabsf(p.h-h0)>.8f*fabsf(p.d-d0)&&p.h>h0;if(steep&&!s){if(m==9||m==2)m=13;else if(m==10)m=14;}
      strip(g*(5.6f+d0),h0,g*(5.6f+p.d),p.h,g*(5.6f+e0),f0,g*(5.6f+q.d),q.h,m);}}
  strip(-5,0,5,0,-5,0,5,0,1);
  for(int g=-1;g<=1;g+=2){strip(g*5,0,g*5.6f,0,g*5,0,g*5.6f,0,band?3:2);if(k<50)strip(g*4.5f,0,g*4.7f,0,g*4.5f,0,g*4.7f,0,2);if(i%6<3&&k<28){float w=.13f;strip(g*1.667f-w,0,g*1.667f+w,0,g*1.667f-w,0,g*1.667f+w,0,2);}}}
static void portal(int i,int br){float x=cenx(i)+br*sep[i-ML],y=N[i].Y,k=i-c0;if(k<.8f)return;dk=k;auto Q=[&](float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,int c){P2 q[4]={pr(k,x+x0,y+y0),pr(k,x+x1,y+y1),pr(k,x+x2,y+y2),pr(k,x+x3,y+y3)};fill(q,4,c);};
  int R=st==2?10:st==4?9:11,T=st==0||st==1?7:14;float in=sep[i-ML]*-br;float xl=br<0?-70:in,xr=br<0?in:70;
  Q(xl,-2,xr,-2,xr,18,xl,13,R);Q(-24,13,24,13,13,24,-13,24,R);for(int q=0;q<5;q++){float a=-30+q*13;Q(a,-1,a+5,-1,a+9,11+q%2*5,a+6,12,T);}
  Q(-7.2f,0,7.2f,0,7.2f,5.6f,-7.2f,5.6f,2);Q(-7.2f,5.6f,7.2f,5.6f,4.2f,8.7f,-4.2f,8.7f,2);Q(-6.1f,0,6.1f,0,6.1f,5.2f,-6.1f,5.2f,15);Q(-6.1f,5.2f,6.1f,5.2f,3.5f,7.6f,-3.5f,7.6f,15);
  // a little of the inside: lit road and a row of lamps
  P2 r[4]={pr(k,x-5,y),pr(k,x+5,y),pr(k+7,x+5,y),pr(k+7,x-5,y)};fill(r,4,12);for(int q=1;q<5;q++)for(int g=-1;g<=1;g+=2){P2 a=pr(k+q*1.6f,x+g*4.6f,y+4.6f);float z=16/(k+q*1.6f);P2 l[4]={{a.x-z*.5f,a.y},{a.x+z*.5f,a.y},{a.x+z*.5f,a.y+z*.35f},{a.x-z*.5f,a.y+z*.35f}};fill(l,4,2);}}
struct Ob{int n,t;float u,h;int flip,br;};static vector<Ob> obs;static vector<vector<int>> at_;
// lay what has just been drawn over the picture; a pixel changes when most of its 3x3 samples are covered
static void lay(float k){if(bx1<0)return;
  for(int y=by0/SS;y<=by1/SS;y++)for(int x=bx0/SS;x<=bx1/SS;x++){int c[16],q[16],n=0,t=0;for(int j=0;j<SS;j++)for(int i=0;i<SS;i++){int a=(y*SS+j)*BW+x*SS+i,v=cb[a];cb[a]=-1;zb[a]=0;if(v>=0){t++;int m=0;while(m<n&&c[m]!=v)m++;if(m==n)c[n]=v,q[n++]=0;q[m]++;}}
    if(t*2<=SS*SS)continue;int b=0;for(int m=1;m<n;m++)if(q[m]>q[b])b=m;fb[y*PW+x]=1<<24|c[b];dep[y*PW+x]=k;}}
// suspension bridges: main cables sag from tower to tower and run down to the deck at each end, hangers every 8.8 m.  they follow the road
static vector<pair<int,int>> spans;
static float cable(const pair<int,int>&s,float i){float L=s.second-s.first,t0=s.first+(int)L/4,t1=s.second-(int)L/4;if(i<t0){float t=(i-s.first)/(t0-s.first);return 1.1f+15.4f*t*(.55f+.45f*t);}if(i>t1){float t=(s.second-i)/(s.second-t1);return 1.1f+15.4f*t*(.55f+.45f*t);}float t=2*(i-t0)/(t1-t0)-1;return 3.2f+13.3f*t*t;}
static void bridge(int b,int e){for(auto&s:spans)if(e>s.first&&b<s.second){setcam(v3(0,cy,0),0,0);place(v3(0,0,0));CY=hor;bx0=by0=1<<30;bx1=by1=-1;Mat C=T2(0xfcfcfc,0xfcfcfc),D=C;
    for(int i=max(b,s.first);i<min(e,s.second);i++){int j=i+1;float za=(i-c0)*2.2f,zb_=(j-c0)*2.2f;if(zb_<.5f)continue;float ya=N[i].Y+cable(s,i),yb=N[j].Y+cable(s,j);
      for(int g=-1;g<=1;g+=2){float xa=cenx(i)+g*7.1f,xb=cenx(j)+g*7.1f,w=.2f+.0013f*max(za,0.f);quad({xa,ya-w,za},{xb,yb-w,zb_},{xb,yb+w,zb_},{xa,ya+w,za},C);quad({xa-w,ya,za},{xa+w,ya,za},{xb+w,yb,zb_},{xb-w,yb,zb_},C);
        if((i-s.first)%4==0&&za>1&&cable(s,i)>2.f){float y0=N[i].Y+.7f,h=.1f+.0011f*za;quad({xa-h,y0,za},{xa+h,y0,za},{xa+h,ya,za},{xa-h,ya,za},D);quad({xa,y0,za-h},{xa,y0,za+h},{xa,ya,za+h},{xa,ya,za-h},D);}}}
    lay(b-c0);}}
// a roadside model: its own depth buffer at 3x3 samples a pixel, then laid over the picture (models are visited far to near)
static void model(const Ob&o,int side){float k=o.n-c0;if(k<-2)return;float x=cenx(o.n)+o.u;if(o.br){int b=o.u<0?-1:1;x+=b*sep[o.n-ML];}
  if(k>1.5f&&(fabsf(x)-objs[o.t].w)*212/(2.2f*k)>PW/2)return;
  CY=hor;setcam(v3(-x,cy-N[o.n].Y-o.h,-2.2f*k),0,0);place(v3(0,0,0));rl=0;BI=1;RK=k;MX=o.flip?-1:1;bx0=by0=1<<30;bx1=by1=-1;objs[o.t].f();MX=1;if(bx1<0)return;
  lay(k);}
static void frame(int c,int side){c0=c;sl=(N[c+8].X-N[c].X)/8;float S0=0;cx=N[c].X;if(side&&c>=ML){S0=side*sep[c-ML];cx+=S0;sl+=side*(sep[c-ML+8]-sep[c-ML])/8;}
  int g=(int)floorf((N[c+8].Y-N[c].Y)*128);int h=103+((g*18)>>8);hor=max(84,min(126,h));cy=N[c].Y+3;memset(fb,0,sizeof fb);for(auto&d:dep)d=1e9;
  int lim=fk?ML+96:n-1,far_=min(c+110,lim);
  // haze: level ground out to the horizon hides the join
  {int hy=(int)hor;int m=MAP[N[min(c+60,n-1)].s[1][4].a];if(m)for(int y=hy;y<PH;y++)for(int x=0;x<PW;x++)fb[y*PW+x]=m,dep[y*PW+x]=200;}
  if(fk&&far_>=lim){if(side)portal(lim,-side);portal(lim,side?side:-1);if(!side)portal(lim,1);}
  for(int i=far_;i>c-1;){int s=i-c>60?6:i-c>24?3:1;int b=i-s;if(s>1)b=(i-1)/3*3;if(s==6)b=(i-1)/6*6;b=max(b,c);if(fk&&i>ML&&b<ML)b=ML;if(b>=i)break;
    if(fk&&b>=ML){if(side){ribbon(b,i,-side,side);ribbon(b,i,side,side);}else{ribbon(b,i,-1,0);ribbon(b,i,1,0);}}else ribbon(b,i,0,0);bridge(b,i);
    for(int j=i-1;j>=b;j--)for(int q:at_[j])model(obs[q],side);i=b;}}

static float px3[32][3];
static float dif(const float*a,const float*b){float r=a[0]-b[0],g=a[1]-b[1],l=a[2]-b[2];return .30f*r*r+.59f*g*g+.20f*l*l;}
static unordered_map<int,u8> nearc;static u8 index_(int v){if(v<16)return v;auto it=nearc.find(v);if(it!=nearc.end())return it->second;float c[3]={(v>>16&255)/255.f,(v>>8&255)/255.f,(v&255)/255.f},b=1e9;int k=1;for(int i=17;i<32;i++){float d=dif(c,px3[i]);if(d<b)b=d,k=i;}return nearc[v]=k;}
static unsigned seen(int side){unsigned m=0;for(int b=0;b<16;b++){int k=3+b*5,i=c0+k;if(i>=n-1||(fk&&i>=ML&&!side)){m|=1u<<b;continue;}float x=cenx(i);if(side&&i>=ML)x+=side*sep[i-ML];int hid=0,tot=0;
    for(int l=-1;l<=1;l++)for(int h=0;h<2;h++){P2 p=pr(k,x+l*3.2f,N[i].Y+.4f+h*.6f);int X=(int)p.x,Y=(int)p.y;if(X<16||X>=PW-16||Y<0||Y>=PH)continue;tot++;hid+=dep[Y*PW+X]<k-3;}if(hid*2<=tot)m|=1u<<b;}return m;}
int main(int ac,char**av){st=atoi(av[1]);char nm[64];sprintf(nm,"gen/course%d.bin",st);FILE*f=fopen(nm,"rb");int hd[4];fread(hd,4,4,f);ML=hd[0];n=hd[1];fk=hd[2];N.resize(n);
  for(auto&q:N){fread(&q.X,4,2,f);for(int s=0;s<2;s++)for(int j=0;j<5;j++)fread(&q.s[s][j],16,1,f);}fread(sep,4,150,f);fclose(f);
  at_.resize(n+200);sprintf(nm,"gen/objs%d.bin",st);f=fopen(nm,"rb");Ob o;while(fread(&o,sizeof o,1,f)==1){at_[o.n].push_back(obs.size());obs.push_back(o);}fclose(f);
  sprintf(nm,"gen/spans%d.txt",st);f=fopen(nm,"r");{int a,b;while(f&&fscanf(f,"%d %d",&a,&b)==2)spans.push_back({a,b});}if(f)fclose(f);
  SS=3;rinit(PW,PH);CX=PW/2;F=212;auto draw=[&](int c,int s){frame(c,s);};
  u8 tp[8][48];f=fopen("gen/tpal.bin","rb");fread(tp,1,sizeof tp,f);fclose(f);for(int i=0;i<16;i++)for(int k=0;k<3;k++)px3[i][k]=tp[st][i*3+k]/7.f;
  int tr=fk?ML:ML+36,b=fk?90:0;
  // model palette: the ground colours that models stand against, then the best 11 or so for the models themselves
  map<int,double> hist;double gr[16]={0};for(int c=0;c<tr;c+=9){draw(c,0);for(int ty=0;ty<28;ty++)for(int tx=0;tx<PW/8;tx++){int m=0,g[16]={0};for(int i=0;i<64;i++){int v=fb[(ty*8+i/8)*PW+tx*8+i%8];if(v>>24)m++;else g[v]++;}if(m)for(int i=1;i<16;i++)gr[i]+=g[i];for(int i=0;i<64&&m;i++){int v=fb[(ty*8+i/8)*PW+tx*8+i%8];if(v>>24)hist[v]++;}}}
  vector<array<float,3>> pc;for(int q=0;q<NG;q++){int b=max_element(gr+1,gr+16)-gr;gr[b]=0;pc.push_back({px3[b][0],px3[b][1],px3[b][2]});}
  {vector<array<float,3>> x;vector<double> w;for(auto&h:hist){x.push_back({(h.first>>16&255)/255.f,(h.first>>8&255)/255.f,(h.first&255)/255.f});w.push_back(pow(h.second,.6));}
   auto snap=[](array<float,3> a){for(auto&v:a)v=roundf(v*7)/7;return a;};int fixedn=pc.size();
   while(pc.size()<15){double be=-1;int bi=0;for(size_t i=0;i<x.size();i++){float d=1e9;for(auto&p:pc)d=min(d,dif(x[i].data(),p.data()));if(d*w[i]>be)be=d*w[i],bi=i;}pc.push_back(snap(x[bi]));}
   for(int it=0;it<30;it++){vector<array<double,4>> s(15,{0,0,0,0});for(size_t i=0;i<x.size();i++){int k=0;for(int p=1;p<15;p++)if(dif(x[i].data(),pc[p].data())<dif(x[i].data(),pc[k].data()))k=p;for(int q=0;q<3;q++)s[k][q]+=x[i][q]*w[i];s[k][3]+=w[i];}
     for(int p=fixedn;p<15;p++)if(s[p][3]>0){array<float,3> a={(float)(s[p][0]/s[p][3]),(float)(s[p][1]/s[p][3]),(float)(s[p][2]/s[p][3])};a=snap(a);bool dup=false;for(int q=0;q<15;q++)if(q!=p&&dif(a.data(),pc[q].data())<1e-6)dup=true;if(!dup)pc[p]=a;}}}
  sprintf(nm,"gen/opal%d.bin",st);f=fopen(nm,"wb");for(int k=0;k<3;k++)fputc(0,f);for(int p=0;p<15;p++)for(int k=0;k<3;k++){px3[17+p][k]=pc[p][k];fputc((int)roundf(pc[p][k]*7),f);}fclose(f);
  sprintf(nm,"gen/t%d.idx",st);f=fopen(nm,"wb");sprintf(nm,"gen/v%d.bin",st);FILE*g=fopen(nm,"wb");static u8 ob[PW*PH];
  auto out=[&](int c,int s){draw(c,s);for(int i=0;i<PW*PH;i++)ob[i]=index_(fb[i]);fwrite(ob,1,sizeof ob,f);unsigned m=seen(s);fwrite(&m,4,1,g);};
  int step=ac>2?atoi(av[2]):1;for(int c=0;c<tr;c+=step)out(c,0);for(int s=-1;s<=1&&b;s+=2)for(int c=0;c<b;c+=step)out(ML+c,s);fclose(f);fclose(g);
  sprintf(nm,"gen/t%d.txt",st);f=fopen(nm,"w");fprintf(f,"%d %d\n",tr,b);fclose(f);printf("stage %d: %d + 2x%d steps, %zu models\n",st,tr,b,obs.size());}
