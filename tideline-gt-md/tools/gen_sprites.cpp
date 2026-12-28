// renders every sprite at every size it is needed.  out: gen/sprites.bin (records), usage: gen_sprites
#include "cars.h"
#define NSC 19   // sizes, four to an octave
static FILE*fo;static int nrec=0;
// frame record: int32 set,type,view,scale,w,h,ax,ay + w*h ARGB.  set: 0 hero 1 traffic 2 scenery 3 showroom
static void rec(int set,int type,int view,int sc,vector<unsigned>&p,int w,int h,int ax,int ay){int x0=w,x1=-1,y0=h,y1=-1;for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(p[y*w+x]){x0=min(x0,x);x1=max(x1,x);y0=min(y0,y);y1=max(y1,y);}if(x1<0)x0=x1=y0=y1=0;
  int q[8]={set,type,view,sc,x1-x0+1,y1-y0+1,ax-x0,ay-y0};fwrite(q,4,8,fo);for(int y=y0;y<=y1;y++)fwrite(&p[y*w+x0],4,x1-x0+1,fo);nrec++;}
#define CAMH 3.0f
static int MB=24;
static void shot(int set,int type,int view,int sc,float ppm,float u,float wm,float hm,bool major,function<void()> f){ // ppm pixels per metre at the model origin
  float z=212/ppm;int w=((int)(wm*ppm)+15)&~7,h=((int)(hm*ppm)+15+MB)&~7;w=max(w,16);h=max(h,16);rinit(w,h);F=212;int ax=w/2,ay=h-MB;CX=ax-F*u/z;CY=ay-F*CAMH/z;setcam(v3(-u,CAMH,-z),0,0);place(v3(0,0,0));rl=0;BI=1;f();auto p=down(0,major);rec(set,type,view,sc,p,w,h,ax,ay);}
int main(){fo=fopen("gen/sprites.bin","wb");cars_init();
  // hero: 17 poses (yaw), brake lights off/on
  for(int m=0;m<3;m++)for(int b=0;b<2;b++)for(int i=-8;i<=8;i++){float a=i*.062f;shot(0,m,(b*17)+i+8,0,26.f,0,4.6f,2.4f,true,[&]{place(v3(0,0,1.95f),a);rl=-i*.006f;hero(m,b);});}
  void(*tf[6])()={hatch,van,truck,bus,bike,rival};float tw[6]={3,3.2f,4,5,1.6f,3.4f},th[6]={2,2.5f,3.6f,3.6f,2.4f,1.9f};
  for(int k=0;k<6;k++)for(int v=0;v<2;v++)for(int s=0;s<NSC;s++){float p=36/powf(2,s/4.f);if((k==2||k==3)&&s<1)continue;shot(1,k,v,s,p,v?3.0f:0,tw[k]+(v?2.2f:0),th[k],true,[&]{place(v3(0,0,(float[]){1.7f,2.2f,2.8f,3.1f,1.0f,2.0f}[k]));tf[k]();});}
  for(int s=4;s<NSC;s++)for(int m=0;m<3;m++)shot(1,6+m,0,s,36/powf(2,s/4.f),0,4,2.4f,true,[&]{place(v3(0,0,2));hero(m,0);}); // player cars seen far off (endings)
  SHDW=true;for(int m=0;m<3;m++)for(int i=0;i<8;i++){int w=112,h=72;rinit(w,h);F=235;CX=w/2;CY=h/2;setcam(v3(0,2.4f,-9.4f),0,-.17f);place(v3(0,0,0),i*.7854f+.4f);rl=0;hero(m,0);auto p=down(0,true);rec(3,m,i,0,p,w,h,w/2,h/2);}
  int e[8]={-1};fwrite(e,4,8,fo);fclose(fo);printf("%d frames\n",nrec);}
