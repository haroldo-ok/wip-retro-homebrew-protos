/* STORMLAMP RUN - offline scene renderer (all models/scenes original).
 * Emits gen/frames.bin (palette indices), gen/meta.txt (segments, events). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define W 256
#define H 88
#define V 2.2f            /* cruise units/position */
#define STR (V*3)         /* stripe length: pattern repeats every 6 positions */
static float F=170.f,camS=0;static unsigned char ob[88][256];static int oid=0;
typedef struct {float x,y,z;} v3;
static unsigned char fb[H][W]; static float zb[H][W];
static FILE *fo,*fm; static int npos;
static v3 A(v3 a,v3 b){return (v3){a.x+b.x,a.y+b.y,a.z+b.z};}
static v3 D(v3 a,v3 b){return (v3){a.x-b.x,a.y-b.y,a.z-b.z};}
static v3 M(v3 a,float k){return (v3){a.x*k,a.y*k,a.z*k};}
static float dot(v3 a,v3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static v3 X(v3 a,v3 b){return (v3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static v3 N(v3 a){return M(a,1/sqrtf(dot(a,a)));}
/* camera */
static v3 cp,cr,cu,cf;static float rl;
static void look(v3 p,v3 t){cp=p;cf=N(D(t,p));cr=N(X((v3){0,1,0},cf));cu=X(cf,cr);rl=0;}
static void roll(float a){v3 r=A(M(cr,cosf(a)),M(cu,sinf(a)));cu=D(M(cu,cosf(a)),M(cr,sinf(a)));cr=r;rl=a;}
static v3 view(v3 p){v3 d=D(p,cp);return (v3){dot(d,cr),dot(d,cu),dot(d,cf)};}
static float bias=0;
static void rtri(v3 a,v3 b,v3 c,int col){ /* view-space, z>near */
  float ax=W/2+F*a.x/a.z,ay=H/2-F*a.y/a.z,bx=W/2+F*b.x/b.z,by=H/2-F*b.y/b.z,cx=W/2+F*c.x/c.z,cy=H/2-F*c.y/c.z;
  float ar=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax); if(fabsf(ar)<1e-4)return;
  float ia=1/a.z,ib=1/b.z,ic=1/c.z;
  int x0=floorf(fminf(ax,fminf(bx,cx))),x1=ceilf(fmaxf(ax,fmaxf(bx,cx)));
  int y0=floorf(fminf(ay,fminf(by,cy))),y1=ceilf(fmaxf(ay,fmaxf(by,cy)));
  if(x0<0)x0=0;if(y0<0)y0=0;if(x1>W)x1=W;if(y1>H)y1=H;
  for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
    float px=x+.5f,py=y+.5f;
    float w0=((bx-px)*(cy-py)-(by-py)*(cx-px))/ar,w1=((cx-px)*(ay-py)-(cy-py)*(ax-px))/ar,w2=1-w0-w1;
    if(w0<0||w1<0||w2<0)continue;
    float iz=(w0*ia+w1*ib+w2*ic)*(1+bias);
    if(iz>zb[y][x]){zb[y][x]=iz;fb[y][x]=col;ob[y][x]=oid;}
  }}
static void tri(v3 a,v3 b,v3 c,int col){
  v3 in[3]={view(a),view(b),view(c)},o[4];int n=0;const float nr=.6f;
  for(int i=0;i<3;i++){v3 p=in[i],q=in[(i+1)%3];
    if(p.z>nr)o[n++]=p;
    if((p.z>nr)!=(q.z>nr)){float t=(nr-p.z)/(q.z-p.z);o[n++]=A(p,M(D(q,p),t));}}
  for(int i=2;i<n;i++)rtri(o[0],o[i-1],o[i],col);}
static void quad(v3 a,v3 b,v3 c,v3 d,int col){tri(a,b,c,col);tri(a,c,d,col);}
/* road */
#define NS 4000
static float hd[NS],rx[NS],rz[NS],kv[NS];
static void buildroad(void){float h=0,x=0,z=0;for(int i=0;i<NS;i++){hd[i]=h;rx[i]=x;rz[i]=z;h+=kv[i]*.5f;x+=sinf(h)*.5f;z+=cosf(h)*.5f;}}
#define S0 60.f
static float li(float*a,float s){s=(s+S0)*2;int i=(int)s;if(i<0)i=0;if(i>NS-2)i=NS-2;return a[i]+(a[i+1]-a[i])*(s-i);}
static v3 R(float s,float l,float y){float h=li(hd,s);return (v3){li(rx,s)+cosf(h)*l,y,li(rz,s)-sinf(h)*l};}
/* object frame */
typedef struct{v3 o,r,u,f;}fr;
static fr mk(float s,float l,float y,float yaw,float pitch,float roll){
  fr q;q.o=R(s,l,y);float h=li(hd,s)+yaw;
  v3 f={sinf(h)*cosf(pitch),sinf(pitch),cosf(h)*cosf(pitch)},r={cosf(h),0,-sinf(h)};v3 u=X(f,r);
  q.f=f;q.r=A(M(r,cosf(roll)),M(u,-sinf(roll)));q.u=A(M(u,cosf(roll)),M(r,sinf(roll)));return q;}
static v3 P(fr*q,float x,float y,float z){return A(q->o,A(A(M(q->r,x),M(q->u,y)),M(q->f,z)));}
/* tapered box: bottom rect, top rect */
static void tbox(fr*q,float x0,float x1,float z0,float z1,float y0,float tx0,float tx1,float tz0,float tz1,float y1,int ct,int cs,int cb,int cfr){
  v3 a=P(q,x0,y0,z0),b=P(q,x1,y0,z0),c=P(q,x1,y0,z1),d=P(q,x0,y0,z1);
  v3 e=P(q,tx0,y1,tz0),f=P(q,tx1,y1,tz0),g=P(q,tx1,y1,tz1),h=P(q,tx0,y1,tz1);
  quad(e,f,g,h,ct);quad(a,b,f,e,cb);quad(b,c,g,f,cs);quad(a,d,h,e,cs);quad(d,c,g,h,cfr);quad(a,b,c,d,0);}
static void box(fr*q,float x0,float x1,float y0,float y1,float z0,float z1,int ct,int cs,int cb){tbox(q,x0,x1,z0,z1,y0,x0,x1,z0,z1,y1,ct,cs,cb,cb);}
static void disc(v3 c,float r,int n,int col,float rot){v3 p=c,q;for(int i=0;i<=n;i++){float a=rot+i*6.2831853f/n;q=A(c,A(M(cr,r*cosf(a)),M(cu,r*sinf(a))));if(i)tri(c,p,q,col);p=q;}}
static void star(v3 c,float r,int col,float rot){v3 p=c,q;for(int i=0;i<=16;i++){float a=rot+i*6.2831853f/16,k=(i&1)?r*.5f:r;q=A(c,A(M(cr,k*cosf(a)),M(cu,k*sinf(a))));if(i)tri(c,p,q,col);p=q;}}

/* ---- hero vehicle: the "Lampbug" ---- */
static int sc;
static void wheel(fr*q,float x,float z){ box(q,x-.22f,x+.22f,0,.84f,z-.44f,z+.44f,0,0,0);
  float s=x>0?.25f:-.25f; quad(P(q,x+s,.26f,z-.17f),P(q,x+s,.6f,z-.17f),P(q,x+s,.6f,z+.17f),P(q,x+s,.26f,z+.17f),14);}
static void car(float s,float l,float y,float yaw,float pitch,float roll,int brake,int boost,int lamp){oid=0;
  fr g=mk(s,l,.03f,yaw,0,0);
  if(y>-.1f&&y<6)quad(P(&g,-1.2f,0,-1.9f),P(&g,1.2f,0,-1.9f),P(&g,1.2f,0,1.9f),P(&g,-1.2f,0,1.9f),0);
  if(sc==1&&y<6&&y>-.1f)quad(P(&g,-1,0,-2),P(&g,-1,0,2),P(&g,-5.5f,0,2.6f),P(&g,-5.5f,0,-1.4f),8);          /* long evening shadow */
  if((sc==3||sc==4)&&y<1&&y>-.1f){quad(P(&g,-.9f,.02f,2.4f),P(&g,.9f,.02f,2.4f),P(&g,2.6f,.02f,15),P(&g,-2.6f,.02f,15),8);}
  oid=1;fr q=mk(s,l,y,yaw,pitch,roll);
  wheel(&q,-1.02f,-1.35f);wheel(&q,1.02f,-1.35f);wheel(&q,-1.02f,1.45f);wheel(&q,1.02f,1.45f);
  tbox(&q,-1,1,-2.15f,2.35f,.38f,-1.04f,1.04f,-2.1f,2.25f,.78f,10,11,11,11);         /* sill */
  tbox(&q,-1.04f,1.04f,-2.1f,2.25f,.78f,-.96f,.96f,-2.0f,2.1f,1.06f,10,10,10,10);      /* shoulder line, catching light */
  tbox(&q,-.92f,.92f,-1.95f,.75f,1.06f,-.74f,.74f,-1.55f,-.1f,1.62f,10,0,0,0);          /* cabin, glass blacked out */
  bias=.012f;
  quad(P(&q,-.8f,1.12f,.7f),P(&q,.8f,1.12f,.7f),P(&q,.68f,1.52f,.08f),P(&q,-.68f,1.52f,.08f),12);
  quad(P(&q,-.45f,1.12f,.71f),P(&q,-.2f,1.12f,.71f),P(&q,.02f,1.52f,.09f),P(&q,-.2f,1.52f,.09f),14);
  quad(P(&q,-.72f,1.14f,-1.9f),P(&q,.72f,1.14f,-1.9f),P(&q,.62f,1.5f,-1.65f),P(&q,-.62f,1.5f,-1.65f),12);
  for(int d=-1;d<=1;d+=2){float x0=d*.915f,x1=d*.79f;
    quad(P(&q,x0,1.12f,-.45f),P(&q,x0,1.12f,.5f),P(&q,x1,1.5f,0),P(&q,x1,1.5f,-.45f),12);quad(P(&q,x0,1.12f,-1.6f),P(&q,x0,1.12f,-.6f),P(&q,x1,1.5f,-.6f),P(&q,x1,1.5f,-1.4f),12);
    quad(P(&q,d*1.06f,.74f,-2),P(&q,d*1.06f,.74f,2.2f),P(&q,d*1.06f,.81f,2.2f),P(&q,d*1.06f,.81f,-2),0);}
  /* nose: black grille, sealed-beam pairs, steel bumper */
  quad(P(&q,-.95f,.6f,2.37f),P(&q,.95f,.6f,2.37f),P(&q,.93f,.98f,2.2f),P(&q,-.93f,.98f,2.2f),0);
  bias=.03f;for(int d=-1;d<=1;d+=2){disc(P(&q,d*.76f,.8f,2.4f),.15f,7,sc==2?14:13,0);disc(P(&q,d*.44f,.8f,2.4f),.12f,7,sc==2?14:13,0);}
  bias=.012f;quad(P(&q,-1.05f,.4f,2.45f),P(&q,1.05f,.4f,2.45f),P(&q,1.05f,.54f,2.45f),P(&q,-1.05f,.54f,2.45f),14);
  /* tail: black panel, lamps, spare wheel */
  quad(P(&q,-.96f,.62f,-2.17f),P(&q,.96f,.62f,-2.17f),P(&q,.94f,.95f,-2.1f),P(&q,-.94f,.95f,-2.1f),0);
  bias=.025f;for(int d=-1;d<=1;d+=2)quad(P(&q,d*.92f,.7f,-2.2f),P(&q,d*.5f,.7f,-2.2f),P(&q,d*.5f,.86f,-2.2f),P(&q,d*.92f,.86f,-2.2f),brake?13:11);
  quad(P(&q,-1.05f,.4f,-2.25f),P(&q,1.05f,.4f,-2.25f),P(&q,1.05f,.52f,-2.25f),P(&q,-1.05f,.52f,-2.25f),14);
  bias=0;
  /* the lens, crated on a steel roof rack */
  box(&q,-.7f,.7f,1.62f,1.72f,-1.5f,-.1f,0,0,0);
  box(&q,-.55f,.55f,1.72f,2.5f,-1.2f,-.35f,14,15,15);bias=.02f;
  for(int d=-1;d<=1;d+=2){disc(P(&q,0,2.12f,d<0?-1.24f:-.31f),.33f,8,0,0);disc(P(&q,0,2.12f,d<0?-1.28f:-.27f),.24f,8,lamp?9:13,0);}
  bias=0;
  if(boost){oid=31;float k=.8f+.9f*(boost&1);for(int d=-1;d<=1;d+=2){v3 a=P(&q,d*.4f,.36f,-2.3f);tri(P(&q,d*.4f-.17f,.36f,-2.3f),P(&q,d*.4f+.17f,.36f,-2.3f),P(&q,d*.4f,.5f,-2.3f-k*1.6f),13);disc(a,.17f,6,9,0);}}
  if(lamp){oid=0;v3 t=P(&q,0,2.12f,-.2f);
    tri(t,P(&q,-7,.4f+.3f*(lamp&1),24),P(&q,7,.4f+.3f*(lamp&1),24),13);
    tri(t,P(&q,-5,5.5f,24),P(&q,5,5.5f,24),9); disc(P(&q,0,2.12f,-1.3f),.5f+.1f*(lamp&1),8,9,.2f);}
}
/* ---- hazards ---- */
static float SS[900];

enum{ROCK,TURN,GAP,CROSS,DRONE,TOPPLE,GATE,WAVE,FALLROCK,CRATE,TRAIN,ROOF,ARM,CLAW,STUCK};
enum{TAP,COMBO,HOLD,MASH,EITHER};
/* in1,in2: what the player presses (1 L 2 R 3 brake 4 boost 5 lamp); cmd: how the car moves; sd: which way it goes */
typedef struct{int kind,in1,in2,cmd,haz,sd;const char*hint;}ev;
typedef struct{int after;const char*art,*txt;}line;
typedef struct{int scene;const char*name;line intro;ev e[6];line ln[4];int n;}stage;
#define NST 7
static stage ST[NST]={
 {1,"SALT FLATS",{0,"talk","TAVI: THREE HUNDRED MILES.|I HAVE DONE WORSE FOR LESS."},{
  {TAP,1,0,1,ROCK,1,"SOMETHING IN THE ROAD.|ROOM ON THE LEFT."},{TAP,5,0,5,DRONE,1,"SCOUTS. LIGHT BLINDS THEM."},{TAP,4,0,4,GAP,1,"THE GROUND HAS OPENED UP.|TOO LATE TO STOP."},
  {TAP,2,0,2,TURN,2,"HARD RIGHT. NO SHOULDER."},{HOLD,3,0,3,CROSS,1,"A HARVESTER. NOBODY ABOARD.|WAIT FOR IT TO PASS."},{TAP,4,0,4,TOPPLE,1,"THE MAST IS COMING DOWN.|GET UNDER IT."}},
  {{0,"grin","TAVI: STILL GOT THE HANDS.|FOR NOW."},{2,"bram","BRAM: WHAT WAS THAT NOISE?|TAVI: NOTHING. SUSPENSION."},{4,"talk","TAVI: MACHINES DO NOT GET|TIRED. THAT IS THE PROBLEM."},{-1}},6},
 {2,"CLIFF ROAD",{0,"bram","BRAM: THE COAST, THEN.|WHAT IS LEFT OF IT."},{
  {TAP,1,0,1,TURN,1,"FIRST BEND. LEFT.|LONG WAY DOWN."},{HOLD,3,0,3,FALLROCK,1,"THE CLIFF IS LETTING GO.|LET IT FALL."},{TAP,4,0,4,GAP,1,"THERE USED TO BE A BRIDGE."},
  {EITHER,1,2,1,ROCK,1,"LEFT IS SAFE.|RIGHT IS FASTER."},{TAP,5,0,5,DRONE,1,"THEY PICKED UP THE TRAIL.|EYES LIKE THAT HATE LIGHT."},{COMBO,3,2,2,TURN,2,"LAST BEND. TOO FAST.|SLOW IT, THEN RIGHT."}},
  {{0,"talk","TAVI: I KNEW A MAN WHO|LOOKED DOWN HERE. ONCE."},{2,"grin","TAVI: THEY SHOULD REALLY|PUT UP A SIGN."},{4,"bram","BRAM: I CAN HEAR THEIR HORNS.|TAVI: THEN TALK LESS."},{-1}},6},
 {5,"THE OLD TUNNEL",{0,"calm","TAVI: SIX MILES UNDER A HILL.|NO SIGNAL. NO COMPANY."},{
  {TAP,1,0,1,TRAIN,1,"HEADLAMP. THE LINE IS LIVE.|GET LEFT."},{COMBO,3,2,3,ROOF,2,"THE ROOF IS COMING IN.|STOP, THEN GO RIGHT."},{HOLD,5,0,5,DRONE,1,"THEY NEST IN THE DARK.|KEEP THE LIGHT ON THEM."},
  {TAP,2,0,2,TURN,2,"THE TUNNEL BENDS RIGHT."},{TAP,4,0,4,GATE,1,"FLOOD DOOR. STILL WORKS.|OUTRUN IT."},{EITHER,2,1,2,TRAIN,2,"RIGHT IS SAFE.|LEFT IS FASTER."}},
  {{0,"grin","TAVI: SO MUCH FOR ABANDONED."},{2,"look","TAVI: I CAN HEAR THEM|MOVING IN THE WALLS."},{4,"talk","TAVI: DAYLIGHT. OR WHAT|PASSES FOR IT."},{-1}},6},
 {3,"IRON HARBOR",{0,"calm","TAVI: NOBODY WORKS HERE NOW.|SOMEONE LEFT THE LIGHTS ON."},{
  {TAP,2,0,2,CRATE,2,"LOOSE CARGO.|OPEN ON THE RIGHT."},{COMBO,3,1,3,CROSS,1,"HAULER. IT CANNOT SEE US.|STOP, THEN GO LEFT."},{TAP,4,0,4,GATE,1,"IT IS SHUTTING THE GATES.|FASTER."},
  {HOLD,5,0,5,DRONE,1,"EYES IN THE DARK.|HOLD THE LIGHT ON THEM."},{TAP,1,0,1,TURN,1,"DOCK CORNER. SHARP LEFT."},{COMBO,1,4,4,GATE,1,"LAST GATE. LINE UP LEFT,|THEN EVERYTHING SHE HAS."}},
  {{0,"machine","DREDGE: STOP. YOU CARRY WHAT|IS OWED TO SALVAGE."},{2,"grin","TAVI: GET IN LINE."},{4,"look","TAVI: ONE MORE. COME ON."},{-1}},6},
 {6,"THE VIADUCT",{0,"talk","TAVI: A RAIL BRIDGE. IN FOG.|I USED TO HAVE STANDARDS."},{
  {TAP,2,0,2,TRAIN,2,"SOMETHING ON THE RAILS.|GET RIGHT."},{TAP,4,0,4,GAP,1,"THE TRACK JUST ENDS.|DO NOT LIFT."},{MASH,4,0,4,STUCK,1,"WHEEL IN THE RAILS.|HAMMER THE BOOST."},
  {TAP,5,0,5,DRONE,1,"SCOUTS IN THE FOG.|BURN THEM OFF."},{COMBO,1,4,4,TOPPLE,1,"THE FRAME IS GOING.|LEFT, THEN GO."},{TAP,4,0,4,GAP,1,"ONE SPAN MISSING.|IT WILL HAVE TO DO."}},
  {{0,"grin","TAVI: IT HAD NO DRIVER.|OF COURSE IT HAD NO DRIVER."},{2,"bram","BRAM: WHERE ARE YOU?|TAVI: ON THE BRIDGE. SORT OF."},{4,"machine","DREDGE: EVERY ROAD|COMES DOWN TO THE SEA."},{-1}},6},
 {4,"STORM CAUSEWAY",{0,"look","TAVI: LAST STRETCH.|HOLD TOGETHER, OLD GIRL."},{
  {TAP,2,0,2,WAVE,2,"THE SEA IS ON THE ROAD.|KEEP RIGHT."},{HOLD,5,0,5,DRONE,1,"SCOUTS IN THE RAIN.|KEEP THE LIGHT ON THEM."},{EITHER,1,2,1,ROCK,1,"SOMEBODY DID NOT MAKE IT.|LEFT IS SAFE, RIGHT FASTER."},
  {TAP,4,0,4,TOPPLE,1,"THE PYLON WILL NOT HOLD.|GO, GO."},{COMBO,3,1,3,CROSS,1,"IT IS BLOCKING THE ROAD.|STOP, THEN LEFT."},{TAP,4,0,4,GAP,1,"THE LAST SPAN IS GONE."}},
  {{0,"ships","BRAM: THEY ARE DRIFTING IN.|TEN MINUTES. MAYBE LESS."},{2,"fierce","TAVI: I SEE THE TOWER."},{4,"machine","DREDGE: THERE IS NO MORE ROAD."},{-1}},6},
 {7,"THE DREDGE",{0,"machine","DREDGE: ALL THAT IS LOST|BELONGS TO ME."},{
  {TAP,1,0,1,ARM,1,"IT IS REACHING FOR US.|GET LEFT."},{TAP,2,0,2,ARM,2,"THE OTHER ARM.|RIGHT."},{MASH,4,0,4,CLAW,1,"IT HAS US BY THE ROOF.|HAMMER THE BOOST."},
  {COMBO,3,1,3,ARM,1,"IT IS LEADING US.|STOP SHORT, THEN LEFT."},{HOLD,5,0,5,DRONE,1,"THE EYE IS OPEN. WIDE OPEN.|HOLD THE LAMP ON IT."},{TAP,4,0,4,GAP,1,"ITS BACK IS A RAMP.|OVER THE TOP."}},
  {{1,"look","TAVI: YOU WANT IT?|COME AND LOOK AT IT."},{2,"machine","DREDGE: RETURN|WHAT IS OWED."},{3,"fierce","TAVI: SEND ME THE BILL."},{-1}},6}};
#define LEAD 8
static int WINOF(ev*e){return e->kind==COMBO?26:e->kind==MASH?30:e->kind==HOLD?22:16;}
#define SEA (sc==4||sc==7)
static int sc; static float T; /* now */
static float evs[10]; static int evt[10]; static stage*G; static int failing,altev=-1;
static int side(int i){int d=G->e[i].sd;return altev==i?3-d:d;}
static float hazl(int i){return G->e[i].kind==EITHER&&G->e[i].haz==ROCK?0:side(i)==1&&altev!=i||side(i)==2&&altev==i?1.3f:-1.3f;}
static void rock(float s,float l,float y,float r,float a){fr q=mk(s,l,y,a,0,a*.6f);
  tbox(&q,-r,r,-r,r,0,-r*.55f,r*.65f,-r*.5f,r*.55f,r*1.15f,9,15,14,15);quad(P(&q,-r,-.03f,-r),P(&q,r,-.03f,-r),P(&q,r,-.03f,r),P(&q,-r,-.03f,r),15);}
static void drone(float s,float l,float y,int k){fr q=mk(s,l,y,.2f,0,0);q.r=M(q.r,1.6f);q.u=M(q.u,1.6f);q.f=M(q.f,1.6f);
  tbox(&q,-.7f,.7f,-.6f,.6f,0,-.4f,.4f,-.35f,.35f,.6f,14,15,15,15);
  disc(P(&q,0,.3f,-.75f),.26f,6,13,0);
  float w=(k&1)?1.7f:1.3f; bias=.01f;
  quad(P(&q,-w,.75f,-.15f),P(&q,-.5f,.6f,-.15f),P(&q,-.5f,.8f,.1f),P(&q,-w,.95f,.1f),12);
  quad(P(&q,w,.75f,-.15f),P(&q,.5f,.6f,-.15f),P(&q,.5f,.8f,.1f),P(&q,w,.95f,.1f),12);bias=0;}
static void hazard(int i){oid=2+i;ev e=G->e[i];float s=evs[i],dt=T-evt[i];float sg=G->e[i].sd==1?1:-1;int k=(int)T;
  if(dt<-60||dt>30)return;
  int ok=!(failing==i+1);
  switch(e.haz){
  case ROCK:{float l=hazl(i);rock(s+1.5f,l,0,2.2f,.4f);rock(s+4,l*2.6f,0,1.5f,1.1f);rock(s,l*2.3f,0,.9f,.2f);}break;
  case CRATE:{fr q=mk(s+3,hazl(i)*1.6f,0,.12f,0,0);box(&q,-2.6f,2.6f,0,2.6f,-1.5f,3,14,15,14);
     bias=.01f;for(int j=0;j<4;j++)quad(P(&q,-2.2f+j*1.25f,.3f,-1.55f),P(&q,-1.7f+j*1.25f,.3f,-1.55f),P(&q,-1.7f+j*1.25f,2.3f,-1.55f),P(&q,-2.2f+j*1.25f,2.3f,-1.55f),15);bias=0;}break;
  case CROSS:{float l=dt*1.25f; if(l<-50||l>34)break; if((!ok||e.kind==COMBO)&&l>1.8f)l=1.8f; fr q=mk(s+3,l,0,1.5708f,0,0);
     /* autonomous hauler: slab body, eye mast, treads */
     box(&q,-1.5f,1.5f,0,1,-3,3,0,0,0);tbox(&q,-1.7f,1.7f,-3.2f,3.2f,.9f,-1.4f,1.4f,-3,2.2f,2.6f,14,14,15,15);
     box(&q,-.5f,.5f,2.6f,3.6f,.6f,1.7f,15,15,15);disc(P(&q,-.7f,3.1f,1.1f),.42f,6,(k&2)?13:9,0);
     bias=.01f;for(int j=0;j<3;j++)quad(P(&q,-1.75f,1.2f,-2.6f+j*1.9f),P(&q,-1.75f,1.2f,-1.7f+j*1.9f),P(&q,-1.6f,2.f,-1.7f+j*1.9f),P(&q,-1.6f,2.f,-2.6f+j*1.9f),15);bias=0;}break;
  case FALLROCK:{float l=-7+(dt+6)*1.2f,y=0;if(dt<-6){l=-7+(dt+6)*.12f;y=-(dt+6)*.42f;}if(y>16)break; if(!ok&&l>.4f)l=.4f;
     if(l>8)y=-(l-8)*(l-8)*.35f; rock(s+3,l,y,2.3f,k*.5f);rock(s+7,l-3.5f,y*1.2f,1.2f,k*.7f);}break;
  case DRONE:{float u=ok&&dt>-LEAD+2?(dt+LEAD-2):0;for(int j=0;j<3;j++){float l=(j-1)*2.7f;
     drone(s+2+j%2,l+(j-1)*u*.8f+(j-1)*.9f,1.5f+.25f*((k/2+j)&1)+u*(j==1?.9f:.55f),k);}}break;
  case GAP:case STUCK:case CLAW:break;
  case TRAIN:{float z=s-dt*2.6f,l=hazl(i)*1.35f;if(z>s+110||z<s-60)break;fr q=mk(z,l,0,0,0,0);
     box(&q,-1.9f,1.9f,.5f,3.9f,0,14,14,15,15);box(&q,-1.6f,1.6f,0,.5f,.4f,13,0,0,0);box(&q,-1.3f,1.3f,3.9f,4.3f,1,13,15,15,15);
     bias=.012f;quad(P(&q,-1.5f,2.4f,-.05f),P(&q,1.5f,2.4f,-.05f),P(&q,1.5f,3.4f,-.05f),P(&q,-1.5f,3.4f,-.05f),0);quad(P(&q,-1.9f,.6f,-.05f),P(&q,1.9f,.6f,-.05f),P(&q,1.9f,.9f,-.05f),P(&q,-1.9f,.9f,-.05f),11);
     for(int j=0;j<4;j++)for(int d=-1;d<=1;d+=2)quad(P(&q,d*1.93f,2.2f,1.5f+j*3),P(&q,d*1.93f,2.2f,3.4f+j*3),P(&q,d*1.93f,3.2f,3.4f+j*3),P(&q,d*1.93f,3.2f,1.5f+j*3),0);
     bias=.03f;disc(P(&q,0,1.65f,-.1f),.62f,9,13,0);disc(P(&q,0,1.65f,-.14f),.36f,8,9,0);bias=0;}break;
  case ROOF:{float l=-sg*-2.4f,y=dt<-9?7.2f:7.2f-(dt+9)*(dt+9)*.32f;if(y<0)y=0;l=e.sd==2?-2.3f:2.3f;if(!ok)l*=.35f;
     rock(s+4,l,y,2.3f,.5f);rock(s+7,l*1.7f,y>2?y+.6f:0,1.6f,1.3f);rock(s+2.6f,l*.2f,y>1?y+1:0,.7f,.2f);if(dt<-6)for(int j=0;j<5;j++){fr q=mk(s+3+j%3,(j-2)*1.1f,6.2f-(((int)dt+80+j*3)%9)*.7f,j,0,0);box(&q,-.14f,.14f,0,.3f,-.14f,.14f,15,15,14);}}break;
  case ARM:{float hl=e.kind==COMBO?1.7f*sg:hazl(i)*1.9f,y=dt<-11?8.5f-sinf(dt*.2f)*.6f:8.5f-(dt+11)*(dt+11)*.085f;if(y<0)y=0;if(ok&&dt>9&&e.kind!=COMBO)y=(dt-9)*1.2f;if(!ok)hl*=.3f;
     fr q=mk(s+3,hl,y,.3f,0,0);tbox(&q,-.9f,.9f,-.9f,.9f,3.2f,-1.3f,1.3f,-1.3f,1.3f,26,14,15,14,15);box(&q,-1.7f,1.7f,2.4f,3.6f,-1.7f,1.7f,14,15,15);
     for(int j=0;j<4;j++){float a=j*1.5708f+.78f,x=cosf(a)*1.9f,z=sinf(a)*1.9f;tbox(&q,x*.55f-.3f,x*.55f+.3f,z*.55f-.3f,z*.55f+.3f,0,x-.45f,x+.45f,z-.45f,z+.45f,2.6f,14,j&1?15:14,j&1?14:15,15);}
     bias=.02f;disc(P(&q,0,3,-1.75f),.4f,7,11,0);bias=0;for(int j=0;j<5;j++){bias=.01f;quad(P(&q,-1.1f,5+j*3.6f,-1.05f-j*.05f),P(&q,1.1f,5.8f+j*3.6f,-1.05f-j*.05f),P(&q,1.1f,6.4f+j*3.6f,-1.07f-j*.05f),P(&q,-1.1f,5.6f+j*3.6f,-1.07f-j*.05f),0);bias=0;}}break;
  case TOPPLE:{float a=(dt+7)/9;if(a<0)a=0;if(a>1)a=1;a=a*a*1.5f; fr q=mk(s+3.5f,-6.5f,0,0,0,a);
     box(&q,-.5f,.5f,0,13,-.5f,.5f,14,15,14);box(&q,-1.8f,1.8f,11,11.5f,-.3f,.3f,14,15,15);box(&q,-1.3f,1.3f,8.6f,9.1f,-.3f,.3f,14,15,15);
     if(dt<3)disc(P(&q,0,12.6f,-.6f),.5f,6,13,0);}break;
  case GATE:{float y=dt<-22?6.2f:dt<-8?6.2f-(dt+22)*.07f:5.2f;if(!ok&&dt>-8)y=5.2f-(dt+8)*.75f;if(ok&&dt>7)y=5.2f-(dt-7)*.8f;if(y<0)y=0; fr q=mk(s+3,0,0,0,0,0);
     box(&q,-7,-5.2f,0,8,-.8f,.8f,14,15,15);box(&q,5.2f,7,0,8,-.8f,.8f,14,15,15);box(&q,-7,7,7,8.6f,-.8f,.8f,14,15,15);
     box(&q,-5.2f,5.2f,y,7,-.3f,.3f,14,14,14);bias=.01f;
     for(int j=0;j<6;j++)quad(P(&q,-5+j*1.8f,y,-.35f),P(&q,-4.1f+j*1.8f,y,-.35f),P(&q,-3.4f+j*1.8f,y+.9f,-.35f),P(&q,-4.3f+j*1.8f,y+.9f,-.35f),13);
     disc(P(&q,0,7.8f,-.9f),.5f,6,(k&2)?10:9,0);bias=0;}break;
  case WAVE:{float a=dt<-14?(dt+40)/90:.29f+(dt+14)*.052f;if(a<0)a=0;if(a>1.4f)a=2.8f-a;if(a<=0)break;
     for(int j=0;j<4;j++){float z=s-2+j*3,hh=a*(j==1||j==2?7:4.5f),r=-7+a*8;fr q=mk(z,0,-1,0,0,0);
       v3 p0=P(&q,-14,0,0),p1=P(&q,r,0,0),p2=P(&q,r-1.5f,hh*.7f,0),p3=P(&q,r-4,hh,0),p4=P(&q,-14,hh*.8f,0);
       tri(p0,p1,p2,12);tri(p0,p2,p3,12);tri(p0,p3,p4,14);bias=.02f;tri(p2,p3,P(&q,r-.2f,hh*.95f,0),9);disc(p3,.9f*a,6,9,j);disc(p1,.8f*a,6,9,j);bias=0;}}break;
  }}
static int ingap(float s){for(int i=0;i<G->n;i++)if(G->e[i].haz==GAP&&s>=evs[i]+2&&s<evs[i]+15)return 1;return 0;}
static void sky(void){ float ph=atan2f(cf.x,cf.z),hy=F*tanf(asinf(cf.y)),cs=cosf(rl),sn=sinf(rl);
  for(int py=0;py<H;py++)for(int px=0;px<W;px++){float X_=px-W/2,Y_=H/2-py;float u=X_*cs-Y_*sn,v=X_*sn+Y_*cs; /* unrolled, up */
    if(sc==5){fb[py][px]=0;zb[py][px]=0;ob[py][px]=0;continue;}
    float an=ph+atanf(u/F),a=an*9;int x=(int)(u+W/2+400),d=(int)floorf(v+hy+.5f);int m=0,c; /* d>0 above horizon */
    d=(int)floorf(v+hy*1.f+.5f);
    if(sc==1){float p=sinf(a*1.3f)+.6f*sinf(a*2.9f+1);m=p>.7f?9:p>.25f?6:p>-.3f?2:0;}
    else if(sc==2){float p=sinf(a*.8f)+.5f*sinf(a*2.3f);if(p>.5f)m=(int)((p-.5f)*7);}
    else if(sc==3){int q=(int)floorf(an*14+500);unsigned r=q*2654435761u;m=3+((r>>24)&15);}
    m=m*F/170;
    if(d>m)c=d>21*F/170?1:d>8*F/170?2:3; else if(d>0)c=4; else c=5;
    if(sc==3&&c==4&&((x>>1)%4==1)&&(d%5==2)&&((((int)floorf(an*14+500))*7+d)%3))c=13;
    if(sc==6){int f=d+(int)(3*sinf(a*.7f));c=f>34*F/170?1:f>12*F/170?2:3;}
    if(sc!=1&&sc!=3&&sc!=6&&d<-1&&d>-14&&((-d)%5==2)&&(((x-d*7)>>4)%3==0))c=6;
    fb[py][px]=c;zb[py][px]=0;ob[py][px]=0;}
}
static void ink(void){static unsigned char o[H][W];memcpy(o,fb,sizeof o);
  for(int y=0;y<H-1;y++)for(int x=0;x<W-1;x++){int p=ob[y][x];if((p||ob[y][x+1]||ob[y+1][x])&&(p!=ob[y][x+1]||p!=ob[y+1][x]))o[y][x]=0;}
  memcpy(fb,o,sizeof o);}
static void flat(float x0,float y0,float x1,float y1,float x2,float y2,int c){float ar=(x1-x0)*(y2-y0)-(y1-y0)*(x2-x0);if(fabsf(ar)<1)return;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float a=((x1-x)*(y2-y)-(y1-y)*(x2-x))/ar,b=((x2-x)*(y0-y)-(y2-y)*(x0-x))/ar;if(a>=0&&b>=0&&a+b<=1)fb[y][x]=c;}}
static void slines(int t,int n,float r0,int c){for(int i=0;i<n;i++){unsigned h=(i*7919u+(t%3)*104729u)*2654435761u;float a=(i+((h>>8)&255)/256.f)*6.2832f/n,w=.015f+((h>>16)&15)*.002f,r=r0+((h>>20)&31);
   flat(128+cosf(a)*r*1.6f,44+sinf(a)*r*.8f,128+cosf(a-w)*300,44+sinf(a-w)*300,128+cosf(a+w)*300,44+sinf(a+w)*300,c);}}
static void lighthouse(float s,float l,float k,int lit){oid=20;fr q=mk(s,l,0,0,0,0);
  tbox(&q,-6*k,6*k,-6*k,6*k,-2,-4*k,4*k,-4*k,4*k,2*k,14,15,14,15);
  for(int i=0;i<5;i++){float a=(2.4f-i*.22f)*k,b=(2.18f-i*.22f)*k;tbox(&q,-a,a,-a,a,(2+i*3)*k,-b,b,-b,b,(5+i*3)*k,9,i&1?11:14,i&1?10:9,9);}
  box(&q,-1.8f*k,1.8f*k,17*k,17.5f*k,-1.8f*k,1.8f*k,15,15,15);
  box(&q,-1.f*k,1.f*k,17.5f*k,20*k,-1.f*k,1.f*k,lit?9:12,lit?13:12,lit?9:12);
  tbox(&q,-1.5f*k,1.5f*k,-1.5f*k,1.5f*k,20*k,0,0,0,0,22*k,11,11,10,10);
  if(lit){v3 t=P(&q,0,18.8f*k,-1.2f*k);bias=.02f;disc(t,2.2f*k,8,9,.3f);bias=0;
    float a=lit*.16f;v3 d=A(M(q.r,cosf(a)*90*k),M(q.f,-sinf(a)*70*k));v3 e=A(t,d);
    tri(t,A(e,(v3){0,9*k,0}),A(e,(v3){0,-7*k,0}),13);
    e=D(t,d);tri(t,A(e,(v3){0,9*k,0}),A(e,(v3){0,-7*k,0}),13);}}
static float endS=0;
static void world(float s0,float s1){oid=0;
  for(float s=floorf(s0/STR)*STR;s<s1;s+=STR/2){int st=((int)floorf(s/STR+.01f))&1;float e=s+STR/2;
    float hw=5.2f; int g=ingap(s+STR/4);
    int ga=5,ra=7; if(fabsf(s-camS)*170/F>62){ga=5;ra=7;}
    if(sc==5){quad(R(s,-7.5f,0),R(s,-hw,0),R(e,-hw,0),R(e,-7.5f,0),5);quad(R(s,hw,0),R(s,7.5f,0),R(e,7.5f,0),R(e,hw,0),5);
      for(int d=-1;d<=1;d+=2){quad(R(s,d*7.5f,0),R(e,d*7.5f,0),R(e,d*7.5f,4.6f),R(s,d*7.5f,4.6f),15);quad(R(s,d*7.5f,4.6f),R(e,d*7.5f,4.6f),R(e,d*4.4f,7),R(s,d*4.4f,7),0);
        if(st){float w=s+STR*.13f;quad(R(s,d*7.4f,0),R(w,d*7.4f,0),R(w,d*7.4f,4.6f),R(s,d*7.4f,4.6f),14);quad(R(s,d*7.4f,4.6f),R(w,d*7.4f,4.6f),R(w,d*4.35f,6.95f),R(s,d*4.35f,6.95f),14);}
        else quad(R(s,d*7.35f,3.1f),R(s+STR*.3f,d*7.35f,3.1f),R(s+STR*.3f,d*7.35f,3.5f),R(s,d*7.35f,3.5f),13);}
      quad(R(s,-4.4f,7),R(e,-4.4f,7),R(e,4.4f,7),R(s,4.4f,7),0);}
    if(sc==1||sc==3){
      if(!g){quad(R(s,-90,0),R(s,-hw,0),R(e,-hw,0),R(e,-90,0),ga);quad(R(s,hw,0),R(s,90,0),R(e,90,0),R(e,hw,0),ga);}
      else {quad(R(s,-90,0),R(s,-14,0),R(e,-14,0),R(e,-90,0),ga);quad(R(s,14,0),R(s,90,0),R(e,90,0),R(e,14,0),ga);}
    }else if(sc==2&&!g)quad(R(s,-9,0),R(s,-hw-.8f,0),R(e,-hw-.8f,0),R(e,-9,0),ga==5?14:15);
    if(sc==2){quad(R(s,-9,0),R(e,-9,0),R(e,-11,15),R(s,-11,15),st?14:15);
      if(!g)quad(R(s,hw+.8f,0),R(e,hw+.8f,0),R(e,hw+1.5f,-14),R(s,hw+1.5f,-14),15);}
    if(g&&sc==6)continue;
    if(g){quad(R(s,-14,-6),R(s,14,-6),R(e,14,-6),R(e,-14,-6),SEA?12:0);
      if(!ingap(e+STR/4))quad(R(e,-14,-6),R(e,14,-6),R(e,14,0),R(e,-14,0),SEA?0:sc==1?11:15);continue;}
    float ow=(sc==2||SEA||sc==6)?hw+.8f:hw;
    if(SEA||sc==6){quad(R(s,-ow,0),R(e,-ow,0),R(e,-ow,-3),R(s,-ow,-3),15);quad(R(s,ow,0),R(e,ow,0),R(e,ow,-3),R(s,ow,-3),15);}
    quad(R(s,-ow,0),R(s,ow,0),R(e,ow,0),R(e,-ow,0),ra);
    bias=.004f;
    if(!g&&st&&fabsf(s-camS)*170/F<62){int n6=(int)floorf(s/STR+.01f);float j=((n6%3+3)%3)-1; /* patched asphalt, sparse ground marks */
      quad(R(s,j*2-1.6f,0),R(s,j*2+1.6f,0),R(s+STR*.16f,j*2+1.9f,0),R(s+STR*.16f,j*2-1.3f,0),8);
      if(sc==6){quad(R(s,-4.6f,0),R(s,4.6f,0),R(s+STR*.2f,4.6f,0),R(s+STR*.2f,-4.6f,0),8);bias=.007f;for(int d=-1;d<=1;d+=2)quad(R(s,d*1.7f-.12f,0),R(s,d*1.7f+.12f,0),R(s+STR,d*1.7f+.12f,0),R(s+STR,d*1.7f-.12f,0),14);bias=.004f;}
      if(sc==1||sc==3)for(int d=-1;d<=1;d+=2){float l0=d*(12+j*4);quad(R(s,l0-5,0),R(s,l0+5,0),R(s+STR*.12f,l0+7,0),R(s+STR*.12f,l0-3,0),6);}}
    int ec=(st||fabsf(s-camS)*170/F>62)?9:(sc==3?13:sc==1?10:9);
    quad(R(s,-hw,0),R(s,-hw+.45f,0),R(e,-hw+.45f,0),R(e,-hw,0),ec);quad(R(s,hw-.45f,0),R(s,hw,0),R(e,hw,0),R(e,hw-.45f,0),ec);
    if(st&&sc!=6)quad(R(s,-.15f,0),R(s,.15f,0),R(e,.15f,0),R(e,-.15f,0),9);
    bias=0;}
  /* roadside furniture, period-locked */
  float per=STR*4;oid=22;
  for(int n=(int)floorf(s1/per);n*per>s0;n--){float s=n*per;if(ingap(s)||ingap(s+3)||ingap(s-3))continue;
    if(sc==1){fr q=mk(s,(n&1)?8.5f:-8.5f,0,0,0,0);box(&q,-.2f,.2f,0,2.6f,-.2f,.2f,14,15,15);box(&q,-.7f,.7f,1.8f,2.6f,-.15f,.15f,10,10,(n&1)?10:12);}
    if(sc==2){fr q=mk(s,5.7f,0,0,0,0);box(&q,-.2f,.2f,0,1.3f,-.2f,.2f,9,10,9);q=mk(s+per/2,5.7f,0,0,0,0);box(&q,-.2f,.2f,0,1.3f,-.2f,.2f,9,10,9);}
    if(sc==3){for(int d=-1;d<=1;d+=2){fr q=mk(s,d*13.f,0,0,0,0);int v=(n+d+400)&1;box(&q,-3,3,0,3.4f,-5,5,14,v?15:11,v?14:10);
        if(((n+d+400)%3)==0){box(&q,-3,3,3.4f,6.8f,-5,5,14,11,12);} }
      fr q=mk(s+per/2,(n&1)?7.f:-7.f,0,0,0,0);box(&q,-.15f,.15f,0,6.5f,-.15f,.15f,15,15,15);disc(P(&q,0,6.6f,0),.6f,6,13,0);}
    if(sc==6){fr q=mk(s,0,0,0,0,0);for(int d=-1;d<=1;d+=2){box(&q,d*6.2f-.3f,d*6.2f+.3f,-3,8.6f,-.35f,.35f,14,15,14);quad(R(s,d*6.2f,.2f),R(s,d*6.2f,.9f),R(s+per,d*6.2f,8.6f),R(s+per,d*6.2f,7.9f),15);}box(&q,-6.5f,6.5f,8.6f,9.4f,-.4f,.4f,14,15,15);}
    if(SEA){for(int d=-1;d<=1;d+=2){fr q=mk(s,d*5.7f,0,0,0,0);box(&q,-.25f,.25f,0,1.5f,-.25f,.25f,9,15,14);bias=.01f;disc(P(&q,0,1.6f,-.3f),.28f,6,10,0);bias=0;}}
  }
  oid=23;
  for(int i=0;i<G->n;i++)if(G->e[i].haz==TURN){int d=G->e[i].sd==1?1:-1;for(int j=0;j<4;j++){float s=evs[i]+5+j*5;if(s<s0||s>s1+20)continue;
    fr q=mk(s,d*6.6f,0,d*.75f,0,0);box(&q,-1.4f,1.4f,.8f,2.8f,-.1f,.1f,10,10,10);bias=.02f;float k=-d;
    for(int m=0;m<2;m++){float x=(-.5f+m*.9f)*k;quad(P(&q,x-.4f*k,2.6f,-.15f),P(&q,x,2.6f,-.15f),P(&q,x+.4f*k,1.8f,-.15f),P(&q,x,1.8f,-.15f),9);quad(P(&q,x-.4f*k,1.f,-.15f),P(&q,x,1.f,-.15f),P(&q,x+.4f*k,1.8f,-.15f),P(&q,x,1.8f,-.15f),9);}bias=0;}}
  if(sc==4)lighthouse(endS+34,0,1.6f,0);
  if(sc==7){lighthouse(SS[(int)T]+118,-26,1.7f,0); /* the Dredge, always just ahead, walking backward over the causeway */
    oid=24;float k=sinf(T*.25f)*.5f;fr q=mk(fmaxf(SS[(int)T]+74,camS+(F>200?0:66)),k,-3+fabsf(k),0,0,k*.03f);
    tbox(&q,-15,15,-4,12,0,-11,11,-2,10,15,14,15,15,15);tbox(&q,-7,7,-5,6,12,-5,5,-3,5,21,14,15,14,15);bias=.02f;
    disc(P(&q,0,11,-5.2f),4.3f,14,0,0);disc(P(&q,0,11,-5.3f),3.4f,12,11,0);disc(P(&q,0,11,-5.4f),1.5f,9,13,0);bias=0;
    for(int j=0;j<5;j++)box(&q,-10+j*4.4f,-8.6f+j*4.4f,-4,3.5f,-6,-4,0,15,0);
    for(int d=-1;d<=1;d+=2){box(&q,d*13-1.2f,d*13+1.2f,8,27,-1,1.4f,15,14,15);box(&q,d>0?4:-13,d>0?13:-4,25,27,-1,1.4f,15,14,15);}}
}
static void emit(int seg){fwrite(fb,1,W*H,fo);npos++;(void)seg;}
/* vehicle state */
static float cs,cl,cy_,cyaw,cpit,crol,cvel;static int fbk,fbo,fla;
static float bump(float t,float a,float b,float c,float d){if(t<=a||t>=d)return 0;float u=t<b?(t-a)/(b-a):t>c?(d-t)/(d-c):1;return u*u*(3-2*u);}
static const float BR[]={.6f,.3f,.1f,0,0,0,0,0,0,0,0,0,0,.3f,.7f};           /* loss = 13 */
static const float BO[]={1.25f,1.5f,1.5f,1.5f,1.5f,1.5f,1.5f,1.5f,1.5f,1.5f,1.25f}; /* gain = 5 */
static float spd(int t){
  for(int i=0;i<G->n;i++){int d=t-(evt[i]-LEAD);if(d<0)continue;
    if(G->e[i].cmd==3&&d<15)return BR[d];if(G->e[i].cmd==4&&d<11)return BO[d];}return 1;}
static void state(int t){ cl=cy_=cyaw=cpit=crol=0;fbk=fbo=fla=0;
  for(int i=0;i<G->n;i++){int d=t-(evt[i]-LEAD);if(d<0||d>32||failing==i+1)continue;ev e=G->e[i];float g=side(i)==1?-1:1;
    if(e.haz!=TURN&&e.cmd<=2){cl=g*3.1f*bump(d,0,7,11,19);float n=g*3.1f*bump(d+1,0,7,11,19)-cl;cyaw=n*.35f;crol=n*.12f;}
    if(e.haz==TURN){cyaw=g*.38f*bump(d,1,7,14,20);cl=-g*1.2f*bump(d,3,9,14,22);crol=-g*.06f*bump(d,1,6,14,18);fbk=e.kind==COMBO&&d<6;}
    if(e.cmd==3){fbk=d<12;cpit=d<5?-.07f:0;if(e.kind==COMBO){cl=g*3.3f*bump(d,12,18,23,30);float n=g*3.3f*bump(d+1,12,18,23,30)-cl;cyaw=n*.35f;crol=n*.12f;}}
    if(e.cmd==4){fbo=d<11?1+(d&1):0;cpit=d<3?.08f:0;if(e.kind==COMBO)cl=g*1.4f*bump(d,0,4,12,20);
      if(e.haz==GAP){float u=(d-LEAD)/9.f;if(u>0&&u<1){cy_=4*2.f*u*(1-u);cpit=.22f*(1-2*u);}}}
    if(e.cmd==5)fla=d<(e.kind==HOLD?12:7)?1+(d&1):0;}
}
static void puffs(float s,float l,int d,int water){if(d>14||d<0)return;for(int i=0;i<11;i++){oid=0;float a=i*.62f,r=.8f+d*.34f+.25f*(i%3);
   disc(R(s+(i%4-1.5f)*.8f,l+cosf(a)*r*1.4f,.3f+(i%4)*.34f*(1+d*.12f)),(.5f+.17f*(i%4))*(d<6?1.1f:(16-d)/9.f),9,water?(i%3?12:9):(i%3?15:14),i);}}
static void sub(const char*t){fprintf(fm,"sub %d %s\n",npos,t);}
static int dlen=40;
static void art(const char*n,int len,int ch,const char*t){ /* ch = scene number */
  static const char*SP[]={"jump","land","hit","fall","brakewheel","boostwheel","claw","stuck","blind","sink","headlights","station",0};
  int pal=!strncmp(n,"bram",4)?15:!strcmp(n,"machine")||!strncmp(n,"ships",5)?16:!strcmp(n,"dawn")?17:!strcmp(n,"title")?11:7+ch;
  for(int i=0;SP[i];i++)if(!strcmp(n,SP[i]))pal=ch;
  if(!strcmp(n,"station"))pal=18;
  if(t)len=strchr(t,'|')?dlen:30;
  fprintf(fm,"cut %d %d\nart %d %d %s %d\n",npos,pal,npos,len,n,ch);if(t)sub(t);memset(fb,0,sizeof fb);for(int i=0;i<len;i++)emit(0);}
enum{THREAT,CUE,PAY,PAY2,BEAUTY,INTRO,OUTRO,FAIL};
static float hs_;static int sdOf(int i){return sc==2?1:(i&1)?1:-1;}
static int cockpit(int i){return G->e[i].haz!=TURN&&(i+sc)%3==1&&sc!=7;}
static void camera(int k,int i,int t,float s,float l){float e=evs[i],sd=sdOf(i);int h=G->e[i].haz;float g=side(i)==1?-1:1;F=170;
  #define LK(cs_,cl_,ch_,ts,tl,th,ro) do{float L_=cl_,H_=ch_;if(sc==5){L_=fminf(6.6f,fmaxf(-6.6f,L_));H_=fminf(5.6f,H_);}camS=cs_;look(R(cs_,L_,H_),R(ts,tl,th));roll(ro);}while(0)
  switch(k){
  case THREAT:switch(h){
    case TURN:LK(e-17+t*.3f,-g*2,11-t*.25f,e+9,g*3,0,g*.08f);break;
    case GAP:LK(e-8+t*.25f,sd*4,1.7f,e+10,-sd*1,-1.2f,sd*.13f);break;
    case CROSS:{float hl=(T-evt[i])*1.25f;LK(e-5,hl+13,1.f,e+3,hl,1.9f,.12f);}break;
    case FALLROCK:LK(e-7,3.5f,.9f,e+3,-9.5f,7.5f,-.15f);break;
    case TOPPLE:LK(e-9+t*.1f,3,.6f,e+3.5f,-5.5f,6.2f,.16f);break;
    case GATE:LK(e-13+t*.3f,-2.5f,.7f,e+3,0,3.8f,-.12f);break;
    case WAVE:LK(e-9,5,1.5f,e+3,-12,2.f,.14f);break;
    case DRONE:LK(e-9+t*.2f,sd*2.5f,.8f,e+2,0,2.6f,sd*.15f);break;
    case TRAIN:LK(e-8+t*.2f,-hazl(i)*2.4f,.8f,e+9,hazl(i),2.1f,g*.13f);break;
    case ROOF:LK(e-7+t*.2f,3.8f,.8f,e+5,0,4.6f,.15f);break;
    case ARM:LK(e-13+t*.3f,-hazl(i)*3.2f,.7f,e+4,hazl(i)*1.2f,5.4f,g*.1f);break;
    case STUCK:LK(e-8+t*.2f,2.8f,.6f,e+4,0,.8f,.14f);break;
    case CLAW:LK(SS[(int)T]+10,2,1.6f,SS[(int)T]+74,0,9,-.1f);F=230;break;
    default:LK(e-11+t*.3f,sd*3.5f,.7f,e+2,hazl(i),1.6f,sd*.14f);}
    if(sc==7&&h==DRONE){LK(SS[(int)T]+6,3,1.8f,SS[(int)T]+74,0,9.5f,.1f);F=260+t*5;}break;
  case CUE:
    if(cockpit(i)){LK(s-.3f,0,2.1f,s+20,0,1.5f,0);F=150;}
    else if(h==TURN||(i+sc)%3==2)LK(s-10,sd*4.5f,6.2f,s+11,0,.4f,sd*.05f);
    else LK(s-7.5f,-sd*3.2f,1.3f,s+12,sd*.8f,1.9f,-sd*.12f);
    break;
  case PAY:
    if(h==GAP)LK(e+9,sd*13.5f,.9f,s*.6f+(e+9)*.4f,0,2.2f,-sd*.07f);
    else if(h==DRONE)LK(s-8.5f,sd*2,1.2f,s+10,0,3.f,sd*.1f);
    else if(h==TURN){LK(e+13,sc==2&&g<0?-6.5f:g*7.5f,1.3f,s,l,1.4f,g*.13f);}
    else if(h==CROSS||h==FALLROCK||h==ROOF||(h==ARM&&G->e[i].kind==COMBO))LK(e-8.5f,sd*2.6f,.8f,s,0,1.4f,sd*.14f);
    else if(h==GATE||h==TOPPLE||h==STUCK||h==CLAW)LK(e+17,sd*3.4f,.9f,s,0,2.2f,sd*.1f);
    else LK(e+15,g*-1.2f,.9f,s,l,1.5f,g*.15f);
    break;
  case PAY2:if(G->e[i].kind==COMBO)LK(s-7.5f,g*1.4f+l*.7f,1.9f,s+10,g*.8f+l*.5f,1.7f,g*.06f);else LK(s-7.5f,g*-2.6f,1.7f,s+10,0,1.8f,.07f);break;
  case BEAUTY:LK(s+2+t*.3f,(sc==2||sc==6)?5.6f:-7.4f,1.1f,s+.5f,0,1.7f,-.06f);break;
  case INTRO:LK(SS[0]+30,4.5f,.8f,s,0,1.6f,.1f);F=170+(t<8?(8-t)*30:0);break;
  case OUTRO:LK(SS[(int)T-t]+10,3.6f,.8f,s,0,1.5f,-.1f);break;
  case FAIL:
    if(h==GAP)LK(e-7,sd*4.5f,1.2f,s+3,0,.8f,-sd*.1f);
    else if(h==TURN)LK(e-3,-g*2.f,2.4f,s,l*.8f,1,-g*.1f);
    else LK(s+7.5f,sd*2.6f,.7f,s,0,1.5f,sd*.16f);
    break;}
}
static void draw(int k,int i,int t,int tt){T=tt;float s=SS[tt];camera(k,i,t,s,cl);
  sky();world(fminf(s,camS)-50,fmaxf(s,camS)+130);for(int q=0;q<G->n;q++)hazard(q);}
static void shot(int k,int i,int t0,int n,const char*txt){
  fprintf(fm,"cut %d %d\n",npos,sc);if(txt)sub(txt);
  int cock=k==CUE&&cockpit(i);if(cock)fprintf(fm,"cock %d %d %d\n",npos,n,0);
  for(int t_=0;t_<n;t_++){int t=k==CUE?t_:k==THREAT?t_*12/n:t_&~1;state(t0+t);draw(k,i,t,t0+t);
    if(k!=THREAT&&!cock)car(SS[t0+t],cl,cy_,cyaw,cpit,crol,fbk,fbo,fla);
    if(k==THREAT&&(sc==7&&(G->e[i].haz==CLAW||G->e[i].haz==DRONE)))car(SS[t0+t],cl,cy_,cyaw,cpit,crol,0,0,0);
    ink();emit(0);}
}
static void insert(int c){
  if(c==1)art("wheelL",6,sc,0);if(c==2)art("wheelR",6,sc,0);if(c==5)art("lamp",7,sc,0);
  if(c==3){art("brake",5,sc,0);art("brakewheel",7,sc,0);}
  if(c==4){art("boost",6,sc,0);art("boostwheel",6,sc,0);}}
static void payoff(int i){ev*e=&G->e[i];int c=evt[i];
  if(e->haz==GAP){art("jump",16,sc,0);art("land",11,sc,0);return;}
  if(sc==7&&e->haz==DRONE){shot(PAY,i,c-LEAD,12,0);art("blind",16,sc,0);return;}
  if(e->cmd==3){shot(PAY,i,c-LEAD,e->kind==COMBO?9:8,0);shot(PAY2,i,c-LEAD+(e->kind==COMBO?11:8),e->kind==COMBO?17:11,0);}
  else shot(PAY,i,c-LEAD,e->haz==TURN||e->haz==DRONE?18:e->cmd==4?12:14,0);}
int main(void){
  fo=fopen("gen/frames.bin","wb");fm=fopen("gen/meta.txt","w");
  {int st=npos;art("title",30,4,0);fprintf(fm,"title %d %d\n",st,npos-1);}
  static stage t0={4,"T"};
  #define TOWER(n_,sub_,lit_,z_) do{G=&t0;sc=0;memset(kv,0,sizeof kv);buildroad();endS=-900;camS=0;fprintf(fm,"cut %d 0\n",npos);sub(sub_);\
    for(int t_=0;t_<n_;t_++){int t=t_&~1;F=170;look((v3){0,4,z_},(v3){0,14.5f,12});sky();lighthouse(26,4,1.35f,lit_);ink();emit(0);}}while(0)
  {int st=npos;
   TOWER(40,"CAPE MARROW. 21:40.",t<20?t+1:(t==22||t==26)?20:0,-44+t*.15f);
   art("ships",22,4,"FORTY SHIPS OUT THERE.|NO LIGHT TO STEER BY.");
   art("bram",22,4,"BRAM: THE LENS IS GONE, TAVI.|YOURS IS THE LAST.");
   art("lens",14,4,"THREE HUNDRED MILES INLAND.");
   art("talk",20,4,"TAVI: I TOLD YOU I WAS DONE|WITH THAT ROAD.");
   art("machine",20,4,"DREDGE: GLASS. GRADE ONE.|ALL UNITS, RECOVER.");
   art("goggles",16,1,"TAVI: KEEP THE COFFEE ON.");
   fprintf(fm,"film OPENING %d %d\n",st,npos-1);}
  for(int si=0;si<NST;si++){G=&ST[si];sc=G->scene;failing=0;altev=-1;
    int t=66;for(int i=0;i<G->n;i++){evt[i]=t+(i?68:0);t=evt[i];}
    int len=t+44;
    SS[0]=0;for(int i=0;i<len+60;i++)SS[i+1]=SS[i]+V*spd(i);
    memset(kv,0,sizeof kv);
    for(int i=0;i<G->n;i++){evs[i]=SS[evt[i]-LEAD]+LEAD*V+1.6f;if(G->e[i].haz==GAP)evs[i]-=1.f;
      if(G->e[i].haz==TURN){float g=G->e[i].sd==1?-1:1;for(float s=evs[i]-3;s<evs[i]+23;s+=.5f)kv[(int)((s+S0)*2)]=g*.05f;}}
    buildroad();endS=SS[len]-20;
    int base=npos;int cp[10],op[10],dd[10],as[10]={0},ae[10]={0},re[10];
    char nm[80];sprintf(nm,"%s",G->name);
    shot(INTRO,0,2,24,nm);art(G->intro.art,16,sc,G->intro.txt);
    for(int i=0;i<G->n;i++){int c=evt[i];ev*e=&G->e[i];int w=WINOF(e);
      cp[i]=npos;shot(THREAT,i,c-LEAD-w-12,strchr(e->hint,'|')?34:26,e->hint);
      op[i]=npos;
      if(e->haz==CLAW)art("claw",w,sc,0);else if(e->haz==STUCK)art("stuck",w,sc,0);else shot(CUE,i,c-LEAD-w,w,0);
      dd[i]=npos-1;
      insert(e->in1);if(e->kind==COMBO)insert(e->in2);
      payoff(i);re[i]=npos;
      for(int j=0;j<4;j++)if(G->ln[j].art&&G->ln[j].after==i)art(G->ln[j].art,16,sc,G->ln[j].txt);
      if(i==1||i==3)shot(BEAUTY,i,c+8,10,0);
    }
    if(sc==7)art("sink",44,sc,"DREDGE: ...LIGHT...|TAVI: YES. THAT IS WHAT IT IS.");else shot(OUTRO,0,len-20,20,0);
    fprintf(fm,"stage %d %d %d %s\n",sc,base,npos-1,G->name);
    for(int i=0;i<G->n;i++)if(G->e[i].kind==EITHER){altev=i;as[i]=npos;insert(side(i));payoff(i);ae[i]=npos-1;altev=-1;}
    int fs[10],fe[10],fl[10];
    for(int i=0;i<G->n;i++){int td=evt[i]-LEAD,h=G->e[i].haz;failing=i+1;fs[i]=npos;float g=G->e[i].sd==1?-1:1;fl[i]=h==GAP||(h==TURN&&(sc==2||SEA||sc==6));
      art("shock",5,sc,0);
      if(h!=CLAW&&h!=STUCK){fprintf(fm,"cut %d %d\n",npos,sc);
        for(int d=1;d<=LEAD+(h==TURN?6:0);d++){cl=cy_=cyaw=cpit=crol=0;float s=SS[td]+d*V,o=SS[td+d];SS[td+d]=s;
          if(h==TURN&&d>LEAD-1){float q=s-evs[i]+3;cl=-g*.025f*q*q;cyaw=-g*.05f*q;}
          draw(FAIL,i,d,td+d);car(s,cl,0,cyaw,cpit,crol,h!=GAP,0,0);ink();emit(0);SS[td+d]=o;}}
      fe[i]=npos-1;failing=0;}
    int ht=npos;art("hit",16,sc,0);int fa=npos;art("fall",16,sc,0);int dz=npos;art("dizzy",14,sc,0);
    fprintf(fm,"wreck %d %d %d %d\n",ht,fa,dz,dz+13);
    for(int i=0;i<G->n;i++){ev*e=&G->e[i];fprintf(fm,"event %d %d %d %d %d %d %d %d %d %d %d %d %d\n",e->kind,e->in1,e->in2,op[i],dd[i],fs[i],fe[i],cp[i],as[i],ae[i],re[i],fl[i],e->sd);}
  }
  /* the two forks */
  for(int f=0;f<2;f++){int st=npos;sc=f?2:1;art(f?"forkB":"forkA",56,sc,0);int en=npos-1,l=npos;art("wheelL",8,sc,0);int rr=npos;art("wheelR",8,sc,0);fprintf(fm,"fork %d %d %d %d\n",st,en,l,rr);}
  /* mile 188: why she stopped driving */
  {int st=npos;sc=4;dlen=48;
   art("station",40,4,"MILE 188.|FIVE MINUTES. NO MORE.");
   art("bram",40,4,"BRAM: YOU NEVER TOLD ME|WHY YOU QUIT.");
   art("calm",40,4,"TAVI: ELEVEN YEARS DRIVING|RESCUE. NEVER ONCE LATE.");
   art("watch",40,4,"TAVI: THEN ONE NIGHT I WAS.|FOUR MINUTES.");
   art("calm",40,4,"TAVI: FOUR MINUTES IS A LONG|TIME TO WAIT FOR SOMEBODY.");
   art("station",40,4,"BRAM: TONIGHT YOU ARE EARLY.|TAVI: THEN LET ME DRIVE.");
   dlen=40;fprintf(fm,"film QUIET %d %d\n",st,npos-1);}
  /* endings */
  for(int en=0;en<2;en++){int st=npos;G=&t0;sc=0;memset(kv,0,sizeof kv);buildroad();
   fprintf(fm,"cut %d 0\n",npos);sub("CAPE MARROW. 23:56.|FOUR MINUTES EARLY.");
   for(int t_=0;t_<44;t_++){int t=t_&~1;T=t;endS=-900;camS=-20;F=170;sc=4;look(R(-20,-7-.05f*t,2.2f),R(20,2,8.f));world(-40,30);sky();world(-40,30);lighthouse(44,8,1.2f,0);
     float s=t<18?-14+t*1.1f:-14+18*1.1f;car(s,0,0,0,0,0,t>12&&t<20,0,0);ink();emit(0);}
   if(!en){
    art("bramhappy",20,4,"BRAM: YOU LOOK TERRIBLE.|TAVI: YOU ARE WELCOME.");
    art("lamp",18,4,"23:59.");
    TOWER(36,"THE LIGHT AT CAPE MARROW.",t+3,-38-t*.3f);
    art("shipslit",26,4,"FORTY SHIPS TURN FOR HOME.|NONE OF THEM KNOW HER NAME.");
    art("dawn",44,4,"BRAM: YOU COULD STAY.|TAVI: ...IS THERE COFFEE?");
   }else{
    art("lenscrack",20,4,"BRAM: CRACKED RIGHT THROUGH.|IT WILL NOT TAKE THE HEAT.");
    art("look",20,4,"TAVI: THEN WE USE THE CAR.");
    art("headlights",40,4,"SHE PARKED ON THE JETTY AND|KEPT THE ENGINE RUNNING.");
    art("shipslit",26,4,"THIRTY-ONE SHIPS CAME IN.|SHE COUNTED EVERY ONE.");
    art("dawn",44,4,"BRAM: YOU WERE NOT LATE.|TAVI: ...NO. NOT TONIGHT.");
   }
   fprintf(fm,"film %s %d %d\n",en?"ENDB":"ENDA",st,npos-1);}
  fclose(fo);fclose(fm);printf("%d positions\n",npos);return 0;}
