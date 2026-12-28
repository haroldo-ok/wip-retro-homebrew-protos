/* Hot code: runs from SDRAM on both SH-2s. The background is handed out row by row from both ends;
   the draw list is walked by both processors, one taking the even rows and the other the odd rows. */
#include "32x.h"
#include "render.h"
#include "internal.h"
#define CL ((vu16*)UNCACHED(claim_))
static inline s32 divs(s32 a,s32 b){SH2_DIVU_DVSR=b;SH2_DIVU_DVDNT=a;return SH2_DIVU_DVDNT;}
#define ROWP(y) (fb+((y)<<8)+((y)<<6))
static inline void span(u8*d,int n,u32 c){
  if((u32)d&1){*d++=c;if(!--n)return;}
  if(((u32)d&2)&&n>=2){*(u16*)d=c;d+=2;n-=2;}
  while(n>=16){u32*q=(u32*)d;q[0]=c;q[1]=c;q[2]=c;q[3]=c;d+=16;n-=16;}
  while(n>=4){*(u32*)d=c;d+=4;n-=4;}
  if(n&2){*(u16*)d=c;d+=2;}
  if(n&1)*d=c;
}
static inline void lspan(u8*d,int n,const u8*l){
  if((u32)d&1){*d=l[*d];++d;--n;}
  while(n>=2){u32 a=*(u16*)d;*(u16*)d=(l[a>>8]<<8)|l[a&255];d+=2;n-=2;}
  if(n>0)*d=l[*d];
}
#define C4(c) ({u32 q_=(c);q_|=q_<<8;q_|=q_<<16;q_;})
extern void sky8(u8*d,const s16*cx,const u8*s,int n);extern void floor4(u8*d,const u8*t,int n,u32*s);extern void floor8h(u8*d,const u8*t,int n,u32*s);
static void pano_run(u8*d,const u8*s,const s16*cx,int n){
  int k;if(n<=0)return;
  if((u32)d&1){*d++=s[*cx++];--n;}
  k=n>>3;if(k){sky8(d,cx,s,k);k<<=3;d+=k;cx+=k;n-=k;}
  while(n>0){*d++=s[*cx++];--n;}
}
/* one texel per pixel, or (full-screen view) one per two pixels: the texture levels leave at least two pixels per texel sideways */
static void floor_run(u8*d,const Row*r,int x,int n,int half){
  const u8*t=r->tex;u32 s[6];int k;
  if(n<=0)return;
  if(!t){span(d,n,C4(vw.horcol));return;}
  s[2]=r->du;s[3]=r->dv;s[0]=r->u+s[2]*x;s[1]=r->v+s[3]*x;s[4]=r->mu;s[5]=r->mv;
#define PX *d++=t[((s[1]>>16)&s[5])+((s[0]>>16)&s[4])];s[0]+=s[2];s[1]+=s[3];--n
  if((u32)d&1){PX;}
  if(half){k=n>>3;if(k){s[2]<<=1;s[3]<<=1;floor8h(d,t,k,s);s[2]=r->du;s[3]=r->dv;k<<=3;d+=k;n-=k;}}
  else{k=n>>2;if(k){floor4(d,t,k,s);k<<=2;d+=k;n-=k;}}
  while(n>0){PX;}
}
static void bg_row(int y){
  u8*d=ROWP(y);
  if(vw.bg==BG_PIC){const u32*s=(const u32*)(vw.pic+((y<<8)+(y<<6)));u32*q=(u32*)d;int n=20;while(n--){u32 a=*s++,b=*s++,c=*s++,e=*s++;q[0]=a;q[1]=b;q[2]=c;q[3]=e;q+=4;}return;}
  if(vw.bg==BG_CLEAR){u32*q=(u32*)d;int n=80;while(n--)*q++=0x01010101;return;}
  {int L=vw.xl[y],R=320-L,i;const Seg*g=segs;
  i=y-vw.hor;
  if(i>=vw.lofast&&i<vw.hifast&&(L==0||L==16)){         /* plain ground from edge to edge */
    if(L)floorrow(d+16,&rows[i],fsegs[1],vw.nseg1);else if(vw.half)floorrowh(d,&rows[i],fsegs[0],vw.nseg);else floorrow(d,&rows[i],fsegs[0],vw.nseg);return;}
  for(i=vw.nseg;i;--i,++g){int a=g->x0,b=g->x1,rel=y-g->dy-vw.hor;if(a<L)a=L;if(b>R)b=R;if(a>=b)continue;
    if(rel<0){rel+=112;if(rel<0)rel=0;pano_run(d+a,vw.pano+(rel<<10)+(rel<<8),colx+a,b-a);}
    else floor_run(d+a,&rows[rel<NROW?rel:NROW-1],a-160,b-a,vw.half);}}
}
/* rows are claimed eight at a time, the slave from the top and the master from the bottom; meeting blocks may be drawn twice */
void bg_slave(void){int y=vw.y0,e;for(;y<vw.y1;y=e){CL[0]=y;if(y>=(s16)CL[1])break;e=y+8;if(e>vw.y1)e=vw.y1;for(;y<e;++y)bg_row(y);}}
void bg_master(void){int y=vw.y1,e;for(;y>vw.y0;y=e){CL[1]=y;if(y<=(s16)CL[0])break;e=y-8;if(e<vw.y0)e=vw.y0;while(--y>=e)bg_row(y);}}
static void poly(const s16*p,int n,int ya,int yb,int par,u32 col,const u8*lut){
  s16 lx[224],rx[224];int i,y;if(yb-ya==1&&((ya^par)&1))return;const s16*a=p+2*(n-1),*b=p;u8*d;
  for(i=n;i;--i,a=b,b+=2){
    int x0=a[0],yy0=a[1],x1=b[0],yy1=b[1],r0,r1;s16*o=rx;s32 s,x;
    if(yy0==yy1)continue;
    if(yy0>yy1){int t=x0;x0=x1;x1=t;t=yy0;yy0=yy1;yy1=t;o=lx;}
    r0=(yy0+7)>>4;r1=(yy1+7)>>4;if(r0<ya)r0=ya;if(r1>yb)r1=yb;r0+=(r0^par)&1;if(r0>=r1)continue;
    s=divs((x1-x0)<<16,yy1-yy0);
    x=(x0<<12)+((((r0<<4)+8-yy0)*s)>>4)+0x7FFF;s<<=1;o+=r0;
    for(y=r1-r0;y>0;y-=2){*o=x>>16;o+=2;x+=s;}
  }
  ya+=(ya^par)&1;d=ROWP(ya);
  if(lut){for(y=ya;y<yb;y+=2,d+=640){int l=lx[y],r=rx[y],L=vw.xl[y],R=320-L;if(l<L)l=L;if(r>R)r=R;if(l<r)lspan(d+l,r-l,lut);}return;}
  col=C4(col);
  for(y=ya;y<yb;y+=2,d+=640){int l=lx[y],r=rx[y],L=vw.xl[y],R=320-L;if(l<L)l=L;if(r>R)r=R;if(l<r)span(d+l,r-l,col);}
}
static void disc(int x,int y,int r,int par,u32 col,const u8*lut){
  int ya=(y-r+7)>>4,yb=(y+r+7)>>4,k;s32 st;if(r<8){ya=y>>4;yb=ya+1;r=8;}
  if(ya<vw.y0)ya=vw.y0;if(yb>vw.y1)yb=vw.y1;ya+=(ya^par)&1;if(ya>=yb)return;
  st=divs(64<<16,r);col=C4(col);
  for(;ya<yb;ya+=2){int q=(ya<<4)+8-y,w,l,e,L=vw.xl[ya],R=320-L;if(q<0)q=-q;k=(q*st)>>16;if(k>64)k=64;w=(r*circ[k])>>8;l=(x-w+7)>>4;e=(x+w+7)>>4;if(e<=l)e=l+1;if(l<L)l=L;if(e>R)e=R;
    if(l<e){if(lut)lspan(ROWP(ya)+l,e-l,lut);else span(ROWP(ya)+l,e-l,col);}}
}
static void sprite(const u8*px,int sw,int sh,int x,int y,int w,int h,int mir,int par){
  int ya=y,yb=y+h;s32 su,sv,v;
  if(w<=0||h<=0)return;
  if(ya<vw.y0)ya=vw.y0;if(yb>vw.y1)yb=vw.y1;ya+=(ya^par)&1;if(ya>=yb)return;
  su=w==sw?0x10000:divs(sw<<16,w);sv=h==sh?0x10000:divs(sh<<16,h);v=(ya-y)*sv+(sv>>1);
  for(;ya<yb;ya+=2,v+=2*sv){
    int l=x,e=x+w,L=vw.xl[ya],R=320-L;u32 u;const u8*s=px+(v>>16)*sw;u8*d;s32 st=su;
    if(l<L)l=L;if(e>R)e=R;if(l>=e)continue;u=(l-x)*su+(su>>1);if(mir){u=((u32)sw<<16)-1-u;st=-su;}
    if(w>=sw+(sw>>1)){              /* enlarged: two screen pixels per sample, written as words */
      if(l&1){++l;u+=st;}
      d=ROWP(ya)+l;st*=2;for(l=(e-l)>>1;l>0;--l){u32 c=s[u>>16];u+=st;if(c){c|=c<<8;*(u16*)d=c;}d+=2;}
      continue;}
    d=ROWP(ya)+l;for(l=e-l;l;--l){u32 c=s[u>>16];u+=st;if(c)*d=c;++d;}}
}
static void glyphs(const u8*font,int sz,int x,int y,const u16*s,int n,const u8*k,int par){
  int r;
  for(r=0;r<sz;++r){int yy=y+r,i;u8*d;if(((yy^par)&1)||yy<vw.y0||yy>=vw.y1)continue;d=ROWP(yy)+x;
    for(i=0;i<n;++i){u32 c=(s[i>>1]>>((i&1)?0:8))&255;const u8*g;int j;if(!c){d+=sz;continue;}g=font+c*sz*sz+r*sz;for(j=sz;j;--j){u32 q=*g++;if(q)*d=k[q];++d;}}}
}
void fg_pass(int par){
  const u16*p=dl,*ret=0;
  for(;;){
    u32 c=*p++,n=(c>>8)&15,col=c&255;const s16*q=(const s16*)p;
    switch(c>>12){
    case 0:if(!ret)return;p=ret;ret=0;break;
    case 10:ret=p+2;p=(const u16*)(((u32)p[0]<<16)|p[1]);break;
    case 1:poly(q+2,n,q[0],q[1],par,col,0);p+=2+2*n;break;
    case 2:poly(q+2,n,q[0],q[1],par,0,fxlut+(col<<8));p+=2+2*n;break;
    case 3:disc(q[0],q[1],q[2],par,col,0);p+=3;break;
    case 4:disc(q[0],q[1],q[2],par,0,fxlut+(col<<8));p+=3;break;
    case 5:case 6:{int y=q[1],e=y+q[3],l0=q[0],r0=l0+q[2];u32 c4=C4(col);if(y<vw.y0)y=vw.y0;if(e>vw.y1)e=vw.y1;y+=(y^par)&1;
      for(;y<e;y+=2){int l=l0,r=r0,L=vw.xl[y],R=320-L;if(l<L)l=L;if(r>R)r=R;if(l<r){if((c>>12)==5)span(ROWP(y)+l,r-l,c4);else lspan(ROWP(y)+l,r-l,fxlut+(col<<8));}}
      p+=4;break;}
    case 7:sprite((const u8*)(((u32)p[6]<<16)|p[7]),q[0],q[1],q[2],q[3],q[4],q[5],col,par);p+=8;break;
    case 8:{int k=p[2];glyphs(font_px,8,q[0],q[1],p+3,k,ink[col],par);p+=3+((k+1)>>1);break;}
    case 9:{int k=p[2];glyphs(big_px,16,q[0],q[1],p+3,k,ink[col],par);p+=3+((k+1)>>1);break;}
    default:return;
    }
  }
}
