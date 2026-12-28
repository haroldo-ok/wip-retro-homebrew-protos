// tiny flat-shaded z-buffer polygon renderer
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <map>
#include <unordered_map>
using namespace std;
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
struct V{float x,y,z;};
static inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
static inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
static inline V operator*(V a,float k){return{a.x*k,a.y*k,a.z*k};}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static inline float len(V a){return sqrtf(dot(a,a));}
static inline V norm(V a){float l=len(a);return l>1e-9?a*(1/l):V{0,1,0};}
struct Col{float r,g,b;};            // 0..3 per channel
struct Tri{V a,b,c;Col col;bool emis;float s;int hid;};
static int g_part=0; /* 32X bake: convex-part tag */
struct Cam{V p,r,u,f;float foc,cx,cy;};
struct Pal{int n;int c[16][3];int first;
 int nearest(Col k)const{float bd=1e9;int bi=first;for(int i=first;i<n;i++){float dr=c[i][0]-k.r,dg=c[i][1]-k.g,db=c[i][2]-k.b;
   float d=dr*dr*3+dg*dg*4+db*db*2;if(d<bd){bd=d;bi=i;}}return bi;}
 float d2(int i,int j)const{float a=c[i][0]-c[j][0],b=c[i][1]-c[j][1],d=c[i][2]-c[j][2];return a*a*3+b*b*4+d*d*2;}
 u8 sms(int i)const{return i<n?(c[i][0]|c[i][1]<<2|c[i][2]<<4):0;}};
struct FB{int w,h;vector<float>z;vector<u8>c;FB(int W,int H):w(W),h(H),z(W*H),c(W*H){}};
static void rtri(FB&f,V*s,u8 col){ // s: x,y pixels; z=1/depth
 float ar=(s[1].x-s[0].x)*(s[2].y-s[0].y)-(s[2].x-s[0].x)*(s[1].y-s[0].y);if(fabsf(ar)<1e-6)return;
 float mny=min(s[0].y,min(s[1].y,s[2].y)),mxy=max(s[0].y,max(s[1].y,s[2].y));
 int y0=max(0,(int)ceilf(mny-.5f)),y1=min(f.h-1,(int)floorf(mxy-.5f));
 float dzx=((s[1].z-s[0].z)*(s[2].y-s[0].y)-(s[2].z-s[0].z)*(s[1].y-s[0].y))/ar;
 float dzy=((s[2].z-s[0].z)*(s[1].x-s[0].x)-(s[1].z-s[0].z)*(s[2].x-s[0].x))/ar;
 for(int y=y0;y<=y1;y++){float py=y+.5f,xl=1e9,xr=-1e9;
  for(int e=0;e<3;e++){V a=s[e],b=s[(e+1)%3];if((a.y<=py)!=(b.y<=py)){float x=a.x+(py-a.y)*(b.x-a.x)/(b.y-a.y);xl=min(xl,x);xr=max(xr,x);}}
  int x0=max(0,(int)ceilf(xl-.5f)),x1=min(f.w-1,(int)ceilf(xr-.5f)-1);
  float z=s[0].z+(x0+.5f-s[0].x)*dzx+(py-s[0].y)*dzy;
  for(int x=x0,i=y*f.w+x0;x<=x1;x++,i++,z+=dzx)if(z>f.z[i]){f.z[i]=z;f.c[i]=col;}}}
static void draw(FB&f,const Cam&k,V a,V b,V c,u8 col){
 V in[3]={a,b,c},cv[3];for(int i=0;i<3;i++){V d=in[i]-k.p;cv[i]={dot(d,k.r),dot(d,k.u),dot(d,k.f)};}
 const float N=.8f;V out[5];int n=0;for(int i=0;i<3;i++){V p=cv[i],q=cv[(i+1)%3];if(p.z>=N)out[n++]=p;
  if((p.z>=N)!=(q.z>=N)){float t=(N-p.z)/(q.z-p.z);out[n++]=p+(q-p)*t;}}
 if(n<3)return;for(int i=0;i<n;i++){float iz=1/out[i].z;out[i]={k.cx+out[i].x*k.foc*iz,k.cy-out[i].y*k.foc*iz,iz};}
 for(int i=2;i<n;i++){V t[3]={out[0],out[i-1],out[i]};rtri(f,t,col);}}
static void ppm(const char*fn,const u8*px,int w,int h,const Pal&p){FILE*o=fopen(fn,"wb");fprintf(o,"P6\n%d %d\n255\n",w,h);
 for(int i=0;i<w*h;i++)for(int k=0;k<3;k++)fputc(p.c[px[i]][k]*85,o);fclose(o);}
struct Rng{u32 s;float f(){s=s*1664525u+1013904223u;return (s>>8)/16777216.f;}float r(float a,float b){return a+(b-a)*f();}int i(int n){return (int)(f()*n);}};
static void planar(const u8*t,u8*o){for(int y=0;y<8;y++)for(int p=0;p<4;p++){u8 b=0;for(int x=0;x<8;x++)if(t[y*8+x]>>p&1)b|=0x80>>x;o[y*4+p]=b;}}
struct Mesh{vector<Tri>t;
 void tri(V a,V b,V c,Col k,bool e=false,float s=0){t.push_back({a,b,c,k,e,s,0});}
 void quad(V a,V b,V c,V d,Col k,bool e=false,float s=0){tri(a,b,c,k,e,s);tri(a,c,d,k,e,s);}
 // hexahedron from 8 corners: 0-3 one face loop, 4-7 opposite
 void hex(const V*v,Col k,bool e=false,float s=0){static const int F[6][4]={{0,1,2,3},{4,5,6,7},{0,1,5,4},{1,2,6,5},{2,3,7,6},{3,0,4,7}};
  size_t z=t.size();for(auto&q:F)quad(v[q[0]],v[q[1]],v[q[2]],v[q[3]],k,e,s);++g_part;for(;z<t.size();z++)t[z].hid=g_part;}};
