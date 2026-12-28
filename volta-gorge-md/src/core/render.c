#include "r32.h"
#define NEARZ 51
#define WIN 40
#define LODN 9
Poly plists[2][MAXPOLY];Poly*plist=plists[0];int npoly,poly_drop;
typedef struct{s32 x,y,z;s16 sx,sy;}V3;
#define S14(v) ((s16)((u32)((v)<<2)>>16))   /* the SH-2 has no barrel shifter: >>14 would be a libgcc call */
static Frame cam;static V3 vb[256] __attribute__((aligned(16)));
#define SP(v) do{if((v)->z>=NEARZ)proj((v),&(v)->sx,&(v)->sy);}while(0)
static inline s32 mulq(s32 a,s32 b){return (s32)(((s64)a*b)>>16);}
#ifdef MARS
static inline s32 divq(s32 a,s32 b){volatile s32*d=(volatile s32*)0xFFFFFF00;d[0]=b;d[4]=a>>16;d[5]=a<<16;return d[5];}
#define HOT __attribute__((section(".sdata"),aligned(16),noinline))
#else
static inline s32 divq(s32 a,s32 b){return (s32)(((s64)a<<16)/b);}
#define HOT
#endif
void track_frame(const Course*c,s32 s,Frame*f){int N=c->N,i=s>>8,t=s&255,k;const s16*a,*b;
 while(i>=N)i-=N;while(i<0)i+=N;a=c->node+i*13;b=c->node+(i+1==N?0:i+1)*13;
 for(k=0;k<3;k++)f->p[k]=a[k]+(((b[k]-a[k])*t)>>8);
 
 for(k=0;k<3;k++){f->r[k]=a[3+k]+(((b[3+k]-a[3+k])*t)>>8);f->u[k]=a[6+k]+(((b[6+k]-a[6+k])*t)>>8);f->f[k]=a[9+k]+(((b[9+k]-a[9+k])*t)>>8);}}
static int curve_at(const Course*c,s32 s){int N=c->N,i=s>>8,t=s&255;while(i>=N)i-=N;while(i<0)i+=N;{int a=c->node[i*13+12],b=c->node[(i+1==N?0:i+1)*13+12];return a+(((b-a)*t)>>8);}}
static u32 isq(u32 v){u32 r=0,b=1u<<30;while(b>v)b>>=2;while(b){if(v>=r+b){v-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}return r;}
static void norm14(s32*v,s16*o){s32 m=0,k;u32 l;for(k=0;k<3;k++){s32 a=v[k]<0?-v[k]:v[k];if(a>m)m=a;}while(m>20000){for(k=0;k<3;k++)v[k]>>=1;m>>=1;}l=isq((u32)(v[0]*v[0])+(u32)(v[1]*v[1])+(u32)(v[2]*v[2]));if(!l)l=1;for(k=0;k<3;k++)o[k]=(v[k]*16384)/(s32)l;}
static inline void proj(const V3*v,s16*x,s16*y){s32 z=v->z,k=z<4096?ptab[z]:ptab[((u16)z>>2)]>>2,a=mulq(v->x,k),b=mulq(v->y,k);
 if(a>30000)a=30000;else if(a<-30000)a=-30000;if(b>30000)b=30000;else if(b<-30000)b=-30000;*x=a+SW*2;*y=SH*2-b;}
#ifdef MARS
static inline s32 dot3(const s16*v,const s16*m){s32 r;__asm__ volatile("clrmac\n\tmac.w @%1+,@%2+\n\tmac.w @%1+,@%2+\n\tmac.w @%1+,@%2+\n\tsts macl,%0":"=r"(r),"+r"(v),"+r"(m)::"mach","macl","memory");return r;}
#else
static inline s32 dot3(const s16*v,const s16*m){return v[0]*m[0]+v[1]*m[1]+v[2]*m[2];}
#endif
HOT static void xfn(const s16*p,V3*o,int n){int cx=cam.p[0],cy=cam.p[1],cz=cam.p[2];
 for(;n>0;n--,p+=3,o++){s16 d[3];s32 z;d[0]=p[0]-cx;d[1]=p[1]-cy;d[2]=p[2]-cz;z=S14(dot3(d,cam.f));o->z=z;o->x=S14(dot3(d,cam.r));o->y=S14(dot3(d,cam.u));SP(o);}}
HOT static void emit(const s16*x,const s16*y,int n,int col,int cull){int i,x0=x[0],x1=x0,y0=y[0],y1=y0;Poly*p;
 if(cull){int k=n>3?3:2,l=n>3?1:1,a=0;s32 d=(s32)(x[k-1]-x[0])*(y[k]-y[l])-(s32)(y[k-1]-y[0])*(x[k]-x[l]);(void)a;if(n==3)d=(s32)(x[1]-x[0])*(y[2]-y[0])-(s32)(y[1]-y[0])*(x[2]-x[0]);if(d<=0)return;}
 for(i=1;i<n;i++){if(x[i]<x0)x0=x[i];if(x[i]>x1)x1=x[i];if(y[i]<y0)y0=y[i];if(y[i]>y1)y1=y[i];}
 if(x1<=0||x0>=SW*4||y1<=0||y0>=SH*4)return;y0=(y0+1)>>2;y1=(y1+1)>>2;if(y0==y1)return;
 if(npoly>=MAXPOLY){poly_drop++;return;}
 p=&plist[npoly++];p->n=n;p->col=col;p->y0=y0;p->y1=y1;p->x0=x0>>2;p->x1=(x1>>2)+1;for(i=0;i<n;i++){p->x[i]=x[i];p->y[i]=y[i];}}
/* near-clip, emit */
HOT static void clipface(const V3**v,int n,int col,int cull){s16 x[8],y[8];int i,m=0;
 for(i=0;i<n;i++){const V3*a=v[i],*b=v[i+1==n?0:i+1];if(a->z>=NEARZ){x[m]=a->sx;y[m]=a->sy;m++;}
  if((a->z>=NEARZ)!=(b->z>=NEARZ)){s32 t=divq(NEARZ-a->z,b->z-a->z);V3 c;c.x=a->x+mulq(b->x-a->x,t);c.y=a->y+mulq(b->y-a->y,t);c.z=NEARZ;proj(&c,&x[m],&y[m]);m++;}}
 if(m>=3)emit(x,y,m>6?6:m,col,cull);}
HOT static void face(const V3**v,int n,int col,int cull){const V3*a=v[0],*b=v[1],*c=v[2],*d=n==4?v[3]:v[0];int k=(a->z>=NEARZ)+(b->z>=NEARZ)+(c->z>=NEARZ)+(d->z>=NEARZ);
 if(k==4){int ax=a->sx,ay=a->sy,bx=b->sx,by=b->sy,ex=c->sx,ey=c->sy,dx=d->sx,dy=d->sy,x0,x1,y0,y1;Poly*p;
  if(cull&&(n==4?(ex-ax)*(dy-by)-(ey-ay)*(dx-bx):(bx-ax)*(ey-ay)-(by-ay)*(ex-ax))<=0)return;
  x0=x1=ax;y0=y1=ay;if(bx<x0)x0=bx;else x1=bx;if(ex<x0)x0=ex;else if(ex>x1)x1=ex;if(dx<x0)x0=dx;else if(dx>x1)x1=dx;if(x1<=0||x0>=SW*4)return;
  if(by<y0)y0=by;else y1=by;if(ey<y0)y0=ey;else if(ey>y1)y1=ey;if(dy<y0)y0=dy;else if(dy>y1)y1=dy;if(y1<=0||y0>=SH*4)return;
  y0=(y0+1)>>2;y1=(y1+1)>>2;if(y0==y1)return;if(npoly>=MAXPOLY){poly_drop++;return;}
  p=&plist[npoly++];p->n=n;p->col=col;p->y0=y0;p->y1=y1;p->x0=x0>>2;p->x1=(x1>>2)+1;p->x[0]=ax;p->x[1]=bx;p->x[2]=ex;p->x[3]=dx;p->y[0]=ay;p->y[1]=by;p->y[2]=ey;p->y[3]=dy;return;}
 if(k)clipface(v,n,col,cull);}
void poly2d(int x0,int y0,int x1,int y1,int col){s16 x[4]={x0*4,x1*4,x1*4,x0*4},y[4]={y0*4,y0*4,y1*4,y1*4};emit(x,y,4,col,0);}
static inline int fog(s32 z){z-=40*U;if(z<0)return 0;z=(u16)z>>10;return z>7?7:z;}
HOT static void faces(const u8*f,int n){for(;n;n--,f+=6){const V3*v[4]={vb+f[2],vb+f[3],vb+f[4],vb+f[5]};int k=f[0]&7;face(v,k,P_MAT+f[1]+fog((v[0]->z+v[2]->z)>>1),f[0]>>7);}}
/* ---- craft */
static void loc2v(const Frame*f,int x,int y,V3*o){s32 q[3];int k;for(k=0;k<3;k++)q[k]=f->p[k]+((f->r[k]*x+f->u[k]*y)>>14)-cam.p[k];
 o->x=(q[0]*cam.r[0]+q[1]*cam.r[1]+q[2]*cam.r[2])>>14;o->y=(q[0]*cam.u[0]+q[1]*cam.u[1]+q[2]*cam.u[2])>>14;o->z=(q[0]*cam.f[0]+q[1]*cam.f[1]+q[2]*cam.f[2])>>14;SP(o);}
static const Model*const mdl[12]={&model0,&model1,&model2,&model3,&model4,&model5,&mlod0,&mlod1,&mlod2,&mlod3,&mlod4,&mlod5};
HOT static void mesh(int id,int liv,const V3*at,s16 B[3][3],int scale,int flame,int lod){ /* B: model axes in view space, Q14 */
 const Model*m=mdl[lod?id+6:id];int i,j,k,o[16];s32 dz[16];s32 S[3][3];s32 L[3];static const s16 lv[3]={-5200,13000,-8200};
 for(i=0;i<3;i++){L[i]=(B[i][0]*lv[0]+B[i][1]*lv[1]+B[i][2]*lv[2])>>14;for(k=0;k<3;k++)S[i][k]=(B[i][k]*scale)>>8;}
 {s16 M[3][3];for(i=0;i<3;i++)for(k=0;k<3;k++)M[k][i]=S[i][k];
  for(i=0;i<m->nv;i++){const s16*v=m->v+i*3;V3*q=vb+i;q->x=at->x+S14(dot3(v,M[0]));q->y=at->y+S14(dot3(v,M[1]));q->z=at->z+S14(dot3(v,M[2]));SP(q);}}
 for(i=0;i<m->np;i++){const s16*p=m->p+i*5;s32 z=p[0]*S[0][2]+p[1]*S[1][2]+p[2]*S[2][2];for(j=i;j&&dz[j-1]<z;j--){dz[j]=dz[j-1];o[j]=o[j-1];}dz[j]=z;o[j]=i;}
 for(i=0;i<m->np;i++){const s16*p=m->p+o[i]*5;const s16*f=m->f+p[3]*10;for(j=p[4];j;j--,f+=10){const V3*v[4]={vb+f[2],vb+f[3],vb+f[4],vb+f[5]};int sl=f[1]&15,l=2,c;
   
   if(!(f[1]&16)){s32 d=(f[6]*L[0]+f[7]*L[1]+f[8]*L[2])>>14;l=d>62?2:d>8?1:0;}
   c=P_CRAFT+(sl<6?sl:6+liv*2+sl-6)*3+l;face(v,f[0],c,1);}}
 /* engine plumes: long when surging, flickering */
 if(flame){static const s8 en[6][3][3]={{{-109,-16,-52},{109,-16,-52}},{{0,0,-42}},{{0,0,-45}},{{-96,3,-54},{96,3,-54}},{{0,0,-53},{0,0,-53},{0,0,-53}},{{-125,-6,-48},{125,-6,-48}}};static const u8 rad[6][3]={{26,26,2},{64,12,1},{40,40,1},{20,20,2},{22,22,3},{42,42,2}};
  static const s16 cm3[3][2]={{0,166},{-144,-83},{144,-83}};for(i=0;i<rad[id][2];i++){V3 q[5];int c[5][3],rx=rad[id][0],ry=rad[id][1];for(k=0;k<5;k++){c[k][0]=en[id][i][0];c[k][1]=en[id][i][1];c[k][2]=en[id][i][2]*4;if(id==4){c[k][0]=cm3[i][0];c[k][1]=cm3[i][1];}}
   c[0][0]-=rx;c[1][1]+=ry;c[2][0]+=rx;c[3][1]-=ry;c[4][2]-=flame*8;
   for(k=0;k<5;k++){q[k].x=at->x+((c[k][0]*S[0][0]+c[k][1]*S[1][0]+c[k][2]*S[2][0])>>14);q[k].y=at->y+((c[k][0]*S[0][1]+c[k][1]*S[1][1]+c[k][2]*S[2][1])>>14);q[k].z=at->z+((c[k][0]*S[0][2]+c[k][1]*S[1][2]+c[k][2]*S[2][2])>>14);SP(q+k);}
   for(k=0;k<4;k++){const V3*v[3]={q+k,q+((k+1)&3),q+4};face(v,3,k&1?P_FLAME:P_ORG,0);}}}}
static void rotm(int roll,int pitch,int yaw,s32 R[3][3]){ /* rows: model axes after yaw, roll, pitch */
 int i;for(i=0;i<3;i++){s32 x=i==0?16384:0,y=i==1?16384:0,z=i==2?16384:0,t,c,s;
  c=COS(yaw);s=SIN(yaw);t=(x*c+z*s)>>14;z=(-x*s+z*c)>>14;x=t;c=COS(roll);s=SIN(roll);t=(x*c+y*s)>>14;y=(-x*s+y*c)>>14;x=t;c=COS(pitch);s=SIN(pitch);t=(y*c+z*s)>>14;z=(-y*s+z*c)>>14;y=t;R[i][0]=x;R[i][1]=y;R[i][2]=z;}}
static void craft(const Course*c,const CraftI*q){Frame f;V3 at;s16 B[3][3];s32 R[3][3];int i,k;track_frame(c,q->s,&f);loc2v(&f,q->x,q->y,&at);if(at.z<80)return;
 rotm(q->roll,q->pitch,q->yaw,R);
 {s32 T[3][3];const s16*b[3]={f.r,f.u,f.f};for(i=0;i<3;i++){T[i][0]=(b[i][0]*cam.r[0]+b[i][1]*cam.r[1]+b[i][2]*cam.r[2])>>14;T[i][1]=(b[i][0]*cam.u[0]+b[i][1]*cam.u[1]+b[i][2]*cam.u[2])>>14;T[i][2]=(b[i][0]*cam.f[0]+b[i][1]*cam.f[1]+b[i][2]*cam.f[2])>>14;}
  for(i=0;i<3;i++)for(k=0;k<3;k++)B[i][k]=(R[i][0]*T[0][k]+R[i][1]*T[1][k]+R[i][2]*T[2][k])>>14;}
 {V3 s[4];const V3*v[4]={s,s+1,s+2,s+3};Frame g;track_frame(c,q->s+60,&g);loc2v(&g,q->x,-6*U-50,&s[1]);track_frame(c,q->s-70,&g);loc2v(&g,q->x-100,-6*U-50,&s[0]);loc2v(&g,q->x+100,-6*U-50,&s[2]);track_frame(c,q->s-50,&g);loc2v(&g,q->x,-6*U-50,&s[3]);if(at.z<60*U)face(v,4,P_DARK,0);}
 mesh(q->model,q->liv,&at,B,122,at.z<34*U?q->flame:0,at.z>17*U);}
static void bang(const Course*c,const Fx*e){Frame f;V3 o;int i;track_frame(c,e->s,&f);loc2v(&f,e->x,e->y,&o);if(o.z<NEARZ+8)return;
 if(e->kind<3){int r=e->kind==1?34:26;V3 a={o.x,o.y+r,o.z,0,0},b={o.x+r,o.y,o.z,0,0},d={o.x,o.y-r,o.z,0,0},g={o.x-r,o.y,o.z,0,0};const V3*v[4]={&a,&b,&d,&g};SP(&a);SP(&b);SP(&d);SP(&g);face(v,4,e->kind==1?P_CYAN:P_RED,0);r>>=1;a.y=o.y+r;b.x=o.x+r;d.y=o.y-r;g.x=o.x-r;SP(&a);SP(&b);SP(&d);SP(&g);face(v,4,e->kind==1?P_WHITE:P_YEL,0);return;}
 for(i=0;i<14;i++){int a=i*293+e->t*9,R=(e->t+3)*(9+(i*7&15)),s=70-e->t*4;V3 t[3];const V3*v[3]={t,t+1,t+2};int x,y,k;if(s<8)s=8;x=o.x+((COS(a)*R)>>14);y=o.y+((SIN(a)*R)>>14);for(k=0;k<3;k++){int b=a*3+k*341;t[k].x=x+((COS(b)*s)>>14);t[k].y=y+((SIN(b)*s)>>14);t[k].z=o.z;SP(t+k);}face(v,3,i%3==0?P_WHITE:i%3==1?P_YEL:e->t>8?P_RED:P_ORG,0);}}
/* ---- sliding hazards: a block with blinking warning bars */
int mover_at(const s32*m,int tick,int half,int*x,int*y){int d=(SIN(tick*8+(half?4:0)+(m[5]&1022))*m[6])>>14;*x=m[1]+(m[5]&1?0:d);*y=m[2]+(m[5]&1?d:0);return d;}
static void mover(const Course*c,const s32*m,int tick,int half){V3 v[8],w[4];Frame f;int e,x,y,k,col;mover_at(m,tick,half,&x,&y);
 for(e=0;e<2;e++){track_frame(c,m[0]+(e?90:-90),&f);loc2v(&f,x-m[3],y-m[4],v+e*4);loc2v(&f,x+m[3],y-m[4],v+e*4+1);loc2v(&f,x+m[3],y+m[4],v+e*4+2);loc2v(&f,x-m[3],y+m[4],v+e*4+3);}
 {static const u8 q[5][4]={{0,3,2,1},{0,4,7,3},{1,2,6,5},{3,7,6,2},{0,1,5,4}};static const u8 sh[5]={0,3,3,1,4};k=fog(v[0].z);for(e=4;e>=0;e--){const V3*t[4]={v+q[e][0],v+q[e][1],v+q[e][2],v+q[e][3]};int l=k+sh[e];face(t,4,P_MAT+c->rim+(l>7?7:l),1);}}
 col=(tick>>3)&1?P_RED:P_YEL;track_frame(c,m[0]-94,&f);
 for(e=-1;e<=1;e++){int hx=m[5]&1?m[3]>>4:m[3]*3>>2,hy=m[5]&1?m[4]*3>>2:m[4]>>4,ox=m[5]&1?e*(m[3]*2/3):0,oy=m[5]&1?0:e*(m[4]*2/3);const V3*t[4]={w,w+1,w+2,w+3};loc2v(&f,x+ox-hx,y+oy-hy,w);loc2v(&f,x+ox+hx,y+oy-hy,w+1);loc2v(&f,x+ox+hx,y+oy+hy,w+2);loc2v(&f,x+ox-hx,y+oy+hy,w+3);face(t,4,col,0);}}
/* spinning gems: green repair, cyan shield, orange salvo */
static void gem(const Course*c,const s32*g,int tick){static const u8 cc[3]={P_GRN,P_CYAN,P_ORG};Frame f;V3 o,q[5];int k,r=62,w=(COS(tick*22)*48)>>14,b=(SIN(tick*11)*10)>>14;track_frame(c,g[0],&f);loc2v(&f,g[1],g[2]+b,&o);if(o.z<NEARZ+8)return;if(w<0)w=-w;w+=10;
 for(k=0;k<5;k++)q[k]=o;q[0].y+=r;q[1].x+=w;q[2].y-=r;q[3].x-=w;for(k=0;k<4;k++)SP(q+k);{const V3*v[4]={q,q+1,q+2,q+3};face(v,4,cc[g[3]],0);}
 q[0].y=o.y+r/2;q[1].x=o.x+w/2;q[2].y=o.y-r/2;q[3].x=o.x-w/2;for(k=0;k<4;k++)SP(q+k);{const V3*v[4]={q,q+1,q+2,q+3};face(v,4,P_WHITE,0);}}
/* snow or embers, fixed pattern drifting past the lens */
static void weather(const Scene*s){int i,w=s->c->weather,t=s->tick*2+s->half;if(!w)return;for(i=0;i<11;i++){int z=((i*61-t*5)&127)+14,x=((i*97+(s->tick>>1)*(w==1?1:2))&255)-128,y=((i*53+(w==1?-t:t))&127)-64,k=(x*150)/z,l=(y*150)/z,r=z<50?2:1;if(k>-158&&k<156&&l>-110&&l<108)poly2d(160+k,112-l,160+k+r,112-l+r,w==1?P_WHITE:P_ORG);}}
/* ---- sky: banded gradient that tilts with the camera, plus the sun */
static void sky(int id){int ux=cam.r[1],uy=cam.u[1],uz=cam.f[1],i;s32 nn=((s32)ux*ux+(s32)uy*uy)>>14;static const s16 sun[6][3]={{4500,4500,15000},{-7000,4900,14000},{3000,6000,15000},{-3800,4300,15200},{6000,3800,14900},{1500,6000,15100}};
 int px=0,py=0;for(i=0;i<=14;i++){s32 t=i==0?-14000:i==14?16000:i*620-300;s32 k=((t-uz)*175*4)/(nn?nn:1);int X=(ux*k)>>14,Y=(uy*k)>>14,dx=(-uy*1100)>>14,dy=(ux*1100)>>14;
  if(i==0||i==14){int q=i?1700:-1700;X=(ux*q)>>14;Y=(uy*q)>>14;}
  if(i){s16 x[4]={SW*2+px-dx,SW*2+px+dx,SW*2+X+dx,SW*2+X-dx},y[4]={SH*2-py+dy,SH*2-py-dy,SH*2-Y-dy,SH*2-Y+dy};emit(x,y,4,P_SKY+i-1,0);}px=X;py=Y;}
 {const s16*d=sun[id];s32 z=(d[0]*cam.f[0]+d[1]*cam.f[1]+d[2]*cam.f[2])>>14;if(z>3000){int x=((d[0]*cam.r[0]+d[1]*cam.r[1]+d[2]*cam.r[2])>>14)*700/z,y=((d[0]*cam.u[0]+d[1]*cam.u[1]+d[2]*cam.u[2])>>14)*700/z;s16 a[6],b[6];
   if(x<1200&&x>-1200&&y<1200&&y>-1200){for(i=0;i<6;i++){a[i]=SW*2+x+((COS(i*171)*76)>>14);b[i]=SH*2-y+((SIN(i*171)*76)>>14);}emit(a,b,6,P_SUN,0);}}}}
static void bubble(const Course*c,const CraftI*q,int tick){Frame f;V3 o,v[4];int k,e;track_frame(c,q->s,&f);loc2v(&f,q->x,q->y,&o);if(o.z<120)return;for(k=0;k<6;k++){const V3*t[4]={v,v+1,v+2,v+3};for(e=0;e<4;e++){int a=k*171+tick*6+(e==1||e==2?120:0),r=e<2?150:138;v[e]=o;v[e].x+=(COS(a)*r)>>14;v[e].y+=(SIN(a)*r)>>14;SP(v+e);}face(t,4,k&1?P_WHITE:P_CYAN,0);}}
static void setcam(const Course*c,const Scene*s){Frame a,b;s32 f[3],r[3];int k,ro=0,i;track_frame(c,s->cam_s,&a);track_frame(c,s->cam_s+6*256,&b);
 for(k=0;k<3;k++){cam.p[k]=a.p[k]+((a.r[k]*s->cx+a.u[k]*s->cy)>>14);f[k]=b.p[k]+((b.r[k]*(s->cx*3/4)+b.u[k]*(s->cy-58))>>14)-cam.p[k];}
 norm14(f,cam.f);r[0]=cam.f[2];r[1]=0;r[2]=-cam.f[0];norm14(r,a.r);
 for(k=0;k<3;k++){int p=(k+1)%3,q=(k+2)%3;a.u[k]=(cam.f[p]*a.r[q]-cam.f[q]*a.r[p])>>14;}
 for(i=-3;i<=5;i+=2)ro+=curve_at(c,s->cam_s+896+i*256);ro/=5;ro=ro*3/2;if(ro>2048)ro=2048;if(ro<-2048)ro=-2048;ro=(ro*163)>>12;
 for(k=0;k<3;k++){cam.r[k]=(a.r[k]*COS(ro)-a.u[k]*SIN(ro))>>14;cam.u[k]=(a.u[k]*COS(ro)+a.r[k]*SIN(ro))>>14;}}
void scene_build(const Scene*s){const Course*c=s->c;int N=c->N,i,k,base,prev=-1;static V3 far10[10];int id=c->id;u8 cd[7]={0},fd[8]={0};
 npoly=0;setcam(c,s);base=s->cam_s>>8;while(base>=N)base-=N;
 for(i=0,k=1;i<WIN&&k;i+=2){int j=base+i;if(j>=N)j-=N;k=c->tun[j];}if(!k)sky(id);else poly2d(0,0,SW,SH,P_MAT+7);
 i=WIN-1;if((base+i&1)==0)i--;                     /* pairs start on even segments */
 while(i>=-1){int j=base+i,step=1,ring,x;const u16*h;j=j<0?j+N:j>=N?j-N:j;
  if(i>LODN&&(j&1)&&c->tun[j]==c->tun[j-1])step=2;
  for(x=0;x<step;x++){int g=j-x;const s16*p;const u8*f;V3 keep[10];
   h=c->seg+g*6;p=c->vert+h[0]*3;f=c->face+h[1]*6;
   if(prev==(g+1==N?0:g+1)&&c->tun[g]==c->tun[prev])for(k=0;k<10;k++)vb[10+k]=far10[k];else xfn(p+30,vb+10,10);
   if(step==2&&x==0){for(k=0;k<10;k++)keep[k]=vb[10+k];}
   xfn(p,vb,10);for(k=0;k<10;k++)far10[k]=vb[k];
   xfn(p+60,vb+20,h[2]-20);prev=g;
   faces(f,h[3]);f+=h[3]*6;ring=h[4];
   if(step==1)faces(f,ring);
   else if(x==1){V3 mid[10];static V3 hold[10];(void)mid;for(k=0;k<10;k++){hold[k]=vb[10+k];}
     /* stretch this segment's ring over the pair */
     {extern V3 pairfar[10];for(k=0;k<10;k++)vb[10+k]=pairfar[k];faces(f,ring);for(k=0;k<10;k++)vb[10+k]=hold[k];}}
   if(step==2&&x==0){extern V3 pairfar[10];for(k=0;k<10;k++)pairfar[k]=keep[k];}
   f+=ring*6;if(!(step==2&&x==0))faces(f,h[5]);
   else if(h[5])faces(f,h[5]);
   {const s32*m=c->mov;for(k=c->nmov;k;k--,m+=7)if(m[0]>>8==g)mover(c,m,s->tick,s->half);m=c->pick;for(k=0;k<c->npick;k++,m+=4)if(m[0]>>8==g&&!(s->taken&&s->taken[k]))gem(c,m,s->tick);}
   for(k=0;k<s->ncraft;k++)if(s->cr[k].on&&!cd[k]){int q=(s->cr[k].s>>8);while(q>=N)q-=N;if(q==g){cd[k]=1;craft(c,&s->cr[k]);if(s->shield&&k==s->ncraft-1)bubble(c,&s->cr[k],s->tick);}}
   for(k=0;k<s->nfx;k++)if(!fd[k]){int q=(s->fx[k].s>>8);while(q>=N)q-=N;if(q==g){fd[k]=1;bang(c,&s->fx[k]);}}}
  i-=step;}
 weather(s);
 if(s->streak)for(i=0;i<18;i++){int a=i*57+(s->tick*37&63)*3,r=380+((i*83+s->tick*97)&255),l=60+(i*13&63);s16 x[3],y[3];x[0]=SW*2+((COS(a)*r)>>14);y[0]=SH*2-((SIN(a)*r)>>14);x[1]=SW*2+((COS(a+3)*(r+l*4))>>14);y[1]=SH*2-((SIN(a+3)*(r+l*4))>>14);x[2]=SW*2+((COS(a-2)*(r+l*4))>>14);y[2]=SH*2-((SIN(a-2)*(r+l*4))>>14);emit(x,y,3,P_WHITE,0);}}
V3 pairfar[10];
void show_craft(int model,int liv,int yaw,int pitch,int dist,int ox,int oy){V3 at={ox,oy,dist,0,0};s16 B[3][3];s32 R[3][3];int i,k;rotm(0,pitch,yaw,R);for(i=0;i<3;i++)for(k=0;k<3;k++)B[i][k]=R[i][k];mesh(model,liv,&at,B,256,20,0);}
/* ---- rasteriser. Convex polygons, two edge chains, word-aligned fills. */
static inline void span(u8*d,int n,u32 c){
 if((unsigned long)d&1){*d++=c;n--;}if(n>=2&&(unsigned long)d&2){*(u16*)(void*)d=c;d+=2;n-=2;}
 {u32*w=(u32*)(void*)d;while((n-=16)>=0){w[0]=c;w[1]=c;w[2]=c;w[3]=c;w+=4;}if(n&8){w[0]=c;w[1]=c;w+=2;}if(n&4)*w++=c;d=(u8*)w;}
 if(n&2){*(u16*)(void*)d=c;d+=2;}if(n&1)*d=c;}
/* Nearest polygon first. Every scanline keeps a sorted list of the gaps still open, so each pixel is written once. */
#define GAPS 16
typedef struct{s16 n,v[GAPS*2+1];}Line;
int gap_over;
#define HI(v) ((s16)((u32)(v)>>16))
/* fill [x0,x1): odd edges first, then longwords backwards */
#define FILL(row,X0,X1,c) do{u8*d_=(row)+(X0),*e_=(row)+(X1);if((unsigned long)d_&1)*d_++=c;if((unsigned long)e_&1)*--e_=c;if(d_<e_){int n_;if((unsigned long)d_&2){*(u16*)(void*)d_=c;d_+=2;}if(((unsigned long)e_&2)&&d_<e_){e_-=2;*(u16*)(void*)e_=c;}n_=e_-d_;if(n_>=16){do{*(u32*)(void*)(e_-=4)=c;*(u32*)(void*)(e_-=4)=c;*(u32*)(void*)(e_-=4)=c;*(u32*)(void*)(e_-=4)=c;n_-=16;}while(n_>=16);}while(d_<e_)*(u32*)(void*)(e_-=4)=c;}}while(0)
HOT static int multi(Line*L,u8*row,int a,int b,u32 c){s16*q=L->v,*e=q+L->n*2;
 do{int s=q[0],f=q[1];if(f<=a)continue;if(s>=b)break;
  if(s>=a){if(f<=b){s16*z;FILL(row,s,f,c);for(z=q+2;z<e;z+=2){z[-2]=z[0];z[-1]=z[1];}e-=2;q-=2;if(!--L->n)return 1;continue;}
   FILL(row,s,b,c);q[0]=b;break;}
  if(f<=b){FILL(row,a,f,c);q[1]=a;continue;}
  FILL(row,a,b,c);if(L->n==GAPS){gap_over++;break;}{s16*z=e;for(;z>q+2;z-=2){z[0]=z[-2];z[1]=z[-1];}q[1]=a;z[0]=b;z[1]=f;L->n++;}break;}while((q+=2)<e);
 return 0;}
typedef struct{s32 lx,ld,rx,rd;int h;}Run;
/* one trapezoid; returns how many scanlines became full */
HOT static int lines(Line*L,u8*row,const Run*r,u32 c){s32 lx=r->lx,rx=r->rx,ld=r->ld,rd=r->rd;int h=r->h,done=0;
 do{int k=L->n;if(k){int a=HI(lx),b=HI(rx);if(a<0)a=0;if(b>SW)b=SW;if(a<b){
    if(k==1){int s=L->v[0],f=L->v[1];
     if(a<=s){if(b>=f){a=s;b=f;L->n=0;done++;}else{if(b<=s)goto nx;a=s;L->v[0]=b;}}
     else if(b>=f){if(a>=f)goto nx;b=f;L->v[1]=a;}
     else{L->v[1]=a;L->v[2]=b;L->v[3]=f;L->n=2;}
     FILL(row,a,b,c);}
    else done+=multi(L,row,a,b,c);}}
  nx:lx+=ld;rx+=rd;L++;row+=SW;}while(--h);
 return done;}
/* fb is always SW bytes per line */
HOT void raster(const Poly*p,int cnt,u8*fb,int pitch,int ya,int yb){Line cov[BANDH],*L;int open=yb-ya;
 for(L=cov;L<cov+open;L++){L->n=1;L->v[0]=0;L->v[1]=SW;}
 for(p+=cnt-1;cnt>0&&open;cnt--,p--){int n,top,i,y=p->y0,li,ri,ly,ry,xe=p->y1;s32 lx=0,rx=0,ld=0,rd=0;u32 c;
  if(y>=yb||xe<=ya)continue;if(xe>yb)xe=yb;if(y<ya)y=ya;
  /* anything still open where this polygon could land? */
  {int x0=p->x0,x1=p->x1;Line*e=cov+(xe-ya);for(L=cov+(y-ya);L<e;L++){int k=L->n;if(k&&L->v[0]<x1&&L->v[k*2-1]>x0)break;}if(L==e)continue;y=ya+(L-cov);}
  n=p->n;top=0;
  for(i=1;i<n;i++)if(p->y[i]<p->y[top])top=i;
  c=p->col;c|=c<<8;c|=c<<16;li=ri=top;ly=ry=-32768;
  while(y<xe){int g=0,h;Run r;s32 e0,e1;
   while(ly<=y&&g++<n){int o=li;li=li?li-1:n-1;ly=(p->y[li]+1)>>2;if(ly>y){int y0=p->y[o];s32 x0=p->x[o];ld=divq(p->x[li]-x0,p->y[li]-y0);lx=(x0<<14)+0x7fff+(s32)(((s64)ld*((y*4+2-y0)<<14))>>16);}}
   g=0;while(ry<=y&&g++<n){int o=ri;ri=ri+1==n?0:ri+1;ry=(p->y[ri]+1)>>2;if(ry>y){int y0=p->y[o];s32 x0=p->x[o];rd=divq(p->x[ri]-x0,p->y[ri]-y0);rx=(x0<<14)+0x7fff+(s32)(((s64)rd*((y*4+2-y0)<<14))>>16);}}
   h=ly<ry?ly:ry;if(h>xe)h=xe;h-=y;if(h<=0)break;
   r.h=h;e0=rx-lx;e1=e0+(rd-ld)*(h-1);r.lx=lx;r.ld=ld;r.rx=rx;r.rd=rd;
   if(e0>=0&&e1>=0)open-=lines(cov+(y-ya),fb+y*SW,&r,c);
   else{Run q;q.lx=rx;q.ld=rd;q.rx=lx;q.rd=ld;q.h=h;if(e0>0||e1>0)open-=lines(cov+(y-ya),fb+y*SW,&r,c);open-=lines(cov+(y-ya),fb+y*SW,&q,c);} /* reversed or twisted */
   lx+=ld*h;rx+=rd*h;y+=h;}}}
/* ---- palette */
static u16 rgb(int r,int g,int b){return r|g<<5|b<<10;}
static u16 dim(u16 c,int k){return rgb(((c&31)*k)>>5,((c>>5&31)*k)>>5,((c>>10&31)*k)>>5);}
void set_palette(u16*pal,const Course*c){int i,l;static const u16 cm[18]={0x294a,0x5294,31<<10|10<<5,0x3ff,0x7fff,31|20<<5,
  0x7fff,31|20<<5, 31,0x5294, 31<<10|10<<5,0x7fff, 31<<5,0x294a, 0x3ff,0x294a, 31<<10|10<<5|21,0x7fff};
 pal[0]=0;for(i=0;i<14;i++)pal[P_SKY+i]=c->sky[i];pal[15]=0;for(i=0;i<176;i++)pal[P_MAT+i]=c->pal[i];
 for(i=0;i<18;i++)for(l=0;l<3;l++)pal[P_CRAFT+i*3+l]=dim(cm[i],l==0?15:l==1?23:32);
 pal[P_WHITE]=0x7fff;pal[P_YEL]=0x3ff;pal[P_RED]=31;pal[P_GRN]=rgb(4,28,8);pal[P_CYAN]=rgb(6,29,31);pal[P_GREY]=rgb(15,15,18);pal[P_DARK]=rgb(3,2,5);pal[P_ORG]=rgb(31,18,2);pal[P_SUN]=c->sunc;pal[P_FLAME]=rgb(31,29,14);}
/* ---- overlay */
void rect(u8*fb,int pitch,int x,int y,int w,int h,int col){u32 c=col;c|=c<<8;c|=c<<16;for(;h>0;h--,y++)span(fb+y*pitch+x,w,c);}
static void glyphs(u8*fb,int pitch,int x,int y,const char*s,int col,int k){u32 c=col;c|=c<<8;c|=c<<16;for(;*s;s++,x+=6*k){const u8*g;int j,a,m,b;if(*s<33||*s>95)continue;g=font5x7+(*s-32)*7;
  for(j=0;j<7;j++){u8*r=fb+(y+j*k)*pitch+x;m=g[j];if(!m)continue;
   if(k==2&&!((unsigned long)r&1)){u16*w=(u16*)(void*)r,*q=(u16*)(void*)(r+pitch);for(;m;m=(m<<1)&31,w++,q++)if(m&16)*w=*q=c;continue;}
   for(b=0;m;m=(m<<1)&31,b+=k)if(m&16)for(a=0;a<k;a++)span(r+b+a*pitch,k,c);}}}
void text(u8*fb,int pitch,int x,int y,const char*s,int col,int big){if(big<3)glyphs(fb,pitch,x+(big==2?2:1),y+1,s,P_DARK,big);else glyphs(fb,pitch,x+2,y+2,s,P_DARK,big);glyphs(fb,pitch,x,y,s,col,big);}
