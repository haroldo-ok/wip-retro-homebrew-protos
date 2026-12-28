// flat polygon z-buffer renderer. quads: N*4*3 floats
#include <math.h>
#include <string.h>
typedef struct{float x,y,iz;}V;
static void poly(const V*v,int n,unsigned char c,int W,int H,unsigned char*out,float*zb){
  float miny=1e9,maxy=-1e9;double A=0;
  for(int i=0;i<n;i++){int j=(i+1)%n;if(v[i].y<miny)miny=v[i].y;if(v[i].y>maxy)maxy=v[i].y;A+=(double)v[i].x*v[j].y-(double)v[j].x*v[i].y;}
  if(fabs(A)<1e-3)return;
  // iz plane from the largest triangle of the fan
  int b=1;double bd=0;for(int i=1;i+1<n;i++){double d=(double)(v[i].x-v[0].x)*(v[i+1].y-v[0].y)-(double)(v[i+1].x-v[0].x)*(v[i].y-v[0].y);if(fabs(d)>fabs(bd)){bd=d;b=i;}}
  if(fabs(bd)<1e-6)return;
  double x1=v[b].x-v[0].x,y1=v[b].y-v[0].y,z1=v[b].iz-v[0].iz,x2=v[b+1].x-v[0].x,y2=v[b+1].y-v[0].y,z2=v[b+1].iz-v[0].iz;
  double gx=(z1*y2-z2*y1)/bd,gy=(x1*z2-x2*z1)/bd;
  int Y0=(int)ceilf(miny-.5f),Y1=(int)ceilf(maxy-.5f);if(Y0<0)Y0=0;if(Y1>H)Y1=H;
  for(int y=Y0;y<Y1;y++){float py=y+.5f,l=1e9,r=-1e9;
    for(int i=0;i<n;i++){const V*a=v+i,*e=v+(i+1)%n;if((a->y<=py)!=(e->y<=py)){float x=a->x+(py-a->y)*(e->x-a->x)/(e->y-a->y);if(x<l)l=x;if(x>r)r=x;}}
    if(l>r)continue;if(l<-1)l=-1;if(r>W+1)r=W+1;
    int X0=(int)ceilf(l-.5f),X1=(int)ceilf(r-.5f);if(X0<0)X0=0;if(X1>W)X1=W;
    double iz=v[0].iz+gx*(X0+.5-v[0].x)+gy*(py-v[0].y);
    unsigned char*o=out+y*W;float*z=zb+y*W;
    for(int x=X0;x<X1;x++,iz+=gx)if(iz>z[x]){z[x]=iz;o[x]=c;}
  }}
// cam: 0-2 target,3 pitch,4 yaw,5 dist,6 f,7 cx,8 cy,9 near,10 push,11 pushYc,12 pushH,13 shear,14 ortho
void render(const float*q,const unsigned char*col,int N,const float*C,int W,int H,unsigned char*out,float*zb){
  float cp=cosf(C[3]),sp=sinf(C[3]),cw=cosf(C[4]),sw=sinf(C[4]);
  // fwd: looking ahead(+y) and down by pitch
  float F[3]={sw*cp,cw*cp,-sp},R[3]={cw,-sw,0},U[3]={sw*sp,cw*sp,cp};
  float E[3]={C[0]-F[0]*C[5],C[1]-F[1]*C[5],C[2]-F[2]*C[5]};
  for(int k=0;k<N;k++){
    float p[8][3],w[8][3],t[8][3];int n=4;
    for(int i=0;i<4;i++){const float*s=q+k*12+i*3;float d[3]={s[0]-E[0],s[1]-E[1],s[2]-E[2]};
      for(int j=0;j<3;j++)w[i][j]=s[j];
      p[i][0]=d[0]*R[0]+d[1]*R[1]+d[2]*R[2];p[i][1]=d[0]*U[0]+d[1]*U[1]+d[2]*U[2];p[i][2]=d[0]*F[0]+d[1]*F[1]+d[2]*F[2];}
    if(C[10]<=0&&!C[14]){int m=0;float nr=C[9];
      for(int i=0;i<4;i++){int j=(i+1)&3;float a=p[i][2]-nr,b=p[j][2]-nr;
        if(a>=0){memcpy(t[m++],p[i],12);}
        if((a>=0)!=(b>=0)){float s=a/(a-b);for(int c=0;c<3;c++)t[m][c]=p[i][c]+s*(p[j][c]-p[i][c]);m++;}}
      n=m;if(n<3)continue;memcpy(p,t,sizeof t);}
    V v[8];
    for(int i=0;i<n;i++){float zc=p[i][2];
      if(C[14]){v[i].x=C[7]+C[6]*p[i][0];v[i].y=C[8]-C[6]*p[i][1];v[i].iz=1000-zc;continue;}
      float x=0,y=0,z=1;
      if(C[10]<1){if(zc<20)zc=20;x=C[7]+C[6]*p[i][0]/zc;y=C[8]-C[6]*p[i][1]/zc;z=zc;}
      if(C[10]>0){float g=C[12]-w[i][2],X=128+C[12]*w[i][0]/g,Y=96-(w[i][1]-C[11])-C[13]*w[i][2];float a=C[10];x=x*(1-a)+X*a;y=y*(1-a)+Y*a;z=z*(1-a)+g*a;if(a>=1){x=X;y=Y;z=g;}}
      v[i].x=x;v[i].y=y;v[i].iz=1/z;}
    poly(v,n,col[k],W,H,out,zb);
  }}
