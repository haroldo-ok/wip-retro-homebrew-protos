// Bidirectional tile-stream encoder. Uploads only ever hit slots that are NOT on screen, so flips are tear-free and reversible.
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <pthread.h>
#define FV 256
#define S0 100
#define NS 348
#define NC 672
typedef uint8_t u8;typedef uint16_t u16;
static u8 pal[16][3];
static u8 (*D)[64];static u8 (*DF)[FV];static int nd;   // dictionary (persists across calls)
void dict_reset(int cap){free(D);free(DF);D=malloc(cap*64L);DF=aligned_alloc(64,cap*(long)FV);nd=0;}
int dict_get(u8*o){memcpy(o,D,nd*64L);return nd;}
static void feat(const u8*t,u8*f){int k=0;for(int i=0;i<64;i++)for(int c=0;c<3;c++)f[k++]=pal[t[i]][c]>>2;
 for(int y=0;y<8;y+=2)for(int x=0;x<8;x+=2)for(int c=0;c<3;c++){int s=pal[t[y*8+x]][c]+pal[t[y*8+x+1]][c]+pal[t[y*8+x+8]][c]+pal[t[y*8+x+9]][c];f[k++]=(s>>2)*7/8;}
 while(k<FV)f[k++]=0;}
static inline int dist(const u8*restrict a,const u8*restrict b){int s=0;for(int i=0;i<FV;i++)s+=a[i]>b[i]?a[i]-b[i]:b[i]-a[i];return s;}
static void flip(const u8*a,u8*b,int f){for(int y=0;y<8;y++)for(int x=0;x<8;x++)b[y*8+x]=a[(f&2?7-y:y)*8+(f&1?7-x:x)];}
// out per step: slots[NS] tile ids, nt[NC] = slot|flip<<9
int encode(int n,const u8*fr,const u8*p,int U,int Dmax,int thr,int hyst,int dthr,u16*oslot,u16*ont,int*stats){
 memcpy(pal,p,48);u8 empty[64]={0};int slot[NS],use[NS],nt[NC];static u8 tg[NC][4][FV] __attribute__((aligned(64)));static u8 raw[NC][64];
 if(!nd){memcpy(D[0],empty,64);nd=1;}
 for(int i=0;i<nd;i++)feat(D[i],DF[i]); // features under this palette
 for(int i=0;i<NS;i++)slot[i]=0;for(int i=0;i<NC;i++)nt[i]=S0;
 for(int k=0;k<n;k++){const u8*im=fr+(long)k*168*256;int cap=k?U:NS;int prev[NS]={0};if(k)for(int i=0;i<NC;i++)prev[(nt[i]&511)-S0]=1;
  static int be[NC],bs[NC],uid[NC],rep[NC];int nu=0;
  for(int c=0;c<NC;c++){int X=c%32*8,Y=c/32*8;for(int y=0;y<8;y++)memcpy(raw[c]+y*8,im+(Y+y)*256+X,8);uid[c]=-1;for(int q=0;q<nu;q++)if(!memcmp(raw[rep[q]],raw[c],64)){uid[c]=q;break;}if(uid[c]<0){rep[nu]=c;uid[c]=nu++;}}
  static int ue[NC],us[NC],cnt[NC],w[NC];memset(cnt,0,sizeof cnt);for(int c=0;c<NC;c++)cnt[uid[c]]++;
  for(int q=0;q<nu;q++){int c=rep[q];for(int f=0;f<4;f++){u8 t[64];flip(raw[c],t,f);feat(t,tg[q][f]);}ue[q]=1<<30;
   for(int s=0;s<NS;s++){for(int f=0;f<4;f++){int e=dist(tg[q][f],DF[slot[s]]);if(e<ue[q]){ue[q]=e;us[q]=(S0+s)|f<<9;}}if(!k)break;}}
  // choose uploads by benefit
  static int ord[NC];for(int q=0;q<nu;q++){ord[q]=q;w[q]=ue[q]*cnt[q];}
  for(int i=1;i<nu;i++){int v=ord[i],j=i;while(j&&w[ord[j-1]]<w[v]){ord[j]=ord[j-1];j--;}ord[j]=v;}
  int up=0;static int upq[NC],upt[NC];static u8 isup[NC];memset(isup,0,sizeof isup);
  for(int i=0;i<nu&&up<cap;i++){int q=ord[i];if(ue[q]<=thr)continue;int skip=0;for(int j=0;j<up&&!skip;j++)for(int f=0;f<4;f++)if(dist(tg[q][f],DF[upt[j]])<=(k?thr:thr/3)){skip=1;break;}
   if(skip)continue;int bd=1<<30,bt=0;for(int d=0;d<nd;d++){int e=dist(tg[q][0],DF[d]);if(e<bd){bd=e;bt=d;if(!e)break;}}
   if(bd>dthr){memcpy(D[nd],raw[rep[q]],64);feat(D[nd],DF[nd]);bt=nd++;}upq[up]=q;upt[up]=bt;isup[q]=1;up++;}
  // reassign: drop lowest-benefit uploads until enough free slots remain
  static int as[NC];int newslot[NC];
  for(;;){ for(int q=0;q<nu;q++){int e=ue[q];as[q]=us[q];for(int j=0;j<up;j++)for(int f=0;f<4;f++){int d=dist(tg[q][f],DF[upt[j]]);if(d<e){e=d;as[q]=-(j*4+f)-1;}}be[q]=e;}
   int need[NS]={0};
   for(int c=0;c<NC;c++){int q=uid[c];if(as[q]>=0)need[(as[q]&511)-S0]=1;}
   int fr_=0;for(int s=0;s<NS;s++)if(!need[s]&&!prev[s])newslot[fr_++]=s;
   if(!k)fr_=NS,memset(need,0,sizeof need);
   if(!k)for(int s=0;s<NS;s++)newslot[s]=s;
   if(fr_>=up)break;up-=(up-fr_+1);if(up<0)up=0;}
  if(!k)for(int q=0;q<nu;q++)if(as[q]>=0){int e=1<<30;for(int j=0;j<up;j++)for(int f=0;f<4;f++){int d=dist(tg[q][f],DF[upt[j]]);if(d<e){e=d;as[q]=-(j*4+f)-1;}}}
  for(int j=0;j<up;j++)slot[newslot[j]]=upt[j];
  int nnt[NC];for(int c=0;c<NC;c++){int q=uid[c];nnt[c]=as[q]>=0?as[q]:(S0+newslot[(-as[q]-1)>>2])|((-as[q]-1)&3)<<9;
    if(k){int o=nt[c];int e0=dist(tg[q][o>>9],DF[slot[(o&511)-S0]]),e1=dist(tg[q][nnt[c]>>9],DF[slot[(nnt[c]&511)-S0]]);if(e0<=e1+hyst)nnt[c]=o;}}
  // enforce distinct-slot ceiling so next step has room
  for(;;){int cn[NS]={0},dc=0;for(int c=0;c<NC;c++)cn[(nnt[c]&511)-S0]++;for(int s=0;s<NS;s++)dc+=cn[s]>0;if(dc<=Dmax)break;
   int ex=dc-Dmax;/* evict slots with cheapest replacement */ static int cost[NS],alt[NC];for(int s=0;s<NS;s++)cost[s]=cn[s]&&cn[s]<=3?0:1<<30;
   for(int c=0;c<NC;c++){int s=(nnt[c]&511)-S0;if(cost[s]==1<<30)continue;int e=1<<30;for(int z=0;z<NS;z++)if(z!=s&&cn[z])for(int f=0;f<4;f++){int d=dist(tg[uid[c]][f],DF[slot[z]]);if(d<e){e=d;alt[c]=(S0+z)|f<<9;}}cost[s]+=e;}
   int gone[NS]={0},keep[NS]={0};for(int r=0;r<ex;r++){int b=-1;for(int s=0;s<NS;s++)if(!gone[s]&&!keep[s]&&cost[s]<1<<30&&(b<0||cost[s]<cost[b]))b=s;if(b<0)break;
     int ok=1;for(int c=0;c<NC;c++)if((nnt[c]&511)-S0==b&&gone[(alt[c]&511)-S0])ok=0;if(!ok){keep[b]=1;r--;continue;}gone[b]=1;for(int c=0;c<NC;c++)if((nnt[c]&511)-S0==b)keep[(alt[c]&511)-S0]=1;}
   for(int c=0;c<NC;c++)if(gone[(nnt[c]&511)-S0])nnt[c]=alt[c];}
  int ch=0;long err=0;for(int c=0;c<NC;c++){ch+=nnt[c]!=nt[c];nt[c]=nnt[c];err+=dist(tg[uid[c]][nt[c]>>9],DF[slot[(nt[c]&511)-S0]]);}
  for(int s=0;s<NS;s++)oslot[(long)k*NS+s]=slot[s];for(int c=0;c<NC;c++)ont[(long)k*NC+c]=nt[c];
  stats[k*4]=up;stats[k*4+1]=ch;stats[k*4+2]=nu;stats[k*4+3]=err/NC;}
 return nd;}
// quantise w/ screen-locked bayer
void quant(int n,const float*rgb,const u8*p,float str,u8*out,int w){static const int B[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
 for(int i=0;i<n;i++){int x=i%w,y=i/w;float d=((B[(y&3)*4+(x&3)]+.5f)/16-.5f)*str;float r=rgb[i*3]+d,g=rgb[i*3+1]+d,b=rgb[i*3+2]+d;float be=1e9;int bi=0;for(int k=0;k<16;k++){float a=r-p[k*3]/255.f,c=g-p[k*3+1]/255.f,e=b-p[k*3+2]/255.f;float q=a*a*.9f+c*c*1.4f+e*e*.7f;if(q<be){be=q;bi=k;}}out[i]=bi;}}
