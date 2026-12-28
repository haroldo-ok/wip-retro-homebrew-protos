/* Geometry, master SH-2, runs from SDRAM. Meshes carry a ready-sorted face list for each of 32 headings. */
#include "32x.h"
#include "render.h"
#include "internal.h"
#define MAXV 440
/* models are queued while the scene is composed, then both processors work through the queue from opposite ends;
   each result is a private stretch of draw list that the main list jumps to */
#define ARENA 10000
typedef struct{s16 px[MAXV*2];s32 vx[MAXV*3];u16 list[ARENA+64];u16*p;u16 polys;}Ctx;
typedef struct{u16*slot;u8 kind,id,fl,t;u16 x,y,h;s16 z,bank;}Job;
#define NJOB 120
static Ctx cx_[2] ALIGN16;static Job jobs[NJOB] ALIGN16;static vu16 jclaim[8] ALIGN16;static u8 njob;static u16 nil_[8] ALIGN16;u16 poly_count;
#define JC ((vu16*)UNCACHED(jclaim))
static s16 cs,sn;                             /* camera heading */
static inline s32 divs(s32 a,s32 b){SH2_DIVU_DVSR=b;SH2_DIVU_DVDNT=a;return SH2_DIVU_DVDNT;}
static inline s32 mul16(s32 a,s32 b){s32 r,t;__asm__("dmuls.l %2,%3\n\tsts macl,%0\n\tsts mach,%1\n\txtrct %1,%0":"=&r"(r),"=&r"(t):"r"(a),"r"(b):"mach","macl");return r;}
#define LIM 15900
void geom_begin(void){cs=icos(vw.hd);sn=isin(vw.hd);poly_count=0;njob=0;}
static inline void toscreen(s32 X,s32 Y,s32 Z,s16*o){     /* X right, Y up from the camera, Z forward */
  s32 w=divs((FOCAL*16)<<15,Z),x,y;x=mul16(X<<1,w);y=mul16(Y<<1,w);
  if(x>LIM-2560)x=LIM-2560;else if(x<-LIM)x=-LIM;
  y=(vw.hor<<4)-y+(vw.bob<<4)+((x*vw.tilt)>>11);if(y>LIM)y=LIM;else if(y<-LIM)y=-LIM;o[0]=x+2560;o[1]=y;}
u8 project_pt(u16 wx,u16 wy,s16 wz,Proj*p){
  s32 rx=(s16)(wx-(u16)vw.cx),ry=(s16)(wy-(u16)vw.cy);p->x=(rx*cs-ry*sn)>>15;p->z=(rx*sn+ry*cs)>>15;if(p->z<400)return 0;
  {s16 o[2];toscreen(p->x,wz-vw.h,p->z,o);p->sx=o[0];p->sy=o[1];}return 1;}
s16 scale_of(s32 z,s16 size){s32 r;if(z<200)z=200;r=divs(size*(FOCAL*16),z);return r>8000?8000:r;}
#define FULL (dlp>dl+DLWORDS-60)
/* bounding rows, quick rejects and the command header; the corners follow */
static u8 emit(Ctx*cx,u16 cmd,const s16*xy,int n){
  int lo=32767,hi=-32768,xl=32767,xh=-32768,i;u16*d=cx->p;const s16*p=xy;
  for(i=n;i;--i,p+=2){int x=p[0],y=p[1];if(y<lo)lo=y;if(y>hi)hi=y;if(x<xl)xl=x;if(x>xh)xh=x;}
  if(xh<0||xl>5120)return 0;
  lo=(lo+7)>>4;hi=(hi+7)>>4;if(lo<vw.y0)lo=vw.y0;if(hi>vw.y1)hi=vw.y1;if(lo>=hi||d>cx->list+ARENA)return 0;
  d[0]=cmd|(n<<8);d[1]=lo;d[2]=hi;d+=3;for(i=n,p=xy;i;--i){d[0]=p[0];d[1]=p[1];d+=2;p+=2;}
  cx->p=d;++cx->polys;return 1;}
static void put3(u16 c,s16 x,s16 y,s16 r){if(FULL||x+r<0||x-r>5120||y+r<0||y-r>3584)return;dlp[0]=c;dlp[1]=x;dlp[2]=y;dlp[3]=r;dlp+=4;}
void dl_disc(s16 x,s16 y,s16 r,u8 c){put3(0x3000|c,x,y,r);}
void dl_discl(s16 x,s16 y,s16 r,u8 l){if(r>1200)r=1200;put3(0x4000|l,x,y,r);}
static void put4(u16 c,s16 x,s16 y,s16 w,s16 h){if(FULL||w<=0||h<=0)return;if(x<0){w+=x;x=0;}if(x>=320||w<=0)return;dlp[0]=c;dlp[1]=x;dlp[2]=y;dlp[3]=w;dlp[4]=h;dlp+=5;}
void dl_rect(s16 x,s16 y,s16 w,s16 h,u8 c){put4(0x5000|c,x,y,w,h);}
void dl_rectl(s16 x,s16 y,s16 w,s16 h,u8 l){put4(0x6000|l,x,y,w,h);}
void dl_sprite(const u8*px,s16 sw,s16 sh,s16 x,s16 y,s16 w,s16 h,u8 m){u16*d=dlp;if(FULL||x>=320||y>=224||x+w<=0||y+h<=0)return;d[0]=0x7000|m;d[1]=sw;d[2]=sh;d[3]=x;d[4]=y;d[5]=w;d[6]=h;d[7]=(u32)px>>16;d[8]=(u32)px;dlp=d+9;}
static u8 chr(char c){if(c>='A'&&c<='Z')return c-64;if(c>='0'&&c<='9')return c-21;switch(c){case'-':return 37;case'.':return 38;case'!':return 39;case':':return 40;case'/':return 41;case'%':return 42;case'>':return 43;}return 0;}
static void txt(u16 c,s16 x,s16 y,const char*s){u16*d=dlp;int n=0;if(FULL)return;d[0]=c;d[1]=x;d[2]=y;d+=4;while(*s&&n<40){u16 a=chr(*s++)<<8;++n;if(*s&&n<40){a|=chr(*s++);++n;}*d++=a;}dlp[3]=n;dlp=d;}
void dl_text(s16 x,s16 y,const char*s,u8 k){txt(0x8000|k,x,y,s);}
void dl_big(s16 x,s16 y,const char*s,u8 k){txt(0x9000|k,x,y,s);}
typedef struct{u16 nv,nf,nh,ov,oh,of,oo,ol,rad,top;}Mdl;
static const u8 lite[17]={1,1,2,3,4,5,5,6,7,8,9,10,11,12,13,14,14};
s16 model_scale;                              /* 0 = natural size, else 1/256ths (hangar) */
static void model(Ctx*cx,u8 id,u16 wx,u16 wy,s16 wz,u16 h,s16 bank,u8 fl,u8 t){
  const u8*b=model_data+model_off[id];const Mdl*m=(const Mdl*)b;const s16*v=(const s16*)(b+m->ov);
  s32 rx=(s16)(wx-(u16)vw.cx),ry=(s16)(wy-(u16)vw.cy),tx=(rx*cs-ry*sn)>>15,tz=(rx*sn+ry*cs)>>15,ty=wz-vw.h,ca,sa,lx,ly,lz;
  u16 a=h-vw.hd;int i,n,fog,rad=m->rad;s16*o=cx->px,*px_=o;s32*q=cx->vx,*vx_=q;int fill=fl&F_OWN?4:fl&F_FILL?2:0;const u16*ord;const u8*lut;
  if(tz<360+(rad>>1)||tz>42000)return;
  {s32 e=(tz>>1)+(tz>>2)+(tz>>4)+rad+(rad>>2);if(tx>e||tx<-e)return;}            /* outside the 76 degree view */
  ca=icos(a)*2;sa=isin(a)*2;
  for(i=m->nv;i;--i,v+=3,o+=2,q+=3){
    s32 mx=v[0],my=v[1],mz=v[2],X,Z,Y;if(model_scale){mx=(mx*model_scale)>>8;my=(my*model_scale)>>8;mz=(mz*model_scale)>>8;}X=tx+((mx*ca+my*sa)>>16);Z=tz+((my*ca-mx*sa)>>16);Y=ty+mz;if(bank)Y+=(mx*bank)>>8;
    if(Z<300)Z=300;q[0]=X;q[1]=Y;q[2]=Z;toscreen(X,Y,Z,o);}
  {s32 ch=icos(h),sh=isin(h);lx=(sunv[0]*ch-sunv[1]*sh)>>15;ly=(sunv[0]*sh+sunv[1]*ch)>>15;lz=sunv[2];}
  fog=tz<4096?0:tz<7168?1:tz<10752?2:tz<15360?3:tz<21504?4:tz<29696?5:6;lut=matlut+fog;
  {/* heading relative to the line of sight picks the list */
   s32 g=divs((tx<0?-tx:tx)<<11,tz);u16 w=atantab[g>2048?2048:g];w=tx<0?a+w:a-w;ord=(const u16*)(b+m->ol)+((const u16*)(b+m->oo))[((u16)(w+1024))>>11];}
  n=*ord++;
  {const u8*F=b+m->of;int wide=m->nv>255,fs=wide?22:14;
  for(;n;--n){
    const u8*f=F+*ord++*fs;int k=f[0]&15,c;s16 xy[16];const s8*nn=(const s8*)(f+2);
    if(fl&F_BURST){                 /* blown apart: every plate flies along its own normal and falls */
      s32 X=(nn[0]*ca+nn[1]*sa)>>16,Z=(nn[1]*ca-nn[0]*sa)>>16,Y=nn[2]+30,g=(s32)t*t,j;X=(X*t)>>1;Z=(Z*t)>>2;Y=((Y*t)>>1)-g/2-(g>>2);if((((u32)f>>1)&15)*4<t)continue;
      for(j=0;j<k;++j){const s32*u=vx_+3*(wide?((const u16*)(f+6))[j]:f[6+j]);s32 yy=u[1]+Y,zz=u[2]+Z;if(yy<-vw.h)yy=-vw.h;if(zz<300)zz=300;toscreen(u[0]+X,yy,zz,xy+2*j);}
      {s32 A=(xy[2]-xy[0])*(xy[5]-xy[1])-(xy[4]-xy[0])*(xy[3]-xy[1]);if(A<0){for(i=0;i<k/2;++i){s16 p=xy[2*i],r=xy[2*i+1];xy[2*i]=xy[2*(k-1-i)];xy[2*i+1]=xy[2*(k-1-i)+1];xy[2*(k-1-i)]=p;xy[2*(k-1-i)+1]=r;}}}
    }else{
      int j;s32 A;
      if(wide){const u16*w=(const u16*)(f+6);for(j=0;j<k;++j){const s16*p=px_+2*w[j];xy[2*j]=p[0];xy[2*j+1]=p[1];}}
      else{const u8*w=f+6;for(j=0;j<k;++j){const s16*p=px_+2*w[j];xy[2*j]=p[0];xy[2*j+1]=p[1];}}
      if(k==4)A=(s32)(xy[4]-xy[0])*(xy[7]-xy[3])-(s32)(xy[6]-xy[2])*(xy[5]-xy[1]);else A=(s32)(xy[2]-xy[0])*(xy[5]-xy[1])-(s32)(xy[4]-xy[0])*(xy[3]-xy[1]);
      if(A<0){if(!(f[0]&128))continue;for(j=0;j<k/2;++j){s16 p=xy[2*j],r=xy[2*j+1];xy[2*j]=xy[2*(k-1-j)];xy[2*j+1]=xy[2*(k-1-j)+1];xy[2*(k-1-j)]=p;xy[2*(k-1-j)+1]=r;}A=-A;}
      if(A<90)continue;             /* smaller than a fifth of a pixel */
    }
    if(fl&F_WHITE)c=K_WHITE;else if(fl&F_HOT)c=lut[((u32)f[1]<<7)+(15<<3)];
    else{int s=15;if(!f[5]){s32 d=nn[0]*lx+nn[1]*ly+nn[2]*lz;if(d<0){if(f[0]&128)d=-d;else d=0;}s=lite[d>>10]+(nn[2]>20)+fill;if(s>15)s=15;}c=lut[((u32)f[1]<<7)+(s<<3)];}
    emit(cx,0x1000|c,xy,k);
  }}
}
static void flat(Ctx*cx,const s16*pt,int n,s32 rx,s32 ry,s32 ca,s32 sa,u8 lut){
  s16 xy[20];int i;s32 tx=(rx*cs-ry*sn)>>15,tz=(rx*sn+ry*cs)>>15;if(tz<900||tz>30000||tx>tz+1500||tx<-tz-1500)return;
  for(i=0;i<n;++i){s32 mx=pt[2*i],my=pt[2*i+1],X=tx+((mx*ca+my*sa)>>16),Z=tz+((my*ca-mx*sa)>>16);if(Z<300)Z=300;toscreen(X,-vw.h,Z,xy+2*(n-1-i));}      /* outline is counter-clockwise seen from above */
  emit(cx,0x2000|lut,xy,n);}
static void shadow(Ctx*cx,u8 id,u16 wx,u16 wy,u16 h,s16 lift){
  const u8*b=model_data+model_off[id];const Mdl*m=(const Mdl*)b;u16 a=h-vw.hd;s32 k=(m->top>>1)+lift;
  flat(cx,(const s16*)(b+m->oh),m->nh,(s16)(wx-(u16)vw.cx)-((sunv[0]*k)>>7),(s16)(wy-(u16)vw.cy)-((sunv[1]*k)>>7),icos(a)*2,isin(a)*2,L_DARK);}
static void scorch(Ctx*cx,u16 wx,u16 wy,s16 r){
  s16 p[16];int i;for(i=0;i<8;++i){int q=(i&1)?r:(r*3)>>2;p[2*i]=(icos(i*8192)*q)>>15;p[2*i+1]=(isin(i*8192)*q)>>15;}
  flat(cx,p,8,(s16)(wx-(u16)vw.cx),(s16)(wy-(u16)vw.cy),65534,0,L_DARK);}
static void queue(u8 kind,u8 id,u16 x,u16 y,s16 z,u16 h,s16 bank,u8 fl,u8 t){
  Job*j=&jobs[njob];s32 rx=(s16)(x-(u16)vw.cx),ry=(s16)(y-(u16)vw.cy),Z=(rx*sn+ry*cs)>>15;
  if(njob>=NJOB||FULL||Z<360||Z>42000)return;
  j->kind=kind;j->id=id;j->x=x;j->y=y;j->z=z;j->h=h;j->bank=bank;j->fl=fl;j->t=t;j->slot=dlp;dlp[0]=0xA000;dlp[1]=(u32)nil_>>16;dlp[2]=(u32)nil_;dlp+=3;++njob;}
void draw_model(u8 id,u16 x,u16 y,s16 z,u16 h,s16 bank,u8 fl,u8 t){queue(0,id,x,y,z,h,bank,fl,t);}
void draw_shadow(u8 id,u16 x,u16 y,u16 h,s16 lift){queue(1,id,x,y,lift,h,0,0,0);}
void draw_scorch(u16 x,u16 y,s16 r){queue(2,0,x,y,r,0,0,0,0);}
static void run(Ctx*cx,Job*j){
  u16*a=cx->p,*s=j->slot;if(a>cx->list+ARENA-8)return;
  if(j->kind==0)model(cx,j->id,j->x,j->y,j->z,j->h,j->bank,j->fl,j->t);else if(j->kind==1)shadow(cx,j->id,j->x,j->y,j->h,j->z);else scorch(cx,j->x,j->y,j->z);
  if(cx->p==a)return;*cx->p++=0;s[1]=(u32)a>>16;s[2]=(u32)a;}
void geom_open(void){JC[2]=0xFFFF;}
void geom_jobs(void){JC[0]=0;JC[1]=njob-1;JC[2]=njob;}
void geom_slave(void){int i=0,n;Ctx*c=&cx_[1];while(JC[2]==0xFFFF);n=JC[2];CacheControl(0);CacheControl(SH2_CCTL_CP|SH2_CCTL_CE);c->p=c->list;c->polys=0;for(;i<n;++i){JC[0]=i;if(i>(s16)JC[1])break;run(c,&jobs[i]);}JC[3]=c->polys;}
void geom_master(void){int i=JC[2]-1;Ctx*c=&cx_[0];c->p=c->list;c->polys=0;for(;i>=0;--i){JC[1]=i;if(i<(s16)JC[0])break;run(c,&jobs[i]);}poly_count=c->polys;}
u16 geom_slave_polys(void){return JC[3];}
