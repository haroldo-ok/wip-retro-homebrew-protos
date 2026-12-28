// Offline SDF raymarcher producing the prerendered footage of CINDERWELL.
// usage: render set clip nframes out.raw [only_frame]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define W 256
#define H 112
#define SS 2
#define TAU 6.2831853f
typedef struct{float x,y,z;}v3;
#define V(a,b,c) ((v3){(a),(b),(c)})
static inline v3 add(v3 a,v3 b){return V(a.x+b.x,a.y+b.y,a.z+b.z);}
static inline v3 sub(v3 a,v3 b){return V(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline v3 mul(v3 a,float s){return V(a.x*s,a.y*s,a.z*s);}
static inline v3 had(v3 a,v3 b){return V(a.x*b.x,a.y*b.y,a.z*b.z);}
static inline float dot(v3 a,v3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline float len(v3 a){return sqrtf(dot(a,a));}
static inline v3 norm(v3 a){return mul(a,1.f/(len(a)+1e-9f));}
static inline v3 cross(v3 a,v3 b){return V(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static inline float cl(float x,float a,float b){return x<a?a:x>b?b:x;}
static inline float mx(float a,float b){return a>b?a:b;}
static inline float mn(float a,float b){return a<b?a:b;}
static inline float mix(float a,float b,float t){return a+(b-a)*t;}
static inline v3 mixv(v3 a,v3 b,float t){return add(mul(a,1-t),mul(b,t));}
static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static inline v3 rx(v3 p,float a){float c=cosf(a),s=sinf(a);return V(p.x,c*p.y-s*p.z,s*p.y+c*p.z);}
static inline v3 ry(v3 p,float a){float c=cosf(a),s=sinf(a);return V(c*p.x+s*p.z,p.y,-s*p.x+c*p.z);}
static inline v3 rz(v3 p,float a){float c=cosf(a),s=sinf(a);return V(c*p.x-s*p.y,s*p.x+c*p.y,p.z);}
static inline v3 ax(v3 p){p.x=fabsf(p.x);return p;}
static float h1(float n){float s=sinf(n)*43758.5453f;return s-floorf(s);}
static float h3(float x,float y,float z){return h1(x*127.1f+y*311.7f+z*74.7f);}
static float noise(v3 p){float ix=floorf(p.x),iy=floorf(p.y),iz=floorf(p.z);float fx=p.x-ix,fy=p.y-iy,fz=p.z-iz;
 fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);fz=fz*fz*(3-2*fz);
#define N(a,b,c) h3(ix+a,iy+b,iz+c)
 return mix(mix(mix(N(0,0,0),N(1,0,0),fx),mix(N(0,1,0),N(1,1,0),fx),fy),mix(mix(N(0,0,1),N(1,0,1),fx),mix(N(0,1,1),N(1,1,1),fx),fy),fz);}
static float smin(float a,float b,float k){float h=mx(k-fabsf(a-b),0)/k;return mn(a,b)-h*h*k*.25f;}
static float sph(v3 p,float r){return len(p)-r;}
static float ell(v3 p,v3 r){float k0=len(V(p.x/r.x,p.y/r.y,p.z/r.z)),k1=len(V(p.x/(r.x*r.x),p.y/(r.y*r.y),p.z/(r.z*r.z)));return k0*(k0-1)/(k1+1e-6f);}
static float box(v3 p,v3 b,float r){v3 q=V(fabsf(p.x)-b.x+r,fabsf(p.y)-b.y+r,fabsf(p.z)-b.z+r);
 return len(V(mx(q.x,0),mx(q.y,0),mx(q.z,0)))+mn(mx(q.x,mx(q.y,q.z)),0)-r;}
static float cap(v3 p,v3 a,v3 b,float ra,float rb){v3 pa=sub(p,a),ba=sub(b,a);float h=cl(dot(pa,ba)/dot(ba,ba),0,1);return len(sub(pa,mul(ba,h)))-mix(ra,rb,h);}
static float cyl(v3 p,float r,float h){float a=sqrtf(p.x*p.x+p.z*p.z)-r,b=fabsf(p.y)-h;return mn(mx(a,b),0)+sqrtf(mx(a,0)*mx(a,0)+mx(b,0)*mx(b,0));}
static float tor(v3 p,float R,float r){float a=sqrtf(p.x*p.x+p.z*p.z)-R;return sqrtf(a*a+p.y*p.y)-r;} // in xz
static float cone(v3 p,float r0,float r1,float h){float t=cl(p.y/h,0,1);float a=sqrtf(p.x*p.x+p.z*p.z)-mix(r0,r1,t);float b=mx(-p.y,p.y-h);return mx(a*.85f,b);}

enum{M_NONE,M_WALL,M_FLOOR,M_ROCK,M_WATER,M_LAVA,M_FIRE,M_BLUEFIRE,M_SLIME,M_BONE,M_EYER,M_CHITIN,M_STEEL,M_DARKSTEEL,M_CLOTHR,M_CLOTHB,M_VOID,
 M_FLESH,M_IRIS,M_STONE,M_GLOWO,M_WOOD,M_GOLD,M_TONGUE,M_SCALE,M_BELLY,M_GLOWG,M_GLOWP,M_BLADE,M_SHIELD,M_GLASS,M_RED,M_SKY,M_GRASS,M_CLOTHG,M_SKIN,M_PAPER,M_GLOWW,M_BEAM,M_RUNE,M_MIRROR,M_ICE,M_ICEFLOOR,M_ICEBODY,M_QUILT,M_FROSTCLOTH};
typedef struct{float d;int m;}R;
static inline void U(R*r,float d,int m){if(d<r->d){r->d=d;r->m=m;}}
enum{C_IDLE,C_ATTACK,C_STRIKE,C_FLARE,C_GUARD,C_CHARGE,C_DIE,C_APPEAR,C_ACT,C_ACT2,C_ATTACK2,C_CRIT,C_FINISH,C_L,C_M,C_R};
static int SET,CLIP;static float T,PH;static int ZONE;
static float crit,dim;static float lun,bob,hurt,chg,dis,atk,lit,act,lights;static v3 camP,camT;static float camRoll;static int rel;
static v3 CO;static float CR; // creature bound

static float fire(v3 p,float r,float h){ // flame rooted at origin
 float t=cl(p.y/h,0,1);
 float sx=sinf(p.y*7/h*.8f-PH*2)*.22f*t*r*2, sz=sinf(p.y*5/h-PH+1)*.18f*t*r*2;
 v3 q=V(p.x+sx,p.y,p.z+sz);
 float rr=r*(.55f+1.1f*t)*(1-t)*1.35f+.01f;
 rr+=r*.18f*sinf(q.x*9/r*.35f+PH)*sinf(p.y*9/h-PH*3)*(1-t);
 float a=sqrtf(q.x*q.x+q.z*q.z)-rr;float b=mx(-p.y-.03f,p.y-h);return mx(a,b)*.55f;}
static float skullsd(v3 p,float jaw,int*m){ // radius ~1, facing -z
 float cr=ell(sub(p,V(0,.18f,.1f)),V(.78f,.8f,.9f));
 float ck=box(sub(ax(p),V(.25f,-.32f,-.45f)),V(.33f,.28f,.3f),.16f);
 float d=smin(cr,ck,.35f);
 float br=cap(ax(p),V(.12f,.12f,-.8f),V(.6f,.2f,-.55f),.12f,.1f);d=smin(d,br,.15f);
 float ey=ell(rz(sub(ax(p),V(.33f,-.06f,-.78f)),.25f),V(.24f,.21f,.4f));d=mx(d,-ey);
 float no=ell(sub(p,V(0,-.34f,-.85f)),V(.1f,.15f,.2f));d=mx(d,-no);
 *m=M_BONE;
 float gx=fabsf(p.x)<.42f?p.x-roundf(p.x/.15f)*.15f:9;
 float t1=box(sub(V(gx,p.y,p.z),V(0,-.64f,-.66f)),V(.06f,.13f,.07f),.03f);
 d=mn(d,t1);
 v3 q=rx(sub(p,V(0,-.45f,.1f)),-jaw);
 float jw=box(sub(q,V(0,-.45f,-.42f)),V(.42f,.13f,.4f),.1f);
 jw=mx(jw,-box(sub(q,V(0,-.3f,-.2f)),V(.28f,.2f,.36f),.05f));
 float ra=cap(ax(q),V(.42f,-.05f,.05f),V(.4f,-.42f,-.1f),.1f,.1f);jw=smin(jw,ra,.1f);
 float gx2=fabsf(q.x)<.35f?q.x-roundf(q.x/.15f)*.15f:9;
 jw=mn(jw,box(sub(V(gx2,q.y,q.z),V(0,-.3f,-.74f)),V(.055f,.1f,.06f),.03f));
 d=mn(d,jw);
 float eg=sph(sub(ax(p),V(.33f,-.06f,-.56f)),.12f);if(eg<d){d=eg;*m=M_EYER;}
 return d;}

static R murk(v3 p){R r={1e9,0};
 float w=sinf(PH)*.08f,st=atk;
 p.y*=1-w*.6f;
 float k=1+chg*.18f;
 float n=.05f*sinf(p.x*5+PH)*sinf(p.y*5-PH)*sinf(p.z*5);
 float d=ell(sub(p,V(0,.55f,0)),V(1.45f*k,.8f,1.15f));
 d=smin(d,ell(sub(p,V(sinf(PH)*.06f,1.15f+st*.5f+chg*.3f,-.1f-st*.3f)),V(.92f,.85f+st*.35f,.8f)),.6f);
 for(int i=0;i<3;i++){float a=i*2.1f+.4f;d=smin(d,sph(sub(p,V(cosf(a)*1.35f,.25f,sinf(a)*.8f-.3f)),.33f+.05f*sinf(PH+i*2)),.4f);}
 // pseudopods
 v3 q=ax(p);d=smin(d,cap(q,V(1,.7f,-.2f),V(1.35f+.1f*w-st*.4f,1.25f+st*1.1f,-.5f-st*1.f),.3f,.17f),.35f);
 d+=n;
 int m;v3 s=sub(p,V(0,1.25f+st*.45f+chg*.2f+w*.5f,-.62f-st*.35f));s=rz(s,.12f*sinf(PH));
 float sk=skullsd(mul(s,1/.62f),.15f+st*.7f+chg*.3f,&m)*.62f;
 float cut=sph(sub(s,V(0,0,-.35f)),.62f);d=smin(d,1e9,.1f);d=mx(d,-(cut+.12f));
 U(&r,d*.8f,M_SLIME);U(&r,sk*.9f,m);
 return r;}
static R spider(v3 p){R r={1e9,0};
 float b=sinf(PH)*.05f,at=atk;
 v3 q=sub(p,V(0,1.0f+b+at*.35f+chg*.25f,0));q=rx(q,-at*.35f-chg*.3f);
 float d=ell(sub(q,V(0,.75f,1.05f)),V(1.0f,.9f,1.1f));
 float th=ell(sub(q,V(0,.1f,-.25f)),V(.62f,.48f,.68f));
 d=smin(d,th,.18f);d+=.018f*sinf(q.x*14)*sinf(q.y*14)*sinf(q.z*14);
 U(&r,d,M_CHITIN);
 for(int i=0;i<2;i++)U(&r,sph(sub(ax(q),V(.13f+.24f*i,.26f+.1f*i,-.86f+.13f*i)),.115f-.015f*i),M_EYER);
 U(&r,sph(sub(ax(q),V(.18f,.02f,-.9f)),.06f),M_EYER);
 v3 a=ax(q);float fo=.12f*at;
 U(&r,smin(cap(a,V(.17f,-.12f,-.8f),V(.2f+fo,-.3f,-1.05f),.12f,.1f),cap(a,V(.2f+fo,-.3f,-1.05f),V(.1f+fo,-.68f,-.98f),.09f,.015f),.05f),M_BONE);
 for(int s=-1;s<=1;s+=2)for(int i=0;i<4;i++){
  float ph=PH+i*1.6f+s;float up=.05f*sinf(ph);
  float an=-.95f+i*.55f;v3 h=V(s*.5f,1.05f+b,-.25f+an*.35f);
  float z=an*1.7f-.1f;v3 kn=V(s*(1.35f+.1f*i),2.05f+up-.1f*i,z*.7f),ft=V(s*(2.1f-.1f*(i==0)),0,z*1.15f);
  if(i==0){float l=mx(at,chg*.8f);kn=mixv(kn,V(s*1.05f,2.75f,-.7f),l);ft=mixv(ft,V(s*(1.0f-.5f*at),2.2f+chg*.5f-at*.9f,-2.0f),l);}
  v3 mid=mixv(kn,ft,.55f);mid.x+=s*.12f;
  float l=cap(p,h,kn,.12f,.1f);l=mn(l,cap(p,kn,mid,.115f,.075f));l=mn(l,cap(p,mid,ft,.075f,.02f));l=mn(l,sph(sub(p,kn),.14f));
  U(&r,l,M_CHITIN);}
 return r;}
static float sword(v3 p,v3 h,v3 dir,float L,R*r,int mm){ // blade along dir
 v3 q=sub(p,h);float t=dot(q,dir);v3 side=norm(cross(dir,V(0,0,1)));v3 up=cross(side,dir);
 float x=dot(q,side),z=dot(q,up);
 float w=.13f*(1-ss(L*.75f,L,t))+.01f;
 float bl=mx(mx(fabsf(x)*.8f+fabsf(z)*1.6f-w,.15f-t),t-L)*.75f;U(r,bl,mm);
 U(r,box(V(x,t-.12f,z),V(.32f,.05f,.07f),.03f),M_GOLD);U(r,cap(V(x,t,z),V(0,.1f,0),V(0,-.32f,0),.05f,.05f),M_CLOTHR);U(r,sph(V(x,t+.36f,z),.09f),M_GOLD);return 0;}
static R knight(v3 p){R r={1e9,0};float b=sinf(PH)*.03f;
 v3 q=sub(p,V(0,b,0));q=ry(q,-.25f*atk+.12f);
 // legs
 v3 a=ax(q);U(&r,cap(a,V(.28f,1.0f,0),V(.36f,.12f,-.02f),.2f,.17f),M_DARKSTEEL);U(&r,box(sub(a,V(.38f,.1f,-.12f)),V(.17f,.12f,.3f),.06f),M_STEEL);
 U(&r,sph(sub(a,V(.32f,.58f,-.12f)),.17f),M_STEEL);
 // torso
 float t=smin(ell(sub(q,V(0,1.78f,0)),V(.62f,.52f,.42f)),ell(sub(q,V(0,1.25f,0)),V(.4f,.35f,.32f)),.2f);
 U(&r,t,M_STEEL);
 U(&r,mx(fabsf(cone(sub(q,V(0,.72f,0)),.58f,.4f,.5f))-.03f,-1),M_DARKSTEEL);
 U(&r,box(sub(q,V(0,.85f+.0f,-.45f+.03f*sinf(PH+q.y*4))),V(.2f,.42f,.03f),.02f),M_CLOTHR);
 for(int i=0;i<2;i++)U(&r,ell(sub(a,V(.72f+.06f*i,2.08f-.15f*i,0)),V(.34f,.22f,.36f)),i?M_DARKSTEEL:M_STEEL);
 U(&r,cone(rz(sub(a,V(.8f,2.2f,0)),.5f),.09f,.01f,.35f),M_BONE);
 // helm
 v3 h=sub(q,V(0,2.52f,-.02f));h=rx(h,.1f*sinf(PH)+chg*.2f);
 float hd=mx(ell(h,V(.32f,.42f,.36f)),-box(sub(h,V(0,.03f,-.36f)),V(.27f,.045f,.2f),.01f));hd=mx(hd,-box(sub(h,V(0,-.15f,-.4f)),V(.03f,.2f,.2f),.01f));
 U(&r,hd,M_STEEL);U(&r,ell(h,V(.25f,.3f,.27f)),M_VOID);
 U(&r,sph(sub(ax(h),V(.11f,.03f,-.25f)),.055f),M_BLUEFIRE);
 v3 hh=ax(h);U(&r,mn(cap(hh,V(.27f,.15f,0),V(.55f,.3f,0),.09f,.07f),cap(hh,V(.55f,.3f,0),V(.62f,.72f,-.08f),.07f,.01f)),M_BONE);
 // arms: atk 0 idle; raise=chg; swing=atk
 float rs=chg;v3 sh=V(.75f,2.0f,0),el=V(1.05f,1.5f,-.2f),hn=V(.8f,1.25f,-.7f);v3 dr=norm(V(.35f,1,-.15f));
 el=mixv(el,V(1.1f,2.4f,.0f),rs);hn=mixv(hn,V(.7f,2.95f,-.1f),rs);dr=norm(mixv(dr,V(-.35f,.9f,.45f),rs));
 el=mixv(el,V(.75f,1.6f,-.6f),atk);hn=mixv(hn,V(.1f,1.45f,-1.15f),atk);dr=norm(mixv(dr,V(-.75f,-.12f,-.75f),atk));
 U(&r,mn(cap(q,sh,el,.17f,.14f),cap(q,el,hn,.16f,.13f)),M_DARKSTEEL);U(&r,sph(sub(q,hn),.17f),M_STEEL);
 sword(q,hn,dr,2.1f,&r,M_BLADE);
 v3 sl=V(-.75f,2.0f,0),e2=V(-1.05f,1.45f,-.1f),h2=V(-.85f,1.15f,-.55f);
 U(&r,mn(cap(q,sl,e2,.17f,.14f),cap(q,e2,h2,.16f,.13f)),M_DARKSTEEL);U(&r,sph(sub(q,h2),.16f),M_STEEL);
 // cape
 float cz=.42f+.12f*(2.1f-q.y)+.05f*sinf(q.x*6+PH);
 U(&r,mx(mx(fabsf(q.z-cz)-.04f,fabsf(q.x)-.6f-.15f*(2.1f-q.y)),mx(q.y-2.15f,.35f+.1f*sinf(q.x*9)-q.y))*.6f,M_CLOTHR);
 return r;}
static R wraith(v3 p){R r={1e9,0};float b=sinf(PH)*.09f;v3 q=sub(p,V(0,.25f+b,0));q=rx(q,atk*.25f);
 float an=atan2f(q.x,q.z);float y=q.y;
 float fl=.07f*sinf(an*7+y*2+PH)*(1.8f-cl(y,0,1.8f));
 float bot=.1f+.22f*sinf(an*5+PH)+.1f*sinf(an*11);
 float t=cl(y/2.f,0,1);float rad=mix(.95f,.42f,powf(t,.7f))+fl;
 float d=mx(sqrtf(q.x*q.x+q.z*q.z*1.3f)-rad,mx(bot-y,y-2.05f))*.6f;
 v3 h=sub(q,V(0,2.2f,-.05f));h=rx(h,.15f);
 float hd=smin(ell(h,V(.46f,.55f,.5f)),cap(h,V(0,.3f,.1f),V(0,.62f,.35f),.25f,.05f),.2f);
 d=smin(d,ell(sub(ax(q),V(.35f,1.8f,0)),V(.4f,.28f,.35f)),.2f);
 d=smin(d,hd,.25f);
 float hole=ell(sub(h,V(0,-.05f,-.42f)),V(.32f,.42f,.42f));d=mx(d,-hole);U(&r,d,M_CLOTHB);
 int m;float sk=skullsd(mul(sub(h,V(0,-.06f,-.08f)),1/.33f),.2f+atk*.9f+chg*.4f,&m)*.33f;U(&r,sk,m==M_EYER?M_GLOWG:M_BONE);
 for(int s=-1;s<=1;s+=2){float rs=mx(chg,0);
  v3 sh=V(s*.45f,1.75f,-.05f),el=mixv(mixv(V(s*.95f,1.35f,-.4f),V(s*1.15f,2.3f,-.3f),rs),V(s*.8f,1.75f,-.9f),atk),
   hn=mixv(mixv(V(s*.85f,1.35f+.05f*sinf(PH+s),-1.0f),V(s*1.35f,2.75f,-.6f),rs),V(s*.55f,1.6f,-1.9f),atk);
  U(&r,smin(cap(q,sh,el,.17f,.22f),cap(q,el,mixv(el,hn,.7f),.2f,.25f),.1f),M_CLOTHB);
  v3 fd=norm(sub(hn,el));U(&r,sph(sub(q,hn),.09f),M_BONE);U(&r,cap(q,mixv(el,hn,.6f),hn,.05f,.05f),M_BONE);
  for(int i=-1;i<=2;i++){v3 k=add(hn,add(mul(fd,.2f),V(i*.09f-.04f,.1f,0)));v3 e=add(k,V(i*.05f,-.12f-.05f*atk,-.2f));
   U(&r,mn(cap(q,hn,k,.035f,.035f),cap(q,k,e,.035f,.008f)),M_BONE);}}
 return r;}
static R eye(v3 p){R r={1e9,0};v3 q=sub(p,V(0,1.65f+.1f*sinf(PH),0));
 float R0=1.02f+chg*.1f;
 v3 g=ry(rx(q,.08f*cosf(PH)),.1f*sinf(PH));
 U(&r,sph(g,R0),M_IRIS);
 float sh=fabsf(sph(g,R0+.07f))-.07f;float op=.62f+.1f*sinf(PH)*.3f+.25f*atk-.38f*chg;
 float lid=mx(sh,op-(fabsf(g.y-.03f)*1.15f+ (g.z>0?9:0)+fabsf(g.x)*.42f));
 lid=smin(lid,1e9,.1f);U(&r,(lid+.015f*sinf(g.x*13)*sinf(g.y*13))*.8f,M_FLESH);
 for(int i=0;i<7;i++){float a=i*TAU/7+.3f;v3 o=V(cosf(a)*.55f,-.8f,sinf(a)*.5f+.15f);v3 pr=o;
  for(int k=1;k<=4;k++){float s=sinf(PH+k*1.1f+i*1.7f)*.13f*k;v3 n=V(o.x*(1+.12f*k)+s,-.8f-.3f*k+atk*.13f*k,o.z*(1+.1f*k)+s*.5f-atk*.25f*k);
   U(&r,cap(q,pr,n,.15f-.03f*(k-1),.15f-.03f*k),M_FLESH);pr=n;}}
 for(int i=0;i<5;i++){float a=(i-2)*.5f;v3 o=V(sinf(a)*.95f,cosf(a)*.98f,.2f),e=V(sinf(a)*1.5f+.06f*sinf(PH+i),cosf(a)*1.42f+.05f*cosf(PH+i*2),.05f);
  U(&r,smin(cap(q,o,e,.12f,.06f),sph(sub(q,e),.11f),.05f),M_FLESH);U(&r,sph(sub(q,add(e,V(0,.02f,-.08f))),.075f),M_GLOWP);}
 return r;}
static R golem(v3 p){R r={1e9,0};float b=sinf(PH)*.04f;v3 q=sub(p,V(0,b,0));v3 a=ax(q);
 float n=(noise(mul(p,3.2f))-.5f)*.12f;
 float d=box(rx(sub(q,V(0,1.95f,0)),.1f),V(.95f,.72f,.6f),.2f);
 d=mn(d,box(sub(q,V(0,1.1f,0)),V(.55f,.35f,.42f),.12f));
 d=mn(d,box(rz(sub(a,V(.45f,.5f,0)),.08f),V(.3f,.52f,.34f),.1f));
 d=mn(d,box(sub(a,V(.52f,.12f,-.15f)),V(.38f,.15f,.5f),.07f));
 v3 h=sub(q,V(0,2.72f,-.35f));d=mn(d,box(h,V(.34f,.3f,.34f),.1f));d=mn(d,box(sub(h,V(0,.14f,-.32f)),V(.36f,.08f,.12f),.04f));
 for(int s=-1;s<=1;s+=2){float A=(s>0)?atk:atk*.15f,C=chg;
  v3 sh=V(s*1.2f,2.3f,0),el=mixv(mixv(V(s*1.55f,1.5f,-.1f),V(s*1.6f,2.8f,-.1f),C),V(s*1.2f,1.9f,-1.0f),A),hn=mixv(mixv(V(s*1.45f,.75f,-.4f),V(s*1.05f,3.0f,-.5f),C),V(s*.45f,1.55f,-2.1f),A);
  d=mn(d,box(rz(sub(q,sh),s*.3f),V(.42f,.36f,.42f),.12f));
  d=mn(d,cap(q,sh,el,.24f,.22f));d=mn(d,cap(q,el,hn,.28f,.36f));d=mn(d,box(ry(sub(q,hn),.3f),V(.42f,.4f,.42f),.14f));}
 U(&r,(d+n)*.75f,M_STONE);
 U(&r,box(sub(ax(h),V(.14f,.0f,-.34f)),V(.07f,.035f,.04f),.01f),M_GLOWO);
 U(&r,sph(sub(q,V(0,2.0f,-.52f)),.24f+chg*.05f),M_GLOWO);
 U(&r,tor(rx(sub(q,V(0,2.0f,-.62f)),TAU/4),.29f,.06f),M_GOLD);
 return r;}
static R chest(v3 p,float open,int mon){R r={1e9,0};
 float by=.55f;v3 q=p;
 float d=box(sub(q,V(0,by,0)),V(1.05f,.52f,.68f),.06f);d=mx(d,-box(sub(q,V(0,by+.25f,0)),V(.93f,.5f,.56f),.03f));U(&r,d,M_WOOD);
 v3 a=ax(q);U(&r,box(sub(a,V(.72f,by,0)),V(.1f,.55f,.72f),.03f),M_GOLD);U(&r,mx(box(sub(q,V(0,by+.47f,0)),V(1.09f,.07f,.72f),.02f),-box(sub(q,V(0,by+.4f,0)),V(.93f,.5f,.56f),.02f)),M_GOLD);
 v3 l=rx(sub(q,V(0,by+.54f,.66f)),-open);v3 lc=sub(l,V(0,0,-.66f));
 float ld=mx(sqrtf(lc.y*lc.y*1.4f+lc.z*lc.z)-.68f,mx(fabsf(lc.x)-1.05f,-lc.y))*.85f;
 float in=mx(sqrtf(lc.y*lc.y*1.4f+lc.z*lc.z)-.56f,fabsf(lc.x)-.93f);ld=mx(ld,-in);U(&r,ld,M_WOOD);
 float bd=mx(mx(sqrtf(lc.y*lc.y*1.4f+lc.z*lc.z)-.73f,-(sqrtf(lc.y*lc.y*1.4f+lc.z*lc.z)-.58f)),mx(fabsf(fabsf(lc.x)-.72f)-.1f,-lc.y))*.85f;U(&r,bd,M_GOLD);
 U(&r,box(sub(lc,V(0,0,-.7f)),V(.16f,.17f,.06f),.03f),M_GOLD);
 if(mon){
  U(&r,box(sub(q,V(0,by,0)),V(.9f,.3f,.55f),.05f),M_VOID);
  float gx=fabsf(q.x)<.95f?q.x-roundf(q.x/.27f)*.27f:9;
  U(&r,cone(sub(V(gx,q.y,q.z),V(0,by+.45f,-.62f)),.11f,.0f,.36f),M_BONE);
  float gl=fabsf(lc.x)<.95f?lc.x-roundf((lc.x-.135f)/.27f)*.27f-.135f:9;
  U(&r,cone(V(gl,-lc.y,lc.z+.6f),.11f,.0f,.36f),M_BONE);
  v3 e=sub(ax(lc),V(.4f,.14f,-.12f));U(&r,sph(e,.17f),M_GLOWG);U(&r,sph(add(e,V(0,.03f,.13f)),.075f),M_VOID);
  v3 pr=V(0,by+.2f,.1f);for(int k=1;k<=4;k++){v3 n=V(sinf(PH+k)*.12f*k,by+.45f+.12f*sinf(PH+k*.9f)-(k>2?.18f*(k-2):0)+atk*.12f*k,.1f-.33f*k-atk*.22f*k);U(&r,cap(q,pr,n,.24f-.03f*k,.21f-.03f*k),M_TONGUE);pr=n;}
  for(int i=0;i<2;i++)U(&r,cap(a,V(.9f,.35f,-.3f+.6f*i),V(1.3f,.0f,-.6f+1.f*i),.13f,.04f),M_FLESH);
 }else{
  float hp=(q.y-(by+.12f+.18f*(1-q.x*q.x)*(1-q.z*q.z*2)));float g=mx(hp,box(sub(q,V(0,by+.2f,0)),V(.92f,.45f,.55f),.02f));g+=.03f*sinf(q.x*19)*sinf(q.z*19);U(&r,g*.6f,M_GOLD);
 }
 return r;}
static R cskull(v3 p){R r={1e9,0};v3 q=sub(p,V(0,1.5f+.1f*sinf(PH),0));q=rx(q,-.1f-atk*.2f+chg*.25f);
 int m;float d=skullsd(mul(q,1/.95f),.12f+.06f*sinf(PH)+atk*.75f+chg*.3f,&m)*.95f;U(&r,d,m);
 v3 a=ax(q);U(&r,mn(cap(a,V(.6f,.5f,.1f),V(1.15f,.75f,.05f),.2f,.15f),cap(a,V(1.15f,.75f,.05f),V(1.35f,1.35f,-.25f),.15f,.02f)),M_DARKSTEEL);
 float k=1+chg*.35f+atk*.2f;
 v3 f=sub(q,V(0,.1f,.75f));float fl=fire(f,.75f*k,1.75f*k);
 v3 g=sub(a,V(.55f,.0f,.7f));fl=mn(fl,fire(g,.42f*k,1.3f*k));
 U(&r,fl,M_FIRE);
 if(atk>.3f)U(&r,sph(sub(q,V(0,-.55f,-.65f-atk*.3f)),.33f*atk),M_FIRE);
 return r;}
static R wyrm(v3 p){R r={1e9,0};
 float s1=sinf(PH)*.1f,at=atk,c=chg;
 v3 A=V(1.9f,-.6f,2.2f),B=V(1.95f,1.4f,2.0f),C=V(.9f+s1,2.65f+c*.2f,1.5f+c*.3f),D=V(s1*.6f,2.0f+.06f*sinf(PH)+c*.22f-at*.62f,.3f+c*.7f-at*1.0f);
 v3 pr=A;float d=1e9;float sp=1e9;
 for(int k=1;k<=9;k++){float t=k/9.f,u=1-t;v3 n=add(add(mul(A,u*u*u),mul(B,3*u*u*t)),add(mul(C,3*u*t*t),mul(D,t*t*t)));
  float r0=mix(.78f,.42f,(k-1)/9.f),r1=mix(.78f,.42f,t);d=smin(d,cap(p,pr,n,r0,r1),.12f);
  v3 dr=norm(sub(n,pr));v3 up=norm(V(-dr.y*.8f+.2f,dr.x+.6f,.55f));sp=mn(sp,cap(p,add(n,mul(up,r1*.8f)),add(n,mul(up,r1+.38f)),.12f,.01f));pr=n;}
 float sc=.012f*sinf(p.x*12+p.y*4)*sinf(p.y*12)*sinf(p.z*12);
 U(&r,(d+sc)*.8f,M_SCALE);U(&r,sp,M_BONE);
 v3 q=sub(p,D);q=ry(q,-.32f*(1-at)+.06f*sinf(PH));q=rx(q,-.12f+c*.35f-at*.1f);
 float up=smin(ell(sub(q,V(0,.08f,-.05f)),V(.55f,.46f,.62f)),box(sub(q,V(0,.02f,-.85f)),V(.3f-.08f*cl(-q.z-.4f,0,1),.2f,.65f),.13f),.3f);
 up=smin(up,sph(sub(ax(q),V(.16f,.14f,-1.42f)),.12f),.1f);
 up=smin(up,cap(ax(q),V(.2f,.3f,-.75f),V(.42f,.42f,-.1f),.1f,.13f),.1f);
 up=mx(up,-sph(sub(ax(q),V(.15f,.18f,-1.53f)),.055f));
 U(&r,(up+sc)*.8f,M_SCALE);
 U(&r,ell(rz(sub(ax(q),V(.34f,.22f,-.5f)),.5f),V(.1f,.075f,.15f)),M_GLOWO);
 float jaw=.22f+.05f*sinf(PH)+at*.55f+c*.25f;v3 j=rx(sub(q,V(0,-.18f,-.05f)),-jaw);
 U(&r,smin(box(sub(j,V(0,-.08f,-.7f)),V(.24f,.09f,.62f),.07f),ell(sub(j,V(0,0,0)),V(.4f,.2f,.35f)),.2f)*.9f,M_SCALE);
 U(&r,box(sub(j,V(0,.02f,-.65f)),V(.16f,.05f,.5f),.04f),M_TONGUE);
 float gz=(q.z<-.45f&&q.z>-1.5f)?q.z+.98f-roundf((q.z+.98f)/.2f)*.2f:9;
 U(&r,cone(V(fabsf(q.x)-.23f+.03f*(-q.z-.5f),-(q.y+.12f),gz),.06f,0,.24f),M_BONE);
 float gj=(j.z<-.45f&&j.z>-1.35f)?j.z+.9f-roundf((j.z+.9f)/.2f)*.2f:9;
 U(&r,cone(V(fabsf(j.x)-.2f,j.y,gj),.05f,0,.2f),M_BONE);
 v3 h=ax(q);U(&r,mn(cap(h,V(.3f,.35f,.2f),V(.55f,.75f,.7f),.14f,.11f),cap(h,V(.55f,.75f,.7f),V(.6f,1.25f,.85f),.11f,.01f)),M_BONE);
 U(&r,cap(h,V(.45f,.0f,.2f),V(.85f,.1f,.6f),.1f,.01f),M_BONE);
 if(at>.2f||c>.5f)U(&r,sph(sub(q,V(0,-.2f,-.8f)),.16f+.12f*mx(at,c)),M_FIRE);
 return r;}

static float brazier(v3 p,R*r,int blue){U(r,cone(sub(p,V(0,.75f,0)),.16f,.36f,.28f),M_DARKSTEEL);U(r,cap(p,V(0,0,0),V(0,.8f,0),.1f,.07f),M_DARKSTEEL);U(r,fire(sub(p,V(0,1.0f,0)),.24f,.8f),blue?M_BLUEFIRE:M_FIRE);return 0;}
static R figure(v3 p,int cl_,float arm){ // hooded humanoid, 2.4 tall
 R r={1e9,0};float an=atan2f(p.x,p.z);float y=p.y;float b=.02f*sinf(PH);
 float rad=mix(.75f,.34f,cl(y/1.8f,0,1))+.035f*sinf(an*9);float d=mx(sqrtf(p.x*p.x+p.z*p.z*1.2f)-rad,mx(-y,y-1.8f-b))*.75f;
 v3 h=sub(p,V(0,2.02f+b,-.08f));d=smin(d,ell(sub(ax(p),V(.32f,1.62f+b,0)),V(.36f,.24f,.32f)),.15f);
 float hd=smin(ell(h,V(.38f,.44f,.42f)),cap(h,V(0,.2f,.1f),V(0,.4f,.4f),.2f,.06f),.2f);d=smin(d,hd,.15f);
 d=mx(d,-ell(sub(h,V(0,-.06f,-.34f)),V(.25f,.33f,.33f)));U(&r,d,cl_);U(&r,ell(sub(h,V(0,-.02f,-.05f)),V(.28f,.36f,.25f)),M_VOID);
 for(int s=-1;s<=1;s+=2)U(&r,sph(sub(h,V(s*.1f,.0f,-.29f)),.045f),M_GLOWW);
 v3 e=V(.68f,1.2f+.15f*arm,-.45f),hn=V(.62f,1.3f+.45f*arm,-1.0f);U(&r,smin(cap(p,V(.4f,1.6f,-.05f),e,.16f,.17f),cap(p,e,hn,.17f,.2f),.1f),cl_);U(&r,sph(sub(p,add(hn,V(0,0,-.17f))),.1f),M_SKIN);
 return r;}
static R relic(v3 p){R r={1e9,0};v3 q=ry(sub(p,V(0,1.55f+.06f*sinf(PH),-1.2f)),PH);
 switch(rel){
 case 0: U(&r,smin(cap(q,V(0,.75f,0),V(0,-.3f,0),.1f,.13f),sph(sub(q,V(0,-.5f,0)),.34f),.15f),M_GOLD);U(&r,tor(rx(sub(q,V(0,.85f,0)),TAU/4),.17f,.05f),M_STEEL);U(&r,tor(sub(q,V(0,-.5f,0)),.34f,.05f),M_STEEL);break;
 case 1: {v3 a=ax(q);a=ry(a,.25f*sinf(PH));float d=mx(ell(rz(sub(a,V(.55f,.25f,0)),-.6f),V(.62f,.4f,.3f)),fabsf(a.z)-.035f);d=mn(d,mx(ell(rz(sub(a,V(.4f,-.4f,0)),.5f),V(.42f,.3f,.3f)),fabsf(a.z)-.035f));U(&r,d,M_PAPER);
  U(&r,mx(sph(sub(a,V(.62f,.3f,0)),.15f),fabsf(a.z)-.06f),M_GLOWP);U(&r,cap(q,V(0,.35f,0),V(0,-.5f,0),.11f,.06f),M_CHITIN);U(&r,cap(a,V(.03f,.4f,0),V(.25f,.8f,0),.02f,.02f),M_CHITIN);}break;
 case 2: {v3 a=ax(q);float d=smin(sph(sub(a,V(.24f,.2f,0)),.36f),cone(V(q.x,-(q.y-.1f),q.z),.5f,.0f,.8f),.12f);d+=.03f*sinf(q.x*11)*sinf(q.y*11);U(&r,d*.8f,M_LAVA);U(&r,cap(q,V(0,.35f,0),V(.12f,.75f,0),.13f,.1f),M_DARKSTEEL);U(&r,fire(sub(q,V(0,.45f,.0f)),.22f,.7f),M_FIRE);}break;
 case 3: {for(int i=0;i<4;i++){float y=.6f-i*.35f;v3 t=sub(q,V(0,y,0));float w=.62f-.08f*fabsf(i-1);float d=fabsf(sqrtf(t.x*t.x+t.z*t.z*1.8f)-w)-.01f;d=mx(sqrtf(mx(d,0)*mx(d,0)+t.y*t.y)-.075f,.0f-(fabsf(t.x)-.1f+(t.z>0?1:0)));U(&r,d*.7f,M_STEEL);}U(&r,cap(q,V(0,.75f,.4f),V(0,-.65f,.4f),.09f,.09f),M_DARKSTEEL);}break;
 case 4: {v3 a=V(fabsf(q.x),fabsf(q.y),fabsf(q.z));float o=(a.x*1.2f+a.y*.75f+a.z*1.2f-.62f)*.58f;U(&r,o,M_RED);U(&r,tor(q,.5f,.05f),M_GOLD);U(&r,tor(rx(q,TAU/4),.78f,.045f),M_GOLD);}break;
 case 5: {float d=smin(ell(sub(q,V(0,.3f,0)),V(.42f,.38f,.38f)),cap(ax(q),V(.2f,.1f,0),V(.24f,-.72f,0),.2f,.06f),.12f);d=mx(d,-ell(sub(q,V(0,.72f,0)),V(.22f,.12f,.22f)));U(&r,d,M_GOLD);}break;
 case 6: {U(&r,cyl(sub(V(q.x,fabsf(q.y),q.z),V(0,.78f,0)),.42f,.07f),M_WOOD);float an=roundf(atan2f(q.z,q.x)/(TAU/3))*(TAU/3);v3 k=ry(q,an);U(&r,cap(k,V(.37f,-.75f,0),V(.37f,.75f,0),.04f,.04f),M_GOLD);
   float y=fabsf(q.y);float gl=sqrtf(q.x*q.x+q.z*q.z)-(.05f+.27f*ss(0,.55f,y));U(&r,mx(gl,y-.7f)*.7f,q.y<-.25f||(q.y>0&&q.y<.4f)?M_GLOWO:M_GLASS);}break;
 case 8:{U(&r,cyl(sub(q,V(0,-.55f,0)),.5f,.05f),M_GOLD);U(&r,cap(q,V(0,-.5f,0),V(0,.25f,0),.21f,.18f),M_DARKSTEEL);U(&r,cap(q,V(.18f,.1f,.05f),V(.2f,-.2f,.05f),.06f,.08f),M_DARKSTEEL);U(&r,fire(sub(q,V(0,.42f,0)),.2f,.7f),M_BLUEFIRE);}break;
 case 9:{float an=atan2f(q.x,q.z);float y=q.y+.75f;float rad=mix(.72f,.16f,powf(cl(y/1.5f,0,1),.8f))+.05f*sinf(an*8+y*2);float d=mx(fabsf(sqrtf(q.x*q.x+q.z*q.z)-rad)-.03f,mx(.08f*sinf(an*8)-y,y-1.45f))*.6f;U(&r,d,M_CLOTHB);U(&r,tor(sub(q,V(0,.68f,0)),.2f,.05f),M_GOLD);U(&r,sph(sub(q,V(0,.72f,-.2f)),.08f),M_GLOWP);}break;
 case 10:{v3 a=V(0,.55f,0);for(int k=1;k<=6;k++){float t=k/6.f;v3 n=V(.42f*sinf(t*1.9f)-.0f,.55f-1.25f*t,0);U(&r,cap(q,a,n,.25f*(1-(t-1/6.f))+.02f,.25f*(1-t)+.015f),M_BONE);a=n;}U(&r,cyl(sub(q,V(0,.6f,0)),.29f,.13f),M_GOLD);U(&r,tor(rx(sub(q,V(0,.86f,0)),TAU/4),.13f,.04f),M_GOLD);U(&r,sph(sub(q,V(.41f,-.86f,0)),.1f),M_RED);}break;
 case 11:{q.y=-q.y-.15f;float n=.05f*noise(mul(q,5));float d=box(q,V(.48f,.4f,.42f),.14f);for(int i=0;i<4;i++)d=smin(d,box(sub(q,V(-.36f+.24f*i,-.02f,-.42f)),V(.11f,.3f,.14f),.07f),.05f);d=smin(d,cap(q,V(0,.3f,.05f),V(0,.85f,.05f),.28f,.32f),.1f);U(&r,(d+n)*.8f,M_STONE);U(&r,cyl(sub(q,V(0,.68f,.05f)),.36f,.07f),M_GOLD);}break;
 case 12:{v3 t=rx(q,TAU/4);float d=mx(cyl(t,.72f,.09f),-box(q,V(.2f,.2f,1),.02f));U(&r,d,M_GOLD);v3 u=t;u.y=fabsf(u.y);U(&r,tor(sub(u,V(0,.09f,0)),.64f,.05f),M_GOLD);U(&r,mx(box(V(fabsf(q.x),fabsf(q.y),fabsf(q.z)-.09f),V(.28f,.28f,.03f),.02f),-box(q,V(.2f,.2f,1),.02f)),M_DARKSTEEL);}break;
 case 13:{U(&r,sph(sub(q,V(0,-.2f,0)),.5f),M_LAVA);U(&r,cap(q,V(0,.2f,0),V(0,.62f,0),.16f,.13f),M_GLASS);U(&r,tor(sub(q,V(0,.32f,0)),.18f,.05f),M_GOLD);U(&r,cap(q,V(0,.68f,0),V(0,.85f,0),.12f,.14f),M_WOOD);for(int i=0;i<2;i++){v3 p2=i?ry(q,TAU/4):q;U(&r,mx(fabsf(sph(sub(q,V(0,-.2f,0)),.52f))-.025f,fabsf(p2.x)-.045f),M_DARKSTEEL);}}break;
 case 14:{v3 t=rx(sub(q,V(0,.25f,0)),TAU/4);U(&r,tor(t,.5f,.08f),M_GOLD);U(&r,ell(sub(q,V(0,.25f,0)),V(.47f,.47f,.13f)),M_RED);U(&r,cap(q,V(0,-.3f,0),V(0,-.95f,0),.07f,.1f),M_WOOD);U(&r,sph(sub(q,V(0,-.32f,0)),.11f),M_GOLD);}break;
 case 15:{float d=9;v3 a=V(0,0,0);for(int i=0;i<=26;i++){float t=i*TAU/26;v3 b=V((sinf(t)+2*sinf(2*t))*.25f,(cosf(t)-2*cosf(2*t))*.25f,-sinf(3*t)*.2f);if(i)d=mn(d,cap(q,a,b,.1f,.1f));a=b;}U(&r,d+.012f*sinf(q.x*30+q.y*30),M_PAPER);U(&r,sph(q,.15f),M_GLOWO);}break;
 default:{v3 t=rx(q,TAU/4);U(&r,tor(t,.55f,.11f),M_DARKSTEEL);float a=atan2f(q.y,q.x);float s=roundf(a/(TAU/9))*(TAU/9);v3 k=rz(q,-s);k=sub(k,V(.62f,0,0));U(&r,cone(V(k.y,k.x,k.z),.09f,0,.32f),M_BONE);U(&r,sph(sub(q,V(0,.55f,0)),.18f),M_GLOWG);}
 }
 return r;}

static R figure(v3 p,int cl_,float arm);static float brazier(v3 p,R*r,int blue);
static R lost(v3 p){R r={1e9,0};v3 q=mul(p,1/1.18f);q=rz(q,.05f*sinf(PH)*.5f);q=ry(q,.12f-.3f*atk);R c=figure(V(q.x,q.y,q.z),M_FROSTCLOTH,-.6f);if(c.m==M_SKIN)c.m=M_BONE;U(&r,c.d,c.m);
 // lantern arm
 v3 sh=V(-.42f,1.58f,-.05f),el=V(-.72f,1.3f+.5f*chg,-.35f),hn=V(-.66f,1.35f+1.15f*chg,-.85f);U(&r,smin(cap(q,sh,el,.16f,.17f),cap(q,el,hn,.17f,.19f),.1f),M_FROSTCLOTH);U(&r,sph(sub(q,add(hn,V(0,0,-.16f))),.1f),M_BONE);
 v3 l=sub(q,add(hn,V(0,-.36f,-.2f)));l=rz(l,.12f*sinf(PH));U(&r,cyl(l,.13f,.17f),M_BLUEFIRE);U(&r,cyl(sub(V(l.x,fabsf(l.y),l.z),V(0,.2f,0)),.17f,.03f),M_DARKSTEEL);U(&r,tor(rx(sub(l,V(0,.29f,0)),TAU/4),.08f,.02f),M_DARKSTEEL);
 v3 h=mixv(V(.72f,1.15f,-.75f),V(.1f,1.35f,-1.3f),atk);v3 dr=norm(mixv(V(.25f,1.f,-.25f),V(-.8f,.1f,-.6f),atk));sword(q,h,dr,1.5f,&r,M_ICEBODY);
 r.d*=1.18f;return r;}
static R winter(v3 p){R r={1e9,0};float b=.05f*sinf(PH);v3 q=sub(p,V(0,b*.6f,0));v3 a=ax(q);
 // robe of frost, open chest
 float an=atan2f(q.x,q.z);float t=cl(q.y/1.9f,0,1);float rad=mix(1.35f,.62f,powf(t,.6f))+.07f*sinf(an*11)+.05f*sinf(an*5+PH);
 float d=mx(sqrtf(q.x*q.x+q.z*q.z*1.4f)-rad,mx(-q.y,q.y-1.75f))*.6f;U(&r,d,M_ICEBODY);
 float to=ell(sub(q,V(0,2.25f,.05f)),V(.82f,.62f,.5f));float hole=ell(sub(q,V(0,2.2f,-.45f)),V(.42f,.46f,.55f));U(&r,mx(to,-hole),M_ICEBODY);
 for(int i=0;i<4;i++){float y=1.88f+.22f*i;U(&r,cap(a,V(.0f,y+.02f,-.52f),V(.5f,y+.1f,-.36f),.045f,.06f),M_BONE);}
 U(&r,fire(sub(q,V(0,1.88f,-.2f)),.2f+.1f*chg+.22f*act,.75f+.35f*chg+.9f*act),M_BLUEFIRE);if(act>.03f){for(int i=0;i<4;i++)U(&r,fire(sub(a,V(.6f+.25f*i,3.45f+.3f*(i&1),-.25f)),.09f+.1f*act,.8f*act),M_BLUEFIRE);for(int i=0;i<5;i++){v3 k=sub(a,V(.5f+.62f*i,-1.5f+1.5f*act,-1.2f-.25f*(i%3)));U(&r,cone(rz(k,-.1f-.06f*i),.24f,.0f,1.f+.35f*((i*2)%3)),M_ICE);}}
 // shoulders: ice spikes
 U(&r,ell(sub(a,V(.92f,2.55f,.05f)),V(.42f,.32f,.42f)),M_ICEBODY);for(int i=0;i<4;i++)U(&r,cone(rz(sub(a,V(.72f+.2f*i,2.66f-.05f*i,.05f*(i&1))),.15f+.3f*i),.13f,.0f,.62f-.1f*i),M_ICE);
 // stag skull
 v3 h=sub(q,V(0,3.02f+.03f*sinf(PH),-.28f-.2f*atk));h=rx(h,.18f-.3f*chg+.2f*atk);h=rz(h,.05f*sinf(PH));
 float sk=smin(ell(sub(h,V(0,.05f,.02f)),V(.36f,.34f,.42f)),box(rx(sub(h,V(0,-.2f,-.52f)),.32f),V(.17f-.05f*cl(-h.z-.3f,0,1),.13f,.45f),.08f),.18f);
 sk=mx(sk,-ell(sub(ax(h),V(.21f,.03f,-.28f)),V(.12f,.11f,.18f)));sk=mx(sk,-ell(sub(ax(h),V(.06f,-.32f,-.95f)),V(.04f,.06f,.12f)));U(&r,sk,M_BONE);U(&r,sph(sub(ax(h),V(.2f,.03f,-.2f)),.075f),M_GLOWW);
 v3 j=rx(sub(h,V(0,-.28f,-.1f)),-.12f-atk*.4f-chg*.35f);U(&r,box(sub(j,V(0,-.08f,-.42f)),V(.11f,.05f,.42f),.04f),M_BONE);
 v3 g=ax(h);v3 A0=V(.2f,.3f,.05f),A1=V(.72f,.62f,.2f),A2=V(1.05f,1.12f,.05f),A3=V(.95f,1.62f,-.12f);float an2=mn(mn(cap(g,A0,A1,.09f,.075f),cap(g,A1,A2,.075f,.055f)),cap(g,A2,A3,.055f,.01f));
 an2=mn(an2,cap(g,A1,V(.62f,1.18f,.0f),.055f,.01f));an2=mn(an2,cap(g,A2,V(1.45f,1.42f,-.05f),.05f,.01f));an2=mn(an2,cap(g,V(.45f,.45f,.12f),V(.36f,.85f,-.1f),.05f,.01f));an2=mn(an2,cap(g,V(.9f,.88f,.12f),V(1.32f,.92f,-.1f),.05f,.01f));U(&r,an2,M_BONE);
 // arms with icicle claws
 for(int s=-1;s<=1;s+=2){float K=s>0?atk:atk*.25f;v3 sh=V(s*1.05f,2.4f,0),el=mixv(mixv(V(s*1.6f,1.55f,-.15f),V(s*1.75f,2.5f,-.2f),chg),V(s*1.15f,1.9f,-1.0f),K),hn=mixv(mixv(V(s*1.45f,.95f,-.75f),V(s*1.5f,3.3f,-.5f),chg),V(s*.15f,1.6f,-2.0f),K);
  U(&r,mn(cap(q,sh,el,.17f,.13f),cap(q,el,hn,.14f,.11f)),M_ICEBODY);U(&r,sph(sub(q,el),.17f),M_ICE);v3 fd=norm(sub(hn,el));U(&r,sph(sub(q,hn),.17f),M_ICEBODY);
  for(int i=-1;i<=2;i++){v3 e=add(hn,add(mul(fd,.42f),V(i*.13f-.06f,-.1f-.05f*i*i,-.12f)));U(&r,cap(q,hn,e,.06f,.006f),M_ICE);}}
 return r;}
enum{S_MURK,S_SPIDER,S_KNIGHT,S_WRAITH,S_EYE,S_GOLEM,S_MIMIC,S_CSKULL,S_WYRM,S_LOST,S_WINTER,
 S_CHEST,S_ALTAR,S_FOUNT,S_MERCH,S_CAMP,S_MOUTH,S_BLADES,S_JUN0,S_JUN1,S_JUN2,S_JUN3,S_WALK0,S_WALK1,S_WALK2,S_WALK3,S_STAIRS,S_TITLE,S_RIM,S_TONIC,S_DEATH,S_VICTORY,S_BOOK,S_CAGE,S_GAMBLE,S_MIRROR,S_HERO0,S_HERO1,S_HERO2,S_RESCUE,S_SWISP,S_STAM,S_VAULT,S_KROOM,S_DAWN,S_RELIC0,S_NUM=S_RELIC0+16};
static const char*NAMES[]={"murk","spider","knight","wraith","eye","golem","mimic","cskull","wyrm","lost","winter","chest","altar","fount","merch","camp","mouth","blades","jun0","jun1","jun2","jun3","walk0","walk1","walk2","walk3","stairs","title","rim","tonic","death","victory","book","cage","gamble","mirror","hero0","hero1","hero2","rescue","swisp","stam","vault","kroom","dawn","relic0","relic1","relic2","relic3","relic4","relic5","relic6","relic7","relic8","relic9","relic10","relic11","relic12","relic13","relic14","relic15"};
static const char*CN[]={"idle","attack","strike","flare","guard","charge","die","appear","act","act2","attack2","crit","finish","left","mid","right"};

static R room(v3 p){R r={1e9,0};if(SET==S_SWISP||SET==S_STAM)return r;
 if(SET>=S_RELIC0||SET==S_TONIC||SET==S_DEATH){U(&r,p.y,M_FLOOR);U(&r,5-p.z,M_WALL);return r;}
 if(ZONE==2){
  float n=noise(mul(p,1.3f));U(&r,(p.y+.1f*n)*.9f,M_LAVA);
  float w=(4.2f-p.z+1.1f*n+.35f*noise(mul(p,3.1f)))*.6f;U(&r,w,M_ROCK);v3 a=ax(p);U(&r,(4.9f-a.x+1.2f*n)*.6f,M_ROCK);
  U(&r,(sqrtf((a.x-3.7f)*(a.x-3.7f)+(p.z-1.6f)*(p.z-1.6f))-.45f-.25f*n-.1f*fabsf(p.y-2.2f))*.6f,M_ROCK);
  return r;}
 if(ZONE==3){U(&r,p.y-.12f*noise(V(p.x*.9f,0,p.z*.9f)),M_FLOOR);U(&r,(len(V((p.x+3.2f)*.55f,p.y+1.2f,p.z-7.5f))-2.1f)*.6f,M_ROCK);U(&r,(len(V((p.x-4.5f)*.5f,p.y+1.f,p.z-8.5f))-2.4f)*.6f,M_ROCK);return r;}
 if(ZONE==4){float n=noise(mul(p,1.1f));U(&r,p.y-.02f*n,M_ICEFLOOR);v3 a=ax(p);
  float d=1e9;static const float cx[5]={3.1f,4.3f,2.2f,5.2f,1.0f},cz[5]={1.9f,.6f,3.8f,3.0f,5.2f},ch[5]={3.6f,2.0f,5.0f,4.6f,5.6f},cr[5]={.42f,.36f,.5f,.6f,.55f};
  for(int i=0;i<5;i++){v3 q=sub(a,V(cx[i],0,cz[i]));q=rz(q,-.12f+.07f*i);float t=cl(q.y/ch[i],0,1);v3 h=V(fabsf(q.x),0,fabsf(q.z));float hx=mx(h.x*.866f+h.z*.5f,h.z);d=mn(d,mx(hx-cr[i]*(1-t),-q.y)*.8f);}
  U(&r,d,M_ICE);U(&r,(8.5f-p.z+1.5f*n)*.6f,M_ICE);return r;}
 U(&r,p.y-(ZONE==1?.02f*sinf(p.x*3+sinf(p.z*2.f))*sinf(p.z*5):0),ZONE==1?M_WATER:M_FLOOR);
 v3 a=ax(p);
 float w=4-p.z;float ar=mx(mn(box(sub(p,V(0,.9f,4)),V(1.15f,1.2f,1.8f),.02f),mx(sqrtf(p.x*p.x+(p.y-2.1f)*(p.y-2.1f))-1.15f,fabsf(p.z-4)-1.8f)),-9);
 w=mx(w,-ar);U(&r,w,M_WALL);
 float rim=mx(fabsf(mn(box(sub(V(p.x,p.y,0),V(0,.9f,0)),V(1.15f,1.2f,1),.02f),sqrtf(p.x*p.x+(p.y-2.1f)*(p.y-2.1f))-1.15f))-.12f,fabsf(p.z-3.95f)-.16f);U(&r,rim,M_STONE);
 v3 c=sub(a,V(3.55f,0,2.2f));U(&r,cyl(sub(c,V(0,2.5f,0)),.38f,2.6f),M_STONE);U(&r,box(sub(c,V(0,.2f,0)),V(.55f,.22f,.55f),.05f),M_STONE);
 U(&r,box(sub(c,V(0,3.2f,0)),V(.55f,.18f,.55f),.05f),M_STONE);
 return r;}

static R creature(v3 p){
 switch(SET){case S_MURK:return murk(p);case S_SPIDER:return spider(p);case S_KNIGHT:return knight(p);case S_WRAITH:return wraith(p);case S_EYE:return eye(p);case S_GOLEM:return golem(p);
 case S_MIMIC:return chest(ry(sub(p,V(0,.0f+lun*.5f,0)),.25f*(1-atk)),(CLIP==C_APPEAR?1.0f*ss(.3f,.8f,T):.62f+.1f*sinf(PH)+atk*.55f+chg*.4f),1);
 case S_CSKULL:return cskull(p);case S_LOST:return lost(p);case S_WINTER:return winter(p);default:{R c=wyrm(mul(add(p,V(.1f,-.0f,0)),1/1.45f));c.d*=1.45f;return c;}}}
static float swA;static v3 fbP;static float fbR,shY;
static R map(v3 p){
 R r;
 if(SET<=S_WINTER){
  r=room(p);
  if(!((CLIP==C_DIE||CLIP==C_FINISH)&&T>=.999f)){
   v3 q=sub(p,V(0,0,-lun*1.9f+hurt*.5f));q=rz(q,hurt*.12f);q=rx(q,hurt*.12f);
   if(CLIP==C_APPEAR&&SET!=S_MIMIC)q=sub(q,V(0,0,2.4f*(1-T)));
   float bd=len(sub(q,CO))-CR;
   if(bd>.6f)U(&r,bd,M_VOID);
   else{R c=creature(q);if(dis>0){float n=noise(mul(q,4))*.7f+noise(mul(q,9))*.3f;float e=(dis*1.15f-n)*.22f;if(e>c.d){c.d=e;c.m=M_GLOWO;}else if(e>c.d-.035f)c.m=M_GLOWO;c.d*=.7f;}U(&r,c.d,c.m);}
  }
  if((CLIP==C_STRIKE||CLIP==C_CRIT)&&swA>-9){float a=swA;v3 h=V(.55f*cosf(a)+.2f,.95f+.35f*sinf(a),-3.9f);sword(p,h,norm(V(cosf(a),sinf(a),.75f)),1.7f,&r,M_BLADE);}
  if(CLIP==C_FLARE&&fbR>.01f){float d=sph(sub(p,fbP),fbR);d+=fbR*.22f*sinf(p.x*9/fbR*.3f+PH*2)*sinf(p.y*9/fbR*.3f-PH)*sinf(p.z*3/fbR+PH);U(&r,d*.6f,M_FIRE);}
  if(CLIP==C_GUARD&&shY>-2){v3 q=sub(p,V(-.25f,shY,-3.75f));q=rx(ry(q,.35f),-.1f);float w=.62f*(1-ss(.1f,-.95f,q.y)*.85f);float cu=q.z-.16f*q.x*q.x*2.f;
   float d=mx(fabsf(cu)-.045f,mx(fabsf(q.x)-w,mx(q.y-.55f,-.85f-q.y)));U(&r,d*.75f,M_SHIELD);
   float d2=mx(fabsf(cu)-.075f,mx(fabsf(fabsf(q.x)-w+.03f)-.045f,mx(q.y-.58f,-.85f-q.y)));U(&r,d2*.7f,M_STEEL);U(&r,mx(fabsf(cu)-.075f,mx(fabsf(q.y-.53f)-.05f,fabsf(q.x)-w))*.75f,M_STEEL);
   U(&r,sph(sub(q,V(0,.0f,0)),.15f),M_STEEL);}
  return r;}
 r=room(p);
 switch(SET){
 case S_CHEST:{v3 q=ry(p,.35f);R c=chest(q,act*1.7f,0);U(&r,c.d,c.m);}break;
 case S_ALTAR:{U(&r,box(sub(p,V(0,.55f,0)),V(1.15f,.55f,.5f),.05f),M_STONE);U(&r,box(sub(p,V(0,1.12f,0)),V(1.35f,.1f,.62f),.03f),M_STONE);U(&r,box(sub(p,V(0,1.0f,-.6f)),V(.35f,.6f,.03f),.02f),M_CLOTHR);
   int m;float k=.42f;v3 s=sub(p,V(0,1.62f+act*.45f,-.1f));float d=skullsd(mul(s,1/k),.1f+act*.5f,&m)*k;U(&r,d,m==M_EYER&&act<.05f?M_VOID:m==M_EYER?M_BLUEFIRE:m);
   v3 a=ax(p);for(int i=0;i<2;i++){v3 c=sub(a,V(.75f+.33f*i,1.22f,-.1f+.15f*i));float h=.38f-.14f*i;U(&r,cap(c,V(0,0,0),V(0,h,0),.08f,.07f),M_PAPER);U(&r,fire(sub(c,V(0,h+.03f,0)),.07f+.03f*act,.26f+.25f*act),act>.3f?M_BLUEFIRE:M_FIRE);}
   U(&r,mx(tor(rx(sub(p,V(0,2.3f,.55f)),TAU/4),1.05f,.09f),-9),M_GOLD);}break;
 case S_FOUNT:{v3 q=p;float b=mx(cyl(sub(q,V(0,.4f,0)),1.45f,.42f),-cyl(sub(q,V(0,.7f,0)),1.25f,.42f));U(&r,b,M_STONE);U(&r,cyl(sub(q,V(0,.8f,0)),.22f,.9f),M_STONE);
   U(&r,mx(cyl(sub(q,V(0,1.55f,0)),.72f,.16f),-cyl(sub(q,V(0,1.72f,0)),.6f,.16f)),M_STONE);
   U(&r,cyl(sub(q,V(0,.55f,0)),1.26f,.08f+.01f*sinf(sqrtf(q.x*q.x+q.z*q.z)*16-PH*2)),M_GLOWW);U(&r,cyl(sub(q,V(0,1.6f,0)),.62f,.05f),M_GLOWW);
   float an=atan2f(q.z,q.x);float s=roundf(an/(TAU/6))*(TAU/6);v3 k=ry(q,s);float yy=cl((1.6f-k.y)/1.0f,0,1);float x=k.x-(.7f+.38f*sqrtf(yy));float w=.06f+.025f*sinf(k.y*12+PH*2);
   U(&r,mx(sqrtf(x*x+k.z*k.z)-w,mx(k.y-1.68f,.55f-k.y))*.6f,M_GLOWW);
   U(&r,smin(sph(sub(q,V(0,1.95f,0)),.2f),cap(q,V(0,1.6f,0),V(0,2.3f+.35f*act+.06f*sinf(PH*2),0),.08f,.05f),.15f)*.8f,M_GLOWW);
   if(act>.02f)for(int i=0;i<6;i++){float a=i*TAU/6+act*3;U(&r,sph(sub(q,V(cosf(a)*(1.5f-.4f*act),.5f+fmodf(act*2.4f+i*.4f,2.2f),sinf(a)*(1.2f-.4f*act))),.09f),M_GLOWW);}}break;
 case S_MERCH:{R c=figure(sub(p,V(-.1f,0,.1f)),M_CLOTHG,act);U(&r,c.d,c.m);
   v3 l=sub(p,V(.52f,1.05f+.45f*act+.02f*sinf(PH),-1.08f));l=rz(l,.08f*sinf(PH));U(&r,cyl(l,.13f,.17f),M_GLOWO);U(&r,cyl(sub(V(l.x,fabsf(l.y),l.z),V(0,.2f,0)),.17f,.03f),M_DARKSTEEL);
   U(&r,ell(sub(p,V(-.95f,1.1f,.45f)),V(.62f,.8f,.5f)),M_WOOD);U(&r,cap(p,V(-1.4f,1.95f,.3f),V(-.5f,1.95f,.3f),.13f,.13f),M_CLOTHR);
   U(&r,box(sub(p,V(-1.75f,.32f,-.5f)),V(.62f,.32f,.42f),.04f),M_WOOD);U(&r,box(sub(p,V(-1.75f,.66f,-.5f)),V(.68f,.04f,.48f),.02f),M_CLOTHR);
   for(int i=0;i<3;i++){v3 b=sub(p,V(-2.12f+.36f*i,.86f,-.55f));U(&r,smin(sph(b,.13f),cap(b,V(0,0,0),V(0,.27f,0),.05f,.05f),.06f),i==0?M_RED:i==1?M_GLOWG:M_GLOWP);}
   sword(p,V(1.55f,.35f,.4f),norm(V(.12f,1,.25f)),1.6f,&r,M_BLADE);}break;
 case S_CAMP:case S_RIM:{for(int i=0;i<5;i++){float a=i*TAU/5+.3f;U(&r,cap(p,V(cosf(a)*.62f,.08f,sinf(a)*.62f-.3f),V(-cosf(a)*.08f,.42f,-sinf(a)*.08f-.3f),.1f,.08f),M_WOOD);}
   for(int i=0;i<9;i++){float a=i*TAU/9;U(&r,ell(sub(p,V(cosf(a)*.88f,.08f,sinf(a)*.88f-.3f)),V(.2f,.15f,.18f)),M_STONE);}
   U(&r,fire(sub(p,V(0,.22f,-.3f)),.42f+.2f*act,1.15f+.8f*act),SET==S_RIM&&act>.2f?M_BLUEFIRE:M_FIRE);U(&r,fire(sub(p,V(.28f,.2f,-.4f)),.2f+.1f*act,.75f+.5f*act),M_FIRE);U(&r,fire(sub(p,V(-.3f,.2f,-.35f)),.18f+.1f*act,.65f+.5f*act),M_FIRE);
   if(SET==S_CAMP){U(&r,cap(p,V(-2.7f,.2f,.2f),V(-1.4f,.2f,.5f),.2f,.2f),M_CLOTHR);U(&r,ell(sub(p,V(-2.75f,.45f,.2f)),V(.28f,.18f,.3f)),M_PAPER);
    U(&r,cap(p,V(1.6f,.25f,.6f),V(2.9f,.25f,.2f),.25f,.25f),M_WOOD);sword(p,V(2.0f,.45f,.3f),norm(V(.05f,1,.3f)),1.5f,&r,M_BLADE);
   }else{ // well with crane
    v3 w=sub(p,V(2.35f,0,.9f));float b=mx(cyl(sub(w,V(0,.45f,0)),1.05f,.5f),-cyl(sub(w,V(0,.7f,0)),.8f,.6f));U(&r,b,M_WALL);U(&r,cyl(sub(w,V(0,.5f,0)),.82f,.05f),M_GLOWO);
    U(&r,cap(ax(w),V(.95f,.8f,0),V(.95f,2.4f,0),.08f,.08f),M_WOOD);U(&r,cap(w,V(-1.1f,2.4f,0),V(1.1f,2.4f,0),.1f,.1f),M_WOOD);U(&r,cap(w,V(0,2.4f,0),V(0,1.4f,0),.025f,.025f),M_BONE);U(&r,cyl(sub(w,V(0,1.25f+.02f*sinf(PH),0)),.17f,.17f),M_DARKSTEEL);
    R c=figure(ry(sub(p,V(-2.0f,-.35f,.25f)),-.7f),M_CLOTHB,0);U(&r,c.d,c.m);}}break;
 case S_MOUTH:{v3 q=sub(p,V(0,1.55f,1.2f));float n=.05f*noise(mul(p,4));float d=ell(q,V(1.75f,1.65f,.9f));d=smin(d,cap(ax(q),V(.2f,.55f,-.8f),V(.95f,.8f,-.65f),.2f,.18f),.2f);
   d=smin(d,cap(q,V(0,.4f,-.85f),V(0,-.05f,-1.1f),.15f,.25f),.2f);float op=.32f+.04f*sinf(PH)+(CLIP==C_ACT2?-.24f:.12f)*act;
   d=smin(d,mx(ell(sub(q,V(0,-.72f,-.6f)),V(.95f,.3f+op,.45f)),-9),.12f);d=mx(d,-ell(sub(q,V(0,-.72f,-.95f)),V(.72f,op,.8f)));d=mx(d,-ell(sub(ax(q),V(.6f,.35f,-.95f)),V(.3f,.16f,.35f)));
   U(&r,(d+n)*.8f,M_STONE);U(&r,sph(sub(ax(q),V(.6f,.35f,-.62f)),.15f),CLIP==C_ACT2?M_EYER:act>.2f?M_GLOWG:M_GLOWO);
   float gx=fabsf(q.x)<.62f?q.x-roundf(q.x/.24f)*.24f:9;U(&r,cone(V(gx,-(q.y+.72f-op*.95f+.06f),q.z+.95f),.1f,.03f,.2f),M_BONE);U(&r,cone(V(gx,(q.y+.72f+op*.95f-.06f),q.z+.95f),.1f,.03f,.18f),M_BONE);
   U(&r,ell(sub(q,V(0,-.75f-op*.5f,-.6f)),V(.45f,.1f,.5f)),CLIP==C_ACT?M_GOLD:M_TONGUE);}break;
 case S_BLADES:{for(int i=0;i<3;i++){float z=-1.4f+i*1.6f;float a=.75f*sinf(PH+i*2.1f);v3 q=rz(sub(p,V(0,4.6f,z)),-a);U(&r,cap(q,V(0,0,0),V(0,-3.f,0),.05f,.05f),M_DARKSTEEL);
    float d=mx(mx(sph(sub(q,V(0,-3.0f,0)),.78f),-sph(sub(q,V(0,-2.35f,0)),.72f)),fabsf(q.z)-.06f+.06f*ss(-3.4f,-3.8f,q.y));U(&r,d,M_BLADE);U(&r,sph(sub(q,V(0,-3.1f,0)),.12f),M_GOLD);}
   }break;
 case S_JUN0:case S_JUN1:case S_JUN2:case S_JUN3:{ // room() is replaced: three arches
   r.d=1e9;float w=1.2f-p.z;U(&r,p.y,ZONE==4?M_ICEFLOOR:ZONE==1?M_WATER:M_FLOOR);
   for(int i=-1;i<=1;i++){float x=p.x-i*2.55f;float a=mn(box(V(x,p.y-.8f,p.z-1.9f),V(.72f,1.0f,1.9f),.02f),mx(sqrtf(x*x+(p.y-1.8f)*(p.y-1.8f))-.72f,fabsf(p.z-1.9f)-1.9f));w=mx(w,-a);
     float o=mn(box(V(x,p.y-.8f,0),V(.72f,1.0f,1),.02f),sqrtf(x*x+(p.y-1.8f)*(p.y-1.8f))-.72f);U(&r,mx(fabsf(o)-.1f,fabsf(p.z-1.15f)-.12f),M_STONE);
     int on=(CLIP==C_L&&i==-1)||(CLIP==C_M&&i==0)||(CLIP==C_R&&i==1);
     if(on)U(&r,fire(V(x,p.y-.15f,p.z-1.75f),.3f,1.15f),(ZONE==1||ZONE==4)?M_BLUEFIRE:M_FIRE);
     U(&r,box(V(x,p.y-.08f,p.z-1.75f),V(.34f,.1f,.3f),.04f),M_DARKSTEEL);
     U(&r,sph(V(x,p.y-2.72f,p.z-1.08f),.14f),on?((ZONE==1||ZONE==4)?M_BLUEFIRE:M_GLOWO):M_STONE);}
   U(&r,w,ZONE==4?M_ICE:ZONE==2?M_ROCK:M_WALL);}break;
 case S_WALK0:case S_WALK1:case S_WALK2:case S_WALK3:{r.d=1e9;U(&r,p.y,ZONE==4?M_ICEFLOOR:ZONE==1?M_WATER:ZONE==2?M_LAVA:M_FLOOR);if(ZONE==2)U(&r,box(V(p.x,p.y,0),V(1.0f,.12f,9),.03f),M_FLOOR);
   float hw=1.75f;float w=mn(hw-fabsf(p.x),0);w=hw-fabsf(p.x);float vault=1.75f-sqrtf(p.x*p.x+mx(p.y-1.3f,0)*mx(p.y-1.3f,0));U(&r,mn(w,vault),ZONE==4?M_ICE:ZONE==2?M_ROCK:M_WALL);if(ZONE==4){float zz=p.z-roundf(p.z/.8f)*.8f;v3 k=V(fabsf(p.x)-.62f-.25f*sinf(roundf(p.z/.8f)*2.f*TAU/4),0,zz);float yy=2.75f-p.y;U(&r,mx(sqrtf(k.x*k.x+k.z*k.z)-.11f*(1-cl(yy/.95f,0,1)),yy-.95f)*.8f,M_ICE);}
   float z=p.z-roundf(p.z/3.2f)*3.2f;float o=sqrtf(p.x*p.x+mx(p.y-1.3f,0)*mx(p.y-1.3f,0));U(&r,mx(1.5f-o,fabsf(z)-.22f)*.9f,M_STONE);
   float z2=p.z-1.6f;z2-=roundf(z2/3.2f)*3.2f;v3 t=V(fabsf(p.x)-1.5f,p.y-1.35f,z2);U(&r,cap(t,V(.2f,-.25f,0),V(0,.0f,0),.05f,.07f),M_DARKSTEEL);U(&r,fire(sub(t,V(0,.05f,0)),.11f,.42f),(ZONE==1||ZONE==4)?M_BLUEFIRE:M_FIRE);}break;
 case S_STAIRS:case S_TITLE:{ // looking down the well: rings of masonry with flame at the bottom
   r.d=1e9;float rad=sqrtf(p.x*p.x+p.y*p.y);U(&r,2.6f-rad+.06f*sinf(p.z*4),M_WALL);U(&r,(SET==S_STAIRS?22:11)-p.z,M_ROCK);if(SET==S_STAIRS){float z1=p.z-1.2f;z1-=roundf(z1/2.4f)*2.4f;U(&r,cap(V(fabsf(p.x),p.y,z1),V(2.0f,.1f,0),V(2.35f,-.1f,0),.07f,.07f),M_DARKSTEEL);U(&r,fire(V(fabsf(p.x)-1.98f,p.y-.12f,z1),.17f,.65f),M_FIRE);U(&r,sqrtf((p.x-.35f)*(p.x-.35f)+(p.y-1.05f)*(p.y-1.05f))-.045f,M_BONE);}else{
   float z=p.z-roundf(p.z/2.4f)*2.4f;U(&r,mx(2.35f-rad,fabsf(z)-.16f),M_STONE);
   v3 f=sub(p,V(0,-.95f,6.5f));U(&r,fire(f,.85f,2.7f),M_FIRE);U(&r,fire(sub(f,V(.6f,0,-.2f)),.4f,1.6f),M_FIRE);U(&r,fire(sub(f,V(-.65f,0,-.1f)),.42f,1.5f),M_FIRE);}}break;
 case S_TONIC:{v3 q=sub(p,V(0,1.35f+.5f*act,-1.6f));q=rz(q,-act*1.5f);U(&r,smin(sph(sub(q,V(0,-.15f,0)),.52f),cap(q,V(0,.2f,0),V(0,.75f,0),.17f,.15f),.15f),q.y<.18f?M_RED:M_GLASS);U(&r,tor(sub(q,V(0,.8f,0)),.16f,.05f),M_GLASS);U(&r,tor(sub(q,V(0,.35f,0)),.2f,.04f),M_GOLD);
   if(act<.4f)U(&r,cap(q,V(0,.8f,0),V(0,1.0f,0),.12f,.14f),M_WOOD);
   for(int i=0;i<4;i++){float y=-.1f-i*.18f;U(&r,cap(q,V(.62f,y-.1f,.15f),V(.25f,y,-.5f),.1f,.085f),M_SKIN);}U(&r,cap(q,V(.65f,-.4f,.2f),V(1.6f,-1.3f,.3f),.3f,.36f),M_CLOTHB);
   if(act>.02f)for(int i=0;i<7;i++){float a=i*TAU/7;U(&r,sph(sub(p,V(cosf(a)*1.6f,.4f+fmodf(act*2.6f+i*.37f,2.6f),-1+sinf(a)*.8f)),.07f),M_GLOWG);}}break;
 case S_DEATH:{float t=T;float f=ss(0,.45f,t);float an=f*1.45f;v3 q=sub(p,V(.0f,mix(1.7f,.42f,f*f),-1.3f));q=rz(q,an);
   U(&r,cyl(q,.34f,.42f),t<.75f?M_GLOWO:M_GLASS);U(&r,cyl(sub(V(q.x,fabsf(q.y),q.z),V(0,.46f,0)),.42f,.06f),M_DARKSTEEL);{v3 a=V(fabsf(q.x),q.y,fabsf(q.z));U(&r,cap(a,V(.28f,-.45f,.28f),V(.28f,.45f,.28f),.035f,.035f),M_DARKSTEEL);}
   U(&r,cone(sub(q,V(0,.5f,0)),.36f,.08f,.25f),M_DARKSTEEL);U(&r,tor(rx(sub(q,V(0,.92f,0)),TAU/4),.17f,.035f),M_DARKSTEEL);
   v3 g=sub(p,V(1.6f,.12f,-1.2f));U(&r,cap(g,V(1.7f,.1f,.5f),V(.4f,.05f,.1f),.24f,.16f),M_CLOTHB);for(int i=0;i<4;i++)U(&r,cap(g,V(.35f,.03f,-.05f+.1f*i),V(-.05f-.04f*(i==1),0,-.15f+.14f*i),.07f,.05f),M_SKIN);}break;
 case S_VICTORY:{float f=act;brazier(mul(sub(p,V(0,0,.3f)),1/1.5f),&r,0);r.d*=1;v3 q=mul(sub(p,V(0,0,.3f)),1/1.5f);
   (void)q;U(&r,fire(sub(p,V(0,1.4f,.3f)),.35f+.7f*f,1.2f+2.2f*f),M_FIRE);U(&r,fire(sub(ax(p),V(.45f,1.35f,.3f)),.2f+.45f*f,.7f+1.6f*f),M_FIRE);
   for(int i=0;i<3;i++)U(&r,cyl(sub(p,V(0,.08f+.0f*i,.3f)),1.6f-.35f*i,.1f+.12f*i),M_STONE);}break;
 case S_BOOK:{U(&r,cyl(sub(p,V(0,.1f,0)),.75f,.12f),M_STONE);U(&r,cone(sub(p,V(0,.2f,0)),.32f,.2f,.75f),M_WOOD);v3 q=rx(sub(p,V(0,1.15f,-.05f)),.62f);U(&r,box(q,V(1.05f,.07f,.62f),.03f),M_WOOD);U(&r,box(sub(q,V(0,.1f,-.6f)),V(1.05f,.07f,.05f),.02f),M_GOLD);
   v3 a=ax(q);v3 b=rz(sub(a,V(.0f,.17f,.02f)),-.13f-.05f*sinf(PH)*.3f);U(&r,box(sub(b,V(.46f,0,0)),V(.47f,.07f,.5f),.04f),M_RUNE);U(&r,box(sub(q,V(0,.1f,.02f)),V(1.0f,.035f,.55f),.02f),M_CLOTHR);
   for(int i=0;i<2;i++){v3 c=sub(p,V(i?1.75f:-1.75f,0,.3f));U(&r,cap(c,V(0,0,0),V(0,1.2f,0),.06f,.05f),M_DARKSTEEL);U(&r,cap(c,V(0,1.25f,0),V(0,1.55f,0),.1f,.09f),M_PAPER);U(&r,fire(sub(c,V(0,1.6f,0)),.09f+.05f*act,.32f+.3f*act),act>.3f?M_BLUEFIRE:M_FIRE);}
   for(int i=0;i<5;i++){v3 c=V(-2.9f+.28f*i,.35f+.0f*i,1.9f);U(&r,box(sub(p,c),V(.11f,.42f-.04f*(i%3),.3f),.02f),i%2?M_CLOTHB:M_CLOTHR);U(&r,box(sub(p,V(1.8f+.28f*i,.35f,1.9f)),V(.11f,.42f-.05f*((i+1)%3),.3f),.02f),i%2?M_CLOTHG:M_WOOD);}
   if(act>.05f)for(int i=0;i<5;i++){float an=i*TAU/5+act*4;v3 c=V(cosf(an)*(.5f+.7f*act),1.5f+fmodf(act*1.6f+i*.33f,1.5f),-.3f+sinf(an)*.5f);U(&r,box(rz(ry(sub(p,c),an),an*2),V(.17f,.012f,.22f),.01f)*.8f,M_PAPER);}}break;
 case S_CAGE:{float sw=.09f*sinf(PH)+.25f*act*sinf(PH*2);v3 q=rz(sub(p,V(0,4.6f,.2f)),-sw);U(&r,cap(q,V(0,0,0),V(0,-1.6f,0),.045f,.045f),M_DARKSTEEL);v3 c=sub(q,V(0,-3.0f,0));
   U(&r,cone(sub(c,V(0,.75f,0)),.85f,.08f,.6f),M_DARKSTEEL);U(&r,cyl(sub(c,V(0,-.85f,0)),.85f,.07f),M_DARKSTEEL);U(&r,tor(sub(c,V(0,0,0)),.8f,.035f),M_GOLD);
   float an=atan2f(c.z,c.x);float s=roundf(an/(TAU/12))*(TAU/12);v3 k=ry(c,s);int open=act>.25f&&s<-.9f&&s>-2.2f;if(!open)U(&r,cap(k,V(.8f,-.85f,0),V(.8f,.75f,0),.035f,.035f)*.9f,M_STEEL);
   v3 w=mixv(V(.12f*sinf(PH),-.1f+.12f*cosf(PH),0),V(1.5f,1.1f,-2.2f),act);w=add(w,V(0,-3.0f,0));v3 g=sub(q,w);U(&r,sph(g,.2f),M_GLOWG);U(&r,fire(add(g,V(0,.05f,0)),.24f,.75f),M_BLUEFIRE);U(&r,sph(sub(ax(g),V(.08f,.03f,-.19f)),.04f),M_VOID);}break;
 case S_GAMBLE:{R c=figure(sub(p,V(0,.1f,1.0f)),M_CLOTHR,.35f+.5f*act);U(&r,c.d,c.m);int m;float k=.36f;float d=skullsd(mul(sub(p,V(0,2.1f,.82f)),1/k),.12f+.35f*act+.05f*sinf(PH),&m)*k;U(&r,d,m==M_EYER?M_GLOWO:m);
   U(&r,box(sub(p,V(0,.95f,-.45f)),V(1.75f,.07f,.68f),.03f),M_WOOD);U(&r,box(sub(p,V(0,1.025f,-.45f)),V(1.5f,.02f,.52f),.01f),M_CLOTHG);U(&r,box(sub(ax(p),V(1.5f,.45f,-.45f)),V(.09f,.45f,.45f),.02f),M_WOOD);
   for(int i=0;i<2;i++){float h=act>0?fabsf(sinf(act*TAU*.75f+i))*(1-.2f*i)*.9f*(act<.97f):0;v3 dq=sub(p,V(-.28f+.55f*i,1.21f+h,-.62f));dq=ry(rx(dq,act*9+i),.5f+i+act*7);U(&r,box(dq,V(.16f,.16f,.16f),.045f),M_BONE);v3 e=V(fabsf(dq.x),fabsf(dq.y),fabsf(dq.z));U(&r,mn(sph(sub(e,V(0,.17f,0)),.045f),mn(sph(sub(e,V(.07f,.07f,.17f)),.035f),sph(sub(e,V(.17f,.07f,.07f)),.035f))),M_VOID);}
   for(int i=0;i<4;i++)U(&r,cyl(sub(p,V(1.05f+.2f*(i&1),1.08f+.05f*i,-.35f-.15f*(i>>1))),.13f,.045f),M_GOLD);U(&r,cone(sub(p,V(-1.1f,1.04f,-.45f)),.2f,.15f,.38f),M_DARKSTEEL);
   U(&r,cap(p,V(0,3.9f,-.2f),V(0,3.2f,-.2f),.03f,.03f),M_DARKSTEEL);}break;
 case S_MIRROR:{v3 q=sub(p,V(0,1.75f,.6f));float k0=(len(V(q.x/1.05f,q.y/1.7f,0))-1)*1.05f;U(&r,sqrtf(k0*k0+q.z*q.z)*.8f-.13f,M_GOLD);U(&r,mx(k0,fabsf(q.z-1.7f)-.04f)*.8f,M_MIRROR);U(&r,mx(fabsf(k0+.02f)-.05f,mx(-q.z,q.z-1.7f))*.7f,M_VOID);
   U(&r,mn(sph(sub(p,V(0,3.6f,.5f)),.22f),box(sub(p,V(0,.1f,.6f)),V(.8f,.13f,.4f),.04f)),M_GOLD);
   R c=figure(sub(p,V(0,.12f,1.45f-1.75f*act)),M_CLOTHB,act);if(c.m==M_GLOWW)c.m=M_EYER;U(&r,c.d,c.m);}break;
 case S_HERO0:case S_HERO1:case S_HERO2:{int h=SET-S_HERO0;v3 q=mul(sub(p,V(-.1f,0,-.4f)),1/1.22f);v3 fq=q;if(h==1){fq.x/=1.18f;fq.z/=1.1f;}R c=figure(fq,h==0?M_CLOTHB:h==1?M_CLOTHG:M_CLOTHR,.3f+.06f*sinf(PH));U(&r,c.d*1.1f,c.m);
   if(h==0){U(&r,cap(q,V(.62f,.1f,-1.2f),V(.62f,2.5f,-1.2f),.045f,.04f)*1.2f,M_WOOD);v3 l=rz(sub(q,V(.62f,2.45f,-1.3f)),.1f*sinf(PH));U(&r,cyl(sub(l,V(0,-.2f,0)),.14f,.18f)*1.2f,M_GLOWO);U(&r,cyl(sub(V(l.x,fabsf(l.y+.2f),l.z),V(0,.2f,0)),.18f,.03f)*1.2f,M_DARKSTEEL);sword(q,V(-.72f,1.3f,-.35f),norm(V(-.12f,-1,-.12f)),1.25f,&r,M_BLADE);}
   if(h==1){U(&r,cap(q,V(.75f,.55f,-1.25f),V(.75f,2.3f,-1.2f),.05f,.05f)*1.1f,M_WOOD);v3 b=sub(q,V(.75f,.35f,-1.25f));U(&r,mx(box(b,V(.25f,.34f,.04f),.03f),-b.y-.34f+fabsf(b.x)*.8f)*1.f,M_STEEL);U(&r,cap(q,V(.58f,2.32f,-1.2f),V(.92f,2.32f,-1.2f),.06f,.06f),M_WOOD);U(&r,cyl(sub(q,V(0,2.33f,-.02f)),.62f,.04f),M_DARKSTEEL);U(&r,cyl(sub(q,V(0,2.52f,-.0f)),.33f,.2f),M_DARKSTEEL);}
   if(h==2){for(int i=0;i<5;i++){float a=-1.1f+i*.55f;v3 b=sub(q,V(sinf(a)*.36f,2.42f+.06f*cosf(a),-.05f-cosf(a)*.22f));U(&r,cap(b,V(0,0,0),V(0,.2f,0),.05f,.045f),M_PAPER);U(&r,fire(sub(b,V(0,.24f,0)),.075f,.26f),M_FIRE);}U(&r,fire(sub(q,V(.62f,1.52f,-1.25f)),.2f,.7f),M_FIRE);U(&r,cap(q,V(-.7f,.1f,-.4f),V(-.7f,2.0f,-.4f),.05f,.05f),M_GOLD);U(&r,sph(sub(q,V(-.7f,2.1f,-.4f)),.13f),M_GLOWO);}
   for(int i=0;i<5;i++){float a=i*TAU/5+.3f;U(&r,cap(p,V(2.6f+cosf(a)*.5f,.08f,sinf(a)*.5f+.9f),V(2.6f-cosf(a)*.08f,.36f,-sinf(a)*.08f+.9f),.09f,.07f),M_WOOD);}U(&r,fire(sub(p,V(2.6f,.2f,.9f)),.36f,1.05f),M_FIRE);}break;
 case S_RESCUE:{v3 q=mul(sub(p,V(0,0,.2f)),1/1.12f);R c=figure(q,M_CLOTHB,.1f+.75f*act);U(&r,c.d*1.1f,c.m);
   v3 l=sub(q,V(.62f,1.12f+.42f*act,-1.12f));U(&r,cyl(l,.13f,.17f),act>.45f?M_GLOWO:M_GLASS);U(&r,cyl(sub(V(l.x,fabsf(l.y),l.z),V(0,.2f,0)),.17f,.03f),M_DARKSTEEL);
   for(int i=0;i<11;i++){float an=i*TAU/11+.2f,h=1.0f+.75f*h1(i*3.f),R0=.78f+.12f*h1(i*7.f);float out=act*(.5f+1.3f*h1(i*5.f));v3 k=sub(p,V(sinf(an)*(R0+out),-act*act*(.35f+.5f*h1(i*2.f)),-cosf(an)*(R0+out*.6f)+.2f));k=ry(k,-an);k=rx(k,-.12f+act*(.7f+h1(i*9.f)));float t=cl(k.y/h,0,1);v3 g=V(fabsf(k.x),0,fabsf(k.z));float hx=mx(g.x*.866f+g.z*.5f,g.z);U(&r,mx(hx-.3f*(1-t*.75f),mx(-k.y-.3f,k.y-h))*.8f,M_ICE);}
   for(int i=0;i<7;i++){float x=-2.6f+.87f*i;U(&r,cone(sub(p,V(x+(i==3?.35f:0),0,1.7f+.4f*(i&1))),.28f,0,.7f+.5f*h1(i*4.f)),M_ICE);}}break;
 case S_SWISP:{v3 g=sub(p,V(.05f*sinf(PH),-.05f*cosf(PH),0));U(&r,sph(g,.42f),M_GLOWG);U(&r,fire(add(g,V(0,.12f,0)),.46f,1.45f),M_BLUEFIRE);U(&r,sph(sub(ax(g),V(.17f,.05f,-.42f)),.1f),M_VOID);}break;
 case S_STAM:{R c=figure(ry(sub(p,V(0,.02f*sinf(PH),0)),.5f),M_CLOTHB,.2f);U(&r,c.d,c.m);v3 q=ry(sub(p,V(0,0,0)),.5f);v3 l=sub(q,V(-.6f,1.2f+.04f*sinf(PH),-.75f));U(&r,cyl(l,.2f,.24f),M_GLOWO);
   float k=CLIP==C_ACT?ss(0,1,T):0;v3 d=norm(mixv(V(.35f,1.f,-.1f),V(.9f,-.25f,-.5f),k));sword(q,V(.62f,1.55f-.2f*k,-.95f),d,1.45f,&r,M_BLADE);}break;
 case S_VAULT:{v3 a=ax(p);float n=noise(mul(p,6))*.12f+noise(mul(p,15))*.05f;float h=1.05f*expf(-((a.x-2.9f)*(a.x-2.9f)*.9f+(p.z-1.3f)*(p.z-1.3f)*.6f))+.32f*expf(-((p.x)*(p.x)*.12f+(p.z-1.2f)*(p.z-1.2f)*.5f));U(&r,(p.y-h-n*mn(1,h*4)+.03f)*.55f,h>.05f?M_GOLD:M_FLOOR);
   for(int i=-1;i<=1;i++){v3 q=sub(p,V(i*1.25f,0,-.35f-.25f*(i==0)));U(&r,cyl(sub(q,V(0,.42f,0)),.3f,.42f),M_STONE);U(&r,box(sub(q,V(0,.88f,0)),V(.38f,.07f,.38f),.03f),M_GOLD);v3 g=ry(sub(q,V(0,1.32f+.05f*sinf(PH+i*2)+.35f*act,0)),PH+i);v3 e=V(fabsf(g.x),fabsf(g.y),fabsf(g.z));U(&r,(e.x*1.1f+e.y*.75f+e.z*1.1f-.25f)*.6f,i<0?M_RED:i?M_GLOWG:M_GLOWP);}
   sword(p,V(-2.5f,1.0f,1.f),norm(V(-.25f,-.9f,.1f)),1.2f,&r,M_BLADE);U(&r,mx(cyl(sub(p,V(2.35f,1.2f,.9f)),.26f,.2f),-cyl(sub(p,V(2.35f,1.35f,.9f)),.2f,.2f)),M_GOLD);}break;
 case S_KROOM:{U(&r,box(sub(p,V(-1.75f,.32f,.7f)),V(1.05f,.3f,.62f),.05f),M_WOOD);U(&r,box(sub(p,V(-1.65f,.68f,.7f)),V(.95f,.13f,.58f),.09f),M_QUILT);U(&r,box(sub(p,V(-2.6f,.84f,.7f)),V(.24f,.13f,.42f),.1f),M_PAPER);U(&r,box(sub(p,V(-2.95f,.75f,.7f)),V(.07f,.72f,.66f),.04f),M_WOOD);
   U(&r,box(sub(p,V(1.55f,.9f,.55f)),V(.95f,.06f,.5f),.03f),M_WOOD);U(&r,box(sub(ax(sub(p,V(1.55f,0,0))),V(.82f,.45f,.55f)),V(.07f,.45f,.4f),.02f),M_WOOD);
   U(&r,cap(p,V(1.1f,.98f,.45f),V(1.1f,1.25f,.45f),.08f,.07f),M_PAPER);U(&r,fire(sub(p,V(1.1f,1.29f,.45f)),.09f+.05f*act,.34f+.3f*act),M_FIRE);U(&r,box(ry(sub(p,V(1.75f,1.0f,.45f)),.3f),V(.26f,.04f,.2f),.01f),M_PAPER);U(&r,cap(p,V(2.2f,.98f,.6f),V(2.28f,1.4f,.62f),.05f,.015f),M_BONE);
   v3 q=sub(p,V(0,2.05f,3.7f));U(&r,mx(box(q,V(.95f,1.05f,.1f),.03f),-box(q,V(.78f,.88f,.5f),.02f)),M_GOLD);U(&r,box(sub(q,V(0,0,.08f)),V(.8f,.9f,.04f),.01f),M_MIRROR);
   for(int i=0;i<2;i++){float k=i?.42f:.3f;R c=figure(mul(sub(q,V(i?.28f:-.38f,-.86f,-.02f)),1/(k*1.65f)),i?M_CLOTHB:M_CLOTHR,0);U(&r,c.d*k*1.65f,c.m);}
   for(int i=0;i<3;i++)U(&r,box(sub(p,V(2.75f,1.7f+.0f*i,1.1f+.32f*i)),V(.3f,.3f-.05f*i,.12f),.02f),i&1?M_CLOTHG:M_CLOTHR);}break;
 case S_DAWN:{v3 w=sub(p,V(1.75f,0,.9f));float b=mx(cyl(sub(w,V(0,.45f,0)),1.05f,.5f),-cyl(sub(w,V(0,.7f,0)),.8f,.6f));U(&r,b,M_WALL);U(&r,cyl(sub(w,V(0,.5f,0)),.82f,.05f),M_GLOWO);U(&r,fire(sub(w,V(0,.5f,0)),.4f*act+.1f,1.4f*act+.2f),M_FIRE);
    U(&r,cap(ax(w),V(.95f,.8f,0),V(.95f,2.4f,0),.08f,.08f),M_WOOD);U(&r,cap(w,V(-1.1f,2.4f,0),V(1.1f,2.4f,0),.1f,.1f),M_WOOD);
    R c=figure(ry(sub(p,V(-1.55f,-.1f,.0f)),-2.5f),M_CLOTHB,.2f*act);U(&r,c.d,c.m);c=figure(ry(sub(p,V(-.45f,-.1f,.25f)),2.7f),M_CLOTHR,.1f);U(&r,c.d,c.m);
    for(int i=0;i<14;i++){float x=h1(i*3.f)*7-3.6f,z=-1.9f+h1(i*7.f)*2.2f;float g=act*(.12f+.16f*h1(i*5.f));if(g>.01f){U(&r,cap(p,V(x,0,z),V(x+.03f,g,z),.015f,.012f),M_CLOTHG);U(&r,sph(sub(p,V(x+.03f,g+.04f,z)),.055f),i%3?M_PAPER:M_RED);}}}break;
 default:{R c=relic(p);U(&r,c.d,c.m);U(&r,cyl(sub(p,V(0,.0f,-1.2f)),.75f,.35f),M_STONE);U(&r,cyl(sub(p,V(0,.36f,-1.2f)),.9f,.07f),M_STONE);}
 }
 return r;}

typedef struct{v3 a,e;float s;float rimk;}MT;
static float brick(float u,float v,float bw,float bh,float*id){float row=floorf(v/bh);u+=.5f*bw*(((int)row)&1);float c=floorf(u/bw);float fu=u/bw-c,fv=v/bh-row;*id=h1(row*17.3f+c*5.1f+3);
 float m=mn(mn(fu,1-fu)*bw,mn(fv,1-fv)*bh);return ss(.0f,.055f,m);}
static MT material(int m,v3 p,v3 n,v3 vd){MT t={{.5,.5,.5},{0,0,0},0,0};float f=cl(-dot(n,vd),0,1);
 static const v3 stoneA[3]={{.42f,.42f,.56f},{.3f,.5f,.46f},{.5f,.3f,.27f}};
 v3 sa=stoneA[ZONE>2?0:ZONE];
 switch(m){
 case M_WALL:{float id,b;float u=fabsf(n.x)>.7f?p.z:p.x,v=p.y;if(SET==S_WALK0||SET==S_WALK1){u=p.z;v=(p.y>1.3f)?1.3f+1.75f*atan2f(p.y-1.3f,fabsf(p.x)):p.y;}
   if(SET==S_TITLE||SET==S_STAIRS){u=atan2f(p.y,p.x)*2.6f*1.0f;v=p.z;}
   {int wl=SET==S_TITLE||SET==S_STAIRS;if(wl){v-=floorf(v/2.4f)*2.4f;}if(SET==S_WALK0||SET==S_WALK1)u-=floorf(u/3.2f)*3.2f;b=brick(u,v,wl?1.021f:SET>=S_WALK0&&SET<=S_WALK3?1.0667f:.95f,wl?.6f:.48f,&id);}t.a=mul(sa,(.55f+.5f*id)*(.3f+.7f*b));}break;
 case M_FLOOR:{float id;if(SET>=S_WALK0&&SET<=S_WALK3)p.z-=floorf(p.z/3.2f)*3.2f;float b=brick(p.x,p.z,1.1f,.8f,&id);if(SET==S_WALK2)b=brick(p.x,p.z,1,.8f,&id);t.a=mul(sa,(.6f+.45f*id)*(.35f+.65f*b));if(ZONE==3)t.a=mul(SET==S_DAWN?mixv(V(.55f,.6f,.72f),V(.22f,.5f,.16f),act*ss(.2f,.6f,noise(mul(p,1.7f))+.25f*act)):V(.25f,.36f,.3f),.7f+.5f*noise(mul(p,2)));}break;
 case M_ROCK:if(ZONE==3){t.a=V(.10f,.12f,.24f);break;}t.a=mul(V(.42f,.24f,.24f),.6f+.7f*noise(mul(p,2.5f)));t.e=V(.10f*mx(0,1.2f-p.y),.02f*mx(0,1.2f-p.y),0);break;
 case M_WATER:{float w=sinf(p.x*2.2f+sinf(p.z*3)*1.2f)*sinf(p.z*5+sinf(p.x*1.3f));t.a=V(.08f,.28f,.27f);t.s=.7f;t.e=mul(V(.05f,.4f,.36f),ss(.55f,.95f,w)*.5f*cl(1.3f-fabsf(p.x)*.22f,0,1));}break;
 case M_LAVA:{float c=fabsf(noise(mul(p,1.5f))-.5f)*2+.35f*fabsf(noise(mul(p,3.3f))-.5f);float g=ss(.26f,.03f,c);t.a=V(.22f,.13f,.14f);t.e=add(mul(V(1.5f,.42f,.05f),g),mul(V(1.f,.8f,.2f),g*g*g));if(SET>=S_RELIC0){t.a=V(.5f,.08f,.04f);t.e=mul(t.e,1.2f);t.rimk=.7f;}}break;
 case M_FIRE:t.a=V(0,0,0);t.e=f>.72f?V(3.2f,2.9f,1.3f):f>.42f?V(3.f,1.55f,.22f):V(1.9f,.45f,.06f);break;
 case M_BLUEFIRE:t.a=V(0,0,0);t.e=f>.7f?V(2.2f,3.2f,3.2f):f>.4f?V(.3f,1.9f,2.6f):V(.1f,.6f,1.7f);break;
 case M_SLIME:t.a=V(.1f,.46f,.1f);t.s=1.1f;t.rimk=1.5f;t.e=mul(V(.12f,.5f,.05f),powf(1-f,1.5f)*.8f+.12f+chg*.3f);break;
 case M_BONE:t.a=V(.9f,.84f,.66f);t.s=.15f;t.rimk=.5f;break;
 case M_EYER:t.e=V(3.f,.3f,.1f);if(f>.8f)t.e=V(3,1.7f,.7f);break;
 case M_CHITIN:t.a=V(.3f,.2f,.36f);t.s=.9f;t.rimk=1.4f;if(p.z>.5f&&fabsf(p.x)<.25f&&p.y>1.5f)t.a=V(.8f,.16f,.1f);break;
 case M_STEEL:t.a=V(.6f,.64f,.74f);t.s=1.1f;t.rimk=.9f;break;
 case M_DARKSTEEL:t.a=V(.24f,.25f,.32f);t.s=.8f;t.rimk=.8f;break;
 case M_CLOTHR:t.a=V(.72f,.12f,.12f);t.rimk=.5f;break;
 case M_CLOTHB:t.a=V(.2f,.24f,.46f);t.rimk=1.3f;break;
 case M_CLOTHG:t.a=V(.24f,.46f,.28f);t.rimk=.9f;break;
 case M_VOID:t.a=V(.02f,.02f,.03f);break;
 case M_FLESH:t.a=V(.66f,.27f,.42f);t.s=.7f;t.rimk=1.f;break;
 case M_IRIS:{v3 q=sub(p,V(0,1.65f+.1f*sinf(PH),-lun*1.9f+hurt*.5f));v3 g=norm(ry(rx(q,.08f*cosf(PH)),.1f*sinf(PH)));float a=sqrtf(g.x*g.x+g.y*g.y);if(g.z>0)a=2;t.s=1.4f;
   if(a<.15f+.05f*atk||(fabsf(g.x)<.055f&&a<.36f))t.a=V(.02f,.0f,.03f);else if(a<.42f){float k=.7f+.4f*sinf(atan2f(g.y,g.x)*12);t.a=mul(V(.95f,.75f,.1f),k);t.e=mul(V(1.f,.5f,.05f),.35f*k+chg+atk);}else if(a<.47f)t.a=V(.35f,.12f,.1f);
   else{float vn=fabsf(sinf(atan2f(g.y,g.x)*6+3*noise(mul(g,5))));t.a=vn<.16f?V(.85f,.25f,.25f):V(.9f,.86f,.82f);}}break;
 case M_STONE:{float k=.65f+.5f*noise(mul(p,3));t.a=mul(add(sa,V(.12f,.12f,.1f)),k);t.rimk=SET==S_GOLEM?.9f:.25f;if(SET==S_GOLEM&&!(fabsf(p.x)>2.7f&&p.z>1.2f)){v3 q=V(p.x,p.y,p.z+lun*1.9f);float c=fabsf(noise(mul(q,2.1f))-.5f);t.a=mul(V(.5f,.56f,.5f),k);t.e=mul(V(1.6f,.55f,.06f),ss(.03f,.0f,c)*(.6f+chg+atk*.5f));}}break;
 case M_GLOWO:t.e=f>.6f?V(3,2.1f,.7f):V(2.4f,.9f,.12f);break;
 case M_WOOD:{float g=.75f+.35f*sinf(p.y*22+3*noise(mul(p,4)));t.a=mul(V(.55f,.3f,.13f),g);t.rimk=.4f;}break;
 case M_GOLD:t.a=V(.95f,.66f,.16f);t.s=1.2f;t.rimk=.6f;break;
 case M_TONGUE:t.a=V(.8f,.15f,.25f);t.s=.9f;t.rimk=.5f;break;
 case M_SCALE:{float k=.65f+.5f*fabsf(sinf(p.x*7+p.y*2.5f)*sinf(p.y*7-p.z*2));t.a=mul(V(.16f,.42f,.5f),k);t.s=.6f;t.rimk=1.5f;}break;
 case M_GLOWG:t.e=f>.6f?V(1.6f,3,1.2f):V(.3f,1.9f,.35f);break;
 case M_GLOWP:t.e=f>.6f?V(3,1.6f,3):V(1.9f,.35f,1.7f);break;
 case M_BLADE:t.a=V(.78f,.84f,.95f);t.s=1.6f;t.rimk=.9f;break;
 case M_SHIELD:t.a=V(.2f,.3f,.62f);{v3 q=p;if(fabsf(q.x+.25f)<.06f)t.a=V(.95f,.75f,.25f);}t.s=.5f;t.rimk=.5f;break;
 case M_GLASS:t.a=V(.4f,.55f,.62f);t.s=1.6f;t.rimk=1.5f;break;
 case M_RED:t.a=V(.85f,.08f,.1f);t.e=V(.35f,.02f,.03f);t.s=1.6f;t.rimk=1.2f;break;
 case M_GLOWW:t.a=V(.2f,.5f,.6f);t.s=1;t.e=add(V(.1f,.55f,.75f),mul(V(.6f,1.6f,1.5f),act*.8f));t.rimk=1.3f;break;
 case M_RUNE:{t.a=V(.86f,.76f,.55f);float x=fabsf(p.x);float l=sinf(p.z*34);float on=(l>.35f&&x>.14f&&x<.82f&&sinf(x*41+floorf(p.z*5.4f)*5)>-.35f)?1:0;t.a=mul(t.a,1-.55f*on);t.e=mul(V(.4f,1.3f,1.6f),on*(.35f+1.3f*act));}break;
 case M_MIRROR:t.a=V(.05f,.08f,.16f);t.e=V(.03f,.10f+.1f*act,.22f+.15f*act);t.rimk=.5f;break;
 case M_ICE:{float f2=powf(1-f,1.6f);float c=fabsf(noise(mul(p,2.3f))-.5f);t.a=V(.3f,.5f,.72f);t.s=1.3f;t.rimk=1.3f;t.e=add(mul(V(.12f,.35f,.6f),f2*.6f),mul(V(.5f,.8f,1.f),ss(.03f,0,c)*.35f));}break;
 case M_ICEFLOOR:{if(SET==S_WALK3)p.z-=floorf(p.z/3.2f)*3.2f;float c=fabsf(noise(V(p.x*1.3f,0,p.z*1.3f))-.5f);t.a=mul(V(.24f,.38f,.56f),.7f+.5f*noise(mul(p,2.f)));t.s=1.f;t.e=mul(V(.35f,.7f,1.f),ss(.035f,0,c)*.4f);}break;
 case M_ICEBODY:{float k=.7f+.45f*noise(mul(p,3.4f));t.a=mul(V(.5f,.66f,.86f),k);t.s=1.1f;t.rimk=1.5f;t.e=mul(V(.05f,.14f,.28f),chg+.3f);}break;
 case M_FROSTCLOTH:{float k=ss(.45f,.75f,noise(mul(p,3.f))+.25f*n.y);t.a=mixv(V(.13f,.2f,.36f),V(.7f,.82f,.95f),k);t.rimk=1.2f;}break;
 case M_QUILT:{int c=((int)floorf(p.x*3.3f+50)+(int)floorf(p.z*3.3f+50))&3;t.a=c==0?V(.75f,.2f,.18f):c==1?V(.25f,.35f,.6f):c==2?V(.8f,.65f,.35f):V(.3f,.5f,.32f);t.rimk=.3f;}break;
 case M_SKIN:t.a=V(.82f,.56f,.42f);t.rimk=.4f;break;
 case M_PAPER:t.a=V(.86f,.76f,.55f);t.rimk=.5f;break;
 }return t;}
static v3 normal(v3 p){float e=.004f;v3 a=V(e,-e,-e),b=V(-e,-e,e),c=V(-e,e,-e),d=V(e,e,e);
 return norm(add(add(mul(a,map(add(p,a)).d),mul(b,map(add(p,b)).d)),add(mul(c,map(add(p,c)).d),mul(d,map(add(p,d)).d))));}
static float shadow(v3 p,v3 l,float D){float t=.06f,r=1;for(int i=0;i<26&&t<D;i++){float d=map(add(p,mul(l,t))).d;r=mn(r,9*d/t);if(r<.02f)return 0;t+=cl(d,.05f,.5f);}return cl(r,0,1);}
typedef struct{v3 p,c;float k;}LT;static LT L[4];static int nL;static v3 rimC,amb,fogC;static float fogK,darkBg;
static v3 trace(v3 ro,v3 rd,v3*glow){float t=.3f;R r={0,0};int i;float tm=26;
 for(i=0;i<130;i++){r=map(add(ro,mul(rd,t)));if(r.d<.0022f*t)break;t+=r.d*.9f;if(t>tm)break;}
 *glow=V(0,0,0);
 if(t>tm){if(SET==S_DAWN){v3 d=norm(rd);float y=d.y;v3 nt=mixv(V(.05f,.06f,.2f),V(.16f,.1f,.3f),ss(.25f,-.05f,y));v3 dy=mixv(V(.25f,.4f,.75f),V(1.3f,.55f,.35f),ss(.3f,-.02f,y));v3 c=mixv(nt,dy,act);float m=len(sub(d,norm(V(-.12f,-.16f+.27f*act,1))));if(m<.1f)c=V(3.f,2.3f,1.1f);else c=add(c,mul(V(1.2f,.6f,.2f),act*expf(-m*5.f)));return c;}if(ZONE==4&&SET<=S_WINTER){v3 d=norm(rd);float a=sinf(d.x*7+2*sinf(d.x*3))*.5f+.5f;return add(fogC,mul(V(.05f,.35f,.3f),ss(.02f,.14f,d.y)*(1-ss(.16f,.34f,d.y))*a));}if(ZONE==3){v3 m=sub(norm(rd),norm(V(-.42f,.2f,1)));float d=len(m);v3 c=mixv(V(.05f,.06f,.2f),V(.16f,.1f,.3f),ss(.25f,-.05f,rd.y));if(d<.075f){c=V(2.f,1.9f,1.5f);if(noise(mul(m,40))>.6f)c=V(1.4f,1.35f,1.1f);}else{float sx=floorf(rd.x*90),sy=floorf(rd.y*90);if(rd.y>0&&h1(sx*7.7f+sy*113.f)>.988f)c=V(1.1f,1.1f,1.2f);}return c;}return fogC;}
 v3 p=add(ro,mul(rd,t));v3 n=normal(p);MT m=material(r.m,p,n,rd);
 if(m.e.x+m.e.y>2.2f){*glow=m.e;return m.e;}
 float ao=0,sc=1;for(int k=1;k<=4;k++){float h=.09f*k;ao+=(h-map(add(p,mul(n,h))).d)*sc;sc*=.7f;}ao=cl(1-1.9f*ao,.15f,1);
 v3 c=had(m.a,mul(amb,ao*(.7f+.3f*n.y)));
 for(int k=0;k<nL;k++){v3 d=sub(L[k].p,p);float D=len(d);d=mul(d,1/D);float nd=dot(n,d);if(nd<=0)continue;float at=L[k].k/(1+.12f*D*D);if(at*nd<.01f)continue;float s=r.m!=M_SHIELD&&(k==0||L[k].k>2.5f)?shadow(p,d,D-.7f):1;
  v3 h=norm(sub(d,rd));float sp=m.s*powf(mx(dot(n,h),0),28)*1.3f;c=add(c,mul(had(add(m.a,V(sp,sp,sp)),L[k].c),at*nd*s));}
 float fr=powf(1-cl(-dot(n,rd),0,1),2.4f)*m.rimk;fr*=.35f+.65f*cl(n.x*.5f+n.y*.6f+.4f,0,1);c=add(c,mul(rimC,fr*ao*1.4f));
 c=add(c,m.e);*glow=mul(m.e,.6f);
 int bg=((SET<=S_WINTER||SET==S_JUN3||SET==S_WALK3)&&((r.m==M_ICE&&p.z>.55f)||r.m==M_ICEFLOOR)||r.m==M_WALL||r.m==M_FLOOR||r.m==M_ROCK||r.m==M_WATER||r.m==M_LAVA||r.m==M_STONE&&(SET!=S_GOLEM||fabsf(p.x)>2.7f&&p.z>1.2f));
 float fog=expf(-fogK*mx(t-3,0));c=add(mul(c,fog),mul(fogC,1-fog));if(bg)c=mul(c,SET<=S_WINTER?darkBg*(1-.88f*dim):SET>=S_BOOK&&SET<=S_MIRROR?.42f:(SET==S_VAULT||SET==S_KROOM||SET==S_RESCUE)?.45f:SET==S_DAWN?.95f:SET>=S_HERO0&&SET<S_RELIC0?.7f:SET>=S_RELIC0?.4f:SET<=S_BLADES?.5f:SET==S_TITLE?.8f:SET>=S_JUN0&&SET<=S_STAIRS?.62f:.7f);
 if(!bg&&SET<=S_WINTER&&CLIP==C_APPEAR&&SET!=S_MIMIC){float k=.04f+.96f*ss(.25f,.95f,T);c=add(mul(sub(c,m.e),k),m.e);}
 return c;}

static float env(float a,float b,float c,float d,float t){return ss(a,b,t)*(1-ss(c,d,t));}
static void setup(int nf,int f){
 int loop=(CLIP==C_IDLE||CLIP>=C_L);T=loop?(float)f/nf:(nf>1?(float)(f+1)/nf:1);if(CLIP==C_DIE||CLIP==C_APPEAR)T=(float)(f+1)/nf;
 PH=loop?TAU*T:TAU*T;lun=hurt=chg=dis=atk=act=0;fbR=0;swA=-10;shY=-3;lights=1;
 static const int z[]={0,0,0,1,1,1,0,2,2,4,4, 0,0,1,0,2,1,0, 0,1,2,4,0,1,2,4,0,2,3,0,0,2,0,1,0,1,3,3,3,1,0,0,0,0,3};ZONE=SET<S_RELIC0?z[SET]:0;
 rel=SET-S_RELIC0;
 camP=V(0,1.55f,-6.1f);camT=V(0,1.38f,0);nL=0;
 // T->motion; every action clip starts and ends in idle pose 0 (T==1 -> PH=TAU)
 float t=T;
 if(CLIP==C_ATTACK||CLIP==C_GUARD){chg=env(.0f,.28f,.3f,.45f,t);atk=env(.32f,.5f,.66f,.98f,t);lun=atk;if(CLIP==C_GUARD){shY=mix(-1.f,1.12f,env(.05f,.35f,.75f,.98f,t))+.0f;if(t>.97f)shY=-3;lun=atk*.55f;if(t>.5f&&t<.68f)shY-=.08f;}}
 crit=dim=0;
 if(CLIP==C_ATTACK2){chg=env(0,.25f,.32f,.5f,t);atk=env(.35f,.52f,.68f,.98f,t);lun=.35f*atk;dim=env(0,.2f,.75f,.98f,t);
   if(SET==S_GOLEM){lun=.1f*atk;}if(SET==S_KNIGHT){chg=0;atk=env(.05f,.2f,.4f,.98f,t);lun=.8f*env(.38f,.52f,.66f,.96f,t);}if(SET==S_WRAITH||SET==S_EYE){chg=SET==S_EYE?env(0,.2f,.24f,.36f,t):env(0,.25f,.7f,.98f,t);atk=SET==S_EYE?env(.25f,.45f,.7f,.98f,t):.25f*chg;lun=SET==S_EYE?.55f*atk:0;}if(SET==S_WYRM){chg=env(0,.3f,.7f,.98f,t);atk=0;lun=0;}if(SET==S_MIMIC){lun=.15f*atk;}if(SET==S_CSKULL){chg=env(0,.3f,.7f,.98f,t);atk=.35f*chg;lun=.3f*chg;}if(SET==S_LOST||SET==S_WINTER){chg=env(0,.3f,.7f,.98f,t);atk=0;lun=SET==S_LOST?.25f*chg:0;}}
 if(CLIP==C_CRIT){dim=env(0,.18f,.72f,.98f,t);hurt=1.7f*env(.34f,.5f,.62f,.98f,t);if(t>.05f&&t<.62f)swA=t<.34f?mix(1.9f,3.7f,ss(.05f,.34f,t)):mix(3.6f,.6f,ss(.36f,.6f,t));}
 if(CLIP==C_FINISH){dim=1-ss(.82f,1.f,t)+0;dim*=ss(0,.12f,t);hurt=1.3f*ss(.05f,.2f,t);chg=.6f*ss(.2f,.5f,t);dis=ss(.42f,.86f,t);if(t>=.86f)dis=1.4f;}
 if(SET==S_WINTER&&CLIP==C_ACT){chg=env(0,.4f,.75f,.98f,t);dim=chg;act=chg;}
 if(CLIP==C_CHARGE){chg=env(0,.45f,.6f,.98f,t);}
 if(CLIP==C_STRIKE){hurt=env(.3f,.5f,.6f,.98f,t);if(t>.08f&&t<.72f)swA=mix(1.5f,3.9f,ss(.1f,.62f,t));}
 if(CLIP==C_FLARE){hurt=env(.45f,.6f,.7f,.98f,t);float g=ss(0,.5f,t);fbP=V(mix(-.4f,0,g),mix(.5f,1.45f,g),mix(-4.4f,-1.0f,g));fbR=t<.5f?.24f:mix(.4f,1.25f,ss(.5f,.68f,t))*(1-ss(.7f,.9f,t));}
 if(CLIP==C_DIE){dis=ss(.0f,.95f,t);hurt=.6f*ss(0,.3f,t);if(t>=.95f)dis=1.4f;}
 if(CLIP==C_ACT||CLIP==C_ACT2)act=env(0,.5f,.72f,1.f,t);
 if((SET==S_CHEST||SET==S_VICTORY||SET==S_DAWN)&&CLIP==C_ACT)act=ss(0,.75f,t);
 if((SET==S_VICTORY||SET==S_DAWN)&&CLIP==C_IDLE)act=1;
 v3 key=V(1.0f,.86f,.68f);L[nL++]=(LT){V(-2.4f,3.6f,-4.6f),key,4.6f};
 static const v3 rimz[5]={{.5f,.65f,1.3f},{.3f,1.2f,1.0f},{1.5f,.6f,.2f},{.4f,.5f,1.2f},{.6f,1.f,1.6f}};rimC=rimz[ZONE];
 amb=ZONE==0?V(.2f,.2f,.34f):ZONE==1?V(.12f,.28f,.28f):ZONE==2?V(.34f,.17f,.14f):ZONE==4?V(.16f,.24f,.42f):V(.16f,.18f,.4f);fogC=V(0,0,0);fogK=.05f;darkBg=.36f;if(ZONE==2)darkBg=.42f;if(ZONE==4){darkBg=.6f;fogC=V(.02f,.035f,.09f);fogK=.12f;}
 L[nL++]=(LT){V(2.8f,2.6f,2.4f),rimC,1.8f};
 if(ZONE==2&&SET!=S_WALK2)L[nL++]=(LT){V(0,-.4f,-1.5f),V(1.5f,.5f,.1f),1.3f};
 switch(SET){
 case S_MURK:CO=V(0,1.1f,0);CR=2.2f;break;case S_SPIDER:CO=V(0,1.2f,0);CR=2.9f;break;case S_KNIGHT:CO=V(0,1.8f,0);CR=3.2f;break;case S_WRAITH:CO=V(0,1.7f,-.3f);CR=2.7f;break;
 case S_EYE:CO=V(0,1.4f,0);CR=2.5f;break;case S_GOLEM:CO=V(0,1.8f,0);CR=2.9f;break;case S_MIMIC:CO=V(0,1,0);CR=2.3f;break;case S_CSKULL:CO=V(0,1.7f,.2f);CR=2.8f;break;case S_LOST:CO=V(0,1.5f,-.2f);CR=2.7f;break;case S_WINTER:CO=V(0,2.2f,0);CR=3.6f;break;case S_WYRM:CO=V(1.1f,2.4f,1.f);CR=5.6f;break;}
 if(SET==S_KNIGHT||SET==S_GOLEM){camP=V(0,1.6f,-5.9f);camT=V(0,1.6f,0);}if(SET==S_WYRM){camP=V(0,1.8f,-6.7f);camT=V(.25f,2.05f,0);}if(SET==S_LOST){camP=V(0,1.7f,-5.3f);camT=V(0,1.5f,0);}if(SET==S_WINTER){camP=V(0,1.9f,-7.7f);camT=V(0,2.38f,0);L[nL++]=(LT){V(0,2.2f,-.9f),V(.4f,1.f,1.6f),1.6f+chg*1.5f};}if(SET==S_WRAITH){camP=V(0,1.7f,-5.3f);camT=V(0,1.55f,0);}
 if(SET==S_MURK||SET==S_MIMIC){camP=V(0,1.7f,-5.4f);camT=V(0,1.05f,0);}
 if(SET<=S_WINTER&&CLIP==C_APPEAR&&SET!=S_MIMIC){}
 if(CLIP==C_FLARE&&fbR>.05f)L[nL++]=(LT){fbP,V(1.6f,.7f,.2f),4.5f*fbR+1};
 if(SET==S_CHEST){camP=V(0,1.9f,-4.9f);camT=V(0,.85f,0);if(act>.02f)L[nL++]=(LT){V(0,1.2f,-.1f),V(1.6f,1.1f,.3f),2.2f*act};}
 if(SET==S_ALTAR){camT=V(0,1.5f,0);camP=V(0,1.8f,-5.2f);L[nL++]=(LT){V(0,2.2f,-.9f),act>.3f?V(.3f,1,1.5f):V(1.4f,.8f,.3f),1.2f+act*2.2f};}
 if(SET==S_FOUNT){camP=V(0,2.3f,-5.4f);camT=V(0,1.1f,0);L[nL++]=(LT){V(0,2.2f,-1.3f),V(.3f,1.1f,1.4f),1.2f+2*act};}
 if(SET==S_MERCH){camP=V(-.2f,1.55f,-5.1f);camT=V(-.2f,1.2f,0);L[nL++]=(LT){V(.6f,1.3f,-1.6f),V(1.6f,.8f,.25f),1.8f+act};L[0].k=2.6f;}
 if(SET==S_CAMP||SET==S_RIM){camP=V(0,1.6f,-5.7f);camT=V(0,1.15f,0);L[0].k=SET==S_RIM?1.2f:1.4f;L[nL++]=(LT){V(0,1.1f,-.35f),V(1.7f,.85f,.3f),2.4f+2*act};if(SET==S_RIM){L[0].c=V(.6f,.7f,1.2f);L[nL++]=(LT){V(2.35f,1.6f,.7f),V(1.5f,.6f,.1f),1.f};}}
 if(SET==S_MOUTH){camP=V(0,1.6f,-4.9f);camT=V(0,1.45f,0);if(CLIP==C_ACT2){}}
 if(SET==S_BLADES){camP=V(0,1.7f,-5.6f);camT=V(0,1.7f,0);if(CLIP==C_ACT){float k=t;PH=TAU*2*t;camP.z=mix(-5.6f,2.2f,ss(0,1,k));camT.z=camP.z+6;camP.y+=.08f*sinf(t*TAU*3);}
   if(CLIP==C_ACT2){float k=ss(0,.45f,t);camP.z=mix(-5.6f,-2.7f,k)-.8f*ss(.5f,1,t);camT.z=camP.z+6;camRoll=.35f*ss(.45f,.6f,t)*(1-ss(.8f,1,t));}else camRoll=0;}
 if(SET>=S_JUN0&&SET<=S_JUN3){camP=V(0,1.6f,-5.2f);camT=V(0,1.42f,0);int i=CLIP==C_L?-1:CLIP==C_M?0:1;L[0].k=2.5f;L[0].p=V(0,2.8f,-4.5f);nL=1;L[nL++]=(LT){V(i*2.55f,1.4f,.55f),ZONE==4?V(.7f,1.2f,1.9f):ZONE==1?V(.3f,1.1f,1.6f):V(1.7f,.8f,.25f),2.4f};fogK=.1f;}
 if(SET>=S_WALK0&&SET<=S_WALK3){float z0=3.2f*t;camP=V(.06f*sinf(TAU*t),1.35f+.05f*fabsf(sinf(TAU*t)),z0-3.2f);camT=V(0,1.3f,camP.z+5);nL=0;L[nL++]=(LT){V(camP.x-.4f,1.9f,camP.z+.6f),key,2.6f};PH=TAU*t;
   for(int k=0;k<3;k++){float z=roundf((camP.z+2-1.6f)/3.2f)*3.2f+1.6f+3.2f*k;L[nL++]=(LT){V(k&1?-1.1f:1.1f,1.6f,z),ZONE==4?V(.7f,1.1f,1.8f):ZONE==1?V(.3f,1,1.4f):V(1.6f,.75f,.25f),1.1f};}fogK=.17f;}
 if(SET==S_STAIRS){camP=V(.04f*sinf(TAU*t),.1f,2.4f*t-2.4f);camT=V(0,0,camP.z+6);nL=0;PH=TAU*t;L[nL++]=(LT){V(0,.6f,camP.z+.3f),key,2.2f};
   float z0=roundf((camP.z+2-1.2f)/2.4f)*2.4f+1.2f;for(int k=0;k<3;k++)L[nL++]=(LT){V(0,.5f,z0+2.4f*k),V(1.7f,.75f,.22f),1.7f};fogK=.13f;}
 if(SET==S_TITLE){camP=V(0,.35f,-3.4f);camT=V(0,.3f,5);nL=0;L[nL++]=(LT){V(0,.8f,5.4f),V(1.7f,.65f,.18f),7.f};L[nL++]=(LT){V(0,1.4f,-2.5f),V(.5f,.5f,1.1f),1.f};fogK=0;amb=V(.12f,.1f,.24f);}
 if(SET==S_TONIC){camP=V(0,1.6f,-5.2f);camT=V(0,1.35f,0);fogK=.18f;if(act>.02f)L[nL++]=(LT){V(0,1.4f,-2.6f),V(.5f,1.5f,.5f),2*act};}
 if(SET==S_DEATH){camP=V(.3f,1.3f,-4.8f);camT=V(.3f,.9f,0);fogK=.2f;float g=1-ss(.45f,.95f,t);L[0].k=.5f+1.2f*g;L[1].k=.4f;L[nL++]=(LT){V(0,mix(1.8f,.8f,ss(0,.4f,t)),-2.1f),V(1.6f,.8f,.25f),3.2f*g+.01f};}
 if(SET==S_VICTORY){camP=V(0,1.7f,-6.2f);camT=V(0,1.75f,0);L[nL++]=(LT){V(0,2.6f,-1.2f),V(1.7f,.9f,.3f),1+5*act};L[0].k=1+2*act;}
 if(SET==S_BOOK){camP=V(0,2.25f,-4.5f);camT=V(0,1.25f,0);L[nL++]=(LT){V(0,2.2f,-.7f),V(.3f,.9f,1.4f),.7f+3*act};}
 if(SET==S_CAGE){camP=V(0,1.5f,-5.4f);camT=V(0,1.6f,0);L[nL++]=(LT){V(1.5f*act,1.6f+1.1f*act,-.6f-2*act),V(.35f,1.3f,1.0f),2.4f};}
 if(SET==S_GAMBLE){camP=V(0,2.0f,-4.6f);camT=V(0,1.45f,0);L[0].k=2.4f;L[nL++]=(LT){V(0,3.0f,-.6f),V(1.6f,.95f,.4f),2.6f+act};}
 if(SET==S_MIRROR){camP=V(0,1.75f,-5.2f);camT=V(0,1.72f,0);L[0].k=2.6f;L[nL++]=(LT){V(0,2.3f,.2f-1.2f*act),V(.4f,.8f,1.6f),1.9f+act};}
 if(SET>=S_HERO0&&SET<S_RELIC0){camP=V(0,1.9f,-7.1f);camT=V(.1f,1.62f,0);L[0].k=3.6f;L[0].c=V(.8f,.85f,1.2f);L[nL++]=(LT){V(2.3f,1.1f,.2f),V(1.7f,.8f,.3f),2.4f};if(SET!=S_HERO1)L[nL++]=(LT){V(.7f,SET==S_HERO0?2.6f:2.0f,-2.3f),V(1.7f,.85f,.3f),1.5f};}
 if(SET==S_RESCUE){nL=1;L[0].k=4.f;L[0].c=V(1,.88f,.72f);camP=V(0,1.6f,-5.f);camT=V(0,1.25f,0);act=CLIP==C_ACT?ss(0,.8f,t):0;L[nL++]=(LT){V(2.4f,2.4f,1.5f),rimC,1.6f};L[nL++]=(LT){V(.7f,1.7f,-1.7f),act>.45f?V(1.7f,.85f,.3f):V(.3f,.6f,1.f),.8f+2.4f*act};}
 if(SET==S_SWISP){nL=1;L[0].k=2;camP=V(0,.35f,-4.2f);camT=V(0,.35f,0);fogK=0;}
 if(SET==S_STAM){nL=2;L[0].k=5.5f;camP=V(0,1.4f,-7.4f);camT=V(0,1.32f,0);fogK=0;}
 if(SET==S_VAULT){camP=V(0,1.8f,-5.2f);camT=V(0,1.15f,0);L[nL++]=(LT){V(0,2.4f,-1.2f),V(1.6f,1.1f,.4f),2.f+2*act};}
 if(SET==S_KROOM){camP=V(0,1.9f,-4.6f);camT=V(0,1.4f,0);L[0].k=2.6f;L[nL++]=(LT){V(1.0f,1.7f,-.1f),V(1.7f,.9f,.35f),2.2f+2.2f*act};}
 if(SET==S_DAWN){camP=V(0,1.6f,-5.9f);camT=V(0,1.35f,0);L[0].k=1.3f+1.6f*act;L[0].c=mixv(V(.6f,.7f,1.2f),V(1.3f,.9f,.6f),act);L[nL++]=(LT){V(-1,1.2f+2.4f*act,6.5f),V(1.8f,.95f,.45f),6.f*act+.01f};rimC=mixv(rimC,V(1.8f,.9f,.45f),act);amb=mixv(amb,V(.42f,.36f,.4f),act);}
 if(SET>=S_RELIC0){camP=V(0,1.65f,-5.2f);camT=V(0,1.38f,0);fogK=.2f;L[0].k=5.4f;}
}
static float splat(float u,float v,float t,int n,float seed){float d=9;for(int i=0;i<n;i++){float a=h1(seed+i*3.1f)*TAU,q=.12f+.85f*h1(seed+i*7.7f);float x=cosf(a)*q*1.05f,y=sinf(a)*q*.5f-.12f*t*h1(seed+i);float rr=(.08f+.13f*h1(seed+i*1.9f))*ss(0,.25f,t);float dx=u-x,dy=v-y;if(dy>0)dy*=.6f;d=smin(d,sqrtf(dx*dx+dy*dy)-rr,.08f);}return d;}
// each creature's own mark on the lens
static void sig(float u,float v,float t,float fd,v3*c){float k=t-.44f;
 if(SET==S_MURK){float d=splat(u,v,k*1.6f,15,3);if(d<0&&fd>.05f)*c=d<-.035f?V(.25f,1.2f,.12f):V(.05f,.5f,.05f);if(d<-.05f&&d>-.062f)*c=V(1.4f,2.6f,1.f);}
 else if(SET==S_SPIDER){for(int i=-1;i<=1;i+=2){float x=u-i*(.62f-1.1f*ss(.42f,.56f,t)*(1-fabsf(v)*.4f))*.75f,y=v+.05f;float w=.004f+.045f*ss(-.22f,.4f,y);float l=fabsf(x-i*y*.55f);if(l<w*2.2f*fd&&y>-.2f)*c=l<w*fd?V(2.6f,2.4f,3.f):V(.7f,.35f,1.1f);}}
 else if(SET==S_KNIGHT){float y=v-.02f+.28f*u*u-.1f*u;float w=.075f*(1-u*u*.75f)*fd;float h=(u+1.2f)/2.4f;if(h<ss(.42f,.56f,t)*1.1f&&fabsf(y)<w)*c=fabsf(y)<w*.45f?V(3.2f,3.2f,3.2f):V(.9f,1.4f,2.6f);}
 else if(SET==S_WRAITH){for(int i=0;i<5;i++){float x=u-(-.52f+.26f*i)-.1f*sinf(v*5+i);float top=.5f-1.15f*ss(.42f,.6f+.02f*i,t);float w=.022f*fd*(v>top?1:0);if(fabsf(x)<w)*c=fabsf(x)<w*.45f?V(2.6f,3.f,3.f):V(.2f,1.2f,1.6f);}}
 else if(SET==S_LOST){float x=u*.8f+v*.6f,y=-u*.6f+v*.8f;float w=.06f*(1-x*x*.8f)*fd;if((x+1.1f)/2.2f<ss(.42f,.56f,t)*1.1f&&fabsf(y)<w)*c=fabsf(y)<w*.45f?V(3,3.2f,3.2f):V(.3f,1.3f,2.8f);}
 else if(SET==S_WINTER){float rr=sqrtf(u*u+(v-.02f)*(v-.02f)),an=atan2f(v-.02f,u);float g=ss(.42f,.56f,t)*1.3f;for(int i=0;i<9;i++){float q=i*TAU/9+.35f*h1(i*3.f)+.26f*(h1(floorf(rr*8)+i*5.f)-.5f);float d=an-q;d-=TAU*roundf(d/TAU);float w=(.045f/(rr+.12f))*(1-rr*.55f)*fd;if(rr<g&&rr>.05f&&fabsf(d)<w)*c=fabsf(d)<w*.4f?V(3.2f,3.2f,3.2f):V(.8f,1.7f,2.8f);}for(int i=1;i<4;i++){float q=.24f*i*(1+.12f*cosf(an*5+i));if(rr<g&&fabsf(rr-q)<.008f*fd&&sinf(an*4+i*2)>0)*c=V(2.f,2.6f,3.f);}}
 else if(SET==S_MIMIC){float cl_=.62f-.6f*env(.4f,.55f,.6f,.8f,t);float gx=u-roundf(u/.2f)*.2f;float a=.5f-(.5f-cl_)*1.f,tooth=.16f*(1-fabsf(gx)*10);float up=v-(cl_-tooth*1.0f),lo=-v-(cl_-tooth);if(up>0||lo>0){float q=mx(up,lo);*c=(fabsf(v)>cl_)?V(.35f,.03f,.06f):q<.018f?V(.6f,.5f,.3f):V(1.6f,1.45f,1.f);}(void)a;}
}
static void special(float u,float v,float t,v3*c){float fd=1-ss(.66f,.86f,t);
 switch(SET){
 case S_MURK:{float k=ss(.3f,.55f,t);if(t<.56f){float x=u,y=v-.1f+.1f*k,rr=.04f+.42f*k*k;float d=sqrtf(x*x+y*y)-rr*(1+.18f*sinf(atan2f(y,x)*5+t*20));if(t>.28f&&d<0)*c=d<-rr*.35f?V(1.4f,2.2f,.3f):V(.35f,1.1f,.08f);}else{float d=splat(u,v,(t-.5f)*2.4f,22,11);if(d<0&&fd>.03f)*c=d<-.04f?V(1.2f,2.0f,.25f):V(.3f,.9f,.06f);}}break;
 case S_SPIDER:{if(t>.44f&&t<.86f){for(int i=-1;i<=1;i+=2){float x=u-i*.3f,y=v-.08f;float r=sqrtf(x*x+y*y);if(r<.075f*fd)*c=V(.4f,.0f,.02f);else if(r<.11f*fd)*c=V(2.4f,.3f,.2f);float dl=.5f*ss(.48f,.7f,t);if(fabsf(x)<.028f&&y<0&&y>-dl)*c=V(.5f,2.f,.2f);if(sqrtf(x*x+(y+dl)*(y+dl))<.045f)*c=V(.9f,2.6f,.5f);}float ed=ss(.5f,1.2f,sqrtf(u*u+v*v*3));*c=add(*c,mul(V(.15f,.9f,.05f),ed*fd));}}break;
 case S_KNIGHT:{if(t>.36f&&t<.8f){float a=.55f;for(int i=-1;i<=1;i+=2){float x=u*cosf(a)*i+v*sinf(a),y=-u*sinf(a)*i+v*cosf(a);float w=.05f*(1-x*x)*(1-ss(.5f,.8f,t));if(x*i<2.4f*ss(.36f,.5f,t)*1.f-.9f+0*i&&fabsf(y)<w)*c=fabsf(y)<w*.4f?V(3,3.2f,3.2f):V(.3f,1.2f,3.f);}}else if(t<.36f){float r=fabsf(sqrtf(u*u+v*v)-.42f*ss(.0f,.3f,t));if(r<.012f)*c=V(.4f,1.4f,3.f);}}break;
 case S_WRAITH:{if(t>.2f&&t<.92f){float e=env(.2f,.4f,.75f,.92f,t);for(int i=0;i<5;i++){float s=(i-2)*.42f;float y=(v+.5f)/.82f;if(y>0&&y<1){float x=s*(1-y)*(1-y)+.09f*sinf(y*7-t*16+i*2)*(1-y);float w=.045f*e*(.35f+.65f*fabsf(sinf(y*9-t*20+i)))*(1.1f-y*.6f);float d=fabsf(u-x);if(d<w)*c=d<w*.45f?V(3,2.6f,1.2f):V(2.4f,1.1f,.15f);}}}}break;
 case S_EYE:{if(t>.3f&&t<.86f){float r=sqrtf(u*u+(v-.05f)*(v-.05f));for(int i=0;i<4;i++){float q=fmodf((t-.3f)*2.6f+i*.25f,1.f)*1.25f;float d=fabsf(r-q);if(d<.03f*fd+.004f)*c=d<.012f?V(3,2.4f,3):V(2.f,.3f,2.2f);}*c=add(*c,mul(V(.7f,.05f,.8f),ss(.4f,1.2f,r)*fd));}}break;
 case S_GOLEM:{if(t>.44f&&t<.88f){float k=ss(.44f,.72f,t);float y=(v+.36f)*2.8f;float r=sqrtf(u*u+y*y);for(int i=0;i<2;i++){float q=k*(1.3f-.45f*i);float d=fabsf(r-q);if(d<.05f*fd)*c=d<.022f?V(3,2.8f,2.f):V(2.2f,.9f,.15f);}for(int i=0;i<14;i++){float a=h1(i*5.f)*2.2f-1.1f,sp=.7f+.9f*h1(i*9.f);float ky=-.36f+sp*k*1.5f-1.5f*k*k;float s=.02f+.035f*h1(i*3.f);if(fabsf(u-a*(.4f+k))<s&&fabsf(v-ky)<s)*c=(v>ky)?V(.9f,.95f,.8f):V(.3f,.34f,.3f);}}}break;
 case S_MIMIC:{for(int i=0;i<16;i++){float st=.28f+.3f*h1(i*2.f);float k=cl((t-st)/.3f,0,1);if(k<=0||k>=1)continue;float x0=(h1(i*4.f)*2-1)*1.0f,y0=-.55f;float x=mix(x0,0,k),y=mix(y0,.02f,k)+.35f*sinf(k*3.1416f)*(.5f+h1(i*6.f));float w=.045f*fabsf(cosf(t*22+i))+.012f;float d=((u-x)*(u-x))/(w*w)+((v-y)*(v-y))/(.045f*.045f);if(d<1)*c=d<.35f?V(3,2.6f,.9f):V(2.f,1.1f,.1f);}}break;
 case S_CSKULL:{float e=env(.2f,.5f,.66f,.92f,t);float edge=mx(fabsf(u)*.88f,fabsf(v)*2.f);float n=noise(V(u*6,v*7-t*16,t*5));float k=edge-(1.12f-.62f*e)+.32f*(n-.5f);if(k>0&&e>.02f)*c=k>.3f?V(3.1f,2.7f,1.1f):k>.13f?V(2.9f,1.3f,.15f):V(1.7f,.35f,.04f);}break;
 case S_LOST:{float e=env(.2f,.52f,.7f,.95f,t);float r=sqrtf(u*u*.8f+v*v*1.6f)+.06f*sinf(atan2f(v,u)*7+t*9);float R0=1.35f-1.12f*e;if(r>R0)*c=mul(*c,cl(1-(r-R0)*7,0,1));if(fabsf(r-R0)<.03f*e)*c=V(.25f,.9f,1.8f);for(int i=0;i<10;i++){float st=.25f+.4f*h1(i*3.f),k=(t-st)/.3f;if(k<0||k>1)continue;float x=(h1(i*5.f)*2-1)*(1-k)*.9f,y=-.45f+k*.55f+.1f*sinf(k*9+i);if((u-x)*(u-x)+(v-y)*(v-y)<.0009f*(1.6f-k))*c=V(2.6f,1.5f,.3f);}}break;
 case S_WINTER:{float e=env(.15f,.45f,.72f,.95f,t);float ed=ss(1.05f-.75f*e,1.45f-.75f*e,sqrtf(u*u*.9f+v*v*2.4f)+.18f*noise(V(u*6,v*6,t*7)));*c=mixv(*c,V(.16f,.34f,.62f),ed*e*.92f);for(int i=0;i<34;i++){float sp=1.6f+1.8f*h1(i*3.f);float x=fmodf(h1(i*7.f)*3+t*sp*2.2f,3.f)-1.5f,y=.7f-fmodf(h1(i*11.f)*1.5f+t*sp*.9f,1.5f);float al=(u-x)*.93f-(v-y)*.37f,ac=(u-x)*.37f+(v-y)*.93f;if(fabsf(ac)<.011f&&fabsf(al)<.09f*e)*c=V(.9f,1.4f,1.9f);}}break;
 case S_WYRM:{for(int i=0;i<12;i++){float st=.22f+.36f*h1(i*2.7f);float k=(t-st)/.3f;if(k<0||k>1)continue;float x0=(h1(i*4.4f)*2.4f-1.f),sz=.03f+.05f*h1(i*8.f);float x=x0-.35f*k,y=.62f-1.2f*k;float dx=u-x,dy=v-y;float al=(dx*.28f+dy*.96f),ac=dx*.96f-dy*.28f;float d=al>0?fabsf(ac)/(sz*(1-al/.42f)+1e-3f):sqrtf(dx*dx+dy*dy)/sz;if(d<1&&al<.42f&&d>=0)*c=d<.5f?V(3.2f,2.8f,1.2f):V(2.6f,1.f,.1f);}float ed=ss(.5f,1.2f,sqrtf(u*u+v*v*3));*c=add(*c,mul(V(1.4f,.25f,.02f),ed*env(.4f,.55f,.65f,.9f,t)));}break;
 }}
// 2-D overlays, in linear light. u in [-1.14,1.14], v in [-.5,.5] (up)
static v3 overlay(float u,float v,v3 c){float t=T;
 if(SET==S_TITLE)return c;
 if(SET<=S_WINTER){
  if(CLIP==C_STRIKE&&t>.2f&&t<.8f){float k=ss(.15f,.6f,t),fd=1-ss(.55f,.8f,t);float x=u-.05f,y=v+.62f;float r=sqrtf(x*x+y*y),a=atan2f(y,x);float ah=mix(.7f,2.75f,k),tl=.95f;float q=(ah-a)/tl;
    if(q>0&&q<1){float w=.075f*(1-q)*sinf(mn(1,q*6)*1.57f);float d=fabsf(r-.72f-.0f)/ (w+1e-4f);if(d<1){float i=(1-q)*fd;c=add(mul(c,1-.7f*i),mul(V(2.2f,2.8f,3.2f),i*(1-d*.5f)));}}
    if(t>.42f&&t<.72f){float dx=u,dy=v-.02f;float an=atan2f(dy,dx),rr=sqrtf(dx*dx+dy*dy);float s=.10f+.16f*powf(fabsf(cosf(an*3.5f)),8);if(rr<s*fd)c=add(c,V(3,2.6f,1.6f));}}
  if((CLIP==C_ATTACK)&&t>.46f&&t<.8f){float fd=1-ss(.6f,.8f,t);
    if(SET==S_WYRM||SET==S_CSKULL){float y=v+.05f;float r=sqrtf(u*u*.45f+y*y*1.3f);float n=noise(V(u*7+PH,v*7-t*22,t*6));float e=mix(.0f,.85f,ss(.44f,.58f,t))*(1-ss(.68f,.8f,t));float k=e+.22f*(n-.5f)*2-r;if(k>0)c=k>.28f?V(3.2f,2.9f,1.3f):k>.12f?V(3.f,1.5f,.2f):V(1.9f,.4f,.05f);}
    else if(SET==S_EYE){float r=sqrtf(u*u+(v-.05f)*(v-.05f)),an=atan2f(v-.05f,u);float ray=powf(fabsf(sinf(an*6+t*5)),6);float k=(.12f+.75f*ray*ss(.45f,.55f,t))*fd;if(r<k*.95f)c=add(mul(c,.3f),r<k*.45f?V(3,2.4f,3):V(2.3f,.4f,2.f));}
    else if(SET==S_GOLEM){float r=sqrtf(u*u+(v+.1f)*(v+.1f)),an=atan2f(v+.1f,u);float cr=fabsf(sinf(an*4.5f+3*noise(V(r*6,an,1))));if(cr<.10f*(1.4f-r)&&r>.12f)c=mixv(c,V(2.6f,2.4f,2.0f),fd);}
    else sig(u,v,t,fd,&c);
    float ed=ss(.55f,1.25f,sqrtf(u*u+v*v*3.2f));c=add(c,mul(V(1.6f,.05f,.02f),ed*fd));}
  if(CLIP==C_ATTACK2)special(u,v,t,&c);
  if(CLIP==C_ACT&&SET==S_WINTER){float rr=sqrtf(u*u*.8f+(v+.05f)*(v+.05f)*2.f);for(int i=0;i<3;i++){float q=(t-.25f-.1f*i)*2.2f;if(q<=0||q>1.5f)continue;float d=fabsf(rr-q);if(d<.018f*(1.5f-q)+.004f)c=add(mul(c,.4f),V(.5f,1.1f,1.8f));}}
  if(CLIP==C_CRIT){float fd=1-ss(.66f,.86f,t);for(int i=0;i<2;i++){float t0=i?.38f:.14f;float k=ss(t0,t0+.16f,t);if(k<=0||t>.86f)continue;float s=i?1:-1;float x=(u*.82f*s+v*.57f),y=(-u*.57f*s+v*.82f);float w=.052f*(1-x*x*1.1f)*fd*(i?1.3f:1);if(x<-1+2*k&&fabsf(y)<w)c=fabsf(y)<w*.5f?V(3.2f,3.2f,2.8f):V(3.f,1.7f,.25f);}
    if(t>.46f&&t<.8f){float an=atan2f(v,u),rr=sqrtf(u*u+v*v);float q=.13f+.5f*powf(fabsf(cosf(an*4)),10);if(rr<q*(1-ss(.5f,.8f,t)))c=V(3.2f,3.1f,2.6f);}}
  if(CLIP==C_FINISH){float cy=SET==S_WINTER?-.02f:SET==S_GOLEM?.12f:SET==S_KNIGHT?.05f:.12f,cx=SET==S_WYRM?-.12f:0;float x=u-cx,y=v-cy;float r=sqrtf(x*x+y*y),an=atan2f(y,x);v3 a=SET==S_WINTER?V(3.f,1.9f,.6f):SET==S_KNIGHT?V(.5f,1.6f,3.f):SET==S_GOLEM?V(3.f,1.6f,.2f):V(3.f,1.f,.1f);
    if(t<.24f){float l=fabsf(x*.5f+y*.87f);if(l<.045f*(1-ss(.1f,.24f,t))*(1-x*x*.7f))c=V(3.2f,3.2f,3.f);}
    float g=ss(.2f,.62f,t)*(1-ss(.74f,.94f,t));if(g>.01f){float ray=0;for(int i=0;i<9;i++){float q=h1(i*3.3f)*TAU+t*(i&1?1.1f:-.8f);float d=an-q;d-=TAU*roundf(d/TAU);float w=(.05f+.09f*h1(i*5.f))*g*(t>.2f+.045f*i);if(fabsf(d)<w)ray=mx(ray,fabsf(d)<w*.5f?2.f:1.f);}if(ray>0&&r<1.4f*g+.2f)c=ray>1?V(3.2f,3.1f,2.4f):a;float q=.04f+.34f*g*ss(.4f,.62f,t);if(r<q)c=r<q*.8f?V(3.2f,3.2f,2.8f):a;}}
  if(CLIP==C_GUARD&&t>.48f&&t<.76f){float fd=1-ss(.55f,.76f,t);float x=u+.02f,y=v-.05f;float r=sqrtf(x*x+y*y),an=atan2f(y,x);float s=.11f+.42f*powf(fabsf(sinf(an*5+1)),14)*(1-fd*.3f);if(r<s*(.4f+.6f*fd))c=add(c,r<s*.35f?V(3,3,2.6f):V(2.8f,1.8f,.5f));}
 }
 if(SET==S_CHEST&&act>.15f){float x=u,y=v+.12f;float an=atan2f(x,y+.25f);if(y>-.02f){float k=powf(fabsf(cosf(an*7)),3)*cl(1-fabsf(an)*1.1f,0,1)*cl(1-y*1.4f,0,1);c=add(c,mul(V(1.f,.75f,.25f),k*.75f*act));}}
 if(SET>=S_RELIC0){float x=u,y=v;float k=cl(1-fabsf(x)/(.16f+(.5f-y)*.22f),0,1);c=add(c,mul(V(.22f,.26f,.42f),k*.55f));}
 if(SET==S_BLADES&&CLIP==C_ACT2&&t>.42f&&t<.8f){float fd=1-ss(.5f,.8f,t);c=add(c,mul(V(2.2f,.08f,.03f),fd*(.25f+ss(.2f,1.1f,fabsf(u)))));float x=fabsf(v-u*.35f);if(x<.025f*fd)c=V(3,2.5f,2.4f);}
 if(SET==S_MOUTH&&CLIP==C_ACT2&&t>.42f&&t<.75f){float fd=1-ss(.55f,.75f,t);c=add(c,mul(V(2.f,.06f,.03f),fd*ss(.3f,1.1f,sqrtf(u*u+v*v*3))));}
 return c;}

static float buf[H*SS][W*SS][3],gl[H][W][3],out[H][W][3],tmp[H][W][3];
int main(int c,char**v){
 if(c<5)return 1;SET=CLIP=-1;for(int i=0;i<S_NUM;i++)if(!strcmp(v[1],NAMES[i]))SET=i;for(int i=0;i<=C_R;i++)if(!strcmp(v[2],CN[i]))CLIP=i;if(SET<0||CLIP<0){fprintf(stderr,"bad %s %s\n",v[1],v[2]);return 1;}
 int nf=atoi(v[3]);int only=c>5?atoi(v[5]):-1;FILE*o=fopen(v[4],"wb");
 for(int f=0;f<nf;f++){if(only>=0&&f!=only)continue;setup(nf,f);memset(gl,0,sizeof gl);memset(out,0,sizeof out);
  v3 fw=norm(sub(camT,camP)),rt=norm(cross(V(0,1,0),fw)),up=cross(fw,rt);float fov=(SET==S_TITLE||(SET>=S_WALK0&&SET<=S_STAIRS))?.95f:.62f;
  for(int y=0;y<H*SS;y++)for(int x=0;x<W*SS;x++){float a=((x+.5f)/(W*SS)-.5f)*W/H,b=.5f-(y+.5f)/(H*SS);float a2=a*cosf(camRoll)-b*sinf(camRoll),b2=a*sinf(camRoll)+b*cosf(camRoll);
   v3 rd=norm(add(fw,add(mul(rt,a2*fov),mul(up,b2*fov))));v3 g;v3 q=trace(camP,rd,&g);q=overlay(a,b,q);
   float vg=1-ss(.62f,1.2f,sqrtf(a*a*1.05f+b*b*1.5f))*.96f;if(SET==S_TITLE)vg=1;q=mul(q,vg);
   // tone map per sample
   q=V(1-expf(-1.55f*q.x),1-expf(-1.55f*q.y),1-expf(-1.55f*q.z));
   int X=x/SS,Y=y/SS;out[Y][X][0]+=q.x/(SS*SS);out[Y][X][1]+=q.y/(SS*SS);out[Y][X][2]+=q.z/(SS*SS);gl[Y][X][0]+=mn(g.x,2)*vg/(SS*SS);gl[Y][X][1]+=mn(g.y,2)*vg/(SS*SS);gl[Y][X][2]+=mn(g.z,2)*vg/(SS*SS);}
  // bloom
  for(int pass=0;pass<2;pass++){int rr=9;float s=4.5f;static float k[19];float sum=0;for(int i=-rr;i<=rr;i++)sum+=k[i+rr]=expf(-i*i/(2*s*s));for(int i=0;i<19;i++)k[i]/=sum;
   memcpy(tmp,gl,sizeof gl);for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int ch=0;ch<3;ch++){float a=0;for(int i=-rr;i<=rr;i++){int X=x+(pass?0:i),Y=y+(pass?i:0);if(X<0||Y<0||X>=W||Y>=H)continue;a+=k[i+rr]*tmp[Y][X][ch];}gl[y][x][ch]=a;}}
  static unsigned char ob[H][W][3];for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int ch=0;ch<3;ch++){float a=out[y][x][ch];float b=gl[y][x][ch]*.42f;a=1-(1-a)*expf(-b);ob[y][x][ch]=(unsigned char)(255*powf(cl(a,0,1),1/1.9f)+.5f);}
  fwrite(ob,1,sizeof ob,o);}
 fclose(o);return 0;}
