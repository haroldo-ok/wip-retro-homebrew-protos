// Builds a course out of polygons, films a lap, encodes the tile stream + sidecar.
#include "r3d.h"
const int VW=256,VH=144,TW=32,TH=18,NC=TW*TH,SS=2; const float DS=4.0f,FOC=140,PD=14; const float KD=PD/DS;
const int SLOT0=168,NSLOT=280,SOLID0=96; int MAXUP=104; float TK=atof(getenv("TK")),TM=atof(getenv("TM")),T2=atof(getenv("T2"));
struct Box{float s,x,y,hs,hx,hy;Col c;bool solid;};        // half sizes in local coords
struct Gate{float s,x,y;};
struct Course{const char*name;Pal pal;int N;vector<V>cp;Col wall,wall2,floor1,floor2,tun,tun2,trim,fog,rim;Col sky[4];V sun;Col sunc;int kind;
 vector<pair<int,int>>tn;vector<Box>bx;vector<Gate>gt;vector<pair<int,float>>rot;vector<V>path;Mesh m;u32 seed;};
static V sp(Course&c,float s){int N=c.N;s=fmodf(fmodf(s,N)+N,N);int i=(int)s;float t=s-i;V p0=c.path[(i+N-1)%N],p1=c.path[i%N],p2=c.path[(i+1)%N],p3=c.path[(i+2)%N];
 return (p1*2+(p2-p0)*t+(p0*2-p1*5+p2*4-p3)*(t*t)+(p1*3-p0-p2*3+p3)*(t*t*t))*.5f;}
struct Fr{V o,r,u,f;};
static Fr frame(Course&c,float s){Fr k;k.o=sp(c,s);k.f=norm(sp(c,s+.5f)-sp(c,s-.5f));k.r=norm(cross(V{0,1,0},k.f));k.u=cross(k.f,k.r);return k;}
static V loc(Course&c,float s,float x,float y){Fr k=frame(c,s);return k.o+k.r*x+k.u*y;}
static float curv(Course&c,float s){Fr a=frame(c,s-2),b=frame(c,s+2);return dot(b.f-a.f,frame(c,s).r);} // + = right turn
static bool inTun(Course&c,float s){int N=c.N;s=fmodf(fmodf(s,N)+N,N);for(auto&t:c.tn){if(t.first<=t.second){if(s>=t.first&&s<=t.second)return true;}else if(s>=t.first||s<=t.second)return true;}return false;}
static float hsh(int a,int b,u32 sd){u32 h=a*374761393u+b*668265263u+sd*2246822519u;h=(h^(h>>13))*1274126177u;h^=h>>16;return (h&0xffff)/65535.f;}
static void prof(Course&c,int s,bool tun,V*p){ // 10 points, loop: left-top .. floor .. right-top
 int S=((s%c.N)+c.N)%c.N;
 if(tun){static const float T[10][2]={{-5,7.5},{-9,6},{-11,2},{-11,-3},{-8,-6.6},{8,-6.6},{11,-3},{11,2},{9,6},{5,7.5}};for(int i=0;i<10;i++)p[i]={T[i][0],T[i][1],0};return;}
 float T[3][10][2]={{{-30,27},{-20,21},{-14,12},{-12,3},{-10,-7},{10,-7},{12,3},{14,12},{20,21},{30,27}},
  {{-26,13},{-18,13},{-15,13},{-13,0},{-11,-7},{11,-7},{13,0},{15,13},{18,13},{26,13}},
  {{-18,30},{-15,22},{-12,12},{-12,2},{-9,-7},{9,-7},{12,2},{12,12},{15,22},{18,30}}};
 float amp=c.kind==0?1.f:c.kind==1?.0f:.25f;int q=c.kind==0?S/2:S/4;float fr=c.kind==0?(S&1)*.5f:0;int qn=(q+1)%((c.N+1)/2);
 for(int i=0;i<10;i++){float n=hsh(q,i,c.seed)*(1-fr)+hsh(qn,i,c.seed)*fr;float n2=hsh(q,i+20,c.seed)*(1-fr)+hsh(qn,i+20,c.seed)*fr;
  float k=(i==4||i==5)?.0f:(i==3||i==6)?1.2f:(i==2||i==7)?3.f:5.f;
  p[i]={T[c.kind][i][0]+(i<5?-1:1)*(n*k*amp),T[c.kind][i][1]+(i==4||i==5?0:(n2-.4f)*k*1.1f*amp),0};}}
static void sbox(Course&c,float s,float x,float y,float hs,float hx,float hy,Col k,bool em=false){V v[8];for(int e=0;e<2;e++){float S=s+(e?hs:-hs);
  v[e*4+0]=loc(c,S,x-hx,y-hy);v[e*4+1]=loc(c,S,x+hx,y-hy);v[e*4+2]=loc(c,S,x+hx,y+hy);v[e*4+3]=loc(c,S,x-hx,y+hy);}c.m.hex(v,k,em,s);}
static void build(Course&c){int N=c.N;
 // resample control loop by arc length, scale to N*DS
 for(int it=0;it<6;it++){vector<V>d;int M=c.cp.size();for(int i=0;i<M;i++)for(int j=0;j<200;j++){float t=j/200.f;V p0=c.cp[(i+M-1)%M],p1=c.cp[i],p2=c.cp[(i+1)%M],p3=c.cp[(i+2)%M];
   d.push_back((p1*2+(p2-p0)*t+(p0*2-p1*5+p2*4-p3)*(t*t)+(p1*3-p0-p2*3+p3)*(t*t*t))*.5f);}
  vector<float>L(1,0.f);int D=d.size();for(int i=0;i<D;i++)L.push_back(L.back()+len(d[(i+1)%D]-d[i]));float k=N*DS/L.back();
  if(fabsf(k-1)>1e-3){for(auto&p:c.cp)p=p*k;continue;}
  c.path.clear();int j=0;for(int i=0;i<N;i++){float w=L.back()*i/N;while(L[j+1]<w)j++;float t=(w-L[j])/(L[j+1]-L[j]);c.path.push_back(d[j]+(d[(j+1)%D]-d[j])*t);}break;}
 for(int it=0;it<6;it++){auto q=c.path;for(int i=0;i<N;i++)c.path[i]=(q[(i+N-1)%N]+q[i]*2+q[(i+1)%N])*.25f;}
 // sweep
 auto lerp=[](Col a,Col b,float t){return Col{a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};};
 for(int s=0;s<N;s++){bool a=inTun(c,s),b=inTun(c,s+1);V p[10],q[10],P[10],Q[10];
  bool seg=a&&b;prof(c,s,seg,p);prof(c,s+1,seg,q);
  for(int i=0;i<10;i++){P[i]=loc(c,s,p[i].x,p[i].y);Q[i]=loc(c,s+1,q[i].x,q[i].y);}
  for(int i=0;i<10;i++){int j=(i+1)%10;if(i==9&&!seg)continue;Col k;bool em=false;bool alt=(s/2)&1;
   if(seg){k=(s%4==0)?c.trim:alt?c.tun:c.tun2;if(i==4)k=alt?c.floor1:c.floor2;if(i==9)k=(s%4<2)?Col{3,3,3}:c.tun2,em=s%4<2;if((i==2||i==6)&&s%4==0)em=true;}
   else{k=(i==0||i==8)?c.rim:((i==3||i==5)?c.wall2:alt?c.wall:lerp(c.wall,c.wall2,.5f));
    if(i==4)k=alt?c.floor1:c.floor2;
    if(c.kind==1&&(i==2||i==6)&&s%4==0)k=c.trim;
    if(c.kind==2&&(i==1||i==7)&&s%4==0)k=c.trim,em=true;}
   c.m.quad(P[i],P[j],Q[j],Q[i],k,em,s);}
  // floor centre line, a speed cue
  if(s%4==1)c.m.quad(loc(c,s,-.6f,(-6.5f)),loc(c,s,.6f,(-6.5f)),loc(c,s+1.6f,.6f,(-6.5f)),loc(c,s+1.6f,-.6f,(-6.5f)),c.trim,true,s);
  if(a!=b||(a&&!inTun(c,s-1))){int S=(a&&!b)?s:(b&&!a)?s+1:s; if(a&&!inTun(c,s-1))S=s; // portal face
   V u[10],w[10];prof(c,S,true,u);prof(c,S,false,w);for(int i=0;i<10;i++){int j=(i+1)%10;if(i==4)continue;
    c.m.quad(loc(c,S,u[i].x,u[i].y),loc(c,S,u[j].x,u[j].y),loc(c,S,w[j].x*1.1f,w[j].y+(i>7||i<1?1:0)),loc(c,S,w[i].x*1.1f,w[i].y+(i>8||i<1?1:0)),c.wall2,false,S);
    c.m.quad(loc(c,S-.1f,u[i].x,u[i].y),loc(c,S-.1f,u[j].x,u[j].y),loc(c,S-.1f,u[j].x*1.12f,u[j].y*1.12f),loc(c,S-.1f,u[i].x*1.12f,u[i].y*1.12f),c.trim,true,S);
    c.m.quad(loc(c,S+.1f,u[i].x,u[i].y),loc(c,S+.1f,u[j].x,u[j].y),loc(c,S+.1f,u[j].x*1.12f,u[j].y*1.12f),loc(c,S+.1f,u[i].x*1.12f,u[i].y*1.12f),c.trim,true,S);}}}
 // start banner
 for(int i=0;i<12;i++)sbox(c,2,-8.25f+i*1.5f,5.6f,.12f,.75f,.6f,(i&1)?Col{3,3,3}:Col{0,0,0},true);
 for(int i=0;i<12;i++)sbox(c,2,-8.25f+i*1.5f,4.4f,.12f,.75f,.6f,(i&1)?Col{0,0,0}:Col{3,3,3},true);
 for(auto&b:c.bx){sbox(c,b.s,b.x,b.y,b.hs,b.hx,b.hy,b.c);
  if(b.solid){float e=b.hs+.06f; // hazard trim on the face toward the pilot
   float w=min(.5f,min(b.hx,b.hy)*.5f);if(b.hx<b.hy){for(int k=-1;k<=1;k++)sbox(c,b.s-e+.05f,b.x,b.y+k*b.hy*.55f,.05f,b.hx*.8f,w,c.trim,true);}
   else for(int k=-2;k<=2;k++)sbox(c,b.s-e+.05f,b.x+k*b.hx*.4f,b.y,.05f,w,b.hy*.7f,c.trim,true);}}
 for(auto&r:c.rot){for(int b=0;b<3;b++){float a=r.second+b*2.0944f;V d={cosf(a),sinf(a),0},n={-d.y,d.x,0};V v[8];for(int e=0;e<2;e++){float S=r.first+(e?.12f:-.12f);
    V q[4]={d*1.f+n*.9f,d*1.f-n*.9f,d*13.f-n*1.5f,d*13.f+n*1.5f};for(int i=0;i<4;i++)v[e*4+i]=loc(c,S,q[i].x,q[i].y);}c.m.hex(v,c.rim,false,r.first);}
   sbox(c,r.first,0,0,.3f,1.7f,1.7f,c.trim,true);}
 // charge coils: octagonal double ring
 for(auto&g:c.gt)for(int k=0;k<8;k++){float a0=(k+.5f)*M_PI/4,a1=(k+1.5f)*M_PI/4;V v[8];for(int e=0;e<2;e++){float S=g.s+(e?.12f:-.12f);float R[4]={3.f,3.f,3.9f,3.9f},A[4]={a0,a1,a1,a0};
   for(int i=0;i<4;i++)v[e*4+i]=loc(c,S,g.x+R[i]*cosf(A[i]),g.y+R[i]*sinf(A[i]));}
   c.m.hex(v,(k&1)?Col{3,3,3}:Col{0,3,3},true,g.s);}
 // scenery on the rim
 Rng r{c.seed*77+5};for(int s=4;s<N;s+=c.kind==1?5:7){if(inTun(c,s)||inTun(c,s+3)||inTun(c,s-3))continue;for(int sd=-1;sd<=1;sd+=2){if(r.f()<.35f)continue;
   if(c.kind==0){float h=r.r(6,20),x=sd*r.r(30,44),w=r.r(3,7);V b[4],t[4];for(int i=0;i<4;i++){float dx=(i==1||i==2)?w:-w,dz=(i>1)?w:-w;b[i]=loc(c,s+dz/DS,x+dx,14);t[i]=loc(c,s+dz*.6f/DS,x+dx*.6f,24+h);}
     V v[8]={b[0],b[1],b[2],b[3],t[0],t[1],t[2],t[3]};c.m.hex(v,r.f()<.5?c.wall:c.rim,false,s);}
   else if(c.kind==1){float h=r.r(4,17),w=r.r(3,6),x=sd*r.r(23,30);sbox(c,s,x,13+h,.9f,w,h,r.f()<.5?c.wall:c.rim);
     for(int k=0;k<3;k++)sbox(c,s-.95f,x,13+h*(.5f+k*.5f),.04f,w*.75f,.7f,c.sunc,true);}
   else{float x=sd*17.f,h=r.r(16,26);sbox(c,s,x,16+h/2,.35f,1.2f,h,c.wall2);for(int k=0;k<4;k++)sbox(c,s,x,14+k*5,.6f,2.3f,.7f,k&1?c.trim:c.rim,k&1);}}}}
static Cam camAt(Course&c,float s){V p=loc(c,s,0,1.2f);V t=loc(c,s+6,0,.3f);Cam k;k.p=p;k.f=norm(t-p);V r=norm(cross(V{0,1,0},k.f)),u=cross(k.f,r);
 float ro=0;for(int i=-4;i<=6;i++)ro+=curv(c,s+KD+i);ro/=11;ro=max(-.5f,min(.5f,ro*1.5f));k.r=r*cosf(ro)-u*sinf(ro);k.u=u*cosf(ro)+r*sinf(ro);k.foc=FOC;k.cx=VW/2;k.cy=VH/2;return k;}
static u8 shade(Course&c,const Tri&t,float d){V n=norm(cross(t.b-t.a,t.c-t.a));V L=norm(V{.45f,.8f,-.35f});float l=t.emis?1:.42f+.62f*fabsf(dot(n,L));if(!t.emis)l=l<.6f?.5f:l<.82f?.75f:1.f;
 float f=(d-70)/190;f=f<0?0:f>1?1:f;f=floorf(f*4)/4;Col k={t.col.r*l,t.col.g*l,t.col.b*l};k.r+=(c.fog.r-k.r)*f;k.g+=(c.fog.g-k.g)*f;k.b+=(c.fog.b-k.b)*f;return c.pal.nearest(k);}
static void renderCam(Course&c,const Cam&k0,float s,FB&f,int W,int H,int win){Cam k=k0;k.foc*=SS;k.cx*=SS;k.cy*=SS;
 u8 sk[4];for(int i=0;i<4;i++)sk[i]=c.pal.nearest(c.sky[i]);u8 sc=c.pal.nearest(c.sunc);V sd=norm(c.sun);
 for(int y=0;y<f.h;y++)for(int x=0;x<f.w;x++){V d=k.f*k.foc+k.r*(x+.5f-k.cx)+k.u*(k.cy-y-.5f);d=norm(d);float e=d.y;int i=e<.10f?0:e<.24f?1:e<.42f?2:3;f.c[y*f.w+x]=dot(d,sd)>.985f?sc:sk[i];f.z[y*f.w+x]=1/420.f;}
 for(auto&t:c.m.t){float ds=t.s-s;ds-=c.N*floorf(ds/c.N+.5f);if(ds<-3||ds>win)continue;V ctr=(t.a+t.b+t.c)*(1/3.f);float d=dot(ctr-k.p,k.f);if(d<-20)continue;draw(f,k,t.a,t.b,t.c,shade(c,t,d));}}
static void down(FB&f,u8*o,int W,int H,const Pal&p){for(int y=0;y<H;y++)for(int x=0;x<W;x++){u8 q[4]={f.c[(y*2)*f.w+x*2],f.c[(y*2)*f.w+x*2+1],f.c[(y*2+1)*f.w+x*2],f.c[(y*2+1)*f.w+x*2+1]};int b=0,bn=0;for(int i=0;i<4;i++){int n=0;for(int j=0;j<4;j++)n+=q[j]==q[i];if(n>bn)bn=n,b=q[i];}o[y*W+x]=b;}}
// ---- collision model
static bool solidAt(Course&c,V P,float s0){float bs=s0,bd=1e9;for(float s=s0-3;s<=s0+3;s+=.1f){V d=P-sp(c,s);float q=dot(d,d);if(q<bd)bd=q,bs=s;}
 Fr k=frame(c,bs);V d=P-k.o;float x=dot(d,k.r),y=dot(d,k.u);bool tun=inTun(c,floorf(bs))&&inTun(c,floorf(bs)+1);V p[10];prof(c,(int)floorf(bs),tun,p);
 bool in=false;for(int i=0,j=9;i<10;j=i++)if((p[i].y>y)!=(p[j].y>y)&&x<(p[j].x-p[i].x)*(y-p[i].y)/(p[j].y-p[i].y)+p[i].x)in=!in;
 if(!in&&!(y>12&&!tun))return true;
 for(auto&b:c.bx)if(b.solid){float ds=bs-b.s;ds-=c.N*floorf(ds/c.N+.5f);if(fabsf(ds)<b.hs+.5f&&fabsf(x-b.x)<b.hx+.5f&&fabsf(y-b.y)<b.hy+.4f)return true;}
 for(auto&r:c.rot){float ds=bs-r.first;ds-=c.N*floorf(ds/c.N+.5f);if(fabsf(ds)<.6f){if(x*x+y*y<4.5f)return true;for(int b=0;b<3;b++){float a=r.second+b*2.0944f,u=x*cosf(a)+y*sinf(a),w=-x*sinf(a)+y*cosf(a);if(u>0&&fabsf(w)<1.5f)return true;}}}
 return false;}
// ---- encoder
typedef struct{u8 p[64];}T8;
struct Enc{Course&c;float D[16][16];vector<vector<T8>>fr;vector<u8>stream;vector<u32>stepOfs;long nup=0,raw=0,cells=0;double err=0;float worst=0;int maxup=0;
 T8 slot[16+NSLOT];bool has[16+NSLOT];int last[16+NSLOT];int curPair;
 u16 shown[NC],map0[NC];T8 slot0[16+NSLOT];bool has0[16+NSLOT];
 Enc(Course&k):c(k){for(int i=0;i<16;i++)for(int j=0;j<16;j++)D[i][j]=c.pal.d2(i<c.pal.n?i:0,j<c.pal.n?j:0);
  memset(has,0,sizeof has);memset(last,0,sizeof last);for(int i=0;i<16;i++){memset(slot[i].p,i,64);has[i]=true;}}
 static T8 flip(const T8&t,int f){T8 o;for(int y=0;y<8;y++)for(int x=0;x<8;x++)o.p[y*8+x]=t.p[((f&2)?7-y:y)*8+((f&1)?7-x:x)];return o;}
 float e(const T8&a,const T8&b,float lim){float s=0;for(int i=0;i<64;i+=8){for(int j=0;j<8;j++)s+=D[a.p[i+j]][b.p[i+j]];if(s>lim)return 1e9;}return s;}
 T8 reduce(const T8&t){int h[16]={0};for(int i=0;i<64;i++)h[t.p[i]]++;int n=0;for(int i=0;i<16;i++)n+=h[i]>0;if(n<=2)return t;float be=1e9;int ba=0,bb=0;
  for(int a=0;a<16;a++)if(h[a])for(int b=a+1;b<16;b++)if(h[b]){float s=0;for(int k=0;k<16;k++)if(h[k])s+=h[k]*min(D[k][a],D[k][b]);if(s<be)be=s,ba=a,bb=b;}
  if(be>T2)return t;T8 o;for(int i=0;i<64;i++)o.p[i]=D[t.p[i]][ba]<=D[t.p[i]][bb]?ba:bb;return o;}
 float best(const T8*f4,float lim,int&bs,int&bf,const vector<char>*allow){bs=-1;float bl=lim;for(int i=0;i<16+NSLOT;i++){if(!has[i]||(allow&&!(*allow)[i]))continue;for(int k=0;k<(i<16?1:4);k++){float q=e(slot[i],f4[k],bl);if(q<bl||(q==0&&bs<0)){bl=q;bs=i;bf=k;if(q==0)return 0;}}}return bs<0?1e9:bl;}
 void put(vector<u8>&o,int sl,const T8&t){int ad=0x4000|((SLOT0+sl-16)*32);int a=t.p[0],b=-1;bool two=true;for(int i=0;i<64;i++)if(t.p[i]!=a){if(b<0)b=t.p[i];else if(b!=t.p[i])two=false;}if(b<0)b=a;
  if(two){if(a>b)swap(a,b);int pr=a|b<<4;bool np=pr!=curPair;curPair=pr;o.push_back((ad&0xe0)|(np?2:0));o.push_back(ad>>8);if(np)o.push_back(pr);for(int y=0;y<8;y++){u8 v=0;for(int x=0;x<8;x++)if(t.p[y*8+x]==b&&b!=a)v|=0x80>>x;o.push_back(v);}}
  else{raw++;o.push_back((ad&0xe0)|1);o.push_back(ad>>8);u8 q[32];planar(t.p,q);o.insert(o.end(),q,q+32);}}
 static int pairKey(const T8&t){int a=t.p[0],b=a;for(int i=0;i<64;i++)if(t.p[i]!=a){b=t.p[i];break;}if(a>b)swap(a,b);return a*16+b;}
 u16 ent(int sl,int f){return (sl<16?SOLID0+sl:SLOT0+sl-16)|(f<<9);}
 void emit(vector<int>&up,u16*nm,bool full){vector<u8>o;curPair=-1;stable_sort(up.begin(),up.end(),[&](int a,int b){return pairKey(slot[a])<pairKey(slot[b]);});
  o.push_back(up.size());for(int s:up)put(o,s,slot[s]);
  for(int y=0;y<TH;y++){int x=0;while(x<TW){if(!full&&nm[y*TW+x]==shown[y*TW+x]){x++;continue;}int e=x+1,l=x;for(;e<TW&&e-l<=3;e++)if(full||nm[y*TW+e]!=shown[y*TW+e])l=e;
    int ad=0x7800+((y+3)*32+x)*2;o.push_back((l-x+1)*2);o.push_back(ad&255);o.push_back(ad>>8);for(int i=x;i<=l;i++){o.push_back(nm[y*TW+i]&255);o.push_back(nm[y*TW+i]>>8);cells++;}x=l+1;}}
  o.push_back(0);
  u32 b=stream.size()&16383;if(b+o.size()+1>16384){stream.push_back(255);while(stream.size()&16383)stream.push_back(255);}
  stepOfs.push_back(stream.size());stream.insert(stream.end(),o.begin(),o.end());memcpy(shown,nm,sizeof shown);nup+=up.size();maxup=max(maxup,(int)up.size());}
 void step(int f,bool first,bool last_){auto&d=fr[f%c.N];u16 nm[NC];vector<int>up;int tail=c.N-f;const int K=8;bool conv=!first&&tail<K;
  if(last_){for(int i=16;i<16+NSLOT;i++)if(has0[i]&&(!has[i]||memcmp(slot[i].p,slot0[i].p,64))){slot[i]=slot0[i];has[i]=true;up.push_back(i);}emit(up,map0,false);return;}
  vector<char>ref(16+NSLOT,0),ok(16+NSLOT,1),old(16+NSLOT,0);
  auto sl=[&](u16 v){int t=v&511;return t<SLOT0?t-SOLID0:t-SLOT0+16;};
  if(!first)for(int i=0;i<NC;i++)old[sl(shown[i])]=1;
  if(conv)for(int i=16;i<16+NSLOT;i++)if(has0[i]&&(!has[i]||memcmp(slot[i].p,slot0[i].p,64)))ok[i]=0; // must drain
  vector<int>todo;vector<T8>q(NC);vector<float>be(NC,1e9);
  for(int i=0;i<NC;i++){q[i]=reduce(d[i]);{int k=q[i].p[0];bool so=true;for(int z=1;z<64;z++)if(q[i].p[z]!=k){so=false;break;}if(so){nm[i]=ent(k,0);ref[k]=1;continue;}}T8 f4[4];for(int k=0;k<4;k++)f4[k]=flip(q[i],k);
   if(!first){int s=sl(shown[i]);int k=shown[i]>>9&3;if(ok[s]&&e(slot[s],f4[k],TK)<=TK){nm[i]=shown[i];ref[s]=1;continue;}}
   int s,k;float b=best(f4,1e8,s,k,&ok);if(b<=(first?20:TM)){nm[i]=ent(s,k);ref[s]=1;continue;}be[i]=b;todo.push_back(i);}
  stable_sort(todo.begin(),todo.end(),[&](int a,int b){return be[a]>be[b];});
  vector<int>fre;for(int i=16;i<16+NSLOT;i++)if(!ref[i]&&!old[i]&&ok[i])fre.push_back(i);stable_sort(fre.begin(),fre.end(),[&](int a,int b){return last[a]<last[b];});
  int cap=first?240:MAXUP;size_t fi=0;vector<int>left;
  for(int i:todo){T8 f4[4];for(int k=0;k<4;k++)f4[k]=flip(q[i],k);bool done=false;for(int s:up)for(int k=0;k<4&&!done;k++)if(e(slot[s],f4[k],TM*.6f)<=TM*.6f){nm[i]=ent(s,k);done=true;}
   if(done)continue;if((int)up.size()<cap&&fi<fre.size()){int s=fre[fi++];slot[s]=q[i];has[s]=true;ref[s]=1;up.push_back(s);nm[i]=ent(s,0);}else left.push_back(i);}
  // everything else shows the closest tile that is already safe
  vector<char>al(16+NSLOT,0);for(int i=0;i<16+NSLOT;i++)al[i]=i<16||((ref[i]||old[i])&&ok[i]);for(size_t j=fi;j<fre.size();j++)al[fre[j]]=1;
  for(int i:left){T8 f4[4];for(int k=0;k<4;k++)f4[k]=flip(q[i],k);int s,k;best(f4,1e8,s,k,&al);nm[i]=ent(s,k);ref[s]=1;}
  for(int i=0;i<16+NSLOT;i++)if(ref[i])last[i]=f;
  if(conv&&tail<K-2){int n=0,q=max(8,(int)(MAXUP-up.size()));for(int i=16;i<16+NSLOT&&n<q;i++)if(!ok[i]&&!old[i]){slot[i]=slot0[i];has[i]=true;up.push_back(i);n++;}}
  float te=0;for(int i=0;i<NC;i++)te+=e(slot[sl(nm[i])],flip(d[i],nm[i]>>9&3),1e8);err+=te;worst=max(worst,te);
  emit(up,nm,first);if(first){memcpy(map0,nm,sizeof nm);memset(has0,0,sizeof has0);for(int i=16;i<16+NSLOT;i++)if(ref[i]){has0[i]=true;slot0[i]=slot[i];}}}
 void run(){step(0,true,false);for(int f=1;f<c.N;f++)step(f,false,false);step(c.N,false,true);stream.push_back(254);}
};
static int GSEED(int id){static const int d[6]={11,23,38,51,64,77};const char*e=getenv(("SEED"+to_string(id)).c_str());return e?atoi(e):d[id];}
static Pal mk(vector<vector<int>>v){Pal p;p.n=v.size();p.first=0;for(int i=0;i<p.n;i++)for(int k=0;k<3;k++)p.c[i][k]=v[i][k];return p;}
static void hazards(Course&c){Rng r{c.seed};int N=c.N;Col k=c.rim;int s=22,n=0;while(s<N-16){bool t=inTun(c,s)&&inTun(c,s-1)&&inTun(c,s+1),edge=inTun(c,s-3)!=inTun(c,s+3);if(edge){s+=4;continue;}
  int ty=(c.seed+n*5+r.i(3))%8;n++;float top=t?7.5f:16;
  switch(ty){
   case 0:c.bx.push_back({(float)s,r.r(-4,4),(top-7)/2,.3f,1.4f,(top+7)/2,k,true});break;                // pillar
   case 1:{float g=r.r(3.5,6);c.bx.push_back({(float)s,-g-3,(top-7)/2,.3f,2.2f,(top+7)/2,k,true});c.bx.push_back({(float)s,g+3,(top-7)/2,.3f,2.2f,(top+7)/2,k,true});break;}
   case 2:c.bx.push_back({(float)s,0,r.f()<.5f?4.5f:-4.5f,.35f,14,1.7f,k,true});break;                      // beam
   case 3:{float d=r.f()<.5f?-1:1;c.bx.push_back({(float)s,d*8.f,(top-7)/2,.35f,6.f,(top+7)/2,k,true});break;} // half wall
   case 4:if(t)c.gt.push_back({(float)s,r.r(-4,4),r.r(-1.5,2.5)});else c.bx.push_back({(float)s,0,9.5f,.8f,17,1.6f,k,true});break;     // rotor / bridge
   case 5:case 6:case 7:c.gt.push_back({(float)s,r.r(-4,4),r.r(-1.5,2.5)});break;}
  s+=11+r.i(5);}}
static void setup(Course&c,int id){static const int KIND[6]={0,1,2,0,1,2};c.kind=KIND[id];
 // ---- Frontier courses, new for the 32X
 if(id==3){c.name="glacier";c.N=320;c.seed=GSEED(3);c.pal=mk({{0,0,0}});
  c.cp={{0,0,0},{0,6,120},{-50,16,220},{-160,26,250},{-250,14,200},{-260,0,100},{-190,-12,40},{-210,-22,-60},{-290,-10,-130},{-240,8,-220},{-120,14,-230},{-30,4,-180},{0,0,-90}};
  c.wall={1.9f,2.7f,3};c.wall2={.9f,1.7f,2.7f};c.floor1={1.5f,2.3f,2.9f};c.floor2={1.1f,1.9f,2.6f};c.tun={.8f,1.9f,2.8f};c.tun2={.3f,.9f,1.9f};c.trim={3,.1f,1.7f};c.fog={2.5f,2.4f,2.8f};c.rim={2.9f,3,3};c.sky[0]={3,2.3f,2.2f};c.sky[1]={2,1.8f,2.8f};c.sky[2]={.9f,1.1f,2.4f};c.sky[3]={.3f,.4f,1.6f};c.sun={-.25f,.28f,1};c.sunc={3,3,2};
  c.tn={{304,12},{60,84},{150,186},{236,258}};}
 if(id==4){c.name="foundry";c.N=300;c.seed=GSEED(4);c.pal=mk({{0,0,0}});
  c.cp={{0,0,0},{0,0,130},{60,-8,210},{170,-16,220},{250,-6,150},{230,10,50},{300,22,-30},{280,20,-140},{180,8,-180},{110,-2,-110},{50,-4,-130},{0,0,-80}};
  c.wall={1.3f,1.1f,1.1f};c.wall2={.8f,.6f,.7f};c.floor1={.7f,.6f,.6f};c.floor2={1.f,.8f,.6f};c.tun={1.7f,1.f,.4f};c.tun2={.7f,.5f,.5f};c.trim={3,2.2f,0};c.fog={1.7f,.6f,.3f};c.rim={2.2f,1.6f,.6f};c.sky[0]={2.7f,1.1f,.2f};c.sky[1]={1.7f,.4f,.2f};c.sky[2]={.8f,.1f,.3f};c.sky[3]={.2f,0,.2f};c.sun={.4f,.25f,1};c.sunc={3,1.5f,0};
  c.tn={{284,12},{74,104},{160,176},{222,250}};}
 if(id==5){c.name="crown";c.N=360;c.seed=GSEED(5);c.pal=mk({{0,0,0}});
  c.cp={{0,0,0},{4,14,120},{80,30,190},{190,36,180},{250,20,90},{340,4,60},{400,-16,150},{380,-34,260},{270,-30,320},{140,-10,330},{20,10,340},{-90,24,290},{-130,16,180},{-90,0,80},{-130,-14,-20},{-90,-10,-110},{-20,-2,-90}};
  c.wall={2.6f,.5f,.7f};c.wall2={1.2f,.1f,.6f};c.floor1={.5f,.5f,.8f};c.floor2={.9f,.8f,1.2f};c.tun={2.8f,2.1f,.6f};c.tun2={1.3f,.5f,.3f};c.trim={0,3,3};c.fog={1.4f,.3f,.7f};c.rim={3,2.4f,.9f};c.sky[0]={2.2f,.5f,.8f};c.sky[1]={1,.1f,.8f};c.sky[2]={.3f,0,.6f};c.sky[3]={0,0,.2f};c.sun={.1f,.4f,1};c.sunc={3,3,2};
  c.tn={{344,12},{50,80},{130,160},{214,232},{280,316}};}
 if(id==0){c.name="cinder";c.N=300;c.seed=11;c.pal=mk({{0,0,0},{3,3,3},{3,3,0},{3,1,0},{2,0,0},{1,0,0},{2,1,0},{1,1,0},{3,2,1},{2,1,1},{1,1,1},{2,2,2},{1,0,1},{3,2,2},{3,2,0},{0,3,3}});
  c.cp={{0,0,0},{0,3,120},{40,14,230},{130,24,290},{230,10,270},{270,-6,180},{210,-14,110},{240,-4,20},{330,12,-40},{330,20,-140},{230,8,-190},{130,-8,-160},{50,-6,-110}};
  c.wall={3,2,1};c.wall2={2,1,0};c.floor1={3,1,0};c.floor2={2,0,0};c.tun={2,1,1};c.tun2={1,1,1};c.trim={3,3,0};c.fog={3,2,2};c.rim={3,1,0};c.sky[0]={3,2,2};c.sky[1]={2,1,1};c.sky[2]={1,0,1};c.sky[3]={1,0,1};c.sun={.3f,.3f,1};c.sunc={3,3,0};
  c.tn={{282,12},{70,96},{178,200}};}
 if(id==1){c.name="tidal";c.N=300;c.seed=23;c.pal=mk({{0,0,0},{3,3,3},{3,3,0},{3,1,0},{0,1,1},{0,2,2},{1,2,2},{2,3,3},{0,0,1},{0,1,2},{0,1,3},{1,2,3},{1,1,1},{2,2,2},{0,0,2},{0,3,3}});
  c.cp={{0,0,0},{-6,0,130},{-70,8,220},{-60,16,330},{40,20,390},{150,10,350},{170,0,240},{110,-6,150},{190,0,60},{180,8,-60},{90,6,-130},{10,2,-90}};
  c.wall={2,2,2};c.wall2={1,2,2};c.floor1={0,1,3};c.floor2={0,1,2};c.tun={1,2,2};c.tun2={0,1,1};c.trim={3,1,0};c.fog={2,3,3};c.rim={1,2,2};c.sky[0]={2,3,3};c.sky[1]={1,2,3};c.sky[2]={0,1,3};c.sky[3]={0,1,2};c.sun={-.5f,.35f,1};c.sunc={3,3,3};
  c.tn={{284,12},{100,130},{206,226}};}
 if(id==2){c.name="storm";c.N=320;c.seed=38;c.pal=mk({{0,0,0},{3,3,3},{3,3,0},{1,0,1},{1,0,2},{2,0,2},{2,1,3},{3,1,3},{0,0,1},{0,0,2},{1,1,2},{1,1,3},{1,1,1},{2,2,2},{0,3,1},{0,3,3}});
  c.cp={{0,0,0},{6,-4,110},{70,-20,170},{60,-26,270},{-30,-10,320},{-130,10,270},{-120,24,170},{-190,30,90},{-270,16,10},{-220,0,-90},{-120,-10,-70},{-60,-6,-130},{0,0,-90}};
  c.wall={1,1,3};c.wall2={1,0,2};c.floor1={0,0,2};c.floor2={0,0,1};c.tun={2,1,3};c.tun2={1,0,2};c.trim={0,3,1};c.fog={2,1,3};c.rim={2,0,2};c.sky[0]={2,0,2};c.sky[1]={1,0,2};c.sky[2]={0,0,2};c.sky[3]={0,0,1};c.sun={.2f,.4f,1};c.sunc={3,1,3};
  c.tn={{300,12},{44,92},{140,166},{220,262}};}

 hazards(c);build(c);}
#ifndef LIB
int main(int ac,char**av){int id=atoi(av[1]);bool quick=ac>2&&!strcmp(av[2],"look");Course c;setup(c,id);
 if(ac>3)MAXUP=atoi(av[3]);
 FB f(VW*SS,VH*SS);int N=c.N;Enc E(c);
 if(quick){int st[6]={0,30,85,130,190,250};for(int i:st){vector<u8>o(VW*VH);renderCam(c,camAt(c,i),i,f,VW,VH,75);down(f,o.data(),VW,VH,c.pal);char n[99];sprintf(n,"shots/look%d_%03d.ppm",id,i);ppm(n,o.data(),VW,VH,c.pal);}
  return 0;}
 vector<u8>all;vector<Cam>cams;vector<vector<char>>grid(N);vector<vector<float>>zb(N);
 for(int s=0;s<N;s++){vector<u8>o(VW*VH);Cam k=camAt(c,s);cams.push_back(k);renderCam(c,k,s,f,VW,VH,75);down(f,o.data(),VW,VH,c.pal);all.insert(all.end(),o.begin(),o.end());zb[s]=f.z;
  vector<T8>t(NC);for(int i=0;i<NC;i++)for(int y=0;y<8;y++)memcpy(t[i].p+y*8,&o[(i/TW*8+y)*VW+i%TW*8],8);E.fr.push_back(t);
  grid[s].resize(144);for(int g=0;g<144;g++){float px=(g%16)*16+8-128,py=72-((g/16)*16+8);V P=k.p+k.f*PD+k.r*(px*PD/FOC)+k.u*(py*PD/FOC);grid[s][g]=solidAt(c,P,s+KD);}}
 FILE*fa=fopen((string("gen/")+c.name+".frames").c_str(),"wb");fwrite(all.data(),1,all.size(),fa);fclose(fa);
 E.run();
 // racing line: DP through free cells, maximum clearance
 vector<vector<float>>cl(N,vector<float>(144));for(int s=0;s<N;s++)for(int g=0;g<144;g++){if(grid[s][g]){cl[s][g]=60;continue;}float m=4;for(int h=0;h<144;h++)if(grid[s][h]){float dx=g%16-h%16,dy=g/16-h/16;m=min(m,sqrtf(dx*dx+dy*dy));}
   int x=g%16,y=g/16;cl[s][g]=(4-m)*1.6f+.12f*fabsf(x-7.5f)+.3f*fabsf(y-4.2f);if(x<2||x>13||y<1||y>6)cl[s][g]+=8;}
 vector<vector<float>>dp(2*N,vector<float>(144,1e9));vector<vector<int>>bk(2*N,vector<int>(144,0));for(int g=0;g<144;g++)dp[0][g]=cl[0][g];
 for(int s=1;s<2*N;s++)for(int g=0;g<144;g++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int x=g%16+dx,y=g/16+dy;if(x<0||x>15||y<0||y>8)continue;float v=dp[s-1][y*16+x]+cl[s%N][g]+(abs(dx)+abs(dy))*.7f;if(v<dp[s][g])dp[s][g]=v,bk[s][g]=y*16+x;}
 vector<float>lx(N),ly(N);int g=min_element(dp[2*N-1].begin(),dp[2*N-1].end())-dp[2*N-1].begin();int hits=0;for(int s=2*N-1;s>=0;s--){if(s>=N/2&&s<N/2+N){lx[s%N]=g%16*16+8;ly[s%N]=g/16*16+8;hits+=grid[s%N][g];}g=bk[s][g];}
 for(int it=0;it<2;it++){auto a=lx,b=ly;for(int s=0;s<N;s++){lx[s]=(a[(s+N-1)%N]+2*a[s]+a[(s+1)%N])/4;ly[s]=(b[(s+N-1)%N]+2*b[s]+b[(s+1)%N])/4;}}
 auto wp=[&](int s){s=(s%N+N)%N;Cam&k=cams[s];return k.p+k.f*PD+k.r*((lx[s]-128)*PD/FOC)+k.u*((72-ly[s])*PD/FOC);};
 vector<u8>sc;int ng=0;for(int s=0;s<N;s++){u8 r[64]={0};for(int g=0;g<144;g++)if(grid[s][g])r[g/16*2+(g%16>>3)]|=0x80>>(g&7);
  u16 vis=0;for(int k=0;k<14;k++){V d=wp(s+k-1)-cams[s].p;float z=dot(d,cams[s].f);int x=128,y=72;if(z>2){float X=128+dot(d,cams[s].r)*FOC/z,Y=72-dot(d,cams[s].u)*FOC/z;if(X>=4&&X<252&&Y>=4&&Y<140){x=X;y=Y;if(zb[s][(y*SS)*VW*SS+x*SS]<=1/z+.004f)vis|=1<<k;}}r[18+k*2]=x;r[19+k*2]=y;}
  r[46]=vis;r[47]=vis>>8;r[48]=lx[s];r[49]=ly[s];float cu=0;for(int i=-1;i<=2;i++)cu+=curv(c,s+KD+i)/4;r[50]=(u8)(int8_t)max(-120.f,min(120.f,cu*100));
  for(auto&q:c.gt){float ds=q.s-(s+KD);ds-=N*floorf(ds/N+.5f);if(ds>=-.5f&&ds<.5f){V d=loc(c,q.s,q.x,q.y)-cams[s].p;float z=dot(d,cams[s].f);r[51]=1;r[52]=128+dot(d,cams[s].r)*FOC/z;r[53]=72-dot(d,cams[s].u)*FOC/z;ng++;}}
  sc.insert(sc.end(),r,r+64);}
 auto wr=[&](string ex,vector<u8>&v){FILE*o=fopen((string("gen/")+c.name+ex).c_str(),"wb");fwrite(v.data(),1,v.size(),o);fclose(o);};
 wr(".vid",E.stream);wr(".side",sc);vector<u8>pl;for(int i=0;i<16;i++)pl.push_back(c.pal.sms(i));wr(".pal",pl);
 // decode check + previews from the emitted bytes
 {vector<u8>v(448*64,0);for(int i=0;i<16;i++)memset(&v[(SOLID0+i)*64],i,64);u16 nt[NC]={0};size_t p=0;double tot=0;int bad=0;
  for(int s=0;s<=N;s++){while(E.stream[p]==255)p=(p|16383)+1;int n=E.stream[p++];int pr=0;while(n--){int lo=E.stream[p++],hi=E.stream[p++];int t=((lo&0xe0)|(hi&0x3f)<<8)/32;if(lo&1){for(int y=0;y<8;y++)for(int x=0;x<8;x++){int q=0;for(int b=0;b<4;b++)q|=(E.stream[p+y*4+b]>>(7-x)&1)<<b;v[t*64+y*8+x]=q;}p+=32;}
     else{if(lo&2)pr=E.stream[p++];for(int y=0;y<8;y++,p++)for(int x=0;x<8;x++)v[t*64+y*8+x]=(E.stream[p]>>(7-x)&1)?pr>>4:pr&15;}}
   while(int n=E.stream[p++]){int ad=(E.stream[p]|E.stream[p+1]<<8)-0x7800;p+=2;for(int i=0;i<n/2;i++,p+=2)nt[ad/2-96+i]=E.stream[p]|E.stream[p+1]<<8;}
   vector<u8>o(VW*VH);for(int i=0;i<NC;i++){T8 t;memcpy(t.p,&v[(nt[i]&511)*64],64);t=Enc::flip(t,nt[i]>>9&3);for(int y=0;y<8;y++)memcpy(&o[(i/TW*8+y)*VW+i%TW*8],t.p+y*8,8);}
   int w=0;for(int i=0;i<VW*VH;i++)w+=o[i]!=all[(size_t)(s%N)*VW*VH+i];tot+=w;
   if(s%25==0){char n[99];sprintf(n,"shots/dec%d_%03d.ppm",id,s);ppm(n,o.data(),VW,VH,c.pal);}}
  printf("%s: %d steps, %zu KB, %ld uploads/step max %d (raw %.0f%%), %ld cells/step, wrong px %.2f%%, coils %d, line hits %d, tris %zu\n",c.name,N,E.stream.size()/1024,E.nup/N,E.maxup,100.*E.raw/E.nup,E.cells/N,100*tot/N/VW/VH,ng,hits,c.m.t.size());}
}

#endif
