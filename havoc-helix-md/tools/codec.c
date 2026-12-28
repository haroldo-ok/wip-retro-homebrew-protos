/* Havoc Helix MD stream codec. A frame is 880 cells; each is solid, a repeat of an earlier tile, or 1..3 edge masks from a
   shared dictionary layered over a base colour: out = base ^ (m1&x1) ^ (m2&x2) ^ (m3&x3).
   ops:  00-1F solid (pal<<4|c)   20-3F solid run, +count   40 repeat,+word   41 pair,+pair   42 two masks,+pair,+xor   43 three masks,+pair,+xor
         80-FF one mask with pair (op&7F).  words: dict index<<2 | vflip<<1 | hflip   (repeat: tile | flips<<11 | pal<<13) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
typedef unsigned char u8; typedef unsigned short u16; typedef uint64_t u64;
#define DMAX 8192
static u64 dict[DMAX]; static int nd=0;
static u64 hf(u64 x){x=((x>>1)&0x5555555555555555ull)|((x&0x5555555555555555ull)<<1);x=((x>>2)&0x3333333333333333ull)|((x&0x3333333333333333ull)<<2);return((x>>4)&0x0F0F0F0F0F0F0F0Full)|((x&0x0F0F0F0F0F0F0F0Full)<<4);}
static u64 vf(u64 x){return __builtin_bswap64(x);}
static u64 fl(u64 x,int f){if(f&1)x=hf(x);if(f&2)x=vf(x);return x;}
static void mkiso(void);
void set_dict(const u64*d,int n){memcpy(dict,d,n*8);nd=n;mkiso();}
/* memo: mask -> best dictionary index for one orientation, inverse allowed (sign) */
typedef struct{u64 k;int idx;short h;u8 inv,ok;}ME; static ME*memo; 
#define MS (1<<21)
void reset(void){if(!memo)memo=malloc(sizeof(ME)*MS);memset(memo,0,sizeof(ME)*MS);}
/* pixels with no neighbour of their own value */
static u64 iso1(u64 x){u64 L=(x<<1)&0xFEFEFEFEFEFEFEFEull,R=(x>>1)&0x7F7F7F7F7F7F7F7Full,h=L|R|x;return x&~(L|R|h<<8|h>>8);}
static u64 isol[DMAX][2];
static void best(u64 m,int*idx,int*inv,int*h){
  u64 q=(m*0x9E3779B97F4A7C15ull)>>43;ME*e=&memo[q];if(e->ok&&e->k==m){*idx=e->idx;*inv=e->inv;*h=e->h;return;}
  int b=99,bi=0,bv=0;for(int i=0;i<nd;i++){int c=__builtin_popcountll(m^dict[i]);int v=c>32;if(v)c=64-c;if(c<b){u64 z=v?~m:m;c+=2*__builtin_popcountll((isol[i][0]&~z)|(isol[i][1]&z));}if(c<b){b=c;bi=i;bv=v;if(!c)break;}}
  e->k=m;e->idx=bi;e->h=b;e->inv=bv;e->ok=1;*idx=bi;*inv=bv;*h=b;}
static void mkiso(void){for(int i=0;i<nd;i++){isol[i][0]=iso1(dict[i]);isol[i][1]=iso1(~dict[i]);}}
/* ---- mask collection ---- */
typedef struct{u64 m;unsigned n;}MC; static MC*mc;static unsigned mcn; 
#define MCS (1<<22)
static u64 canon(u64 m){u64 r=~0ull;for(int f=0;f<4;f++){u64 x=fl(m,f);if(x&1)x=~x;if(x<r)r=x;}return r;}
static void addm(u64 m,int w){m=canon(m);if(!m)return;unsigned q=(m*0x9E3779B97F4A7C15ull)>>42;while(mc[q].n&&mc[q].m!=m)q=(q+1)&(MCS-1);if(!mc[q].n){mc[q].m=m;mcn++;}mc[q].n+=w;}
static int cmpm(const void*a,const void*b){unsigned x=((MC*)a)->n,y=((MC*)b)->n;return x<y?1:x>y?-1:0;}
/* ---- per tile ---- */
static float cd[2][16][16]; static u8 lut[2][512]; static float er[2][512];
static int pairs[256][3],npair; static unsigned pcnt[2][16][16];
void set_theme(const float*cd_,const u8*lut_,const float*er_){memcpy(cd,cd_,sizeof cd);memcpy(lut,lut_,sizeof lut);memcpy(er,er_,sizeof er);}
void set_pairs(const int*p,int n){memcpy(pairs,p,n*12);npair=n;}
static int load(const u16*fr,int c,u8*t){int cx=c%40,cy=c/40;float e[2]={0,0};for(int y=0;y<8;y++)for(int x=0;x<8;x++){int v=fr[(cy*8+y)*320+cx*8+x];e[0]+=er[0][v];e[1]+=er[1][v];}
  int p=e[1]<e[0]*.98f;for(int y=0;y<8;y++)for(int x=0;x<8;x++)t[y*8+x]=lut[p][fr[(cy*8+y)*320+cx*8+x]];return p;}
/* merge colours down to K, returns count and list sorted by population */
static int reduce(const u8*t,int p,int K,u8*o,int*cl){int n[16]={0};u8 map[16];for(int i=0;i<16;i++)map[i]=i;for(int i=0;i<64;i++)n[t[i]]++;
  for(;;){int k=0;for(int i=0;i<16;i++)k+=n[i]>0;if(k<=K)break;float bc=1e30;int a=0,b=0;for(int i=0;i<16;i++)if(n[i])for(int j=0;j<16;j++)if(j!=i&&n[j]&&n[j]>=n[i]){float c=n[i]*cd[p][i][j]*((i==0||j==0)?1.5f:1);if(c<bc){bc=c;a=i;b=j;}}
    n[b]+=n[a];n[a]=0;for(int i=0;i<16;i++)if(map[i]==a)map[i]=b;}
  for(int i=0;i<64;i++)o[i]=map[t[i]];int k=0;for(int i=0;i<16;i++)if(n[i])cl[k++]=i;
  for(int i=1;i<k;i++)for(int j=i;j&&n[cl[j]]>n[cl[j-1]];j--){int q=cl[j];cl[j]=cl[j-1];cl[j-1]=q;}return k;}
static u64 mk(const u8*o,int c){u64 m=0;for(int i=0;i<64;i++)m|=(u64)(o[i]==c)<<(63-i);return m;}
void collect_begin(void){if(!mc)mc=malloc(sizeof(MC)*MCS);memset(mc,0,sizeof(MC)*MCS);mcn=0;}
void collect(const u16*fr,int nf,unsigned*pc){memset(pcnt,0,sizeof pcnt);
  for(int f=0;f<nf;f++,fr+=320*176)for(int c=0;c<880;c++){u8 t[64],o[64];int cl[16];int p=load(fr,c,t);int k=reduce(t,p,4,o,cl);if(k<2)continue;
    u64 m[4];for(int i=0;i<k;i++)m[i]=mk(o,cl[i]);
    if(k==2){addm(m[0],4);u64 q=canon(m[0]);(void)q;pcnt[p][cl[0]][cl[1]]++;}
    else{for(int i=0;i<k;i++)addm(m[i],k==3?2:1);if(k==4)addm(m[0]|m[1],1);pcnt[p][cl[0]][cl[1]]++;}}
  memcpy(pc,pcnt,sizeof pcnt);}
int build_dict(u64*out,int want){MC*l=malloc(sizeof(MC)*(mcn+1));int n=0;for(int i=0;i<MCS;i++)if(mc[i].n)l[n++]=mc[i];qsort(l,n,sizeof(MC),cmpm);
  int tot=n;if(n>60000)n=60000;int k=0;float*bd=malloc(4*n);int*as=malloc(4*n);
  /* greedy: popular first, skipping shapes already within one pixel of a kept one unless very common */
  for(int r=3;r>=0&&k<want;r--){for(int i=0;i<n&&k<want;i++){int b=99;for(int j=0;j<k&&b>r;j++)for(int f=0;f<4;f++){int c=__builtin_popcountll(out[j]^fl(l[i].m,f));if(c>32)c=64-c;if(c<b)b=c;}
      if(b>r&&(double)l[i].n*b*b>=(r==3?14:r==2?8:0))out[k++]=l[i].m;}}
  for(int it=0;it<4;it++){static float vote[DMAX][64];static float wt[DMAX];memset(vote,0,sizeof vote);memset(wt,0,sizeof wt);double E=0;
    for(int i=0;i<n;i++){int b=99,bj=0;u64 bm=0;for(int f=0;f<4;f++){u64 x=fl(l[i].m,f);for(int j=0;j<k;j++){int c=__builtin_popcountll(out[j]^x);int v=c>32;if(v)c=64-c;if(c<b){b=c;bj=j;bm=v?~x:x;}}}
      E+=(double)l[i].n*b;wt[bj]+=l[i].n;for(int q=0;q<64;q++)if(bm>>q&1)vote[bj][q]+=l[i].n;}
    for(int j=0;j<k;j++)if(wt[j]>0){u64 m=0;for(int q=0;q<64;q++)if(vote[j][q]*2>wt[j])m|=1ull<<q;out[j]=m;}
    printf("  dict pass %d: %d shapes seen, avg err %.3f px\n",it,tot,E/({double s=0;for(int i=0;i<n;i++)s+=l[i].n;s;}));fflush(stdout);}
  free(l);free(bd);free(as);return k;}
/* ---- encode ---- */
typedef struct{int kind;int pair,x2,x3;int idx[3];int flip;int pal,col;float D;u8 px[64];}Cand;
static float dist(const u8*t,const u8*o,int p){float d=0;for(int i=0;i<64;i++)if(t[i]!=o[i])d+=cd[p][t[i]][o[i]];return d;}
static int find_pair(int p,int a,int b){for(int i=0;i<npair;i++)if(pairs[i][0]==p&&pairs[i][1]==a&&pairs[i][2]==b)return i;return -1;}
static void paint(Cand*c,int b,int x1){for(int i=0;i<64;i++){int v=b;if(c->kind>=1&&dict[c->idx[0]]>>(63-i)&1)v^=x1;if(c->kind>=2&&dict[c->idx[1]]>>(63-i)&1)v^=c->x2;if(c->kind>=3&&dict[c->idx[2]]>>(63-i)&1)v^=c->x3;int j=i;if(c->flip&1)j^=7;if(c->flip&2)j^=56;c->px[j]=v;}}
static float kb_[5]={1,3,7,9,3};
/* masks ms[0..n), xor values xs: allow each mask to be stored inverted by folding its xor into the base */
static void tryl(const u8*t,int p,int base,const u64*ms,const int*xs,int n,Cand*B){
  int h0=99,bf=0;int id[4][3],iv[4][3];for(int f=0;f<4;f++){int s=0;for(int i=0;i<n;i++){int h;best(fl(ms[i],f),&id[f][i],&iv[f][i],&h);s+=h;}if(s<h0){h0=s;bf=f;}}
  Cand c;memset(&c,0,sizeof c);c.kind=n;c.pal=p;c.flip=bf;int b=base;for(int i=0;i<n;i++){c.idx[i]=id[bf][i];if(iv[bf][i])b^=xs[i];}
  /* the first layer's colours must be a table pair: any layer may go first */
  for(int r=0;r<n;r++){int q=find_pair(p,b,b^xs[r]);if(q<0)continue;Cand d=c;d.idx[0]=c.idx[r];d.pair=q;int k=1,xx[2]={0,0};for(int i=0;i<n;i++)if(i!=r){d.idx[k]=c.idx[i];xx[k-1]=xs[i];k++;}d.x2=xx[0];d.x3=xx[1];paint(&d,b,xs[r]);d.D=dist(t,d.px,p);if(d.D<B->D)*B=d;return;}
}
static void cand(const u8*t,int p,int K,Cand*B){ /* best representation with K colours */
  u8 o[64];int cl[16];B->D=1e30f;int k=reduce(t,p,K,o,cl);if(k<K)return;
  if(K==1){B->kind=0;B->pal=p;B->col=cl[0];memset(B->px,cl[0],64);B->D=dist(t,B->px,p);return;}
  u64 m[4];for(int i=0;i<k;i++)m[i]=mk(o,cl[i]);
  if(K==2){int x=cl[0]^cl[1];tryl(t,p,cl[0],&m[1],&x,1,B);
    if(B->D>1e20f){float bd=1e30f;int bq=0;for(int q=0;q<npair;q++)if(pairs[q][0]==p){float d=cd[p][cl[0]][pairs[q][1]]*__builtin_popcountll(m[0])+cd[p][cl[1]][pairs[q][2]]*__builtin_popcountll(m[1]);if(d<bd){bd=d;bq=q;}}
      int xx=pairs[bq][1]^pairs[bq][2];tryl(t,p,pairs[bq][1],&m[1],&xx,1,B);}
    return;}
  if(K==3){for(int a=0;a<3;a++)for(int b=0;b<3;b++)if(b!=a){int c=3-a-b;
      {u64 ms[2]={m[b],m[c]};int xs[2]={cl[a]^cl[b],cl[a]^cl[c]};if(b<c)tryl(t,p,cl[a],ms,xs,2,B);}
      {u64 ms[2]={m[b]|m[c],m[c]};int xs[2]={cl[a]^cl[b],cl[b]^cl[c]};tryl(t,p,cl[a],ms,xs,2,B);}}return;}
  for(int a=0;a<4;a++)for(int b=0;b<4;b++)if(b!=a)for(int c=0;c<4;c++)if(c!=a&&c!=b){int d=6-a-b-c;
      {u64 ms[3]={m[b]|m[c]|m[d],m[c]|m[d],m[d]};int xs[3]={cl[a]^cl[b],cl[b]^cl[c],cl[c]^cl[d]};tryl(t,p,cl[a],ms,xs,3,B);}
      if(c<d){u64 ms[3]={m[b],m[c],m[d]};int xs[3]={cl[a]^cl[b],cl[a]^cl[c],cl[a]^cl[d]};if(b<c)tryl(t,p,cl[a],ms,xs,3,B);
        {u64 m2[3]={m[b]|m[c]|m[d],m[c],m[d]};int x2[3]={cl[a]^cl[b],cl[b]^cl[c],cl[b]^cl[d]};tryl(t,p,cl[a],m2,x2,3,B);}}
      {u64 ms[3]={m[b],m[c]|m[d],m[d]};int xs[3]={cl[a]^cl[b],cl[a]^cl[c],cl[c]^cl[d]};tryl(t,p,cl[a],ms,xs,3,B);}}
}
/* ---- ready-made tile library, one per circuit ---- */
#define LMAX 8192
static u8 lib[LMAX][4][64];static int libp[LMAX],nlib=0; static unsigned luse[LMAX];
static void flipt(const u8*s,int f,u8*d){for(int y=0;y<8;y++)for(int x=0;x<8;x++)d[y*8+x]=s[((f&2)?7-y:y)*8+((f&1)?7-x:x)];}
void set_lib(const u8*t,const int*p,int n){nlib=n;for(int i=0;i<n;i++){libp[i]=p[i];for(int f=0;f<4;f++)flipt(t+i*64,f,lib[i][f]);}memset(luse,0,sizeof luse);}
void lib_use(unsigned*o){memcpy(o,luse,sizeof luse);}
static inline int mism(const u8*a,const u8*b){int n=0;for(int i=0;i<64;i++)n+=a[i]!=b[i];return n;}
static int isospk(const u8*t,const u8*o){int n=0;for(int i=0;i<64;i++)if(t[i]!=o[i]){int y=i>>3,x=i&7,c=0;for(int j=-1;j<2;j++)for(int k=-1;k<2;k++)if((j||k)&&y+j>=0&&y+j<8&&x+k>=0&&x+k<8)c+=o[(y+j)*8+x+k]==o[i];n+=c==0;}return n;}
static void libcand(const u8*t,int p,Cand*B){int bi[3]={-1,-1,-1},bn[3]={99,99,99},bf[3];
  for(int i=0;i<nlib;i++)if(libp[i]==p)for(int f=0;f<4;f++){int n=mism(t,lib[i][f]);if(n<bn[2]){int k=2;while(k&&n<bn[k-1]){bn[k]=bn[k-1];bi[k]=bi[k-1];bf[k]=bf[k-1];k--;}bn[k]=n;bi[k]=i;bf[k]=f;if(n==0)goto done;}}
  done:B->D=1e30f;for(int k=0;k<3;k++)if(bi[k]>=0){float d=dist(t,lib[bi[k]][bf[k]],p)+2.5f*isospk(t,lib[bi[k]][bf[k]]);if(d<B->D){B->D=d;B->kind=4;B->pal=p;B->idx[0]=bi[k];B->flip=bf[k];memcpy(B->px,lib[bi[k]][bf[k]],64);}}}
/* collect: canonical tile -> count */
typedef struct{u8 t[64];u8 p;unsigned n;}TC;static TC*tc;static unsigned tcn;
#define TCS (1<<20)
int lib_build(const u16*fr,int nf,int want,int tol,u8*out,int*op,int seed_every){tc=calloc(TCS,sizeof(TC));tcn=0;
  for(int f=0;f<nf;f+=seed_every)for(int c=0;c<880;c++){u8 t[64],b[64],q[64];int p=load(fr+(long)f*320*176,c,t);int u=0;for(int i=1;i<64;i++)u|=t[i]!=t[0];if(!u)continue;
    int k=0;for(int i=0,m=0;i<64;i++)if(!(m>>t[i]&1)){m|=1<<t[i];k++;}
    memcpy(b,t,64);for(int i=1;i<4;i++){flipt(t,i,q);if(memcmp(q,b,64)<0)memcpy(b,q,64);}
    u64 h=p+1;for(int i=0;i<64;i+=8){u64 w;memcpy(&w,b+i,8);h=(h^w)*0x9E3779B97F4A7C15ull;h^=h>>29;}unsigned q_=h>>44;while(tc[q_].n&&(tc[q_].p!=p||memcmp(tc[q_].t,b,64)))q_=(q_+1)&(TCS-1);
    if(!tc[q_].n){memcpy(tc[q_].t,b,64);tc[q_].p=p;tcn++;if(tcn>TCS*3/4)return -1;}tc[q_].n+=k==2?3:k==3?7:12;}
  int n=0;for(int i=0;i<TCS;i++)if(tc[i].n)tc[n++]=tc[i];
  int cmp(const void*a,const void*b){unsigned x=((TC*)a)->n,y=((TC*)b)->n;return x<y?1:x>y?-1:0;}qsort(tc,n,sizeof(TC),cmp);
  int k=0;for(int r=tol;r>=0&&k<want;r--)for(int i=0;i<n&&k<want;i++){int bad=0;for(int j=0;j<k&&!bad;j++)if(op[j]==tc[i].p){for(int f=0;f<4;f++){const u8*z=lib[j][f];if(mism(z,tc[i].t)<=r){bad=1;break;}}}
      if(!bad){memcpy(out+k*64,tc[i].t,64);op[k]=tc[i].p;for(int f=0;f<4;f++)flipt(tc[i].t,f,lib[k][f]);k++;}if(i>150000)break;}
  free(tc);printf("  library: %d of %d distinct\n",k,n);fflush(stdout);return k;}
static u8 tp[880][64];static int tpal[880];static Cand cs[880][5];
/* lam: distortion worth one byte. returns bytes; stats: tiles, est cycles */
int encode(const u16*fr,float lam,int maxt,int maxcyc,u8*out,int*st,u8*shown){
  for(int c=0;c<880;c++){tpal[c]=load(fr,c,tp[c]);for(int k=1;k<=4;k++)cand(tp[c],tpal[c],k,&cs[c][k-1]);libcand(tp[c],tpal[c],&cs[c][4]);if(cs[c][0].D==0)cs[c][4].D=1e30f;}
  static const float cyc[5]={122,500,840,1140,290}; /* a byte costs about as much as 240 cycles */
  for(int tryn=0;;tryn++,lam*=1.18f){
    u8 op[8192];u16 wd[4096];int no=0,nw=0,nt=0;float cy=0,D=0;static Cand ta[880];int run=-1,runc=-1;static u8 sh[880][64];
    for(int c=0;c<880;c++){Cand*b=0;float bs=1e30f;int dup=-1,df=0;
      for(int k=0;k<5;k++){Cand*q=&cs[c][k];if(q->D>1e20f)continue;float by=kb_[k];if(k==0&&runc==(q->pal<<4|q->col))by=.4f;float s=q->D+lam*by+lam*.0042f*(by<1?20:cyc[k])+(k?lam*1.0f:0);if(s<bs){bs=s;b=q;}}
      /* repeats: exact or near copies of a tile already in this frame */
      for(int i=0;i<nt;i++)if(ta[i].pal==tpal[c]){for(int f=0;f<4;f++){float d=0;const u8*x=ta[i].px,*t=tp[c];float lim=bs-lam*2.5f;if(lim<=0)goto no;for(int y=0;y<8&&d<lim;y++)for(int xx=0;xx<8;xx++){int a=t[y*8+xx],e=x[((f&2)?7-y:y)*8+((f&1)?7-xx:xx)];if(a!=e)d+=cd[tpal[c]][a][e];}
          if(d<lim){bs=d+lam*2.5f;dup=i;df=f;}}}
      no:;
      if(dup>=0){op[no++]=0x40;wd[nw++]=dup|((df^ta[dup].flip)<<11)|ta[dup].pal<<13;cy+=130;runc=-1;for(int y=0;y<8;y++)for(int x=0;x<8;x++)sh[c][y*8+x]=ta[dup].px[((df&2)?7-y:y)*8+((df&1)?7-x:x)];D+=bs;continue;}
      memcpy(sh[c],b->px,64);D+=b->D;
      if(b->kind==0){int v=b->pal<<4|b->col;if((v&15)==0)v=0;if(runc==v&&c){if(run>=0&&op[run+1]<255)op[run+1]++;else if(run<0){op[no-1]|=0x20;run=no-1;op[no++]=2;}else{op[no++]=v;run=-1;}cy+=8;}else{op[no++]=v;runc=v;run=-1;cy+=122;}continue;}
      runc=-1;if(nt>=880)return -1;ta[nt]=*b;nt++;cy+=cyc[b->kind];
      int f=b->flip;if(b->kind==4){op[no++]=0x45+b->pal;wd[nw++]=b->idx[0]<<2|f;luse[b->idx[0]]++;continue;}if(b->kind==1){if(b->pair<128)op[no++]=0x80|b->pair;else{op[no++]=0x41;op[no++]=b->pair;}}else{op[no++]=0x40+b->kind;op[no++]=b->pair;op[no++]=b->x2<<4|b->x3;}
      wd[nw++]=b->idx[0]<<2|f;for(int i=1;i<b->kind;i++)wd[nw++]=b->idx[i]<<2;}
    if((nt>maxt||cy>maxcyc)&&tryn<40)continue;
    int n=0;out[n++]=nw>>8;out[n++]=nw&255;for(int i=0;i<nw;i++){out[n++]=wd[i]>>8;out[n++]=wd[i];}memcpy(out+n,op,no);n+=no;out[n++]=0xFF&0x44;if(n&1)out[n++]=0;
    st[0]=nt;st[1]=(int)cy;st[2]=nw;st[3]=tryn;st[4]=(int)D;
    if(shown)for(int c=0;c<880;c++)for(int y=0;y<8;y++)for(int x=0;x<8;x++)shown[(c/40*8+y)*320+c%40*8+x]=sh[c][y*8+x]|tpal[c]<<4;
    return n;}
}
