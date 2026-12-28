/* KILNSTRIDERS shared declarations. main.c = fixed 32 KB, combat.c = bank 2, menus.c = bank 3 */
#include "SMSlib.h"
#include "PSGlib.h"
#include "assets.h"
typedef unsigned char u8; typedef unsigned int u16; typedef signed char s8;
#define T_P 0
#define T_E (MAXP*4)
#define T_FX (T_E+MAXE*4)
#define LIM 4608            /* arena half size, 18 units in 8.8 */
#define NT 0x3800
enum {ST_WALK,ST_DASH,ST_JUMP,ST_FIRE,ST_MELEE,ST_HIT,ST_DOWN,ST_GUARD,ST_SLAM,ST_SUPER,ST_LUNGE};
enum {P_IDLE,P_WA,P_WB,P_LEAN,P_DASH,P_JUMP,P_FIRE,P_MELEE,P_HIT,P_GUARD,P_SUPER};
#define C_U 1
#define C_D 2
#define C_L 4
#define C_R 8
#define C_FIRE 16
#define C_DASH 32

typedef struct {int x,z,y,vy; int h; int hp; u8 kind,st,t,dir,cool,heat,inv,anim,old,did;
 u8 fury,ward,buff,skcd,cmb,air; } Mech;
typedef struct {int x,z,y,vx,vz,vy; u8 life,own,big,dmg;} Shot;
typedef struct {int x,z; u8 life,kind,own;} Haz; /* ground hazards */
enum {HZ_FIRE,HZ_MINE,HZ_SHELL};
#define NH 7
#define BOTH (C_FIRE|C_DASH)
typedef struct {u8 n,cur,mir; u16 fr; s8 d[MAXP*2]; } Spr;   /* uploaded metasprite */
#define NS 10

enum {HZ_VENT=3};
enum {MO_ARCADE,MO_SURVIVAL,MO_TRAIN,MO_TUTOR};
#define BK_COMBAT 2
#define BK_MENU 3
#define BK_MUL 55
#define K_BOSS 4
#define F_ENEMY 44 /* first rival frame; 105 per machine */
extern Mech pl,en; extern Shot sh[NS]; extern Haz hz[NH]; extern Spr sp,se;
extern u8 sth[4],itk,itt,shake,stop,msgt,cmbn,cmbt,mode,level,wins,agt,agx,quit,stage,round_no,pwins,ewins,sel,arena,diff,secs,tick,over,ptype,etype,aic,ait,boomt,unlocked,bossp,tell,wind,palreq,tuts,gmode;
extern int itx,itz,boomx,boomz,boomy,brg,stx[4],stz[4],wx,wz; extern u16 score,best,frames30,seed,gap; extern volatile u8 vbl;
extern const char * const skn[5],* const spn[5],* const names[5],* const anames[4];
int mulu(u8 a,int b); int muls(s8 a,int b); int sr6(int v); int sr5(int v); int bearing(int dx,int dz); u16 dist(int dx,int dz); u8 rnd(void);
void put(u8 x,u8 y,const char *s); void num(u8 x,u8 y,u8 v,u8 d); void num5(u8 x,u8 y,u16 v); u8 slen(const char*s); void center(u8 y,const char*s); void bar(u8 x,u8 y,u8 v,u8 n,u8 rev);
void waitn(u8 n); void keysup(void); void nosprites(void); void plain(void); void msg(const char*s); void sprite_pal(u8 a,u8 b); void clear_buf(void);
void load_spr(Spr *s,u8 base,u8 cap,u16 fr,u8 mir); void draw_spr(Spr *s,u8 base,u8 cap,int x,int y,u8 rev);
void play(u8 k); void quiet(void); void save_game(void);
void hurt(Mech *m,u8 d,u8 heavy,int kh); void begin_fight(void); void combat(u8 ctl); void menu(void); void select(void); void intro(void); u8 cont(void); void result(void); void ending(void); void tutor(void);
