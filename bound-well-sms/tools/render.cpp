// BOUNDWELL level pre-renderer: 3D polygon rooms -> chase-cam views -> compact SMS tile streams
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <string>
using namespace std;
typedef uint8_t u8; typedef uint64_t u64;
const int W=256,H=176,CW=32,CH=22;
const float F=140,HZ=48,D=120;
int GN=12, CAP=148; const int NMASK=2032; int TH3=7;
struct V{float x,y,z;};
struct Plat{int cx,cz,hs,top;};
struct Geom{vector<Plat> arm; int centre_hs,centre_top; int door_u,door_y,door_hw,door_h;};
Geom G[]={
 {{{60,20,23,22},{84,76,21,48},{28,92,20,76},{36,46,16,104}},0,0, 28,84,20,46},
 {{{72,72,20,24},{0,92,19,56},{52,40,15,84},{100,30,17,108}},24,30, -30,112,20,46},
 {{{34,98,18,20},{98,98,20,46},{60,60,15,74},{0,66,19,98}},0,0, 0,102,20,46},
 {{{0,42,15,26},{56,86,17,52},{104,42,16,80},{62,8,14,108}},0,0, -42,88,18,46},
};
const int NG=4; const float CAMY[2]={98,170};
u8 fb[H][W]; float zb[H][W];
struct Cam{float x,y,z,s,c;} cam; float gHZ=HZ,gF=F;
V xf(V p){float dx=p.x-cam.x,dz=p.z-cam.z;return {dx*cam.c-dz*cam.s, p.y-cam.y, dx*cam.s+dz*cam.c};}
void clearfb(){memset(fb,0,sizeof fb);for(auto&r:zb)for(float&z:r)z=0;}
// zb stores 1/z ; (*pat) lets the floor be a checker
void poly(vector<V> p,int col,int checker=0){
 vector<V> a; for(auto&v:p)a.push_back(xf(v));
 vector<V> b; const float N=6; int n=a.size();
 for(int i=0;i<n;i++){V u=a[i],v=a[(i+1)%n]; bool iu=u.z>=N,iv=v.z>=N; if(iu)b.push_back(u);
  if(iu!=iv){float t=(N-u.z)/(v.z-u.z);b.push_back({u.x+(v.x-u.x)*t,u.y+(v.y-u.y)*t,N});}}
 if(b.size()<3)return; n=b.size();
 // plane in view space -> 1/z linear in screen
 V e1={b[1].x-b[0].x,b[1].y-b[0].y,b[1].z-b[0].z},e2={b[2].x-b[0].x,b[2].y-b[0].y,b[2].z-b[0].z};
 V nn={e1.y*e2.z-e1.z*e2.y,e1.z*e2.x-e1.x*e2.z,e1.x*e2.y-e1.y*e2.x}; float d=nn.x*b[0].x+nn.y*b[0].y+nn.z*b[0].z;
 if(fabs(d)<1e-6)return;
 vector<float> sx(n),sy(n); float y0=1e9,y1=-1e9;
 for(int i=0;i<n;i++){sx[i]=128+gF*b[i].x/b[i].z; sy[i]=gHZ-gF*b[i].y/b[i].z; y0=min(y0,sy[i]);y1=max(y1,sy[i]);}
 int iy0=max(0,(int)ceil(y0-.5f)),iy1=min(H-1,(int)ceil(y1-.5f)-1);
 for(int y=iy0;y<=iy1;y++){float yc=y+.5f,xl=1e9,xr=-1e9;
  for(int i=0;i<n;i++){int j=(i+1)%n; float ya=sy[i],yb=sy[j]; if((ya<=yc)!=(yb<=yc)){float x=sx[i]+(yc-ya)*(sx[j]-sx[i])/(yb-ya);xl=min(xl,x);xr=max(xr,x);}}
  if(xl>xr)continue; int x0=max(0,(int)ceil(xl-.5f)),x1=min(W-1,(int)ceil(xr-.5f)-1);
  for(int x=x0;x<=x1;x++){float rx=(x+.5f-128)/gF,ry=(gHZ-yc)/gF; float iz=(nn.x*rx+nn.y*ry+nn.z)/d;
   if(iz<=zb[y][x])continue; zb[y][x]=iz; int c=col;
   if(checker){float z=1/iz,vx=rx*z; float wx=cam.x+vx*cam.c+z*cam.s, wz=cam.z-vx*cam.s+z*cam.c;
     int i=(int)floor((wx+128)/85.34f),j=(int)floor((wz+128)/85.34f); c=((i+j)&1)?0:15;}
   fb[y][x]=c;}}
}
V rot(V p,int q){while(q--){float t=p.x;p.x=p.z;p.z=-t;}return p;}
void box(float x0,float x1,float y0,float y1,float z0,float z1,int top,int sx,int sz,int bot){
 if(cam.y>y1)poly({{x0,y1,z0},{x1,y1,z0},{x1,y1,z1},{x0,y1,z1}},top);
 if(cam.y<y0)poly({{x0,y0,z0},{x1,y0,z0},{x1,y0,z1},{x0,y0,z1}},bot);
 if(cam.x<x0)poly({{x0,y0,z0},{x0,y1,z0},{x0,y1,z1},{x0,y0,z1}},sx);
 if(cam.x>x1)poly({{x1,y0,z0},{x1,y1,z0},{x1,y1,z1},{x1,y0,z1}},sx);
 if(cam.z<z0)poly({{x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0}},sz);
 if(cam.z>z1)poly({{x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}},sz);
}
void room(const Geom&g,bool cull,bool plats=true){
 poly({{-128,0,-128},{128,0,-128},{128,0,128},{-128,0,128}},15,1);
 for(int q=0;q<4;q++){V nrm=rot({0,0,1},q); if(cam.x*nrm.x+cam.z*nrm.z>=127)continue;
  auto Q=[&](float u0,float u1,float y0,float y1,float w,int col){poly({rot({u0,y0,w},q),rot({u1,y0,w},q),rot({u1,y1,w},q),rot({u0,y1,w},q)},col);};
  Q(-128,128,0,226,128,1+q);
  Q(-128,128,226,400,128,0);
  float u=g.door_u,w=g.door_hw; 
  Q(u-w,u+w,g.door_y,g.door_y+g.door_h,127.4,5+q);}
 if(!plats)return;
 for(int q=0;q<4;q++)for(auto&p:g.arm){V c=rot({(float)p.cx,0,(float)p.cz},q);
  if(cull&&xf(c).z<D-44)continue; float h=p.hs;
  box(c.x-h,c.x+h,p.top-9,p.top,c.z-h,c.z+h,9+q,13,14,0);}
 if(g.centre_hs){if(!(cull&&xf({0,0,0}).z<D-44)){float h=g.centre_hs;box(-h,h,g.centre_top-9,g.centre_top,-h,h,15,13,14,0);}}
}
// ---- encoding
struct Cell{u8 kind,c0,c1,c2; u64 m0,m1; u8 hv;}; // kind 0 solid(c0) 1 two-col(m0 set=c1) 2 three-col
struct View{vector<Cell> c; vector<u8> pre; int cap;};
u64 hflip(u64 m){m=((m>>1)&0x5555555555555555ull)|((m&0x5555555555555555ull)<<1);m=((m>>2)&0x3333333333333333ull)|((m&0x3333333333333333ull)<<2);return((m>>4)&0x0f0f0f0f0f0f0f0full)|((m&0x0f0f0f0f0f0f0f0full)<<4);}
u64 vflip(u64 m){return __builtin_bswap64(m);}
u64 flip(u64 m,int hv){if(hv&1)m=hflip(m);if(hv&2)m=vflip(m);return m;}
void canon(Cell&c){ // bit7 of byte0(row0) .. rows little-endian bytes
 u64 best=~0ull;int bh=0,bi=0; for(int i=0;i<2;i++)for(int h=0;h<4;h++){u64 m=flip(i?~c.m0:c.m0,h);if(m<best){best=m;bh=h;bi=i;}}
 c.m0=best;c.hv=bh;if(bi)swap(c.c0,c.c1);}
void grab(View&v){v.c.resize(CW*CH);
 for(int cy=0;cy<CH;cy++)for(int cx=0;cx<CW;cx++){Cell&c=v.c[cy*CW+cx];memset(&c,0,sizeof c);int h[16]={0};
  for(int y=0;y<8;y++)for(int x=0;x<8;x++)h[fb[cy*8+y][cx*8+x]]++;
  int o[16];for(int i=0;i<16;i++)o[i]=i;stable_sort(o,o+16,[&](int a,int b){return h[a]>h[b];});
  int n=0;while(n<16&&h[o[n]]>0)n++; while(n>1&&h[o[n-1]]<=(n>2?TH3:1))n--; if(n>3)n=3;
  c.kind=n-1;c.c0=o[0];c.c1=n>1?o[1]:0;c.c2=n>2?o[2]:0; if(n==1)continue;
  for(int y=0;y<8;y++)for(int x=0;x<8;x++){int p=fb[cy*8+y][cx*8+x];u64 b=1ull<<(y*8+7-x);
   int k=-1;for(int i=0;i<n;i++)if(o[i]==p)k=i;
   if(k<0){ // adopt neighbour colour
     for(int d=1;d<8&&k<0;d++)for(int s=-1;s<=1&&k<0;s+=2){int xx=x+d*s;if(xx>=0&&xx<8)for(int i=0;i<n;i++)if(o[i]==fb[cy*8+y][cx*8+xx])k=i;} if(k<0)k=0;}
   if(k==1)c.m0|=b; if(k==2)c.m1|=b;}
  if(n==2){if(!c.m0||!~c.m0){c.kind=0;if(c.m0)c.c0=c.c1;}else canon(c);}
 }}
unordered_map<u64,int> hist; vector<u64> dict; unordered_map<u64,pair<int,int>> best; // mask-> id, hv|inv<<2
double err=0;long cells2=0;
pair<int,int> lookup(u64 m){auto it=best.find(m);if(it!=best.end())return it->second;int bd=99;pair<int,int>r;
 for(int f=0;f<8;f++){u64 t=flip(f&4?~m:m,f&3);for(int i=0;i<(int)dict.size();i++){int d=__builtin_popcountll(t^dict[i]);if(d<bd){bd=d;r={i,f};}}}
 return best[m]=r;}
struct Enc{int id,c0,c1,hv;};
vector<u8> encode(View&v,int&uniq,int&n3,u8*recon){
 int nc=v.c.size();
 for(auto&c:v.c)if(c.kind==1){auto r=lookup(c.m0);u64 m=dict[r.first];err+=__builtin_popcountll(flip(r.second&4?~c.m0:c.m0,r.second&3)^m);cells2++;
   c.m0=m;c.hv^=r.second&3;if(r.second&4)swap(c.c0,c.c1);}
 auto key=[](const Cell&c){return c.kind==1?string((char*)&c.m0,8)+char(c.c0)+char(c.c1):string((char*)&c.m0,8)+string((char*)&c.m1,8)+char(c.c0)+char(c.c1)+char(c.c2);};
 for(;;){map<string,int> cnt;for(auto&c:v.c)if(c.kind)cnt[key(c)]++; uniq=cnt.size(); if(uniq<=v.cap)break;
  // over budget: replace the tile whose nearest stand-in (another tile in this view, or a solid) costs fewest pixels
  struct T{Cell c;int n;string k;};vector<T> ts;{map<string,int> seen;for(auto&c:v.c)if(c.kind){string k=key(c);if(seen.emplace(k,1).second)ts.push_back({c,cnt[k],k});}}
  int bc=1<<30,bi=-1,bj=-1,bf=0;
  for(int i=0;i<(int)ts.size();i++){Cell&c=ts[i].c;int a=__builtin_popcountll(c.m0),n=ts[i].n;
   int sc=(c.kind==1?min(a,64-a):__builtin_popcountll(c.m0|c.m1))*n;if(sc<bc){bc=sc;bi=i;bj=-1;}
   if(c.kind==1)for(int j=0;j<(int)ts.size();j++)if(j!=i&&ts[j].c.kind==1){Cell&d=ts[j].c;bool same=d.c0==c.c0&&d.c1==c.c1,inv=d.c0==c.c1&&d.c1==c.c0;if(!same&&!inv)continue;
     for(int f=0;f<4;f++){int e=__builtin_popcountll(flip(inv?~d.m0:d.m0,f)^c.m0)*n;if(e<bc){bc=e;bi=i;bj=j;bf=f;}}}}
  string k=ts[bi].k;for(auto&c:v.c)if(c.kind&&key(c)==k){if(bj<0){int a=__builtin_popcountll(c.m0);if(c.kind==1&&a>32)c.c0=c.c1;c.kind=0;}
    else{int hv=c.hv^bf;c=ts[bj].c;c.hv=hv;}}}
 vector<u8> o=v.pre;map<string,int> idx;n3=0;int lastc=0;
 for(int r=0;r<nc/CW;r++)for(int x=0;x<CW;){Cell&c=v.c[r*CW+x];
  if(!c.kind){int n=1;while(x+n<CW&&!v.c[r*CW+x+n].kind&&v.c[r*CW+x+n].c0==c.c0)n++;x+=n;if(n<8)o.push_back(c.c0<<3|n);else{o.push_back(c.c0<<3);o.push_back(n);}continue;}
  string k=key(c);auto it=idx.find(k);int hv=c.kind==1?c.hv:0;
  if(it!=idx.end()){o.push_back(0xE0|hv);o.push_back(it->second);}
  else{int n=idx.size();idx[k]=n;
   if(c.kind==1){int id=lower_bound(dict.begin(),dict.end(),c.m0)-dict.begin();int cb=c.c1<<4|c.c0;bool same=cb==lastc;lastc=cb;o.push_back(0x80|hv<<4|(same?8:0)|id>>8);o.push_back(id&255);if(!same)o.push_back(cb);}
   else{n3++;o.push_back(0xC0);o.push_back(c.c0<<4|(c.c0^c.c1));o.push_back(c.c0^c.c2);for(int y=0;y<8;y++){o.push_back(c.m0>>(8*y));o.push_back(c.m1>>(8*y));}}}
  x++;}
 o.push_back(0xFF);
 if(recon)for(int i=0;i<nc;i++){Cell&c=v.c[i];u64 a=flip(c.m0,c.kind==1?c.hv:0);for(int y=0;y<8;y++)for(int x=0;x<8;x++){u64 b=1ull<<(y*8+7-x);
   recon[(i/CW*8+y)*W+i%CW*8+x]=!c.kind?c.c0:(a&b)?c.c1:(c.kind==2&&(c.m1&b))?c.c2:c.c0;}}
 return o;}
void setcam(float px,float pz,float a,float y){cam.s=sin(a);cam.c=cos(a);cam.x=px-D*cam.s;cam.z=pz-D*cam.c;cam.y=y;}
#include "title.h"
// ---- occluders: silhouettes of platforms that can stand between the camera and the craft
int maxocc=0;long occb=0,occn=0;
void chain(vector<u8>&o,const vector<int>&v){ // greedy piecewise-linear fit, max error 1 px: {rows,x,slope lo,slope hi}
 int i=0,n=v.size();while(i<n){int bl=1,bs=0;
  for(int len=2;i+len<=n;len++){ // feasible slope interval for this length
   double lo=-127,hi=127;for(int k=1;k<len;k++){lo=max(lo,(v[i+k]-v[i]-1.0)/k);hi=min(hi,(v[i+k]-v[i]+1.0)/k);}
   if(lo>hi)break;int sl=lround((lo+hi)*128);bool ok=true;for(int k=0;k<len;k++){int x=(v[i]*256+128+sl*k)>>8;if(abs(x-v[i+k])>1||x<0||x>255)ok=false;}
   if(ok){bl=len;bs=sl;}else if(len>bl+6)break;}
  o.push_back(bl);o.push_back(v[i]);o.push_back(bs&255);o.push_back((bs>>8)&255);i+=bl;}
}
void occluders(const Geom&g,int lvl,float px,float pz,vector<u8>&out){
 static u8 sf[H][W];static float sz[H][W];memcpy(sf,fb,sizeof fb);memcpy(sz,zb,sizeof zb);
 int n=0;size_t at=out.size();out.push_back(0);const int X0=70,X1=186;
 for(int id=0;id<17;id++){float cx,cz,hs,top;if(id<16){auto&p=g.arm[id&3];V c=rot({(float)p.cx,0,(float)p.cz},id>>2);cx=c.x;cz=c.z;hs=p.hs;top=p.top;}else{if(!g.centre_hs)continue;cx=cz=0;hs=g.centre_hs;top=g.centre_top;}
  if(xf({cx,0,cz}).z<D-44)continue; if(lvl&&top<=40)continue;
  int fl=0;const float M=26; // how far the craft can be from the view's own position
  if(cam.x<cx-hs){fl|=1;if(px+M<cx-hs)continue;} if(cam.x>cx+hs){fl|=2;if(px-M>cx+hs)continue;}
  if(cam.z<cz-hs){fl|=4;if(pz+M<cz-hs)continue;} if(cam.z>cz+hs){fl|=8;if(pz-M>cz+hs)continue;}
  if(cam.y<top)fl|=16;
  clearfb();box(cx-hs,cx+hs,top-9,top,cz-hs,cz+hs,1,1,1,1);
  vector<int> l,rr;int y0=-1;for(int y=0;y<H;y++){int a=-1,b=-1;for(int x=X0;x<X1;x++)if(fb[y][x]){if(a<0)a=x;b=x;}if(a<0){if(y0>=0)break;continue;}if(y0<0)y0=y;l.push_back(a);rr.push_back(b);}
  if(y0<0)continue; n++;
  out.push_back(id|(fl>>4)<<7);out.push_back(fl&15);out.push_back(y0);out.push_back(l.size());chain(out,l);chain(out,rr);}
 out[at]=n;maxocc=max(maxocc,n);occn+=n;occb+=out.size()-at;memcpy(fb,sf,sizeof fb);memcpy(zb,sz,sizeof zb);
}
int main(int argc,char**argv){
 if(argc>1)GN=atoi(argv[1]); if(argc>2)CAP=atoi(argv[2]); if(argc>4)TH3=atoi(argv[4]);
 vector<View> vs;vs.reserve(NG*2*4*GN*GN+4);
 for(int g=0;g<NG;g++)for(int l=0;l<2;l++)for(int r=0;r<4;r++)for(int gz=0;gz<GN;gz++)for(int gx=0;gx<GN;gx++){
  float px=(gx+.5f)*256/GN-128,pz=(gz+.5f)*256/GN-128;
  setcam(px,pz,r*M_PI/8,CAMY[l]);clearfb();room(G[g],true);
  vs.push_back({});View&v=vs.back();v.cap=CAP;grab(v);
  // coil anchors with true occlusion
  int mask=0;vector<u8> a;
  for(int q=0;q<4;q++)for(int k=0;k<4;k++){auto&p=G[g].arm[k];V c=xf(rot({(float)p.cx,p.top+15.f,(float)p.cz},q));if(c.z<D-44)continue;
   int sx=lround(128+F*c.x/c.z),sy=lround(HZ-F*c.y/c.z);if(sx<9||sx>246||sy<9||sy>166)continue; 
   int vis=0;for(int t=-4;t<=4;t+=4)if(zb[sy+t][sx]<1/c.z+1e-6)vis++; if(vis<2)continue;
   mask|=1<<(q*4+k);a.push_back(sx);a.push_back(sy);a.push_back(c.z<170?0:c.z<250?1:2);}
  v.pre={(u8)mask,(u8)(mask>>8)};v.pre.insert(v.pre.end(),a.begin(),a.end());occluders(G[g],l,px,pz,v.pre);
 }
 int nlev=vs.size(); vs.push_back({});title(vs.back());
 for(auto&v:vs)for(auto&c:v.c)if(c.kind==1)hist[c.m0]++;
 vector<pair<int,u64>> hh;for(auto&p:hist)hh.push_back({p.second,p.first});sort(hh.rbegin(),hh.rend());
 for(int i=0;i<(int)hh.size()&&i<NMASK;i++)dict.push_back(hh[i].second);sort(dict.begin(),dict.end());
 vector<u8> rom;vector<u8> tab; const int BASE=4; long tot=0,tu=0,t3=0;int mu=0,mxl=0,over=0;vector<u8> rec(W*H);
 int want=argc>3?atoi(argv[3]):0;
 for(int i=0;i<(int)vs.size();i++){int u,n3;bool d=(want&&i%want==want/2)||i==nlev;vector<u8> e=encode(vs[i],u,n3,d?rec.data():0);
  if(d){char n[64];sprintf(n,"build/v%05d.idx",i);FILE*f=fopen(n,"wb");fwrite(rec.data(),1,W*H,f);fclose(f);}
  tot+=e.size();tu+=u;t3+=n3;mu=max(mu,u);mxl=max(mxl,(int)e.size());over+=u==CAP;
  int off=rom.size()&16383;if(off+e.size()>16384)rom.resize((rom.size()+16383)&~16383);
  int bk=BASE+rom.size()/16384,ad=0x8000+(rom.size()&16383);tab.push_back(bk);tab.push_back(ad&255);tab.push_back(ad>>8);rom.insert(rom.end(),e.begin(),e.end());}
 fprintf(stderr,"views %zu masks %zu avgbytes %ld max %d avguniq %.1f max %d atcap %d avg3 %.1f err %.3fpx/tile rom %.2fMB\n",vs.size(),hist.size(),tot/(long)vs.size(),mxl,(double)tu/vs.size(),mu,over,(double)t3/vs.size(),err/cells2,rom.size()/1048576.);
 fprintf(stderr,"occluders: %ld, max/view %d, bytes %ld, banks %zu\n",occn,maxocc,occb,(rom.size()+16383)/16384);
 FILE*f=fopen("build/views.bin","wb");fwrite(rom.data(),1,rom.size(),f);fclose(f);
 f=fopen("build/table.bin","wb");fwrite(tab.data(),1,tab.size(),f);fclose(f);
 f=fopen("build/dict.bin","wb");while((int)dict.size()<NMASK)dict.push_back(0);for(u64 m:dict)fwrite(&m,1,8,f);for(int c=0;c<16;c++)for(int b=0;b<4;b++)fputc(c>>b&1?255:0,f);fclose(f);
 // game tables
 f=fopen("src/geom.h","w");fprintf(f,"/* generated by tools/render.cpp */\n#define GN %d\n#define NGEOM %d\n#define TITLE_VIEW %d\nstatic const unsigned char plats[NGEOM][17][5]={\n",GN,NG,nlev);
 for(auto&g:G){fprintf(f,"{");for(int q=0;q<4;q++)for(auto&p:g.arm){V c=rot({(float)p.cx,0,(float)p.cz},q);int x=lround(c.x)+128,z=lround(c.z)+128;fprintf(f,"{%d,%d,%d,%d,%d},",x-p.hs,min(255,x+p.hs),z-p.hs,min(255,z+p.hs),p.top);}
  int h=g.centre_hs;if(h)fprintf(f,"{%d,%d,%d,%d,%d}",128-h,128+h,128-h,128+h,g.centre_top);else fprintf(f,"{255,0,255,0,0}");fprintf(f,"},\n");}
 fprintf(f,"};\nstatic const signed char door_u[NGEOM]={");for(auto&g:G)fprintf(f,"%d,",g.door_u);fprintf(f,"};\nstatic const unsigned char door_y[NGEOM]={");for(auto&g:G)fprintf(f,"%d,",g.door_y);fprintf(f,"};\n");
 fprintf(f,"static const unsigned char cellof[256]={");for(int i=0;i<256;i++)fprintf(f,"%d,",i*GN/256);fprintf(f,"};\nstatic const unsigned char cellc[GN]={");for(int i=0;i<GN;i++)fprintf(f,"%d,",(int)((i+.5)*256/GN));
 fprintf(f,"};\nstatic const unsigned char recip[256]={");for(int i=0;i<256;i++)fprintf(f,"%d,",(int)(F*64/max(i,60)+.5));
 fprintf(f,"};\nstatic const signed char sn[80]={");for(int i=0;i<80;i++)fprintf(f,"%d,",(int)lround(64*sin(i*M_PI/32)));fprintf(f,"};\n");fclose(f);
}
