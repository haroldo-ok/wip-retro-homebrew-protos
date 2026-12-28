// supersampling polygon renderer for the build host.  RGB output with coverage.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <functional>
#include <array>
using namespace std;
struct V{float x,y,z;};
static V v3(float x,float y,float z){return{x,y,z};}
static V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
static V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
static V operator*(V a,float k){return{a.x*k,a.y*k,a.z*k};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V norm(V a){float l=sqrtf(dot(a,a));return l<1e-9f?a:a*(1/l);}
static float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
typedef unsigned char u8;
// material: plain colour, or a ramp of exact palette colours (cars) from dark to light
struct Mat{float r,g,b;int ramp;float gloss,glow;};
static Mat C(int hex,float gloss=0,float glow=0){return{(hex>>16&255)/255.f,(hex>>8&255)/255.f,(hex&255)/255.f,-1,gloss,glow};}
static Mat RAMP(int id){Mat m={0,0,0,id,0,0};return m;}
static vector<array<int,2>> tones; // {dark, light}: materials of the stream models
static vector<vector<int>> ramps; // each: list of 0xRRGGBB
static int W,H,SS=4,BW,BH;static vector<float> zb;static vector<int> cb;   // cb: -1 empty
static float CX,CY,F;static V cam;static float ch_=1,sh_=0,cp_=1,sp_=0;
static V LIGHT=norm(v3(-.45f,.62f,-.72f));static float AMB=.48f;static V SHC={.86f,.9f,1.12f};static V SUNC={1.08f,1.03f,.94f};
static float fogA=0;static V fogC={1,1,1};
static void rinit(int w,int h){W=w;H=h;BW=w*SS;BH=h*SS;zb.assign(BW*BH,0);cb.assign(BW*BH,-1);}
static void setcam(V p,float head,float pitch){cam=p;ch_=cosf(head);sh_=sinf(head);cp_=cosf(pitch);sp_=sinf(pitch);}
static V toview(V a){a=a-cam;float x=a.x*ch_-a.z*sh_,z=a.x*sh_+a.z*ch_;float y=a.y*cp_-z*sp_;z=z*cp_+a.y*sp_;return{x,y,z};}
static int pack(float r,float g,float b){auto q=[](float v){int i=(int)lrintf(v*255);return i<0?0:i>255?255:i;};return q(r)<<16|q(g)<<8|q(b);}
static int shade(const Mat&m,V n,V p){V vd=norm(cam-p);if(dot(n,vd)<0)n=n*-1;float d=dot(n,LIGHT);
  if(m.ramp>=1000)return tones[m.ramp-1000][dot(n,LIGHT)>.45f];
  if(m.ramp>=0){auto&R=ramps[m.ramp];float s=d*.5f+.5f;V h=norm(LIGHT+vd);float sp=powf(max(0.f,dot(n,h)),18);s=clampf(s*.95f+sp*.35f,0,.999f);return R[(int)(s*R.size())];}
  float l=max(0.f,d);float k=AMB+(1-AMB)*l;V c={m.r*(AMB*SHC.x*(1-l*.6f)+(k-AMB*(1-l*.6f))*SUNC.x),m.g*(AMB*SHC.y*(1-l*.6f)+(k-AMB*(1-l*.6f))*SUNC.y),m.b*(AMB*SHC.z*(1-l*.6f)+(k-AMB*(1-l*.6f))*SUNC.z)};
  c=c*1.22f;if(m.gloss>0){V h=norm(LIGHT+vd);float s=powf(max(0.f,dot(n,h)),24)*m.gloss;c=c+v3(s,s,s);}
  if(m.glow>0)c={c.x*(1-m.glow)+m.r*m.glow,c.y*(1-m.glow)+m.g*m.glow,c.z*(1-m.glow)+m.b*m.glow};
  if(fogA>0){float dist=sqrtf(dot(cam-p,cam-p));float f=1-expf(-dist*fogA);c=c*(1-f)+fogC*f;}
  return pack(c.x,c.y,c.z);}
static function<int(int,int,int)> post; // optional per-sample hook(x,y,col)
static int bx0=1<<30,bx1=-1,by0=1<<30,by1=-1;   // what has been touched
static void tri(V a,V b,V c,int col,float bias){ // view space, z>0
  float X[3]={(CX+F*a.x/a.z)*SS,(CX+F*b.x/b.z)*SS,(CX+F*c.x/c.z)*SS},Y[3]={(CY-F*a.y/a.z)*SS,(CY-F*b.y/b.z)*SS,(CY-F*c.y/c.z)*SS},Z[3]={1/a.z,1/b.z,1/c.z};
  float ar=(X[1]-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(Y[1]-Y[0]);if(fabsf(ar)<1e-7f)return;float ia=1/ar;
  int y0=max(0,(int)ceilf(min(Y[0],min(Y[1],Y[2]))-.5f)),y1=min(BH-1,(int)floorf(max(Y[0],max(Y[1],Y[2]))-.5f));
  int x0=max(0,(int)ceilf(min(X[0],min(X[1],X[2]))-.5f)),x1=min(BW-1,(int)floorf(max(X[0],max(X[1],X[2]))-.5f));
  if(x0>x1||y0>y1)return;bx0=min(bx0,x0);bx1=max(bx1,x1);by0=min(by0,y0);by1=max(by1,y1);
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float px=x+.5f,py=y+.5f;
    float v=((px-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(py-Y[0]))*ia,w=((X[1]-X[0])*(py-Y[0])-(px-X[0])*(Y[1]-Y[0]))*ia,u=1-v-w;
    if(u<-1e-4f||v<-1e-4f||w<-1e-4f)continue;float iz=(u*Z[0]+v*Z[1]+w*Z[2])*bias;int i=y*BW+x;if(iz>zb[i]){zb[i]=iz;cb[i]=col;}}}
static void polyc(const V*w,int n,int col,float bias=1){V a[16],b[20];int k=0;for(int i=0;i<n;i++)a[i]=toview(w[i]);const float N=.25f;
  for(int i=0;i<n;i++){V p=a[i],q=a[(i+1)%n];if(p.z>=N)b[k++]=p;if((p.z>=N)!=(q.z>=N)){float t=(N-p.z)/(q.z-p.z);b[k++]=p+(q-p)*t;}}
  for(int i=2;i<k;i++)tri(b[0],b[i-1],b[i],col,bias);}
// ---- model space: origin, yaw, roll, scale
static V O={0,0,0};static float oc=1,os=0,rl=0,osc=1;static float BI=1;
static float MX=1;   // -1: mirrored model
static V M(V p){p=p*osc;p.x*=MX;float c=cosf(rl),s=sinf(rl);V q={p.x*c-p.y*s,p.x*s+p.y*c,p.z};return{O.x+q.x*oc+q.z*os,O.y+q.y,O.z-q.x*os+q.z*oc};}
static void place(V o,float yaw=0,float sc=1){O=o;oc=cosf(yaw);os=sinf(yaw);osc=sc;}
static void poly(vector<V> p,const Mat&m){for(auto&q:p)q=M(q);V n=v3(0,0,0);int k=p.size();V ce=v3(0,0,0);for(int i=0;i<k;i++){V a=p[i],b=p[(i+1)%k];n.x+=(a.y-b.y)*(a.z+b.z);n.y+=(a.z-b.z)*(a.x+b.x);n.z+=(a.x-b.x)*(a.y+b.y);ce=ce+a*(1.f/k);}
  polyc(p.data(),k,shade(m,norm(n),ce),BI);}
static void quad(V a,V b,V c,V d,const Mat&m){poly({a,b,c,d},m);}
static void box(float x0,float x1,float y0,float y1,float z0,float z1,const Mat&m){V a={x0,y0,z0},b={x1,y0,z0},c={x1,y1,z0},d={x0,y1,z0},e={x0,y0,z1},f={x1,y0,z1},g={x1,y1,z1},h={x0,y1,z1};
  quad(a,b,c,d,m);quad(b,f,g,c,m);quad(f,e,h,g,m);quad(e,a,d,h,m);quad(d,c,g,h,m);}
// tapered block with bevelled vertical edges
static void blk(float w0,float z0,float z1,float y0,float w1,float z2,float z3,float y1,const Mat&m,const Mat*top=0,float bev=0){
  auto ring=[&](float w,float za,float zb_,float y){vector<V> r;float b=bev;if(b<=0)return vector<V>{{-w,y,za},{w,y,za},{w,y,zb_},{-w,y,zb_}};
    return vector<V>{{-w+b,y,za},{w-b,y,za},{w-b*.3f,y,za+b*.3f},{w,y,za+b},{w,y,zb_-b},{w-b*.3f,y,zb_-b*.3f},{w-b,y,zb_},{-w+b,y,zb_},{-w+b*.3f,y,zb_-b*.3f},{-w,y,zb_-b},{-w,y,za+b},{-w+b*.3f,y,za+b*.3f}};};
  auto A=ring(w0,z0,z1,y0),B=ring(w1,z2,z3,y1);int n=A.size();for(int i=0;i<n;i++)quad(A[i],A[(i+1)%n],B[(i+1)%n],B[i],m);poly(B,top?*top:m);}
static void pan(float x0,float x1,float y0,float y1,float z,const Mat&m,float dz=0){float o=BI;BI=1.012f*o;poly({{x0,y0,z},{x1,y0,z},{x1,y1,z+dz},{x0,y1,z+dz}},m);BI=o;}
static void cyl(float r0,float y0,float r1,float y1,int n,const Mat&m,bool cap=true,float ex=1){vector<V> t;for(int i=0;i<n;i++){float a=6.2832f*i/n,b=6.2832f*(i+1)/n;
  quad({r0*cosf(a),y0,r0*ex*sinf(a)},{r0*cosf(b),y0,r0*ex*sinf(b)},{r1*cosf(b),y1,r1*ex*sinf(b)},{r1*cosf(a),y1,r1*ex*sinf(a)},m);t.push_back({r1*cosf(a),y1,r1*ex*sinf(a)});}if(cap&&r1>0)poly(t,m);}
static void at(float x,float y,float z,function<void()> f){V o=O;O=M(v3(x,y,z));f();O=o;}
static float sink=0;
static void blob(float r,float h,int n,int k,const Mat&m,float rough=0,unsigned seed=1){ // faceted ball / rock, base at y=0..h
  auto rn=[&](int i,int j){unsigned x=(i%n)*374761393u+j*668265263u+seed*2654435761u;x=(x^x>>13)*1274126177u;return ((x^x>>16)&1023)/1023.f-.5f;};
  auto P=[&](int i,int j){float t=3.1416f*j/k;float R=sinf(t)*r*(1+rough*rn(i,j)),y=(1-cosf(t))*.5f*h*(1+(j<k&&j>0?rough*.5f*rn(i,j+7):0));float a=6.2832f*(i+.5f*(j&1))/n;return v3(R*cosf(a),max(y-sink,0.f)+(sink>0?0:0),R*sinf(a));};
  for(int j=0;j<k;j++)for(int i=0;i<n;i++){V a=P(i,j),b=P(i+1,j),c=P(i+1,j+1),d=P(i,j+1);if(j==0)poly({a,c,d},m);else if(j==k-1)poly({a,b,c},m);else{poly({a,b,c},m);poly({a,c,d},m);}}}
static vector<unsigned> down(int transparentMode,bool major){ // -> 0xAARRGGBB per pixel
  vector<unsigned> o(W*H);for(int y=0;y<H;y++)for(int x=0;x<W;x++){int n=0;float r=0,g=0,b=0;int c[64],k=0;for(int j=0;j<SS;j++)for(int i=0;i<SS;i++){int v=cb[(y*SS+j)*BW+x*SS+i];if(v>=0){n++;r+=v>>16&255;g+=v>>8&255;b+=v&255;c[k++]=v;}}
    if(n*2<SS*SS+(transparentMode?0:0)||!n){o[y*W+x]=0;continue;}
    if(major){int best=0,bv=c[0];for(int i=0;i<k;i++){int q=0;for(int j=0;j<k;j++)q+=c[j]==c[i];if(q>best)best=q,bv=c[i];}o[y*W+x]=0xFF000000u|bv;}
    else o[y*W+x]=0xFF000000u|(int)(r/n+.5f)<<16|(int)(g/n+.5f)<<8|(int)(b/n+.5f);}
  return o;}
