#define LIB
#include <array>
#include "course.cpp"
#include "font.h"
static Pal SP(){Pal p=mk({{3,0,3},{0,0,0},{1,1,1},{2,2,2},{3,3,3},{2,0,0},{3,0,0},{0,0,2},{0,1,3},{0,1,0},{0,3,0},{2,2,0},{3,3,0},{1,0,2},{2,1,3},{3,2,0}});p.first=1;return p;}
struct Liv{Col b,t;};
static void loft(Mesh&m,int n,vector<array<float,5>>s,Col k,Col k2,float rot=0){size_t z0=m.t.size();auto P=[&](int i,int j){float a=(j+rot)*2*M_PI/n;return V{s[i][1]+s[i][3]*cosf(a),s[i][2]+s[i][4]*sinf(a),s[i][0]};};
 for(size_t i=0;i+1<s.size();i++)for(int j=0;j<n;j++)m.quad(P(i,j),P(i,j+1),P(i+1,j+1),P(i+1,j),(sinf((j+.5f+rot)*2*M_PI/n)>.3f)?k:k2);
 for(int e=0;e<2;e++){int i=e?s.size()-1:0;for(int j=1;j+1<n;j++)m.tri(P(i,0),P(i,j),P(i,j+1),e?k2:Col{2,2,2});}++g_part;for(;z0<m.t.size();z0++)m.t[z0].hid=g_part;}
static void plate(Mesh&m,V a,V b,V c,V d,float t,Col k){V n{0,t,0};V v[8]={a-n,b-n,c-n,d-n,a+n,b+n,c+n,d+n};m.hex(v,k);}
static void disc(Mesh&m,V c,float r,Col k){for(int i=0;i<8;i++){float a=i*M_PI/4,b=a+M_PI/4;m.tri(c,c+V{r*cosf(a),r*sinf(a),0},c+V{r*cosf(b),r*sinf(b),0},k,true);}}
#include <array>
static Mesh craft(int ty,Liv L,bool fl){Mesh m;Col dk={1,1,1},gy={2,2,2},gl={0,1,3},hot={3,3,0},w={3,3,3};float fk=fl?1.25f:1;
 if(ty==0){ // SKIMMER: long hull, swept wings, twin pods
  loft(m,6,{{-3.f,0,0,.75f,.6f},{-1,0,.05f,1.f,.75f},{1.5f,0,0,.7f,.5f},{4.f,0,-.15f,.12f,.1f}},L.b,L.t);
  loft(m,5,{{-.9f,0,.65f,.35f,.25f},{.3f,0,.72f,.42f,.35f},{1.6f,0,.45f,.2f,.1f}},gl,dk,.25f);
  for(int s=-1;s<=1;s+=2){plate(m,{s*.7f,0,1.3f},{s*3.6f,-.45f,-1.4f},{s*3.7f,-.45f,-2.6f},{s*.7f,0,-1.9f},.12f,L.b);plate(m,{s*2.2f,-.12f,-.3f},{s*2.8f,-.2f,-.9f},{s*2.8f,-.2f,-2.3f},{s*2.2f,-.12f,-2.2f},.18f,L.t);
   loft(m,6,{{-3.1f,s*1.7f,-.25f,.5f,.5f},{-.6f,s*1.7f,-.25f,.55f,.55f},{.4f,s*1.7f,-.25f,.25f,.25f}},gy,dk);disc(m,{s*1.7f,-.25f,-3.16f},.42f*fk,hot);disc(m,{s*1.7f,-.25f,-3.2f},.2f*fk,w);
   V v[8]={{s*3.5f,-.5f,-1.4f},{s*3.8f,-.5f,-1.4f},{s*3.8f,-.5f,-2.9f},{s*3.5f,-.5f,-2.9f},{s*3.7f,.75f,-2.2f},{s*3.8f,.75f,-2.2f},{s*3.8f,.75f,-3.f},{s*3.7f,.75f,-3.f}};m.hex(v,L.t);}}
 else if(ty==1){ // RAY: broad blended delta with a single slot engine
  loft(m,6,{{-2.4f,0,0,1.5f,.5f},{0,0,.1f,1.4f,.65f},{2.8f,0,0,.3f,.15f}},L.b,L.t);loft(m,5,{{-.4f,0,.55f,.3f,.2f},{.7f,0,.6f,.4f,.3f},{1.8f,0,.3f,.2f,.1f}},gl,dk,.25f);
  for(int s=-1;s<=1;s+=2){plate(m,{s*.6f,.05f,2.2f},{s*3.9f,.5f,-1.8f},{s*3.4f,.4f,-2.6f},{s*.8f,.05f,-2.3f},.16f,L.b);plate(m,{s*1.1f,.24f,.9f},{s*2.9f,.52f,-1.2f},{s*2.6f,.5f,-1.8f},{s*1.1f,.24f,-.6f},.06f,L.t);
   V v[8]={{s*1.f,.3f,-1.f},{s*1.2f,.3f,-1.f},{s*1.2f,.3f,-2.5f},{s*1.f,.3f,-2.5f},{s*1.6f,1.5f,-2.f},{s*1.7f,1.5f,-2.f},{s*1.7f,1.5f,-2.7f},{s*1.6f,1.5f,-2.7f}};m.hex(v,gy);}
  V q[8]={{-1.1f,-.25f,-2.5f},{1.1f,-.25f,-2.5f},{1.1f,.25f,-2.5f},{-1.1f,.25f,-2.5f},{-1.1f*fk,-.18f*fk,-2.6f},{1.1f*fk,-.18f*fk,-2.6f},{1.1f*fk,.18f*fk,-2.6f},{-1.1f*fk,.18f*fk,-2.6f}};m.hex(q,hot,true);}
 else if(ty==3){ // MANTIS: forward-swept wings, twin tail booms
  loft(m,6,{{-2.f,0,0,.85f,.6f},{0,0,.1f,1.f,.8f},{2.2f,0,0,.55f,.4f},{3.4f,0,-.1f,.12f,.1f}},L.b,L.t);loft(m,5,{{-.6f,0,.65f,.35f,.25f},{.6f,0,.72f,.45f,.35f},{1.9f,0,.35f,.2f,.1f}},gl,dk,.25f);
  for(int s=-1;s<=1;s+=2){plate(m,{s*.7f,0,-.3f},{s*3.9f,-.35f,2.f},{s*3.9f,-.35f,1.f},{s*.7f,0,-1.9f},.12f,L.b);plate(m,{s*3.f,-.1f,1.35f},{s*3.9f,-.2f,2.05f},{s*3.9f,-.2f,1.05f},{s*3.f,-.1f,.35f},.07f,L.t);
   loft(m,5,{{-3.3f,s*1.5f,.05f,.34f,.34f},{.2f,s*1.5f,.05f,.4f,.4f},{1.f,s*1.5f,.05f,.15f,.15f}},gy,dk);disc(m,{s*1.5f,.05f,-3.36f},.32f,hot);
   V v[8]={{s*1.45f,.3f,-2.f},{s*1.6f,.3f,-2.f},{s*1.6f,.3f,-3.3f},{s*1.45f,.3f,-3.3f},{s*1.9f,1.6f,-2.9f},{s*2.f,1.6f,-2.9f},{s*2.f,1.6f,-3.6f},{s*1.9f,1.6f,-3.6f}};m.hex(v,L.t);}}
 else if(ty==4){ // COMET: a needle with a tail ring of three burners
  loft(m,6,{{-2.6f,0,0,.6f,.6f},{-.5f,0,0,.8f,.7f},{2.f,0,0,.5f,.4f},{5.f,0,0,.06f,.06f}},L.b,L.t);loft(m,5,{{-.7f,0,.6f,.28f,.2f},{.4f,0,.66f,.36f,.3f},{1.8f,0,.4f,.18f,.1f}},gl,dk,.25f);
  for(int k=0;k<3;k++){float a=M_PI/2+k*2.0944f;V d={cosf(a),sinf(a),0},n={-d.y,d.x,0};V v[8];for(int e=0;e<2;e++){V o=n*(e?.1f:-.1f);v[e*4]=d*.5f+o+V{0,0,.2f};v[e*4+1]=d*2.6f+o+V{0,0,-1.6f};v[e*4+2]=d*2.6f+o+V{0,0,-2.6f};v[e*4+3]=d*.5f+o+V{0,0,-2.3f};}m.hex(v,k?L.t:L.b);
   loft(m,5,{{-3.2f,d.x*2.6f,d.y*2.6f,.42f,.42f},{-1.2f,d.x*2.6f,d.y*2.6f,.34f,.34f},{-.3f,d.x*2.6f,d.y*2.6f,.1f,.1f}},gy,dk);disc(m,{d.x*2.6f,d.y*2.6f,-3.26f},.36f,hot);}}
 else if(ty==5){ // BASTION: armoured slab between two huge drums
  loft(m,6,{{-2.4f,0,.1f,1.3f,.8f},{.4f,0,.15f,1.5f,.95f},{2.6f,0,-.05f,.8f,.4f}},L.b,L.t);loft(m,5,{{-.8f,0,.95f,.4f,.25f},{.3f,0,1.f,.5f,.35f},{1.5f,0,.65f,.25f,.1f}},gl,dk,.25f);
  for(int s=-1;s<=1;s+=2){loft(m,8,{{-2.9f,s*2.6f,-.1f,.85f,.85f},{.8f,s*2.6f,-.1f,.95f,.95f},{2.f,s*2.6f,-.1f,.45f,.45f}},gy,dk);disc(m,{s*2.6f,-.1f,-2.96f},.7f,{3,2,0});disc(m,{s*2.6f,-.1f,-3.f},.4f,hot);
   plate(m,{s*1.f,.1f,1.2f},{s*2.2f,.1f,1.f},{s*2.2f,.1f,-1.8f},{s*1.f,.1f,-2.f},.2f,L.b);plate(m,{s*1.9f,.95f,.6f},{s*3.3f,.75f,.4f},{s*3.3f,.75f,-2.4f},{s*1.9f,.95f,-2.2f},.09f,L.t);}}
 else{ // THORN: slim hull inside four crossed fins with a big central burner
  loft(m,6,{{-2.6f,0,0,.85f,.85f},{-.8f,0,0,.95f,.95f},{1,0,0,.6f,.6f},{4.2f,0,0,.1f,.1f}},L.b,L.t);loft(m,5,{{0.f,0,.7f,.25f,.2f},{.8f,0,.7f,.35f,.3f},{1.9f,0,.4f,.2f,.1f}},gl,dk,.25f);
  for(int s=-1;s<=1;s+=2)for(int u=-1;u<=1;u+=2){V d=norm(V{(float)s,u*.6f,0}),n=norm(V{-d.y,d.x,0});V v[8];float R0=.7f,R1=3.3f;for(int e=0;e<2;e++){V o=n*(e?.1f:-.1f);v[e*4]=d*R0+o+V{0,0,-.3f};v[e*4+1]=d*R1+o+V{0,0,.5f};v[e*4+2]=d*R1+o+V{0,0,-1.1f};v[e*4+3]=d*R0+o+V{0,0,-2.4f};}m.hex(v,u>0?L.b:L.t);
   loft(m,5,{{-1.6f,d.x*3.3f,d.y*3.3f,.28f,.28f},{1.5f,d.x*3.3f,d.y*3.3f,.1f,.1f}},gy,dk);}
  disc(m,{0,0,-2.7f},.68f*fk,{3,2,0});disc(m,{0,0,-2.75f},.4f*fk,hot);disc(m,{0,0,-2.8f},.2f*fk,w);}
 return m;}
// perspective render of a mesh into a transparent sprite, 4x supersampled
static void spr(const Mesh&m,const Pal&p,int w,int h,float px,float roll,float pitch,float yaw,u8*o,bool outline){const int Q=4;FB f(w*Q,h*Q);float dist=26;Cam k{{0,0,-dist},{1,0,0},{0,1,0},{0,0,1},px/8.f*dist*Q,w*Q/2.f,h*Q/2.f};
 auto R=[&](V v){float c=cosf(yaw),s=sinf(yaw);v={v.x*c+v.z*s,v.y,-v.x*s+v.z*c};c=cosf(roll);s=sinf(roll);v={v.x*c+v.y*s,-v.x*s+v.y*c,v.z};c=cosf(pitch);s=sinf(pitch);return V{v.x,v.y*c+v.z*s,-v.y*s+v.z*c};};
 V L=norm(V{-.35f,.85f,-.4f});for(auto&t:m.t){V a=R(t.a),b=R(t.b),c=R(t.c);V n=norm(cross(b-a,c-a));if(n.z>0)n=n*-1;float l=t.emis?1:.35f+.75f*max(0.f,dot(n,L));if(!t.emis)l=l<.55f?.5f:l<.8f?.75f:1;Col q={t.col.r*l,t.col.g*l,t.col.b*l};draw(f,k,a,b,c,p.nearest(q));}
 vector<u8>r(w*h,0);for(int y=0;y<h;y++)for(int x=0;x<w;x++){int H[16]={0};for(int j=0;j<Q;j++)for(int i=0;i<Q;i++){int z=(y*Q+j)*w*Q+x*Q+i;if(f.z[z]>0)H[f.c[z]]++;}int n=0,b=0;for(int i=1;i<16;i++){n+=H[i];if(H[i]>H[b]||!b)b=H[i]?i:b;}if(n>=6)r[y*w+x]=b;}
 memcpy(o,r.data(),w*h);if(outline)for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(!r[y*w+x]){bool e=(x&&r[y*w+x-1])||(x<w-1&&r[y*w+x+1])||(y&&r[(y-1)*w+x])||(y<h-1&&r[(y+1)*w+x]);if(e)o[y*w+x]=1;}}
static void put816(vector<u8>&v,const u8*o,int w,int h){for(int y=0;y<h;y+=16)for(int x=0;x<w;x+=8)for(int e=0;e<2;e++){u8 t[64],q[32];for(int j=0;j<8;j++)memcpy(t+j*8,o+(y+e*8+j)*w+x,8);planar(t,q);v.insert(v.end(),q,q+32);}}
static void save(string n,vector<u8>&v){FILE*f=fopen(("gen/"+n).c_str(),"wb");fwrite(v.data(),1,v.size(),f);fclose(f);printf("%s %zu\n",n.c_str(),v.size());}
static void still(string n,const u8*o,int rows,Pal&p,vector<int>slots){ // slots: allowed vram tiles
 vector<array<u8,64>>u;vector<u16>mp(rows*32);int cnt=slots.size();vector<T8>c(rows*32);for(int i=0;i<rows*32;i++)for(int y=0;y<8;y++)memcpy(c[i].p+y*8,o+(i/32*8+y)*256+i%32*8,8);
 vector<T8>t;for(float th=0;;th=th*1.25f+2){t.clear();for(int k=0;k<16;k++){int n=0;for(auto&q:c){bool so=true;for(int z=0;z<64;z++)so&=q.p[z]==k;n+=so;}if(n){T8 q;memset(q.p,k,64);t.push_back(q);}}bool ok=true;for(int i=0;i<rows*32&&ok;i++){int bi=-1,bf=0;float bd=th+.01f;for(size_t j=0;j<t.size();j++)for(int k=0;k<4;k++){T8 q=Enc::flip(c[i],k);float d=0;for(int z=0;z<64&&d<bd;z++)d+=p.d2(q.p[z],t[j].p[z]);if(d<bd)bd=d,bi=j,bf=k;}
   if(bi<0){if((int)t.size()>=cnt){ok=false;break;}bi=t.size();t.push_back(c[i]);bf=0;}mp[i]=slots[bi]|bf<<9;}if(ok){printf("%s: %zu tiles, merge %.0f\n",n.c_str(),t.size(),th);break;}}
 // contiguous runs: [n][vram lo][hi] tiles..., then 0, then map
 vector<u8>v;for(int i=0;i<16;i++)v.push_back(p.sms(i));size_t i=0;while(i<t.size()){size_t j=i+1;while(j<t.size()&&slots[j]==slots[j-1]+1&&j-i<250)j++;int ad=slots[i]*32|0x4000;v.push_back(j-i);v.push_back(ad&255);v.push_back(ad>>8);for(;i<j;i++){u8 q[32];planar(t[i].p,q);v.insert(v.end(),q,q+32);}}
 v.push_back(0);v.push_back(rows);for(u16 m:mp){v.push_back(m&255);v.push_back(m>>8);}if(v.size()>16384){printf("still too big\n");exit(1);}save(n+".still",v);ppm(("shots/"+n+".ppm").c_str(),o,256,rows*8,p);}
static void text3d(Mesh&m,const char*s,V o,float k,float dz,Col a,Col b){for(int i=0;s[i];i++){const char*g=glyph(s[i]);if(!g)continue;for(int y=0;y<7;y++)for(int x=0;x<5;x++)if(g[y*5+x]=='1'){float X=(i*6+x)*k+(6-y)*k*.25f,Y=(6-y)*k;V v[8];for(int e=0;e<2;e++){float z=e?dz:0;float K=e?.0f:k*.25f;
   v[e*4]=o+V{X,Y,z};v[e*4+1]=o+V{X+k,Y,z};v[e*4+2]=o+V{X+k+k*.25f,Y+k,z};v[e*4+3]=o+V{X+k*.25f,Y+k,z};}
   m.quad(v[0],v[1],v[2],v[3],y<3?a:b,true);m.quad(v[0],v[1],v[5],v[4],{1,0,0},true);m.quad(v[1],v[2],v[6],v[5],{1,0,0},true);m.quad(v[2],v[3],v[7],v[6],{2,0,0},true);m.quad(v[3],v[0],v[4],v[7],{2,0,0},true);}}}
static void place(Course&c,const Cam&k,const Mesh&m,V pos,float sc,float roll,float yaw,float pit,FB&f){auto R=[&](V v){float C=cosf(yaw),s=sinf(yaw);v={v.x*C+v.z*s,v.y,-v.x*s+v.z*C};C=cosf(roll);s=sinf(roll);v={v.x*C+v.y*s,-v.x*s+v.y*C,v.z};C=cosf(pit);s=sinf(pit);v={v.x,v.y*C+v.z*s,-v.y*s+v.z*C};v=v*sc+pos;return k.p+k.r*v.x+k.u*v.y+k.f*v.z;};
 V L=norm(k.u*.8f-k.f*.5f+k.r*-.3f);Cam q=k;q.foc*=SS;q.cx*=SS;q.cy*=SS;for(auto&t:m.t){V a=R(t.a),b=R(t.b),d=R(t.c);V n=norm(cross(b-a,d-a));if(dot(n,k.f)>0)n=n*-1;float l=t.emis?1:.4f+.7f*max(0.f,dot(n,L));if(!t.emis)l=l<.55f?.5f:l<.8f?.75f:1;draw(f,q,a,b,d,c.pal.nearest({t.col.r*l,t.col.g*l,t.col.b*l}));}}
int assets_main(){Pal p=SP();vector<u8>v;Liv pl{{3,3,3},{3,2,0}};Liv rv[5]={{{3,0,0},{2,2,2}},{{0,1,3},{3,3,3}},{{0,3,0},{1,1,1}},{{3,3,0},{1,1,1}},{{2,1,3},{3,3,3}}};
 vector<u8>sheet;auto addsh=[&](const u8*o,int w,int h){int x0=sheet.size();(void)x0;};
 vector<u8>cs(320*320,0);int cy=0;auto blit=[&](const u8*o,int w,int h,int X,int Y){for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(X+x<320&&Y+y<320)cs[(Y+y)*320+X+x]=o[y*w+x];};
 for(int c=0;c<3;c++){v.clear();for(int pi=-1;pi<=1;pi++)for(int b=-3;b<=3;b++){u8 o[40*32];spr(craft(c,pl,(b+pi)&1),p,40,32,38,b*.27f,-.2f-pi*.22f,b*.09f,o,true);put816(v,o,40,32);blit(o,40,32,(b+3)*42,(c*3+pi+1)*20);}save("player"+to_string(c)+".bin",v);}
 for(int r=0;r<5;r++){v.clear();for(int k=0;k<14;k++)for(int b=-1;b<=1;b++){u8 o[32*16];float w=min(31.f,max(13.f,40*14.f/(14+4*(k-1))));spr(craft(r%3,rv[r],k&1),p,32,16,w,b*.4f,-.12f,b*.1f,o,k<6);put816(v,o,32,16);if(b==0)blit(o,32,16,(k%10)*32,190+r*17);}save("rival"+to_string(r)+".bin",v);}
 for(int c=0;c<3;c++)for(int h=0;h<2;h++){v.clear();for(int a=0;a<10;a++){u8 o[64*48];spr(craft(c,pl,a&1),p,64,48,58,0,-.42f,(h*10+a)*2*M_PI/20,o,true);put816(v,o,64,48);if(a==3)blit(o,64,48,c*100+h*50,275);}save("show"+to_string(c*2+h)+".bin",v);}
 // effects: explosion x4, bolt, spark, then countdown glyphs
 v.clear();Rng r{99};for(int e=0;e<4;e++){Mesh m;Rng q{5};for(int i=0;i<26;i++){V d=norm({q.r(-1,1),q.r(-1,1),q.r(-1,1)});float R=(1+e*.9f)*q.r(.5f,1.1f),s=(e<2?1.7f:1.2f)-e*.22f;V x=norm(cross(d,{0,1,.3f})),y=cross(d,x);Col k=i%3==0?Col{3,3,3}:i%3==1?Col{3,3,0}:e>1?Col{3,0,0}:Col{3,2,0};if(e==3&&i%3!=1)k={2,0,0};m.tri(d*R+x*s,d*R-x*s*.6f+y*s,d*R-y*s,k,true);}u8 o[256];spr(m,p,16,16,16,0,0,0,o,false);put816(v,o,16,16);}
 auto gem=[&](float R,Col a,Col b,int w,int h,float px){Mesh m;V t{0,R,0},u{0,-R,0};for(int i=0;i<4;i++){float A=i*M_PI/2+.4f,B=A+M_PI/2;V x{R*cosf(A),0,R*sinf(A)},y{R*cosf(B),0,R*sinf(B)};m.tri(t,x,y,i&1?a:b,true);m.tri(u,x,y,i&1?b:a,true);}vector<u8>o(w*h);spr(m,p,w,h,px,0,0,0,o.data(),true);put816(v,o.data(),w,h);};
 gem(3,{3,3,3},{0,1,3},16,16,14);gem(3,{3,3,3},{0,1,3},8,16,8);gem(4,{3,3,0},{3,0,0},16,16,15);gem(3,{3,3,0},{3,0,0},8,16,8);gem(2,{3,3,3},{3,3,0},16,16,16);save("fx.bin",v);
 v.clear();const char*cd[4]={"3","2","1","GO"};for(int i=0;i<4;i++){Mesh m;int L=strlen(cd[i]);text3d(m,cd[i],{0,0,0},1,2,{3,3,0},{3,2,0});for(auto&t:m.t)for(V*q:{&t.a,&t.b,&t.c}){q->x-=(L*6-.0f)/2.f;q->y-=3.5f;q->x*=L==2?.62f:1;}u8 o[256];spr(m,p,16,16,16,0,0,.0f,o,true);put816(v,o,16,16);}save("count.bin",v);
 vector<u8>sp;for(int i=0;i<16;i++)sp.push_back(i?p.sms(i):0);save("sprite.pal",sp);ppm("shots/sprites.ppm",cs.data(),320,320,p);
 // font: tiles 112..167 = '#'..'Z'; first five are bar pieces
 v.clear();for(int ch=35;ch<=90;ch++){u8 t[64]={0};if(ch<40){int w=(ch-35)*2;for(int y=1;y<7;y++)for(int x=0;x<8;x++)t[y*8+x]=x<w?(y==1?1:2):(y==6?1:0);}
  else if(ch==40){for(int x=0;x<8;x++)t[3*8+x]=2;}
  else if(const char*g=glyph(ch))for(int y=0;y<7;y++)for(int x=0;x<5;x++)if(g[y*5+x]=='1')t[y*8+x+1]=t[y*8+x+2]=1;u8 q[32];planar(t,q);v.insert(v.end(),q,q+32);}save("font.bin",v);
 // ---- stills
 vector<int>S;for(int i=168;i<448;i++)S.push_back(i);vector<int>SB=S;for(int i=0;i<96;i++)SB.push_back(i);
 {Course c;setup(c,0);FB f(512,384);Cam k=camAt(c,138);k.p=k.p+V{0,9,0};k.cy=110;k.cx=128;k.foc=120;Mesh logo;text3d(logo,"VOLTA",{-26,8.f,30},1.7f,4,{3,3,3},{3,3,0});text3d(logo,"GORGE",{-26,-5.4f,30},1.7f,4,{3,3,0},{3,2,0});
  auto keep=c.m.t;renderCam(c,k,138,f,256,192,75);for(auto&z:f.z)z=min(z,1/60.f);place(c,k,logo,{1.5f,5.5f,0},1,0,0,-.0f,f);
  place(c,k,craft(0,pl,true),{-7,-6.5f,17},1.25f,-.45f,.5f,-.25f,f);place(c,k,craft(1,rv[1],true),{9.5f,-6.f,24},1.1f,.4f,-.45f,-.2f,f);place(c,k,craft(2,rv[0],true),{4,-9.5f,30},1,.2f,-.2f,-.2f,f);
  vector<u8>o(256*192);down(f,o.data(),256,192,c.pal);still("title",o.data(),24,c.pal,SB);}
 int vs[3]={136,40,196};for(int i=0;i<3;i++){Course c;setup(c,i);FB f(512,192);Cam k=camAt(c,vs[i]);k.p=k.p+V{0,i==2?4.f:11.f,0};k.cy=48;k.foc=110;renderCam(c,k,vs[i],f,256,96,75);vector<u8>o(256*96);down(f,o.data(),256,96,c.pal);still("view"+to_string(i),o.data(),12,c.pal,S);}
 {Course c;c.N=9999;c.pal=mk({{0,0,0},{3,3,3},{3,3,0},{3,2,0},{0,0,1},{0,1,1},{0,1,2},{1,1,1},{1,1,2},{2,2,2},{1,2,2},{0,2,2},{2,1,0},{1,0,0},{0,0,2},{0,3,3}});FB f(512,384);fill(f.z.begin(),f.z.end(),1e-6f);fill(f.c.begin(),f.c.end(),4);Mesh m;Cam k{{0,6,-24},{1,0,0},{0,.985f,.17f},{0,-.17f,.985f},150,128,84};
  for(int z=0;z<9;z++)for(int x=-5;x<5;x++)m.quad({x*5.f,-4,z*5.f-15},{x*5.f+5,-4,z*5.f-15},{x*5.f+5,-4,z*5.f-10},{x*5.f,-4,z*5.f-10},(x+z)&1?Col{0,1,2}:Col{0,1,1},true);
  for(int z=0;z<8;z++)for(int s=-1;s<=1;s+=2){m.quad({s*20.f,-4,z*5.f-15},{s*20.f,-4,z*5.f-10},{s*15.f,14,z*5.f-10},{s*15.f,14,z*5.f-15},z&1?Col{1,1,2}:Col{0,0,2},true);m.quad({s*19.3f,-1,z*5.f-14},{s*19.3f,-1,z*5.f-12},{s*17.7f,5,z*5.f-12},{s*17.7f,5,z*5.f-14},{0,3,3},true);}
  m.quad({-20,-4,25},{20,-4,25},{16,14,25},{-16,14,25},{0,0,1},true);for(int i=0;i<4;i++)m.quad({-13+i*7.f,0,24.8f},{-8.f+i*7,0,24.8f},{-8.f+i*7,8,24.8f},{-13+i*7.f,8,24.8f},i&1?Col{3,2,0}:Col{2,1,0},true);
  for(int i=0;i<16;i++){float a=i*M_PI/8,b=a+M_PI/8;m.tri({0,-3.3f,0},{7*cosf(a),-3.3f,7*sinf(a)},{7*cosf(b),-3.3f,7*sinf(b)},i&1?Col{2,2,2}:Col{1,2,2},true);m.quad({7*cosf(a),-3.3f,7*sinf(a)},{7*cosf(b),-3.3f,7*sinf(b)},{7.6f*cosf(b),-4,7.6f*sinf(b)},{7.6f*cosf(a),-4,7.6f*sinf(a)},{3,3,0},true);}
  c.m=m;place(c,{{0,6,-24},k.r,k.u,k.f,150,128,84},Mesh(),{0,0,0},1,0,0,0,f);Cam q=k;q.foc*=2;q.cx*=2;q.cy*=2;for(auto&t:m.t)draw(f,q,t.a,t.b,t.c,c.pal.nearest(t.col));vector<u8>o(256*192);down(f,o.data(),256,192,c.pal);
  for(int y=0;y<24;y++)for(int x=0;x<32;x++)if(y>=15)for(int j=0;j<8;j++)memset(&o[(y*8+j)*256+x*8],y==15&&j<2?3:0,8);still("hangar",o.data(),24,c.pal,S);}
}
