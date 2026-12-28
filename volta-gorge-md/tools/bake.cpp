// Bakes the original Volta Gorge courses and craft into real-time 3D data for the 32X.
#include "orig/assets.cpp"
#include <set>
#include <functional>
static const float U=64;                       // world units -> 1/64
static const int NMAT=22,NFOG=8;               // course palette: 22 lit materials x 8 fog steps
static int q(float v){return (int)floorf(v*U+.5f);}
static int c555(Col k){auto f=[](float v){int i=(int)(v*31/3+.5f);return i<0?0:i>31?31:i;};return f(k.r)|f(k.g)<<5|f(k.b)<<10;}
static Col mix(Col a,Col b,float t){return{a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};}
struct Face{V v[4];int n;Col lit;float s;int part;bool emis;};
static vector<Face> faces(const vector<Tri>&t){vector<Face>o;for(size_t i=0;i<t.size();i++){auto eq=[](V a,V b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};Face f;f.s=t[i].s;f.part=t[i].hid;f.emis=t[i].emis;f.lit=t[i].col;f.v[0]=t[i].a;f.v[1]=t[i].b;f.v[2]=t[i].c;f.n=3;
  if(i+1<t.size()&&eq(t[i].a,t[i+1].a)&&eq(t[i].c,t[i+1].b)&&t[i].hid==t[i+1].hid){f.v[3]=t[i+1].c;f.n=4;i++;}o.push_back(f);}return o;}
static V nrm(const Face&f){V n=cross(f.v[1]-f.v[0],f.v[2]-f.v[0]);if(f.n==4)n=n+cross(f.v[2]-f.v[0],f.v[3]-f.v[0]);return norm(n);}
static V ctr(const Face&f){V c{0,0,0};for(int i=0;i<f.n;i++)c=c+f.v[i];return c*(1.f/f.n);}
static void orient(vector<Face>&f){map<int,pair<V,int>>c;for(auto&k:f)if(k.part){auto&p=c[k.part];p.first=p.first+ctr(k);p.second++;}
 for(auto&k:f)if(k.part){V m=c[k.part].first*(1.f/c[k.part].second);if(dot(nrm(k),ctr(k)-m)<0){if(k.n==4)swap(k.v[1],k.v[3]);else swap(k.v[1],k.v[2]);}}}
FILE*O;
static void arr(const char*ty,string nm,const vector<int>&v){fprintf(O,"const %s %s[%zu]={",ty,nm.c_str(),v.size()?v.size():1);for(size_t i=0;i<v.size();i++)fprintf(O,"%s%d,",i%24?"":"\n",v[i]);fprintf(O,"};\n");}
static void course(int id){Course c;setup(c,id);auto rot=c.rot;
 // rebuild without the rotors: they really spin now
 {Course d;setup(d,id);d.rot.clear();d.m.t.clear();d.cp=c.cp;build(d);c=d;}
 int N=c.N;string P="c"+to_string(id)+"_";V L=norm(V{.45f,.8f,-.35f});
 auto light=[&](const Face&f){float l=f.emis?1:.40f+.66f*fabsf(dot(nrm(f),L));if(l>1)l=1;Col k=f.lit;return Col{k.r*l,k.g*l,k.b*l};};
 vector<vector<Face>>ring(N),back(N),front(N);auto all=faces(c.m.t);orient(all);
 // boxes: drop faces a forward-flying camera never sees (far side, slivers, undersides below the floor)
 {vector<Face>o;int cut=0;for(auto&f:all){if(f.part){Fr k=frame(c,f.s);V n=nrm(f);V e=cross(f.v[1]-f.v[0],f.v[2]-f.v[0]);if(f.n==4)e=e+cross(f.v[2]-f.v[0],f.v[3]-f.v[0]);float area=len(e)*.5f;bool low=true;for(int i=0;i<f.n;i++)low&=dot(f.v[i]-k.o,k.u)<-6.4f;
   if(dot(n,k.f)>.85f||area<.45f||(low&&n.y<-.5f)){cut++;continue;}}o.push_back(f);}all=o;printf("  %d hidden faces cut; ",cut);}
 for(auto&f:all){f.lit=light(f);int s=((int)floorf(f.s)%N+N)%N;
  // tower / mesa scenery stands behind the canyon wall, everything else inside it
  Fr k=frame(c,f.s);V d=ctr(f)-k.o;float x=fabsf(dot(d,k.r)),y=dot(d,k.u);
  if(!f.part)ring[s].push_back(f);else if(c.kind!=2&&(x>19||y>17)&&f.part)back[s].push_back(f);else front[s].push_back(f);}
 // materials: k-means over lit colours, weighted by use
 map<int,int>h;vector<Col>src;for(auto*g:{&ring,&back,&front})for(auto&l:*g)for(auto&f:l){src.push_back(f.lit);}
 vector<Col>m;m.push_back(src[0]);auto D=[](Col a,Col b){float r=a.r-b.r,g=a.g-b.g,e=a.b-b.b;return r*r*3+g*g*4+e*e*2;};
 while((int)m.size()<NMAT){float bd=-1;Col b{};for(auto&k:src){float d=1e9;for(auto&q:m)d=min(d,D(k,q));if(d>bd)bd=d,b=k;}m.push_back(b);}
 for(int it=0;it<20;it++){vector<Col>s(NMAT,Col{0,0,0});vector<int>n(NMAT,0);for(auto&k:src){int b=0;for(int i=1;i<NMAT;i++)if(D(k,m[i])<D(k,m[b]))b=i;s[b].r+=k.r;s[b].g+=k.g;s[b].b+=k.b;n[b]++;}for(int i=0;i<NMAT;i++)if(n[i])m[i]={s[i].r/n[i],s[i].g/n[i],s[i].b/n[i]};}
 auto mat=[&](Col k){int b=0;for(int i=1;i<NMAT;i++)if(D(k,m[i])<D(k,m[b]))b=i;return b;};
 vector<int>pal;for(int i=0;i<NMAT;i++)for(int f=0;f<NFOG;f++)pal.push_back(c555(mix(m[i],c.fog,f*.88f/(NFOG-1))));
 arr("u16",P+"pal",pal);vector<int>sk;for(int i=0;i<14;i++){float t=i/13.f*3;int a=min(2,(int)t);sk.push_back(c555(mix(c.sky[a],c.sky[a+1],t-a)));}arr("u16",P+"sky",sk);
 // path frames
 vector<int>nd,fl;for(int s=0;s<N;s++){Fr k=frame(c,s);for(V v:{k.o})for(float t:{v.x,v.y,v.z})nd.push_back(q(t));for(V v:{k.r,k.u,k.f})for(float t:{v.x,v.y,v.z})nd.push_back((int)lroundf(t*16384));nd.push_back((int)lroundf(max(-.5f,min(.5f,curv(c,s)))*4096));fl.push_back(inTun(c,s)&&inTun(c,s+1));}
 arr("s16",P+"node",nd);arr("u8",P+"tun",fl);
 // geometry chunks. verts deduped per segment; face = n|cull<<7, mat, 4 indices
 vector<int>vt,fc,ix;size_t mv=0,mf=0;for(int s=0;s<N;s++){vector<array<int,3>>v;vector<int>f;int cnt[3];
  // ring first: 20 fixed verts so neighbouring segments can be merged at a distance
  bool tn=fl[s];V p[10];int nring=0;for(int e=0;e<2;e++){prof(c,s+e,tn,p);for(int i=0;i<10;i++){V w=loc(c,s+e,p[i].x,p[i].y);v.push_back({q(w.x),q(w.y),q(w.z)});}}
  auto add=[&](Face&k){vector<int>id;for(int i=0;i<k.n;i++){array<int,3>a={q(k.v[i].x),q(k.v[i].y),q(k.v[i].z)};int j=0;for(;j<(int)v.size();j++)if(v[j]==a)break;if(j==(int)v.size())v.push_back(a);id.push_back(j);}
   if(k.n==3)id.push_back(id[2]);f.push_back(k.n|(k.part?128:0));f.push_back(mat(k.lit)*NFOG);for(int i:id)f.push_back(i);};
  auto run=[&](vector<Face>&l){stable_sort(l.begin(),l.end(),[](const Face&a,const Face&b){return a.s>b.s;});size_t z=f.size();for(auto&k:l)add(k);return (int)(f.size()-z)/6;};
  cnt[0]=run(back[s]);cnt[1]=run(ring[s]);cnt[2]=run(front[s]);
  if(v.size()>255){printf("seg %d: %zu verts\n",s,v.size());exit(1);}
  mv=max(mv,v.size());mf=max(mf,f.size()/6);
  ix.push_back(vt.size()/3);ix.push_back(fc.size()/6);ix.push_back(v.size());for(int k:cnt)ix.push_back(k);
  for(auto&a:v)for(int k:a)vt.push_back(k);fc.insert(fc.end(),f.begin(),f.end());}
 arr("s16",P+"vert",vt);arr("u8",P+"face",fc);arr("u16",P+"seg",ix);
 // solids, coils, rotors in track space (s in 1/256 step, x,y in 1/64)
 vector<int>b;for(auto&k:c.bx)if(k.solid){b.push_back((int)lroundf(k.s*256));b.push_back((int)lroundf(k.hs*256));for(float t:{k.x,k.y,k.hx,k.hy})b.push_back(q(t));}arr("s32",P+"box",b);
 vector<int>g;for(auto&k:c.gt){g.push_back((int)lroundf(k.s*256));g.push_back(q(k.x));g.push_back(q(k.y));}arr("s32",P+"coil",g);
 vector<int>r;for(auto&k:rot){r.push_back(k.first*256);r.push_back((int)lroundf(k.second*1024/(2*M_PI))&1023);}arr("s32",P+"rot",r);
 // cross-sections for collision, both kinds
 vector<int>pr;for(int s=0;s<N;s++){V p[10];prof(c,s,fl[s],p);for(int i=0;i<10;i++){pr.push_back(q(p[i].x));pr.push_back(q(p[i].y));}}arr("s16",P+"prof",pr);
 // racing line in track space: DP over a 21x13 grid of 1-unit cells
 const int GW=19,GH=11;const int G=GW*GH;auto gx=[&](int g){return (g%GW-9)*1.f;};auto gy=[&](int g){return (g/GW-4)*1.f;};
 c.rot=rot;vector<vector<char>>so(N,vector<char>(G));for(int s=0;s<N;s++)for(int i=0;i<G;i++){bool t=false;for(int e=-1;e<=1;e++)t|=solidAt(c,loc(c,s+e*.33f,gx(i),gy(i)),s+e*.33f);so[s][i]=t;}
 vector<vector<float>>cl(N,vector<float>(G));for(int s=0;s<N;s++)for(int i=0;i<G;i++){if(so[s][i]){cl[s][i]=80;continue;}float mn=4;for(int j=0;j<G;j++)if(so[s][j]){float dx=i%GW-j%GW,dy=i/GW-j/GW;mn=min(mn,sqrtf(dx*dx+dy*dy));}cl[s][i]=(4-mn)*2.2f+.05f*fabsf(gx(i))+.12f*fabsf(gy(i));}
 vector<vector<float>>dp(2*N,vector<float>(G,1e9));vector<vector<int>>bk(2*N,vector<int>(G,0));for(int i=0;i<G;i++)dp[0][i]=cl[0][i];
 for(int s=1;s<2*N;s++)for(int i=0;i<G;i++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int x=i%GW+dx,y=i/GW+dy;if(x<0||y<0||x>=GW||y>=GH)continue;float v=dp[s-1][y*GW+x]+cl[s%N][i]+(abs(dx)+abs(dy))*.6f;if(v<dp[s][i])dp[s][i]=v,bk[s][i]=y*GW+x;}
 vector<float>lx(N),ly(N);int e=min_element(dp[2*N-1].begin(),dp[2*N-1].end())-dp[2*N-1].begin(),hits=0;for(int s=2*N-1;s>=0;s--){if(s>=N/2&&s<N/2+N){lx[s%N]=gx(e);ly[s%N]=gy(e);hits+=so[s%N][e];}e=bk[s][e];}
 for(int it=0;it<2;it++){auto a=lx,b=ly;for(int s=0;s<N;s++){lx[s]=(a[(s+N-1)%N]+2*a[s]+a[(s+1)%N])/4;ly[s]=(b[(s+N-1)%N]+2*b[s]+b[(s+1)%N])/4;}}
 vector<int>ln;for(int s=0;s<N;s++){ln.push_back(q(lx[s]));ln.push_back(q(ly[s]));}arr("s16",P+"line",ln);
 // sliding hazards (Frontier courses) and pickups, both placed around the finished racing line
 auto near=[&](float s,float gap){for(auto&k:c.bx)if(k.solid){float d=s-k.s;d-=N*floorf(d/N+.5f);if(fabsf(d)<gap)return true;}for(auto&k:c.gt){float d=s-k.s;d-=N*floorf(d/N+.5f);if(fabsf(d)<gap*.6f)return true;}return false;};
 vector<int>mv_,pk;vector<int>used;Rng r2{c.seed*131+7};
 if(id>2)for(int s=26,n=0;s<N-18;s++){if(near(s,6)||inTun(c,s-4)!=inTun(c,s+4))continue;float x0=99,x1=-99,y0=99,y1=-99;for(int e=-4;e<=4;e++){int j=(s+e+N)%N;x0=min(x0,lx[j]);x1=max(x1,lx[j]);y0=min(y0,ly[j]);y1=max(y1,ly[j]);}
  bool t=inTun(c,s);float top=t?7.5f:15,x,y,hx,hy,amp;int ax=n&1;if(!ax){hx=2.4f;hy=(top+7)/2;y=(top-7)/2;amp=t?2.2f:3.f;x=x0+x1<=0?x1+2.4f+hx+amp:x0-2.4f-hx-amp;}
  else{hx=t?9.f:11.f;hy=1.5f;x=0;amp=2.f;y=y0+y1<=2?y1+2.2f+hy+amp:y0-2.2f-hy-amp;if(y<-6.5f)y=y1+2.2f+hy+amp;}
  for(int v:{s*256,q(x),q(y),q(hx),q(hy),ax|((int)(r2.r(0,1023))&~1),q(amp)})mv_.push_back(v);used.push_back(s);n++;s+=22;}
 arr("s32",P+"mov",mv_);
 for(int s=18,n=0;s<N-8;s++){if(near(s,3.5f)||inTun(c,s-3)!=inTun(c,s+3))continue;bool bad=false;for(int u:used)bad|=abs(u-s)<5;if(bad)continue;
  float dx=(n&1)?3.2f:-3.2f;int j=s%N;float x=lx[j]+dx;if(fabsf(x)>6.5f)x=lx[j]-dx;for(int v:{s*256+128,q(x),q(max(-4.f,min(5.f,ly[j]+(n%3-1)*1.2f))),n%3})pk.push_back(v);n++;s+=N/9;}
 arr("s32",P+"pick",pk);if(pk.size()/4>12)exit(3);
 for(int v:nd)if(abs(v)>32767){printf("%s: coordinate overflow\n",c.name);exit(4);}
 fprintf(O,"const Course course%d={%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%zu,%s,%zu,%s,%zu,%s,%zu,%s,%zu,%d,%d,%d,%d};\n",id,N,(P+"pal").c_str(),(P+"sky").c_str(),(P+"node").c_str(),(P+"tun").c_str(),(P+"vert").c_str(),(P+"face").c_str(),(P+"seg").c_str(),(P+"prof").c_str(),(P+"line").c_str(),(P+"box").c_str(),b.size()/6,(P+"coil").c_str(),g.size()/3,(P+"rot").c_str(),r.size()/2,(P+"mov").c_str(),mv_.size()/7,(P+"pick").c_str(),pk.size()/4,c555(c.sunc),mat(c.rim)*NFOG,id,id==3?1:id==4?2:0);
 printf("%s: %d segs, %zu verts, %zu faces (max/seg %zu v %zu f), %zu solids %zu coils %zu rotors %zu movers %zu pickups, line hits %d\n",c.name,N,vt.size()/3,fc.size()/6,mv,mf,b.size()/6,g.size()/3,r.size()/2,mv_.size()/7,pk.size()/4,hits);}
// craft: convex parts, outward faces with normals. colour slot 15 = body, 14 = trim (livery)
static void craft32(int id,bool lod){g_part=0;Liv L{{9,0,0},{0,9,0}};Mesh m=craft(id,L,false);auto f=faces(m.t);orient(f);vector<Col>cs={{1,1,1},{2,2,2},{0,1,3},{3,3,0},{3,3,3},{3,2,0}};
 map<int,vector<Face>>pt;int lone=1000;for(auto&k:f){if(!k.part){V n=nrm(k);if(n.z>0){swap(k.v[1],k.v[k.n-1]);}pt[lone].push_back(k);}else pt[k.part].push_back(k);}
 if(lod){ // far model: keep the bulky parts only, and only the faces a chasing camera can see
  map<int,float>sz;float mx=0;for(auto&p:pt){V lo{99,99,99},hi{-99,-99,-99};for(auto&k:p.second)for(int i=0;i<k.n;i++){V w=k.v[i];lo={min(lo.x,w.x),min(lo.y,w.y),min(lo.z,w.z)};hi={max(hi.x,w.x),max(hi.y,w.y),max(hi.z,w.z)};}V d=hi-lo;sz[p.first]=d.x*d.z+d.y*d.z*.5f+d.x*d.y;mx=max(mx,sz[p.first]);}
  for(auto it=pt.begin();it!=pt.end();){auto&f=it->second;if(it->first>=1000||sz[it->first]<mx*.22f){it=pt.erase(it);continue;}for(size_t i=0;i<f.size();)if(nrm(f[i]).z>.35f||(nrm(f[i]).y<-.8f&&f.size()>8))f.erase(f.begin()+i);else i++;++it;}}
 vector<array<int,3>>v;vector<int>fc,ps;for(auto&p:pt){V c{0,0,0};for(auto&k:p.second)c=c+ctr(k);c=c*(1.f/p.second.size());ps.push_back(q(c.x));ps.push_back(q(c.y));ps.push_back(p.first>=1000?q(id==4?-3.9f:-3.6f):q(c.z));ps.push_back(fc.size()/10);ps.push_back(p.second.size());
  for(auto&k:p.second){int sl=0;if(k.lit.r==9)sl=6;else if(k.lit.g==9)sl=7;else{float b=1e9;for(int i=0;i<6;i++){float d=powf(cs[i].r-k.lit.r,2)+powf(cs[i].g-k.lit.g,2)+powf(cs[i].b-k.lit.b,2);if(d<b)b=d,sl=i;}}
   V n=nrm(k);fc.push_back(k.n);fc.push_back(sl|(k.emis?16:0));for(int i=0;i<4;i++){V w=k.v[min(i,k.n-1)];array<int,3>a={q(w.x),q(w.y),q(w.z)};int j=0;for(;j<(int)v.size();j++)if(v[j]==a)break;if(j==(int)v.size())v.push_back(a);fc.push_back(j);}
   fc.push_back((int)lroundf(n.x*127));fc.push_back((int)lroundf(n.y*127));fc.push_back((int)lroundf(n.z*127));fc.push_back(0);}}
 if(v.size()>255)exit(2);
 vector<int>vv;for(auto&a:v)for(int k:a)vv.push_back(k);string P=(lod?"l":"m")+to_string(id)+"_";arr("s16",P+"v",vv);arr("s16",P+"f",fc);arr("s16",P+"p",ps);fprintf(O,"const Model %s%d={%s,%zu,%s,%zu,%s,%zu};\n",lod?"mlod":"model",id,(P+"v").c_str(),v.size(),(P+"f").c_str(),fc.size()/10,(P+"p").c_str(),ps.size()/5);printf("craft%s %d: %zu verts %zu faces %zu parts\n",lod?" (far)":"",id,v.size(),fc.size()/10,ps.size()/5);}
int main(){O=fopen("gen/data.c","w");fprintf(O,"/* generated by tools/bake.cpp */\n#include \"r32.h\"\n");for(int i=0;i<6;i++)course(i);for(int i=0;i<6;i++)craft32(i,false),craft32(i,true);
 vector<int>s;for(int i=0;i<1024;i++)s.push_back((int)lround(sin(i*M_PI/512)*16384));arr("s16","sintab",s);
 vector<int>r;for(int i=0;i<4096;i++)r.push_back(i?(int)min(2147483647.0,65536.0*4*175/i):0);arr("s32","ptab",r);
 vector<int>f;for(int ch=32;ch<96;ch++){const char*g=glyph(ch);if(ch==',')g="00000000000000000000001000010001000";for(int y=0;y<7;y++){int b=0;if(g)for(int x=0;x<5;x++)if(g[y*5+x]=='1')b|=16>>x;f.push_back(b);}}arr("u8","font5x7",f);fclose(O);}
