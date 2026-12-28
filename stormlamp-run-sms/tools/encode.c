/* cinematic encoder: fuzzy tile dictionary, capped deltas, snapshots on cuts/checkpoints */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <immintrin.h>
#define NC 352
#define BK 16384
typedef unsigned char u8;
static u8 (*cell)[NC][64]; static u8 *dic; static int nd;
static int FZ_,TH_,MAXU;
static inline int df(const u8*a,const u8*b){return 64-__builtin_popcount(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_loadu_si256((void*)a),_mm256_loadu_si256((void*)b))))-__builtin_popcount(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_loadu_si256((void*)(a+32)),_mm256_loadu_si256((void*)(b+32)))));}
static unsigned mk(const u8*t){unsigned m=0;for(int i=0;i<64;i++)m|=1u<<t[i];return m;}
static unsigned *dm;static int exact,art;
static unsigned enc(unsigned t){unsigned k=t&511,b=t>>9;return ((k&7)<<5|(b&31))|((k>>3)|((b>>5)<<6))<<8;}
static int find(const u8*t){unsigned m=mk(t);int FZ=exact?0:art==2?6:art?3:FZ_;int best=FZ+1,bi=-1;for(int i=nd-1;i>=0;i--){int d=df(t,dic+i*64);if(d<best&&!(dm[i]&~m)){best=d;bi=i;if(!d)break;}}
  if(bi>=0)return bi;memcpy(dic+nd*64,t,64);dm[nd]=m;return nd++;}
static int cmpd(const void*a,const void*b){return ((int*)b)[1]-((int*)a)[1];}
static u8*bl;static int blen;
static int place(const u8*d,int n){if(blen/BK!=(blen+n-1)/BK)blen=(blen/BK+1)*BK;int o=blen;memcpy(bl+o,d,n);blen+=n;return o;}
int main(int c,char**v){FZ_=atoi(v[1]);TH_=atoi(v[2]);MAXU=atoi(v[3]);
  FILE*f=fopen("gen/frames.bin","rb");fseek(f,0,2);int n=ftell(f)/(256*88);rewind(f);
  cell=malloc((size_t)n*NC*64);u8*fr=malloc(256*88);
  for(int i=0;i<n;i++){fread(fr,1,256*88,f);for(int k=0;k<NC;k++)for(int y=0;y<8;y++)memcpy(cell[i][k]+y*8,fr+((k/32)*8+y)*256+(k%32)*8,8);}
  u8*cut=calloc(n+1,1),*snap=calloc(n+1,1),*cpal=calloc(n+1,1),*ck=calloc(n+1,1),*fk=calloc(n+20,1);char ln[200];f=fopen("gen/meta.txt","r");
  char**txt=calloc(n+1,sizeof*txt);while(fgets(ln,200,f)){int a,b,d,e,g;{int o=0;if(sscanf(ln,"sub %d %n",&a,&o)==1&&o){ln[strcspn(ln,"\n")]=0;txt[a]=strdup(ln+o);}}if(sscanf(ln,"cock %d",&a)==1||sscanf(ln,"art %d",&a)==1)ck[a]=1;if(sscanf(ln,"fork %d %d",&a,&b)==2)for(int z=a;z<=b;z++)fk[z]=1;if(sscanf(ln,"cut %d %d",&a,&b)==2){cut[a]=1;cpal[a]=b;}
    if(sscanf(ln,"event %d %d %d %d %d",&a,&b,&d,&e,&g)==5){}}
  dic=malloc(64*400000);dm=malloc(4*400000);int t1=29,e0=n;f=fopen("gen/meta.txt","r");while(fgets(ln,200,f)){int q;sscanf(ln,"title %d %d",&q,&t1);}bl=calloc(1,5<<20);int shown[NC];
  u8**dl=malloc(n*sizeof*dl);int*dn=malloc(n*4);unsigned short*sn=malloc(n*NC*2);int*si=malloc(n*4);int ns=0,mx=0,mxb=0;long tot=0,err=0;
  for(int i=0;i<n;i++){int ch[NC][2],m=0;exact=i<=t1||i>=e0||fk[i];if(cut[i])art=cpal[i]>=8?1:ck[i]?2:0;int TH=exact?0:art==2?5:art?2:TH_;
    if(cut[i]){for(int k=0;k<NC;k++)shown[k]=find(cell[i][k]);}
    else{for(int k=0;k<NC;k++){int d=df(cell[i][k],dic+shown[k]*64);
         if(!d)continue;int bad=!!(dm[shown[k]]&~mk(cell[i][k]));if(d>TH||bad){ch[m][0]=k;ch[m][1]=d+bad*8;m++;}}
      if(m>MAXU){qsort(ch,m,8,cmpd);m=MAXU;}}
    u8 up[NC]={0};for(int j=0;j<m;j++)up[ch[j][0]]=1;
    u8*b=dl[i]=malloc(1500);int o=0,cur=0;
    for(int k=0;k<NC;k++)if(up[k]){int nw=find(cell[i][k]);if(nw==shown[k]){up[k]=0;m--;}else shown[k]=nw;}
    for(int k=0;k<NC;){if(!up[k]){k++;continue;}int j=k;while(j<NC&&up[j]&&j-k<254)j++;int s=k-cur;if(s>=255){b[o++]=255;b[o++]=0;s-=254;}
      b[o++]=s;b[o++]=j-k;for(int q=k;q<j;q++){b[o++]=enc(shown[q]);b[o++]=enc(shown[q])>>8;}cur=k=j;}
    b[o++]=0;b[o++]=0;dn[i]=o;if(o>mxb)mxb=o;if(m>mx)mx=m;tot+=m;
    if(cut[i]){si[ns]=i;for(int k=0;k<NC;k++)sn[ns*NC+k]=enc(shown[k]);ns++;}
    for(int k=0;k<NC;k++)err+=df(cell[i][k],dic+shown[k]*64);}
  for(int i=0;i<nd;i++){u8 p[32]={0};for(int y=0;y<8;y++)for(int x=0;x<8;x++)for(int q=0;q<4;q++)if(dic[i*64+y*8+x]>>q&1)p[y*4+q]|=128>>x;memcpy(bl+i*32,p,32);}
  blen=nd*32;
  int*fo=calloc(n,4);u8*pl=calloc(n,1);int k2=0;
  for(int i=0;i<n;i++){
    if(cut[i]){u8 b[900];memcpy(b,sn+k2*NC,NC*2);k2++;int q=NC*2;b[q++]=cpal[i];if(txt[i]){strcpy((char*)b+q,txt[i]);q+=strlen(txt[i]);}b[q++]=0;fo[i]=place(b,q);pl[i]=128;}
    else fo[i]=place(dl[i],dn[i]);}
  int vb=(blen+BK-1)/BK;u8*ft=calloc(1,4*BK);
  for(int i=0;i<n;i++){ft[i*4]=2+fo[i]/BK;ft[i*4+1]=fo[i]%BK;ft[i*4+2]=0x80|(fo[i]%BK)>>8;ft[i*4+3]=pl[i];}
  int tb=(n*4+BK-1)/BK;
  FILE*h=fopen("gen/video.h","w");fprintf(h,"#ifndef VIDEO_H\n#define VIDEO_H\n#define NPOS %d\n#define MAXDELTA %d\n#define FT_BANK %d\n#define VIDEO_BANKS %d\n#endif\n",n,mxb>90?mxb:90,2+vb,vb+tb);
  f=fopen("gen/video.bin","wb");fwrite(bl,1,vb*BK,f);fwrite(ft,1,tb*BK,f);fclose(f);
  if(nd>65535||2+vb+tb>250){printf("TOO BIG\n");}
  printf("fz%d th%d max%d: %d pos, %d tiles (%dK), %d cuts, upd mean %.1f max %d, err %.2f%%, %d banks = %dK\n",FZ_,TH_,MAXU,n,nd,nd/32,ns,(double)tot/n,mx,100.*err/n/NC/64,vb+tb,(vb+tb)*16);return nd>65535||2+vb+tb>250;}
