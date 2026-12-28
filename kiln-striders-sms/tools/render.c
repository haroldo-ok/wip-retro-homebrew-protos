// polygon ray tracer + floor renderer + tile clustering
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <float.h>
// parts: pstart[np+1], psph[np][4]; tri: v0,e1,e2 (9 floats)
void trace(int np,const int*ps,const float*sph,const float*T,int nr,const float*O,const float*D,int*id,float*tt){
 #pragma omp parallel for schedule(dynamic,256)
 for(int r=0;r<nr;r++){const float*o=O+3*r,*d=D+3*r;float best=1e9;int bi=-1;
  for(int p=0;p<np;p++){const float*s=sph+4*p;float cx=s[0]-o[0],cy=s[1]-o[1],cz=s[2]-o[2];
   float b=cx*d[0]+cy*d[1]+cz*d[2],c2=cx*cx+cy*cy+cz*cz;if(c2-b*b>s[3]*s[3]||b+s[3]<0||b-s[3]>best)continue;
   for(int i=ps[p];i<ps[p+1];i++){const float*t=T+9*i,*e1=t+3,*e2=t+6;
    float px=d[1]*e2[2]-d[2]*e2[1],py=d[2]*e2[0]-d[0]*e2[2],pz=d[0]*e2[1]-d[1]*e2[0];
    float det=e1[0]*px+e1[1]*py+e1[2]*pz;if(fabsf(det)<1e-9f)continue;float inv=1/det;
    float sx=o[0]-t[0],sy=o[1]-t[1],sz=o[2]-t[2];float u=(sx*px+sy*py+sz*pz)*inv;if(u<0||u>1)continue;
    float qx=sy*e1[2]-sz*e1[1],qy=sz*e1[0]-sx*e1[2],qz=sx*e1[1]-sy*e1[0];
    float v=(d[0]*qx+d[1]*qy+d[2]*qz)*inv;if(v<0||u+v>1)continue;
    float h=(e2[0]*qx+e2[1]*qy+e2[2]*qz)*inv;if(h>1e-3f&&h<best){best=h;bi=i;}}}
  id[r]=bi;tt[r]=best;}}
// floor: polygon checker, quads clipped analytically == point test per subsample. out 0..1 coverage of light tile
#define F 163.0f
#define HC 4.27f
#define HOR 84.0f
#define DC 7.5f
void floorimg(float px,float pz,float ang,float*out){ // 256x96, y=96..191
 float s=sinf(ang),c=cosf(ang);
 for(int y=0;y<96;y++)for(int x=0;x<256;x++){float acc=0;
  for(int a=0;a<4;a++){float z=F*HC/(96+y+(a+.5f)/4-HOR);
   for(int b=0;b<4;b++){float xr=(x+(b+.5f)/4-128)*z/F,zr=z-DC;
    float wx=px+xr*c+zr*s,wz=pz-xr*s+zr*c;
    acc+=((int)floorf((wx+2)/4)+(int)floorf((wz+2)/4))&1;}}
  float fg=(y+3)/26.f;if(fg>1)fg=1;out[y*256+x]=.5f+(acc/16-.5f)*fg;}}
static void cells(const float*im,float*P){for(int cy=0;cy<12;cy++)for(int cx=0;cx<32;cx++)for(int y=0;y<8;y++)for(int x=0;x<8;x++)P[(cy*32+cx)*64+y*8+x]=im[(cy*8+y)*256+cx*8+x];}
static int nearest(const float*p,const float*C,int K,float*bd){float b=1e9;int bi=0;for(int k=0;k<K;k++){const float*c=C+64*k;float d=0;for(int i=0;i<64;i++){float q=p[i]-c[i];d+=q*q;}if(d<b){b=d;bi=k;}}*bd=b;return bi;}
void quant(float*C,int K){for(int i=0;i<K*64;i++)C[i]=roundf(C[i]*4)/4;}
double kmeans(const float*P,int n,float*C,int K,int it){float*S=malloc(K*64*4);int*N=malloc(K*4);double E=0;
 for(int q=0;q<it;q++){memset(S,0,K*256);memset(N,0,K*4);E=0;float wd=0;int wi=0;
  #pragma omp parallel
  {float*s=calloc(K*64,4);int*m=calloc(K,4);double e=0;float w=0;int wj=0;
   #pragma omp for
   for(int i=0;i<n;i++){float d;int k=nearest(P+64*i,C,K,&d);e+=d;if(d>w){w=d;wj=i;}m[k]++;for(int j=0;j<64;j++)s[k*64+j]+=P[64*i+j];}
   #pragma omp critical
   {E+=e;if(w>wd){wd=w;wi=wj;}for(int i=0;i<K*64;i++)S[i]+=s[i];for(int i=0;i<K;i++)N[i]+=m[i];}free(s);free(m);}
  for(int k=0;k<K;k++){if(N[k])for(int j=0;j<64;j++)C[k*64+j]=S[k*64+j]/N[k];else memcpy(C+k*64,P+64*wi,256);}
 }free(S);free(N);return E/n;}
void samples(int nf,int seed,float*P){float*im=malloc(256*96*4);srand(seed);for(int f=0;f<nf;f++){floorimg((rand()%8)*.5f,(rand()%16)*.5f,(rand()%17)*2*M_PI/128,im);cells(im,P+f*384*64);}free(im);}
double table(const float*C,int K,unsigned char*out){double E=0; // out[h][chunk][phase][128]
 #pragma omp parallel for reduction(+:E) schedule(dynamic)
 for(int h=0;h<17;h++){float*im=malloc(256*96*4),*P=malloc(384*256);
  for(int ph=0;ph<128;ph++){floorimg((ph>>4)*.5f,(ph&15)*.5f,h*2*M_PI/128,im);cells(im,P);
   for(int c=0;c<384;c++){float d;int k=nearest(P+64*c,C,K,&d);E+=d;out[(h*3+c/128)*16384+ph*128+c%128]=k;}}free(im);free(P);}
 return E/(17*128*384);}
