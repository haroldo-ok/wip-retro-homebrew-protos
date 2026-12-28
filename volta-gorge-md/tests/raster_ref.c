/* plain painter version: the reference the console rasteriser must match pixel for pixel */
#include "../src/core/r32.h"
static inline s32 divq(s32 a,s32 b){return (s32)(((s64)a<<16)/b);}
static inline void span(u8*d,int n,u32 c){while(n-->0)*d++=c;}
void raster_ref(const Poly*p,int cnt,u8*fb,int pitch,int ya,int yb){
 for(;cnt>0;cnt--,p++){int n,top=0,i,y,li,ri,ly,ry,xe=p->y1;s32 lx=0,rx=0,ld=0,rd=0;u32 c;u8*row;
  if(p->y0>=yb||xe<=ya)continue;if(xe>yb)xe=yb;n=p->n;
  for(i=1;i<n;i++)if(p->y[i]<p->y[top])top=i;
  c=p->col;c|=c<<8;c|=c<<16;li=ri=top;y=p->y0>ya?p->y0:ya;ly=ry=-32768;row=fb+y*pitch;
  while(y<xe){int g=0,h;
   while(ly<=y&&g++<n){int o=li;li=li?li-1:n-1;ly=(p->y[li]+1)>>2;if(ly>y){int dy=p->y[li]-p->y[o];s32 t;ld=divq(p->x[li]-p->x[o],dy);t=y*4+2-p->y[o];lx=(p->x[o]<<14)+(s32)(((s64)ld*(t<<14))>>16);}}
   g=0;while(ry<=y&&g++<n){int o=ri;ri=ri+1==n?0:ri+1;ry=(p->y[ri]+1)>>2;if(ry>y){int dy=p->y[ri]-p->y[o];s32 t;rd=divq(p->x[ri]-p->x[o],dy);t=y*4+2-p->y[o];rx=(p->x[o]<<14)+(s32)(((s64)rd*(t<<14))>>16);}}
   h=ly<ry?ly:ry;if(h>xe)h=xe;h-=y;if(h<=0)break;y+=h;
   do{int a=(lx+0x7fff)>>16,b=(rx+0x7fff)>>16;lx+=ld;rx+=rd;if(a>b){int t=a;a=b;b=t;}if(a<0)a=0;if(b>SW)b=SW;b-=a;if(b>0)span(row+a,b,c);row+=pitch;}while(--h);}}}
