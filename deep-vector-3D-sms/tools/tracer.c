// Small BVH triangle ray tracer: smooth normals, 2 lights + shadows, fog, coverage alpha.
#include <math.h>
#include <stdlib.h>
#include <string.h>
typedef struct{float v[9],n[9],c[3],emis,spec;}Tri; // 23 floats
typedef struct{float lo[3],hi[3];int a,b,n;}Node;
static Tri*T;static int*ix;static Node*N;static int nn;static float*cen;static int ax;
static int cmp(const void*p,const void*q){float a=cen[*(int*)p*3+ax],b=cen[*(int*)q*3+ax];return(a>b)-(a<b);}
static int build(int s,int e){int me=nn++;Node nd;for(int k=0;k<3;k++){nd.lo[k]=1e9;nd.hi[k]=-1e9;}
 for(int i=s;i<e;i++)for(int j=0;j<9;j++){float v=T[ix[i]].v[j];int k=j%3;if(v<nd.lo[k])nd.lo[k]=v;if(v>nd.hi[k])nd.hi[k]=v;}
 for(int k=0;k<3;k++){nd.lo[k]-=1e-4f;nd.hi[k]+=1e-4f;}
 if(e-s<=4){nd.a=s;nd.n=e-s;N[me]=nd;return me;}
 ax=0;for(int k=1;k<3;k++)if(nd.hi[k]-nd.lo[k]>nd.hi[ax]-nd.lo[ax])ax=k;
 qsort(ix+s,e-s,sizeof(int),cmp);int m=(s+e)/2;nd.n=0;nd.a=build(s,m);nd.b=build(m,e);N[me]=nd;return me;}
static int hit(const float*o,const float*d,float tmax,int any,float*tt,float*uu,float*vv){
 float id[3]={1/(fabsf(d[0])<1e-9f?1e-9f:d[0]),1/(fabsf(d[1])<1e-9f?1e-9f:d[1]),1/(fabsf(d[2])<1e-9f?1e-9f:d[2])};
 int st[64],sp=0,best=-1;st[sp++]=0;
 while(sp){Node*q=&N[st[--sp]];float a=1e-4f,b=tmax;
  for(int k=0;k<3;k++){float t0=(q->lo[k]-o[k])*id[k],t1=(q->hi[k]-o[k])*id[k];if(t0>t1){float x=t0;t0=t1;t1=x;}if(t0>a)a=t0;if(t1<b)b=t1;}
  if(a>b)continue;
  if(!q->n){st[sp++]=q->a;st[sp++]=q->b;continue;}
  for(int i=q->a;i<q->a+q->n;i++){Tri*t=&T[ix[i]];float*A=t->v;
   float e1[3]={A[3]-A[0],A[4]-A[1],A[5]-A[2]},e2[3]={A[6]-A[0],A[7]-A[1],A[8]-A[2]};
   float p[3]={d[1]*e2[2]-d[2]*e2[1],d[2]*e2[0]-d[0]*e2[2],d[0]*e2[1]-d[1]*e2[0]};
   float det=e1[0]*p[0]+e1[1]*p[1]+e1[2]*p[2];if(fabsf(det)<1e-10f)continue;float inv=1/det;
   float s[3]={o[0]-A[0],o[1]-A[1],o[2]-A[2]};float u=(s[0]*p[0]+s[1]*p[1]+s[2]*p[2])*inv;if(u<-1e-6f||u>1.000001f)continue;
   float qv[3]={s[1]*e1[2]-s[2]*e1[1],s[2]*e1[0]-s[0]*e1[2],s[0]*e1[1]-s[1]*e1[0]};
   float v=(d[0]*qv[0]+d[1]*qv[1]+d[2]*qv[2])*inv;if(v<-1e-6f||u+v>1.000001f)continue;
   float tq=(e2[0]*qv[0]+e2[1]*qv[1]+e2[2]*qv[2])*inv;
   if(tq>1e-3f&&tq<tmax){tmax=tq;best=ix[i];*tt=tq;*uu=u;*vv=v;if(any)return best;}}}
 return best;}
// cam: ex,ey,ez,f,shiftx,cx,cy ; ortho if f<0 (scale=-f)
// lights: nl * {x,y,z(rel cam),r,g,b,falloff,shadow}; env: amb rgb, fog rgb, fogdens
int render(Tri*tr,int nt,int W,int H,int ss,const float*cam,const float*L,int nl,const float*env,float*out){
 T=tr;ix=malloc(nt*sizeof(int));N=malloc(sizeof(Node)*(2*nt+2));cen=malloc(nt*12);nn=0;
 for(int i=0;i<nt;i++){ix[i]=i;for(int k=0;k<3;k++)cen[i*3+k]=(T[i].v[k]+T[i].v[k+3]+T[i].v[k+6])/3;}
 build(0,nt);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){float ac[4]={0,0,0,0};
  for(int j=0;j<ss*ss;j++){float px=x+((j%ss)+.5f)/ss-cam[5]-cam[4],py=cam[6]-(y+((j/ss)+.5f)/ss);
   float o[3]={cam[0],cam[1],cam[2]},d[3];
   if(cam[3]>0){d[0]=px/cam[3];d[1]=py/cam[3];d[2]=1;}else{o[0]+=px/-cam[3];o[1]+=py/-cam[3];d[0]=d[1]=0;d[2]=1;}
   float dl=1/sqrtf(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);for(int k=0;k<3;k++)d[k]*=dl;
   float t,u,v;int h=hit(o,d,1e8,0,&t,&u,&v);
   if(h<0){for(int k=0;k<3;k++)ac[k]+=env[3+k];continue;}
   Tri*q=&T[h];float n[3],p[3],c[3];float w=1-u-v;
   for(int k=0;k<3;k++){n[k]=q->n[k]*w+q->n[k+3]*u+q->n[k+6]*v;p[k]=o[k]+d[k]*t;}
   float nl2=1/sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]+1e-12f);for(int k=0;k<3;k++)n[k]*=nl2;
   if(n[0]*d[0]+n[1]*d[1]+n[2]*d[2]>0)for(int k=0;k<3;k++)n[k]=-n[k];
   for(int k=0;k<3;k++)c[k]=q->c[k]*(env[k]*(1+.35f*n[1])+q->emis);
   if(q->emis<.99f)for(int l=0;l<nl;l++){const float*z=L+l*8;float r[3]={cam[0]*0+z[0]-p[0],z[1]-p[1],cam[2]+z[2]-p[2]};
    float R=sqrtf(r[0]*r[0]+r[1]*r[1]+r[2]*r[2]);for(int k=0;k<3;k++)r[k]/=R;
    float nd=n[0]*r[0]+n[1]*r[1]+n[2]*r[2];if(nd<=0)continue;
    if(z[7]>0){float po[3]={p[0]+n[0]*2e-3f,p[1]+n[1]*2e-3f,p[2]+n[2]*2e-3f},a,b,g;if(hit(po,r,R-.01f,1,&a,&b,&g)>=0)continue;}
    float att=1/(1+z[6]*R*R);float hv[3]={r[0]-d[0],r[1]-d[1],r[2]-d[2]};float hl=1/sqrtf(hv[0]*hv[0]+hv[1]*hv[1]+hv[2]*hv[2]+1e-9f);
    float sp=fmaxf(0,(n[0]*hv[0]+n[1]*hv[1]+n[2]*hv[2])*hl);sp=powf(sp,28)*q->spec;
    for(int k=0;k<3;k++)c[k]+=z[3+k]*att*(q->c[k]*nd+sp);}
   float zz=p[2]-cam[2];float fg=1-expf(-env[6]*zz*zz);if(q->emis>.99f)fg*=.6f;
   for(int k=0;k<3;k++){float r=c[k]*(1-fg)+env[3+k]*fg;ac[k]+=r>1?1:r;}ac[3]+=1;}
  for(int k=0;k<4;k++)out[(y*W+x)*4+k]=ac[k]/(ss*ss);}
 free(ix);free(N);free(cen);return nn;}
