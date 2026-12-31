/* MERIDIAN DRIFT - an original space trading & combat game for the Sega Master System */
#include "SMSlib.h"
#include "PSGlib.h"
typedef unsigned char u8; typedef signed char s8; typedef unsigned int u16;
/* ---- engine ---- */
extern const u8 *r_model; extern int r_cx,r_cy; extern u8 r_K,r_grp; extern s8 r_S[3],r_U[3],r_N[3];
extern u8 *g_list; extern u8 g_cnt,g_mark,g_left,g_max,g_ocnt; extern u16 g_tile;
extern u8 dot_x,dot_y,dot_t,st_n,st_q[4],st_cy,st_h; extern s8 st_roll; extern int st_pit; extern u16 st_seed; extern int stars[64];
extern int *r2a,*r2b; extern s8 r2t; extern volatile u8 tick; extern u8 vc_n; extern u16 cell_w;
extern int pl_x,pl_y; extern u8 pl_w,pl_h,pl_t,pl_max,spr_t,sat_n;
void rotv(int*p); int iabs(int v); int mul8(s8 a,s8 b); void rot2(void); int proj(int v,int z); void rt_run(void); void rt_init(void); extern u8 rt_done,rt_hold,rt_lim,b_cnt,b_buf[]; void advance(int*p); u16 vmag(int*p); extern u8 adv_s,adv_f; void reemit(u8*s); extern u8 re_n,trow; void vword(u16 a,u16 w); void vcopy(const u8*s,u16 tile);
void vfill(u16 a,u16 n); void dot(void); void cell(u8 c,u8 r); void stars_run(void); u16 rnd(void); void flush(u8*o,u8*n); void planet(void); void spr(u8 x,u8 y);
void line_isr(void);
extern const u8 mdl_heron[],mdl_shrike[],mdl_bulwark[],mdl_warden[],mdl_freighter[],mdl_station[],mdl_crate[],mdl_missile[],mdl_umbral[];
extern const u8 base_tiles[],cmap[],dash_tiles[],dash_map[],misc_sprites[],planet_pal_[];
extern const u8 logo_tiles[]; extern const u16 logo_map[]; extern const u8 logo_n;
extern const u8 mus_title[],mus_dock[],mus_flight[],sfx_laser[],sfx_elaser[],sfx_hit[],sfx_boom[],sfx_beep[],sfx_nope[],sfx_jump[],sfx_launch[],sfx_chime[];
extern const u16 pl_off0[],pl_off1[],pl_off2[],pl_off3[],pl_off4[],pl_off5[];
extern const u8 pl_dat0[],pl_dat1[],pl_dat2[],pl_dat3[],pl_dat4[],pl_dat5[];
#define BANK(n) (*(volatile u8*)0xFFFF=(n))
#define DYN 197
#define MISC 118   /* 374-256 */
#define PLT 136    /* 392-256 */
#define ONE 16128
#define occ ((u8*)0xCD00)

/* ---- state ---- */
typedef struct { u8 type,flags; int p[3],n[3],u[3]; u8 spd,hp,t,mode; int sx,sy; u8 k; } Obj;
enum{T_NONE,T_STATION,T_RAIDER,T_BULWARK,T_WARDEN,T_FREIGHT,T_CRATE,T_MISSILE,T_UMBRAL};
#define F_HOST 1
#define F_VIS 2
#define NOBJ 6
EXT Obj ob[NOBJ];
EXT u8 lists[2][600];
EXT u8 cur,lastn,pad,opad,lasttick,vs;
EXT u16 frame;
EXT u8 fps_vs;
EXT s8 alpha,beta;
EXT u8 pspd,cruise,heat,firing,twin;
EXT int fsh,rsh,energy;
EXT u8 lockd,msgt;
EXT u8 shake;
EXT int pl[3];
EXT u8 plsize,pltype,plshown;
EXT u16 stationZ;
EXT u8 hasst;
EXT u8 autod;
EXT u8 dead,deadt;
EXT u8 jumping;
EXT u8 spawnt;
EXT u8 massl;
EXT u8 part_n;
EXT int px[16],py[16],vx[16],vy[16];
EXT u8 part_t;
EXT u8 boomx,boomy,boomt;
EXT u8 elx,ely,elt;
EXT u8 ndyn,nslot;
EXT u16 trg;
/* commander */
#define MAGIC 0x4D45
struct Save { u16 magic; u8 sys; u16 cr; u8 fuel; u8 cargo[10]; u8 hold; u8 mis; u8 eq; u16 kills; u16 mrng; u8 legal; u8 sum; };
EXT struct Save C;
#define E_TWIN 1
#define E_SHLD 2
#define E_AUTO 4
#define E_SCOOP 8
EXT u8 target;
EXT u8 state;
EXT u8 mkp[10],mkq[10];
EXT u8 sysx,sysy,syseco,sysdng,systech,syspl;
EXT char sname[10];


void prt(u8 x,u8 y,const char*s,u8 hi); void prn(u8 x,u8 y,u16 v,u8 w,u8 hi); void clr(u8 y0,u8 n); void msg(const char*s); void sysgen(u8 n); u8 grnd(void); void mkmarket(void); u8 dist(u8 a,u8 b); u8 cargo_n(void); int iabs(int v); void reset_lists(void); void nosprites(void); void frame_box(const char*t); void curs(u8 x,u8 y0,u8 y,u8 n,u8 st); void money(void); void wait_vb(void); u8 rank(void);
void market(void); void yard(void); void chart(void); void logs(void); u8 pausemenu(void);
extern const char*const eco[8]; extern const char*const dng[4]; extern const char*const goods[10]; extern const char*const ranks[8];
#define SFX(x) PSGSFXPlay((void*)(x),SFX_CHANNELS2AND3)
#define HIT(k) ((keys&(k))&&!(okeys&(k)))
EXT u16 keys,okeys; EXT u8 uir;
#define UI(e) (BANK(12),uir=(e),uir)
