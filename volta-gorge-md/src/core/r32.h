/* VOLTA GORGE 32X - portable core. No OS calls, no floats, endian-clean. */
#ifndef R32_H
#define R32_H
typedef unsigned char u8; typedef signed char s8; typedef unsigned short u16; typedef short s16; typedef unsigned int u32; typedef int s32; typedef long long s64;
#define SW 320
#define SH 224
#define U 64                    /* world unit */
typedef struct{int N;const u16*pal,*sky;const s16*node;const u8*tun;const s16*vert;const u8*face;const u16*seg;const s16*prof,*line;const s32*box;int nbox;const s32*coil;int ncoil;const s32*rot;int nrot;const s32*mov;int nmov;const s32*pick;int npick;int sunc,rim,id,weather;}Course;
/* mov: s,x,y,hx,hy,axis|phase,amp   pick: s,x,y,type(0 repair 1 shield 2 salvo) */
typedef struct{const s16*v;int nv;const s16*f;int nf;const s16*p;int np;}Model;
extern const Course course0,course1,course2,course3,course4,course5;extern const Model model0,model1,model2,model3,model4,model5,mlod0,mlod1,mlod2,mlod3,mlod4,mlod5;
extern const s16 sintab[1024];extern const s32 ptab[4096];extern const u8 font5x7[448];
#define SIN(a) sintab[(a)&1023]
#define COS(a) sintab[((a)+256)&1023]
/* palette map */
enum{P_SKY=1,P_MAT=16,P_CRAFT=192,P_WHITE=246,P_YEL,P_RED,P_GRN,P_CYAN,P_GREY,P_DARK,P_ORG,P_SUN,P_FLAME};
typedef struct{s32 p[3];s16 r[3],u[3],f[3];}Frame;   /* position 1/64, basis Q14 */
typedef struct{u8 n,col;s16 y0,y1,x0,x1;s16 x[6],y[6];}Poly; /* bounds in pixels, corners in quarter pixels */
#define MAXPOLY 1100
extern Poly plists[2][MAXPOLY],*plist;extern int npoly,poly_drop;
typedef struct{s32 s;s16 x,y,roll,pitch,yaw;u8 model,liv,flame,on;}CraftI; /* s Q8 steps, x/y 1/64 */
typedef struct{s32 s;s16 x,y;u8 kind,t;}Fx;                             /* 1 bolt 2 spark 3 blast */
typedef struct{const Course*c;s32 cam_s;s16 cx,cy;int ncraft;CraftI cr[7];int nfx;Fx fx[8];int tick;int streak;int half;const u8*taken;int shield;}Scene; /* fx kinds: 1 bolt 2 spark 3 blast */
#define NCOURSE 6
#define NCRAFT 6
extern const Course*const courses[NCOURSE];
int mover_at(const s32*m,int tick,int half,int*x,int*y); /* where a sliding hazard is now */
void track_frame(const Course*c,s32 s,Frame*f);
void scene_build(const Scene*s);          /* fills plist, far to near */
void show_craft(int model,int liv,int yaw,int pitch,int dist,int ox,int oy);
#define BANDH 32                          /* most lines one raster() call may cover */
void raster(const Poly*list,int n,u8*fb,int pitch,int ya,int yb);/* scanlines [ya,yb): one call per CPU */
void set_palette(u16*pal,const Course*c);
void poly2d(int x0,int y0,int x1,int y1,int col);
/* overlay, drawn after the raster pass */
void text(u8*fb,int pitch,int x,int y,const char*s,int col,int big);
void rect(u8*fb,int pitch,int x,int y,int w,int h,int col);
/* game */
enum{B_UP=1,B_DOWN=2,B_LEFT=4,B_RIGHT=8,B_FIRE=16,B_SURGE=32,B_START=64};
enum{SC_TITLE,SC_MODE,SC_CRAFT,SC_TRACK,SC_RACE,SC_RESULT,SC_CUP,SC_CUPSEL,SC_UNLOCK};
enum{M_CUP,M_RACE,M_TRIAL,M_SURV,NMODE};
enum{SFX_FIRE=1,SFX_HIT,SFX_BOOM,SFX_COIL,SFX_SURGE,SFX_BEEP,SFX_GO,SFX_LAP,SFX_MOVE,SFX_PICK,SFX_ITEM=14,SFX_FANFARE};
typedef struct{s32 pos;s16 spd;s16 lane;s16 stun;u8 skill;s16 x,y,roll;}Rival;
typedef struct{int scene,mode,track,craft,t,cur,demo,paused;int cup[6],order[6],nrv;Rival rv[5];
 s32 pos;int spd;s32 px,py;int vx,vy,charge,hull,inv,dead,surge,cool,coilcd,place,lap,finished,started,fin;int time,lapt,best[NCOURSE];const char*msg;int msgt;
 Fx bolt,spark,blast[3];s16 sdx,sdy;int hits,coils,kills;u32 rs;u8 sfx;u8 music;int pal_track,flash;
 int cls,cupid,round,unlock,surv,survbest,dist,shield,salvo,newun,dirty,delta,deltat;u8 taken[12];}Game;
/* unlock bits: 1,2,4 = Mantis, Comet, Bastion   8 = Frontier Cup   16 = Grand Tour */
extern Game G;extern int view_half;
void game_init(void);void game_tick(int pad);   /* 30 Hz */
void game_view(void);                            /* builds plist */
void game_hud(u8*fb,int pitch);
#endif
