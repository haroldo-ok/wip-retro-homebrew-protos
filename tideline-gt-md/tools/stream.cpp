// terrain stream encoder.  follows every video tile and map cell; new tiles only go to slots that neither the picture on show nor the next one uses.
// step: u8 count, u8 pad, count*{u8 colour set, u8 slot step (0: absolute slot in the next word), u16 pattern}, then cell bytes:
// 00 end  01-3F skip  40-4F solid colour of the model palette  50-5F of the terrain palette (slots 0-15 hold them for good)  60-7F repeat last cell n+1 times  80-BF next new tiles, flips ff, n+1 of them  C0-FF ff, model palette bit, 3 high bits of the slot, low byte
// a colour set belongs to one of the two palettes, so a new tile knows its palette from its set
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <map>
#include <string>
#include <array>
#include <algorithm>
#include <unordered_map>
using namespace std;typedef unsigned char u8;typedef unsigned long long u64;
#define CW 44
#define CH_ 28
#define NC (CW*CH_)
static int NSL=1000,SLT,CAPT=84,CAPC=460,TH0=40,TH1=26,HAM=2,MINOR=3;
struct Pat{u8 p[64];bool operator==(const Pat&o)const{return !memcmp(p,o.p,64);}};
struct HH{size_t operator()(const Pat&a)const{const u64*q=(const u64*)a.p;u64 h=1469598103934665603ull;for(int i=0;i<8;i++){h^=q[i];h*=0x9E3779B97F4A7C15ull;h^=h>>29;}return h;}};
static Pat flip(const Pat&a,int f){Pat r;for(int y=0;y<8;y++)for(int x=0;x<8;x++)r.p[y*8+x]=a.p[((f&2)?7-y:y)*8+((f&1)?7-x:x)];return r;}
static int D[32][32],DN[2][16][16];static u8 NR[2][32];static u8 pal[8][48];
static unordered_map<Pat,int,HH> dict;static vector<Pat> tiles;
static int canon(const Pat&a,int&f){for(int i=0;i<4;i++){Pat c=i?flip(a,i):a;auto it=dict.find(c);if(it!=dict.end()){f=i;return it->second;}}f=0;dict[a]=tiles.size();tiles.push_back(a);return tiles.size()-1;}
static int dist(const Pat&a,const Pat&b,int lim){int s=0;for(int i=0;i<64;i+=8){for(int j=0;j<8;j++)s+=D[a.p[i+j]][b.p[i+j]];if(s>lim)return s;}return s;}
// left-overs of something that has moved on look worse than a rough edge: colours that do not belong in the tile cost extra
static int GHOST=30;static u8 same[32];static unsigned cols(const Pat&a){unsigned m=0;for(u8 c:a.p)m|=1u<<same[c];return m;}
static bool uni(const Pat&a){for(int i=1;i<64;i++)if(a.p[i]!=a.p[0])return false;return true;}
// a pattern may stand in for another only if every changed pixel touches a pixel of its new value: edges may wobble, no stray dots
static u64 dil(u64 t){return ((t<<1)&0xFEFEFEFEFEFEFEFEull)|((t>>1)&0x7F7F7F7F7F7F7F7Full)|(t<<8)|(t>>8);}
static bool dots(u64 c,u64 t){u64 d=c^t;return (d&c&~dil(t))|(d&t&~dil(~t));}
static bool dots2(const array<u64,2>&c,const array<u64,2>&t){for(int v=0;v<4;v++){u64 a=((v&1)?c[0]:~c[0])&((v&2)?c[1]:~c[1]),b=((v&1)?t[0]:~t[0])&((v&2)?t[1]:~t[1]);if(a&~b&~dil(b))return true;}return false;}
// pattern pools: one bit or two bits a pixel
static vector<u64> one;static vector<array<u64,2>> two;static vector<int> combos[8];
struct Rom{int kind,id,col,pl,id2=0;Pat px;};static unordered_map<Pat,Rom,HH> memo;
static int combo(int s,int key){auto&c=combos[s];for(size_t i=0;i<c.size();i++)if(c[i]==key)return i;c.push_back(key);return c.size()-1;}
static bool fixedC=false;static map<int,long> cuse[8];
static bool ok(int s,int key){return !fixedC||find(combos[s].begin(),combos[s].end(),key)!=combos[s].end();}
static Rom romtile_(const Pat&in,int s,int PL);
static Rom romtile(const Pat&in,int s){int pl=0;for(u8 c:in.p)if(c>15)pl=1;Rom r=romtile_(in,s,pl);r.pl=pl;return r;}
static vector<long> pcount;static void puse(int i){if((int)pcount.size()<=i)pcount.resize(i+1);pcount[i]++;}
// closest shared mask, or a new one when none is close enough.  allowed difference: HAM pixels, all of them on edges
static unordered_map<u64,pair<int,int>> lmemo;
static int find1(u64 m,int&best){auto it=lmemo.find(m);if(it!=lmemo.end()&&it->second.second<=2){best=it->second.second;return it->second.first;}
  best=99;int bi=-1;for(size_t i=0;i<one.size();i++){int h=__builtin_popcountll(one[i]^m);if(h<best&&!dots(one[i],m)){best=h;bi=i;if(!h)break;}}if(bi>=0)lmemo[m]={bi,best};return bi;}
static int have(u64 m){int h,b=find1(m,h);if(b>=0&&h<=HAM)return b;one.push_back(m);lmemo[m]={(int)one.size()-1,0};return one.size()-1;}
static Rom romtile_(const Pat&in,int s,int PL){auto&D=DN[PL];const int PB=PL<<17;auto up=[&](int c){return c?c+16*PL:0;};
  auto it=memo.find(in);if(it!=memo.end()){Rom&r=it->second;cuse[s][combos[s][r.col]]++;puse(r.id);if(r.kind==2)puse(r.id2);return r;}Pat p=in;for(auto&c:p.p)c&=15;
  int cnt[16]={0};for(u8 c:p.p)cnt[c]++;Rom r;
  // the tile in a colour set (k colours in code order): its masks, and how far they are from shared ones
  auto masks=[&](const int*cs,int k,u64*m){m[0]=m[1]=0;for(int i=0;i<64;i++){int c=p.p[i],b=0;for(int q=1;q<k;q++)if(D[c][cs[q]]<D[c][cs[b]])b=q;m[0]|=(u64)(b&1)<<(63-i);m[1]|=(u64)(b>>1)<<(63-i);}};
  auto done=[&](const int*cs,int k,int key){u64 m[2];masks(cs,k,m);r.kind=k==2?1:2;r.id=have(m[0]);r.id2=k==4?have(m[1]):0;r.col=combo(s,key);puse(r.id);if(k==4)puse(r.id2);cuse[s][key]++;
    for(int i=0;i<64;i++)r.px.p[i]=up(cs[(one[r.id]>>(63-i)&1)|(k==4?(one[r.id2]>>(63-i)&1)<<1:0)]);memo[in]=r;return r;};
  auto split=[&](int key,int*cs){if(key&0x10000){for(int q=0;q<4;q++)cs[q]=key>>(12-4*q)&15;return 4;}cs[0]=key>>4&15;cs[1]=key&15;return 2;};
  auto fit=[&](const int*cs,int k){u64 m[2];masks(cs,k,m);int a,b=0;find1(m[0],a);if(k==4)find1(m[1],b);return (a>HAM?a+6:a)+(b>HAM?b+6:b);};
  if(fixedC){vector<pair<long,int>> l;for(int key:combos[s])if((key>>17)==PL){int cs[4],k=split(key,cs);long e=k==4?12:0;for(int i=0;i<16;i++)if(cnt[i]){int m=99;for(int q=0;q<k;q++)m=min(m,D[i][cs[q]]);e+=cnt[i]*m;}l.push_back({e,key});}
    sort(l.begin(),l.end());int bk=l[0].second;long be=1l<<40;for(size_t i=0;i<l.size()&&i<12&&l[i].first<=l[0].first+24;i++){int cs[4],k=split(l[i].second,cs);long e=l[i].first+fit(cs,k)*4;if(e<be)be=e,bk=l[i].second;}int cs[4],k=split(bk,cs);return done(cs,k,bk);}
  int o[16];for(int i=0;i<16;i++)o[i]=i;stable_sort(o,o+16,[&](int a,int b){return cnt[a]>cnt[b];});int minor=64-cnt[o[0]]-cnt[o[1]];
  if(minor<=MINOR){int a=o[0],b=cnt[o[1]]?o[1]:o[0];int c1[2]={a,b},c2[2]={b,a};int f1=fit(c1,2),f2=fit(c2,2);const int*c=a!=b&&(f2<f1||(f2==f1&&b<a))?c2:c1;return done(c,2,PB|c[0]<<4|c[1]);}
  int cc[4]={o[0],o[1],o[2],cnt[o[3]]?o[3]:-1},pm[4]={0,1,2,3},bs=1<<30,bc[4];
  do{int cs[4];for(int q=0;q<4;q++)cs[q]=cc[pm[q]];for(int q=0;q<4;q++)if(cs[q]<0)cs[q]=cs[q^1];int e=fit(cs,4)*64+(cs[0]>cs[3])*8+cs[0];if(e<bs)bs=e,memcpy(bc,cs,sizeof bc);}while(next_permutation(pm,pm+4));
  return done(bc,4,PB|0x10000|bc[0]<<12|bc[1]<<8|bc[2]<<4|bc[3]);}
struct Slot{int id=-1,pl=0;unsigned mk=0;Pat v[4];};struct State{vector<Slot> s;vector<int> cell,ref,age;};
static vector<bool> vis(NC);static vector<u8> blob;
// the same steps as symbols for the bit packer: context<<16 | value.  contexts: 0 colour set, 1 slot step, 2 mask of a two-colour tile, 3/4 masks of a four-colour one, 6 cell code, 7 slot low byte, 8 new tiles in a step; 9 = 16 plain bits
static vector<int> sym;static void S(int c,int v){sym.push_back(c<<16|v);}static long cnt_[9][256];static long plus1=0,refs=0;static long nstep=0,nup=0,ncell=0,npx=0,nerr=0,nrun=0;static int worst=0,maxup=0,maxb=0;
static void encode(const vector<vector<Pat>>&fr,State&st,int s,bool first,vector<vector<u8>>*dec){int n=fr.size();vector<vector<pair<int,int>>> tg(n);unordered_map<int,vector<int>> uses;
  for(int t=0;t<n;t++){tg[t].resize(NC);for(int c=0;c<NC;c++)if(vis[c]){int f;int id=canon(fr[t][c],f);tg[t][c]={id,f};auto&u=uses[id];if(u.empty()||u.back()!=t)u.push_back(t);}}
  auto next=[&](int id,int t){auto it=uses.find(id);if(it==uses.end())return 1<<28;auto j=lower_bound(it->second.begin(),it->second.end(),t);return j==it->second.end()?1<<28:*j;};
  unordered_map<int,int> where;for(int i=0;i<SLT;i++)if(st.s[i].id>=0)where[st.s[i].id]=i;
  for(int t=0;t<n;t++){bool big=first&&t==0;int capT=big?400:CAPT,capC=big?NC:CAPC;vector<int> old=st.ref,oc=st.cell;vector<pair<int,int>> q;
    for(int c=0;c<NC;c++)if(vis[c]){unsigned mt=cols(fr[t][c]);int e=st.cell[c]<0?1<<20:dist(st.s[st.cell[c]>>2].v[st.cell[c]&3],fr[t][c],1<<20)+(st.s[st.cell[c]>>2].mk&~mt?GHOST:0);if(!e){st.age[c]=0;continue;}int th=TH0>>min(st.age[c]/2,4);bool un=uni(fr[t][c]);if(un)th=0;if(e>th)q.push_back({e*(4+st.age[c])+(un?1<<21:0),c});else st.age[c]++;}
    sort(q.rbegin(),q.rend());int nc=0;vector<int> want; // tiles to upload, cells waiting for them
    map<int,vector<pair<int,int>>> wc;auto assign=[&](int c,int v){if(st.cell[c]>=0)st.ref[st.cell[c]>>2]--;st.cell[c]=v;st.ref[v>>2]++;nc++;st.age[c]=0;};
    int freeN=0;for(int i=0;i<NSL;i++)freeN+=!old[i];
    for(auto&pr:q){int c=pr.second;if(nc>=capC){st.age[c]++;continue;}int id=tg[t][c].first,f=tg[t][c].second;auto w=where.find(id);if(w!=where.end()){int v=w->second*4+(w->second<16||w->second>=NSL?0:f);if(v!=st.cell[c])assign(c,v);continue;}
      if(wc.count(id)){wc[id].push_back({c,f});nc++;continue;}
      unsigned mt=cols(fr[t][c]);int ce=st.cell[c]<0?1<<20:dist(st.s[st.cell[c]>>2].v[st.cell[c]&3],fr[t][c],1<<20)+(st.s[st.cell[c]>>2].mk&~mt?GHOST:0),be=1<<29,bv=-1;int mult=next(id,t+1)-t,th=mult>4?TH1:TH1/2;if(uni(fr[t][c]))th=0;
      for(int i=0;i<SLT;i++)if(st.s[i].id>=0)for(int k=0;k<(i<16||i>=NSL?1:4);k++){int e=(st.s[i].mk&~mt?GHOST:0);if(e<be)e+=dist(st.s[i].v[k],fr[t][c],be-e);if(e<be){be=e;bv=i*4+k;}}
      if(bv>=0&&be<=th&&be<ce){assign(c,bv);continue;}
      if((int)want.size()<capT&&(int)want.size()<freeN-4){want.push_back(id);wc[id].push_back({c,f});nc++;continue;}
      st.age[c]++;if(bv>=0&&be<ce*3/4){int a=st.age[c];assign(c,bv);st.age[c]=a;}}
    // choose slots: free now and in the old picture, soonest-needed contents spared, long runs preferred
    struct U{int slot,id;Rom r;};vector<U> up;
    if(!want.empty()){vector<int> cost(NSL,1<<30);for(int i=0;i<NSL;i++)if(!old[i]&&!st.ref[i]){int u=st.s[i].id<0?1<<28:next(st.s[i].id,t+1)-t;cost[i]=u>40?0:u>16?1:u>6?3:9;}
      vector<int> pick;vector<bool> used(NSL);for(int lv:{0,1,3,9}){vector<pair<int,int>> runs;for(int i=0;i<NSL;){if(cost[i]>lv||used[i]){i++;continue;}int j=i;while(j<NSL&&cost[j]<=lv&&!used[j])j++;runs.push_back({j-i,i});i=j;}sort(runs.rbegin(),runs.rend());for(auto&r:runs)for(int k=0;k<r.first&&pick.size()<want.size();k++){pick.push_back(r.second+k);used[r.second+k]=true;}if(pick.size()==want.size())break;}
      sort(pick.begin(),pick.end());if(pick.size()<want.size()){want.resize(pick.size());}
      vector<pair<int,int>> ord;for(int id:want){int m=1<<30;for(auto&c:wc[id])m=min(m,c.first);ord.push_back({m,id});}sort(ord.begin(),ord.end());
      for(size_t k=0;k<ord.size();k++){int sl=pick[k],id=ord[k].second;if(st.s[sl].id>=0)where.erase(st.s[sl].id);Rom r=romtile(tiles[id],s);st.s[sl].id=id;st.s[sl].pl=r.pl;st.s[sl].mk=cols(r.px);for(int f=0;f<4;f++)st.s[sl].v[f]=flip(r.px,f);where[id]=sl;up.push_back({sl,id,r});for(auto&c:wc[id]){nc--;assign(c.first,sl*4+c.second);}}}
    // bytes
    size_t b0=blob.size();blob.push_back(up.size());blob.push_back(0);int ls=-1;for(auto&u:up){int d=u.slot-ls;blob.push_back(u.r.col);if(d>255||d<1){blob.push_back(0);blob.push_back(u.slot>>8);blob.push_back(u.slot&255);}else blob.push_back(d);if(d!=1||ls<0)nrun++;int id=u.r.id;blob.push_back(id>>8);blob.push_back(id&255);ls=u.slot;}
    int cur=0,last=-1;size_t nu=0;int newrun=-1;for(int c=0;c<NC;c++)if(st.cell[c]!=oc[c]&&st.cell[c]>=0){int sk=c-cur;if(sk){newrun=-1;while(sk>63){blob.push_back(63);sk-=63;}blob.push_back(sk);}int v=st.cell[c];
        if(nu<up.size()&&up[nu].slot==v>>2){int f=v&3;if(newrun>=0&&((blob[newrun]>>4)&3)==f&&(blob[newrun]&15)<15)blob[newrun]++;else{newrun=blob.size();blob.push_back(0x80|f<<4);}nu++;}
        else{newrun=-1;if(!sk&&v==last&&blob.back()>=0x60&&blob.back()<0x7F&&nrun>=0&&blob.size()>b0+2){/* extend */}
          static size_t rep=0;if(!(c-cur)&&v==last){if(rep==blob.size()-1&&blob[rep]>=0x60&&blob[rep]<0x7F)blob[rep]++;else{rep=blob.size();blob.push_back(0x60);}}else if(v>>2<16){blob.push_back(0x50|v>>2);rep=0;}else if(v>>2>=NSL){blob.push_back(0x40|((v>>2)-NSL));rep=0;}else{blob.push_back(0xC0|(v&3)<<4|st.s[v>>2].pl<<3|(v>>2)>>8);blob.push_back((v>>2)&255);rep=0;}}
        last=v;cur=c+1;ncell++;}
    if(nu!=up.size()){fprintf(stderr,"order %zu %zu\n",nu,up.size());exit(1);}
    blob.push_back(0);if(blob.size()&1)blob.push_back(0);
    {const u8*p=&blob[b0];int n=up.size();S(8,n&255);if(big)S(8,n>>8);p+=2;for(auto&u:up){S(0,p[0]);S(1,p[1]);if(!p[1]){p+=2;S(9,p[0]<<8|p[1]);}S(u.r.kind==1?2:3,u.r.id);if(u.r.kind==2)S(4,u.r.id2);p+=4;}
     for(int prev=-1;;){int b=*p++;S(6,b);if(!b)break;if(b>=0xC0){S(7,*p);int v=b<<8|*p++;refs++;plus1+=v==prev+1;prev=v;}else if(b>=0x80)prev=-1;}}
    if(!big){nstep++;nup+=up.size();maxup=max(maxup,(int)up.size());maxb=max(maxb,(int)(blob.size()-b0));}
    int er=0;for(int c=0;c<NC;c++)if(vis[c]){const Pat&v=st.s[st.cell[c]>>2].v[st.cell[c]&3];for(int i=0;i<64;i++)er+=D[v.p[i]][fr[t][c].p[i]]>0;npx+=64;}nerr+=er;worst=max(worst,er);
    if(dec){vector<u8> im(NC*64);for(int c=0;c<NC;c++)if(st.cell[c]>=0)for(int i=0;i<64;i++)im[(c/CW*8+i/8)*(CW*8)+(c%CW)*8+i%8]=st.s[st.cell[c]>>2].v[st.cell[c]&3].p[i];dec->push_back(im);}
  }}
int main(int ac,char**av){for(int i=1;i<ac;i++){int x;
#define OPT(n,v) if(sscanf(av[i],n "=%d",&x)==1)v=x;
    OPT("nsl",NSL)OPT("capt",CAPT)OPT("capc",CAPC)OPT("th0",TH0)OPT("th1",TH1)OPT("ham",HAM)OPT("minor",MINOR)OPT("ghost",GHOST)}
  FILE*pf=fopen("gen/tpal.bin","rb");fread(pal,1,sizeof pal,pf);fclose(pf);
  SLT=NSL+16;for(int c=0;c<NC;c++){int y0=c/CW*8,y1=y0+8,m=(int)ceilf(max(0.f,.1143f*max(y1-84,126-y0)-.01f)/8);m=min(m,2);int x=c%CW;vis[c]=x>=2-m&&x<42+m;}   // the lean shows this much of the margins
  if(getenv("FIXC")){fixedC=true;FILE*f=fopen("gen/combos1.txt","r");int a,b;while(fscanf(f,"%d %d",&a,&b)==2)if(combos[a].size()<256)combos[a].push_back(b);fclose(f);}
  string only=getenv("STAGES")?getenv("STAGES"):"01234567";bool dump=getenv("DUMP");FILE*o=fopen("gen/clips.txt","w");
  for(char ch:only){int s=ch-'0',m,b;char nm[64];sprintf(nm,"gen/t%d.txt",s);FILE*f=fopen(nm,"r");fscanf(f,"%d %d",&m,&b);fclose(f);
    int P3[32][3];{for(int i=0;i<16;i++)for(int k=0;k<3;k++)P3[i][k]=pal[s][i*3+k];char q[64];sprintf(q,"gen/opal%d.bin",s);FILE*o=fopen(q,"rb");for(int i=16;i<32;i++)for(int k=0;k<3;k++)P3[i][k]=fgetc(o);fclose(o);}
    auto cd=[&](int i,int j){int dr=P3[i][0]-P3[j][0],dg=P3[i][1]-P3[j][1],db=P3[i][2]-P3[j][2];return (2*dr*dr+4*dg*dg+db*db)/6.f;};
    for(int i=0;i<32;i++)for(int j=0;j<32;j++){bool a=!(i&15),b=!(j&15);D[i][j]=i==j||(a&&b)?0:a||b?14:cd(i,j)==0?0:max(3,min(14,(int)cd(i,j)));}
    for(int i=0;i<32;i++){same[i]=i;for(int j=i-1;j>=0;j--)if(!D[i][j])same[i]=j;}
    for(int p=0;p<2;p++){for(int i=0;i<16;i++)for(int j=0;j<16;j++)DN[p][i][j]=i==j?0:max(1,D[i?p*16+i:0][j?p*16+j:0]);for(int i=0;i<32;i++){if(!(i&15)){NR[p][i]=0;continue;}int b=p*16+1;for(int j=1;j<16;j++)if(cd(i,p*16+j)<cd(i,b))b=p*16+j;NR[p][i]=b;}}
    sprintf(nm,"gen/t%d.idx",s);f=fopen(nm,"rb");vector<u8> im(CW*8*224);vector<vector<Pat>> fr(m+2*b);for(auto&F:fr){fread(im.data(),1,im.size(),f);F.resize(NC);for(int c=0;c<NC;c++){Pat&t=F[c];for(int y=0;y<8;y++)memcpy(t.p+y*8,&im[(c/CW*8+y)*CW*8+(c%CW)*8],8);
        float e[2]={0,0};for(int p=0;p<2;p++)for(u8 v:t.p)e[p]+=v&15?cd(v,NR[p][v]):0;int p=e[1]<e[0]-.5f;for(u8&v:t.p)v=NR[p][v];}}fclose(f);
    {static const float K[8]={1.05f,.95f,.8f,1.2f,1.05f,1.2f,1.55f,.8f};static const int a=TH0,b=TH1;TH0=a*K[s];TH1=b*K[s];}   // the busiest courses give up a little more, to keep the player's work even
    memo.clear();State st;st.s.resize(SLT);st.cell.assign(NC,-1);st.ref.assign(SLT,0);for(int j=0;j<32;j++){int k=j<16?j:NSL+j-16;st.ref[k]=1<<20;if(j==16)continue;Pat p;memset(p.p,j,64);int f;st.s[k].id=canon(p,f);st.s[k].pl=j>15;st.s[k].mk=1u<<same[j];for(auto&q:st.s[k].v)q=p;}st.age.assign(NC,0);vector<vector<u8>> dec;auto part=[&](int a,int k){return vector<vector<Pat>>(fr.begin()+a,fr.begin()+a+k);};
    long b0=blob.size(),e0=nerr,p0=npx,u0=nup,n0=nstep;fprintf(o,"%d %zu",m,sym.size());encode(part(0,m),st,s,true,dump?&dec:0);for(int k=0;k<2;k++){fprintf(o," %zu",sym.size());if(b){State s2=st;encode(part(m+k*b,b),s2,s,false,dump?&dec:0);}}fprintf(o,"\n");
    if(dump){sprintf(nm,"gen/d%d.idx",s);f=fopen(nm,"wb");for(auto&d:dec)fwrite(d.data(),1,d.size(),f);fclose(f);}
    printf("stage %d: %ld bytes a step, %.1f uploads, error %.2f%%, colour sets %zu, pools %zu/%zu\n",s,(blob.size()-b0)/(nstep-n0),(nup-u0)/(double)(nstep-n0),100.*(nerr-e0)/(npx-p0),combos[s].size(),one.size(),memo.size());fflush(stdout);}
  fclose(o);
  {vector<int> ord(one.size()),nw(one.size());for(size_t i=0;i<ord.size();i++)ord[i]=i;pcount.resize(one.size());stable_sort(ord.begin(),ord.end(),[&](int a,int b){return pcount[a]>pcount[b];});for(size_t i=0;i<ord.size();i++)nw[ord[i]]=i;
   for(int&v:sym){int c=v>>16;if(c>=2&&c<=4)v=c<<16|nw[v&65535];}o=fopen("gen/pat1.bin","wb");for(int i:ord)for(int y=0;y<8;y++)fputc((one[i]>>(56-8*y))&255,o);fclose(o);}
  o=fopen("gen/sym.bin","wb");fwrite(sym.data(),4,sym.size(),o);fclose(o);
  {double tot=0;for(int v:sym){int c=v>>16,w=v&65535;if(c==9)tot+=16;else if(c>=2&&c<=4)cnt_[c][w>>8]++,tot+=8;else if(c>=7)tot+=8;else cnt_[c][w]++;}
   for(int c=0;c<7;c++){double b=0;long n=0;for(long k:cnt_[c])n+=k;for(long k:cnt_[c])if(k)b-=k*log2((double)k/n);tot+=b;if(n)printf("ctx %d: %ld symbols, %.2f bits\n",c,n,b/n);}
   printf("stream about %.0f KB + masks %zu KB; uploads avg %.1f max %d, cells %.1f, max step %d bytes, worst error %.1f%%\n",tot/8192,one.size()*8/1024,nup/(double)nstep,maxup,ncell/(double)nstep,maxb,100.*worst/(NC*64));}
  o=fopen("gen/combos.txt","w");for(int s=0;s<8;s++){vector<int> l=combos[s];if(!fixedC)stable_sort(l.begin(),l.end(),[&](int a,int b){return cuse[s][a]>cuse[s][b];});for(int k:l)fprintf(o,"%d %d\n",s,k);}fclose(o);}
