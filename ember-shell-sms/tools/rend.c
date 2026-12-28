// Offline polygon renderer: BVH light baker (sun shadows, AO, point lights) + gouraud z-buffer rasteriser
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
typedef struct{float x,y,z;}V;
static inline V sub(V a,V b){return (V){a.x-b.x,a.y-b.y,a.z-b.z};}
static inline V cross(V a,V b){return (V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
typedef struct{float lo[3],hi[3];int l,r,s,n;}N;
static N*nd;static int nn;static int*idx;static V*P;static float*cen;
static int axis_;static int cmp(const void*a,const void*b){float d=cen[*(int*)a*3+axis_]-cen[*(int*)b*3+axis_];return d<0?-1:d>0;}
static int build(int s,int n){int me=nn++;N*q=&nd[me];for(int k=0;k<3;k++){q->lo[k]=1e9;q->hi[k]=-1e9;}
 for(int i=s;i<s+n;i++)for(int v=0;v<3;v++){float*p=(float*)&P[idx[i]*3+v];for(int k=0;k<3;k++){if(p[k]<q->lo[k])q->lo[k]=p[k];if(p[k]>q->hi[k])q->hi[k]=p[k];}}
 q->s=s;q->n=n;q->l=-1;if(n<=4)return me;int a=0;float e=0;for(int k=0;k<3;k++)if(q->hi[k]-q->lo[k]>e){e=q->hi[k]-q->lo[k];a=k;}
 axis_=a;qsort(idx+s,n,sizeof(int),cmp);int m=n/2;int l=build(s,m);int r=build(s+m,n-m);nd[me].l=l;nd[me].r=r;nd[me].n=0;return me;}
static int occl(V o,V d,float tm){float id[3]={1/(fabsf(d.x)<1e-7?1e-7f:d.x),1/(fabsf(d.y)<1e-7?1e-7f:d.y),1/(fabsf(d.z)<1e-7?1e-7f:d.z)};float*op=(float*)&o;int st[64],sp=0;st[sp++]=0;
 while(sp){N*q=&nd[st[--sp]];float t0=0,t1=tm;for(int k=0;k<3;k++){float a=(q->lo[k]-op[k])*id[k],b=(q->hi[k]-op[k])*id[k];if(a>b){float t=a;a=b;b=t;}if(a>t0)t0=a;if(b<t1)t1=b;}if(t0>t1)continue;
  if(q->l>=0){st[sp++]=q->l;st[sp++]=q->r;continue;}
  for(int i=q->s;i<q->s+q->n;i++){V*p=&P[idx[i]*3];V e1=sub(p[1],p[0]),e2=sub(p[2],p[0]),h=cross(d,e2);float a=dot(e1,h);if(fabsf(a)<1e-9)continue;float f=1/a;V s=sub(o,p[0]);float u=f*dot(s,h);if(u<0||u>1)continue;V qv=cross(s,e1);float v=f*dot(d,qv);if(v<0||u+v>1)continue;float t=f*dot(e2,qv);if(t>1e-3&&t<tm)return 1;}}
 return 0;}
typedef struct{int a,b;V*nr;float*alb,*em,*out,*sun,*amb,*lights;int nl,ao;float aod;}Job;
static float rf(unsigned*s){*s=*s*1664525u+1013904223u;return (*s>>8)/16777216.f;}
static void*bj(void*x){Job*j=x;for(int i=j->a;i<j->b;i++){V n=j->nr[i],p=P[i],tn=n;int t=i/3;V c={(P[t*3].x+P[t*3+1].x+P[t*3+2].x)/3,(P[t*3].y+P[t*3+1].y+P[t*3+2].y)/3,(P[t*3].z+P[t*3+1].z+P[t*3+2].z)/3};
  V o={p.x*.94f+c.x*.06f+n.x*.02f,p.y*.94f+c.y*.06f+n.y*.02f,p.z*.94f+c.z*.06f+n.z*.02f};
  unsigned s=1234567u; /* same dirs everywhere: noise-free gradients */
  int hit=0;for(int k=0;k<j->ao;k++){float u=(k+.5f)/j->ao,a=k*2.39996f,r=sqrtf(u),h=sqrtf(1-u);V up=fabsf(n.y)<.9f?(V){0,1,0}:(V){1,0,0};V tx=cross(up,n);float l=1/sqrtf(dot(tx,tx));tx.x*=l;tx.y*=l;tx.z*=l;V ty=cross(n,tx);float cx=r*cosf(a),cy=r*sinf(a);
   V d={tx.x*cx+ty.x*cy+n.x*h,tx.y*cx+ty.y*cy+n.y*h,tx.z*cx+ty.z*cy+n.z*h};hit+=occl(o,d,j->aod);}
  float ao=j->ao?1-(float)hit/j->ao:1;ao=.25f+.75f*ao;float L[3];float hemi=.65f+.35f*n.y;for(int k=0;k<3;k++)L[k]=j->amb[k]*ao*hemi;
  V sd={j->sun[0],j->sun[1],j->sun[2]};float nl=dot(n,sd);if(nl>0&&!occl(o,sd,60))for(int k=0;k<3;k++)L[k]+=nl*j->sun[3+k];
  for(int q=0;q<j->nl;q++){float*l=j->lights+q*7;V d={l[0]-o.x,l[1]-o.y,l[2]-o.z};float D=sqrtf(dot(d,d));if(D>l[6])continue;d.x/=D;d.y/=D;d.z/=D;float c=dot(n,d);if(c<=0)continue;if(occl(o,d,D-.45f))continue;float f=1-D/l[6];f=f*f*c;for(int k=0;k<3;k++)L[k]+=f*l[3+k];}
  for(int k=0;k<3;k++)j->out[i*3+k]=j->alb[i*3+k]*L[k]+j->em[i*3+k];}return 0;}
void bake(int nt,V*pos,V*nr,float*alb,float*em,float*out,float*sun,float*amb,int nl,float*lights,int ao,float aod){
 P=pos;idx=malloc(nt*4);cen=malloc(nt*12);nd=malloc(sizeof(N)*nt*2+99);nn=0;for(int i=0;i<nt;i++){idx[i]=i;for(int k=0;k<3;k++)cen[i*3+k]=((float*)&pos[i*3])[k]+((float*)&pos[i*3+1])[k]+((float*)&pos[i*3+2])[k];}
 build(0,nt);pthread_t th[2];Job j[2];for(int i=0;i<2;i++){j[i]=(Job){i?nt*3/2:0,i?nt*3:nt*3/2,nr,alb,em,out,sun,amb,lights,nl,ao,aod};pthread_create(&th[i],0,bj,&j[i]);}for(int i=0;i<2;i++)pthread_join(th[i],0);free(idx);free(cen);free(nd);}
// col buffer: float rgba w*h (already holds sky), zb filled by us. ss handled by caller.
void render(int nt,const V*pos,const float*col,const float*cam,float f,float cx,float cy,int w,int h,float*fb,const float*fogc,float fog0,float fog1,float zfar){
 float*zb=malloc(w*h*4);for(int i=0;i<w*h;i++)zb[i]=0;const float zn=.6f;
 for(int t=0;t<nt;t++){float in[3][6];int ok=0,far=1;for(int v=0;v<3;v++){V p=pos[t*3+v];in[v][0]=p.x-cam[0];in[v][1]=p.y-cam[1];in[v][2]=p.z-cam[2];if(in[v][2]>zn)ok++;if(in[v][2]<zfar)far=0;for(int k=0;k<3;k++)in[v][3+k]=col[(t*3+v)*3+k];}
  if(!ok||far)continue;float po[4][6];int n=0;for(int v=0;v<3;v++){float*a=in[v],*b=in[(v+1)%3];if(a[2]>zn)memcpy(po[n++],a,24);if((a[2]>zn)!=(b[2]>zn)){float u=(zn-a[2])/(b[2]-a[2]);for(int k=0;k<6;k++)po[n][k]=a[k]+(b[k]-a[k])*u;n++;}}
  float S[4][6];for(int v=0;v<n;v++){float iz=1/po[v][2];S[v][0]=cx+f*po[v][0]*iz;S[v][1]=cy-f*po[v][1]*iz;S[v][2]=iz;for(int k=0;k<3;k++)S[v][3+k]=po[v][3+k]*iz;}
  for(int q=1;q+1<n;q++){float*A=S[0],*B=S[q],*C=S[q+1];float ar=(B[0]-A[0])*(C[1]-A[1])-(C[0]-A[0])*(B[1]-A[1]);if(fabsf(ar)<1e-6)continue;float ia=1/ar;
   int x0=ceilf(fminf(A[0],fminf(B[0],C[0]))-.5f),x1=floorf(fmaxf(A[0],fmaxf(B[0],C[0]))-.5f),y0=ceilf(fminf(A[1],fminf(B[1],C[1]))-.5f),y1=floorf(fmaxf(A[1],fmaxf(B[1],C[1]))-.5f);
   if(x0<0)x0=0;if(y0<0)y0=0;if(x1>=w)x1=w-1;if(y1>=h)y1=h-1;
   for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float X=x+.5f,Y=y+.5f;float b=((X-A[0])*(C[1]-A[1])-(C[0]-A[0])*(Y-A[1]))*ia,c=((B[0]-A[0])*(Y-A[1])-(X-A[0])*(B[1]-A[1]))*ia,a=1-b-c;if(a<-1e-5f||b<-1e-5f||c<-1e-5f)continue;
    float iz=a*A[2]+b*B[2]+c*C[2];if(iz<=zb[y*w+x])continue;zb[y*w+x]=iz;float z=1/iz;float g=(z-fog0)/(fog1-fog0);g=g<0?0:g>1?1:g;g=g*g*(3-2*g);float*o=fb+(y*w+x)*4;for(int k=0;k<3;k++){float cc=(a*A[3+k]+b*B[3+k]+c*C[3+k])*z;o[k]=cc+(fogc[k]-cc)*g;}o[3]=1;}}}
 free(zb);}
