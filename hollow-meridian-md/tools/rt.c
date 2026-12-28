// Tiny flat-shaded polygon ray caster (offline renderer). gcc -O3 -march=native -ffast-math -fopenmp -shared -fPIC
#include <math.h>
#include <stdlib.h>
typedef struct{float a[3],e1[3],e2[3],n[3],c[3],em;} Tri;
static inline int hit(const Tri*t,const float*o,const float*d,float*best){
  float px=d[1]*t->e2[2]-d[2]*t->e2[1],py=d[2]*t->e2[0]-d[0]*t->e2[2],pz=d[0]*t->e2[1]-d[1]*t->e2[0];
  float det=t->e1[0]*px+t->e1[1]*py+t->e1[2]*pz; if(fabsf(det)<1e-9f)return 0;
  float inv=1/det,tx=o[0]-t->a[0],ty=o[1]-t->a[1],tz=o[2]-t->a[2];
  float u=(tx*px+ty*py+tz*pz)*inv; if(u<-1e-5f||u>1.00001f)return 0;
  float qx=ty*t->e1[2]-tz*t->e1[1],qy=tz*t->e1[0]-tx*t->e1[2],qz=tx*t->e1[1]-ty*t->e1[0];
  float v=(d[0]*qx+d[1]*qy+d[2]*qz)*inv; if(v<-1e-5f||u+v>1.00001f)return 0;
  float s=(t->e2[0]*qx+t->e2[1]*qy+t->e2[2]*qz)*inv; if(s<1e-3f||s>=*best)return 0;
  *best=s;return 1;}
static inline int sph(const float*s,const float*o,const float*d,float dd){
  float x=s[0]-o[0],y=s[1]-o[1],z=s[2]-o[2],b=x*d[0]+y*d[1]+z*d[2],c=x*x+y*y+z*z-s[3]*s[3];
  return c<0||(b>0&&b*b>=c*dd);}
// objs: [cx,cy,cz,r,start,end] ; out rgba (alpha = coverage), rgb premultiplied averaged
void render(const float*tv,const float*tc,int nt,const float*ob,int no,const float*org,const float*rays,int npx,int ss,
  const float*sun,const float*suncol,const float*amb,const float*fog,float fogd,int shadow,float*out){
  Tri*T=malloc(sizeof(Tri)*(nt+1));
  for(int i=0;i<nt;i++){const float*p=tv+9*i;Tri*t=T+i;for(int k=0;k<3;k++){t->a[k]=p[k];t->e1[k]=p[3+k]-p[k];t->e2[k]=p[6+k]-p[k];t->c[k]=tc[4*i+k];}t->em=tc[4*i+3];
    float*a=t->e1,*b=t->e2;t->n[0]=a[1]*b[2]-a[2]*b[1];t->n[1]=a[2]*b[0]-a[0]*b[2];t->n[2]=a[0]*b[1]-a[1]*b[0];
    float l=sqrtf(t->n[0]*t->n[0]+t->n[1]*t->n[1]+t->n[2]*t->n[2])+1e-12f;for(int k=0;k<3;k++)t->n[k]/=l;}
#pragma omp parallel for schedule(dynamic,64)
  for(int i=0;i<npx;i++){float acc[4]={0,0,0,0};
    for(int s=0;s<ss;s++){const float*d=rays+3*(i*ss+s);float dd=d[0]*d[0]+d[1]*d[1]+d[2]*d[2],best=1e30f;int bi=-1;
      for(int o=0;o<no;o++){const float*b=ob+6*o;if(!sph(b,org,d,dd))continue;for(int t=(int)b[4];t<(int)b[5];t++)if(hit(T+t,org,d,&best))bi=t;}
      if(bi<0)continue;Tri*t=T+bi;float n[3]={t->n[0],t->n[1],t->n[2]};
      if(n[0]*d[0]+n[1]*d[1]+n[2]*d[2]>0){n[0]=-n[0];n[1]=-n[1];n[2]=-n[2];}
      float L=n[0]*sun[0]+n[1]*sun[1]+n[2]*sun[2];if(L<0)L=0;
      if(shadow&&L>0){float p[3];for(int k=0;k<3;k++)p[k]=org[k]+d[k]*best+n[k]*0.02f;
        for(int o=0;o<no&&L>0;o++){const float*b=ob+6*o;if(!sph(b,p,sun,1))continue;for(int q=(int)b[4];q<(int)b[5];q++){float bb=1e30f;if(q!=bi&&hit(T+q,p,sun,&bb)){L=0;break;}}}}
      float up=.5f+.5f*n[2],f=fogd>0?1-expf(-best*sqrtf(dd)/fogd):0;if(t->em>0)f*=.1f;else if(shadow&&f>.5f)f=.5f;
      for(int k=0;k<3;k++){float c=t->em>0?t->c[k]*t->em:t->c[k]*(amb[k]*(.45f+.55f*up)+suncol[k]*L);acc[k]+=c*(1-f)+fog[k]*f;}acc[3]+=1;}
    for(int k=0;k<4;k++)out[4*i+k]=acc[k]/ss;}
  free(T);}
