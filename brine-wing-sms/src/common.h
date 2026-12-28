/* BRINEWING - an original vertical shooter for the Sega Master System (1 MB, never more).
 * Code layout: main.c is always mapped (below 0x4000); play.c, boss.c and menu.c each own slot 1
 * (0x4000-0x7FFF) while they run. Slot 2 is data: maps, tiles, parallax phases, music, pictures, save RAM. */
#include "SMSlib.h"
#include "PSGlib.h"
#include "data.h"
typedef unsigned char u8; typedef unsigned int u16; typedef signed char s8; typedef signed int s16;
#ifdef MAIN
#define EX
#else
#define EX extern
#endif
enum { ST_TITLE=1, ST_BRIEF, ST_PLAY, ST_DOCK, ST_OVER, ST_END, ST_SCENE, ST_CREDITS, ST_CHART, ST_PASS };
enum { JELLY, DART, URCHIN, BARN, CRAB, NAUT, LANT, GEAR, SHARD, EEL, MINE, PUFF, GLIM, VALV, CACHE, RELIC };
#define NTYPE 16
#define NEN 10
#define NSH 18
#define NEB 14
#define NPK 8
#define NBM 7
#define NSP 4
#define NOB 8
/* Every actor starts with the same 6 bytes so one asm loop can draw them all:
 * vis (0 hidden, 1 = 8x16, 2 = 16x16), sprite tile, x 8.8, y 8.8 (hi bytes = pixels) */
typedef struct { u8 on,spr,xl,x,yl,y; s16 vx,vy; } Eb;
typedef struct { u8 on,spr,xl,x,yl,y; s16 vx,vy; u8 t,hp,c,ph,fl; } En;
typedef struct { u8 on,spr; s8 vx; u8 x; s8 vy; u8 y,k; } Sh;   /* velocity sits in the unused fraction bytes */
typedef struct { u8 on,spr,xl,x,yl,y; u8 k,c; } Pk;
typedef struct { u8 n,ty,x,dl,c; s8 dx; } Sp;
typedef struct { u8 on,x,y,c; } Xb;
EX En en[NEN]; EX Sh sh[NSH]; EX Eb eb[NEB]; EX Pk pk[NPK]; EX Pk bm[NBM]; EX Pk ob[NOB]; EX Sp sp[NSP]; EX Xb xb[2];
EX u8 state, stage, tick, godmode;
EX u16 fscroll, gscroll;
EX u8 px, py, pinv, cool, shield, shieldmax, hull, pulses, shregen, flash;
EX u16 pearls, score, hiscore, kills;
/* the ship: one item per slot, every slot fires together as long as the generator keeps up */
EX u8 hullmax, rec, fins, magnet, gen, rage, espr[NTYPE];
EX u8 bow, bowlv, stern, sternlv, podt[2], cools, coolp[2], dslot;
EX u16 energy; EX u8 enbar;
#define EMAX 3200
/* run options */
EX u8 diff, loop, visited, secrets, rush, unlocked; EX u16 rushsec; EX u8 rushfr;
EX u8 bossmode, boss_open; EX u8 podhp[2]; EX u16 corehp, coremax; EX u16 btime; EX u8 eyefl;
EX s8 bx, bxn; EX u8 by, traits, bl_row, bl_ready, bl_col;        /* where the boss is, and its redraw state */
EX u16 bmap[128], blit[8*18];
EX u16 mhp; EX u8 mx, my, mc, mon, mfl;                            /* mid-boss */
EX u8 bigtiles;                                                    /* 0 mid-boss tiles, 1 fireball wanted, 2 fireball loaded */
EX u8 speed, scry, rowpend, rowbuf[48]; EX u16 rowaddr;
EX u8 ns, ebhit, ebfull, shfull, hudd, sc_n;
EX u16 rng2; EX volatile u8 vbl; EX u8 musicbank, mustick, sfxpri, sfxt;
EX const u8 *evp;
EX u16 slowframes, frames, keys, kp;
EX s16 SPD[80];                                                    /* shot speed table: sine x this sea's speed */
EX s8 svx,svy;                                                     /* passed by global: SDCC miscompiles two pushed zero bytes */
#ifdef MAIN
__at(0xC800) u8 sy[64]; __at(0xC880) u8 sx[128]; __at(0xC840) u8 ly[NSH]; __at(0xC860) u8 li[NSH];   /* one page: fast 8-bit pointers */
#else
extern __at(0xC800) u8 sy[64]; extern __at(0xC880) u8 sx[128]; extern __at(0xC840) u8 ly[NSH]; extern __at(0xC860) u8 li[NSH];
#endif
#define MAP1(b) (*(volatile u8*)0xFFFE)=(b)
#define VRAM_SAT 0x3F00
#define D_SCORE 1
#define D_PEARL 2
#define D_SHIELD 4
#define D_HULL 8
#define D_PULSE 16
#define D_WEAP 32
#define D_PROG 64
#define D_STERN 128
#define FX_SHOT  sfx(SFX_SHOT,SFX_CHANNEL3,0,2)
#define FX_TICK  sfx(SFX_TICK,SFX_CHANNEL3,1,2)
#define FX_BOOM  sfx(SFX_BOOM,SFX_CHANNEL3,2,11)
#define FX_CLANK sfx(SFX_CLANK,SFX_CHANNEL2,1,4)
#define FX_CORE  sfx(SFX_CORE,SFX_CHANNEL2,2,4)
#define FX_HIT   sfx(SFX_HIT,SFX_CHANNEL2,4,6)
#define FX_CRUNCH sfx(SFX_CRUNCH,SFX_CHANNEL3,7,12)
#define FX_ALARM sfx(SFX_ALARM,SFX_CHANNEL2,3,14)
#define FX_PEARL sfx(SFX_PEARL,SFX_CHANNEL2,1,6)
#define FX_PULSE sfx(SFX_PULSE,SFX_CHANNEL2,5,24)
#define FX_BIG   sfx(SFX_BIG,SFX_CHANNEL3,6,48)
#define FX_BUY   sfx(SFX_BUY,SFX_CHANNEL2,5,8)
#define FX_NO    sfx(SFX_NO,SFX_CHANNEL2,5,6)
extern const u8 GENP[6],DRAW[6],DRAWS[6],DRAWP[7]; extern const u8 DMG[12]; extern const u8 BOOMF[10]; extern const u8 PODSPR[7]; extern const char * const INAME[3][7];
u8 rnd(void); void music(u8 b,u16 a); void jingle(u8 b,u16 a); void sfx(const u8 *p,u8 ch,u8 pri,u8 len); void audio(void); void sync(void);
void at(u8 x,u8 y); void text(u8 x,u8 y,const char *s); void num(u16 v,u8 trail); void cls(u8 t); void off(void); void on(void);
void put8(u8 x,u16 yt) __sdcccall(1); void put16_(u8 x,u16 yt) __sdcccall(1); void list(void *p,u16 ns_) __sdcccall(1);
#define YT(y,t) (((u16)(u8)(y)<<8)|(u8)(t))
#define PUT(X,Y,T) put8((X),YT((Y),(T)))
#define put16(X,Y,T) put16_((X),YT((Y),(T)))
#define LIST(p,n) list((p),((u16)sizeof(*(p))<<8)|(n))
void sat(void); void phase(u8 k); void common_load(void); void stage_pal(void); void waitkey(u16 lim);
void boom(u8 x,u8 y); void drop(u8 x,u8 y,u8 k); void bigboom(u8 x,u8 y); void hurt(void); void ebullet(u8 x,u8 y,s16 vx,s16 vy,u8 k);
void dirshot(u8 x,u8 y,u8 a,u8 k); u8 aim(u8 x,u8 y); void spawn(u8 ty,u8 x); u8 scan(u8 from,u8 c) __sdcccall(1); u16 scaled(u16 v);
/* trampolines into the boss bank, callable from play.c */
void boss_ai(void); void boss_start(void); void boss_shots(void); void mid_ai(void); void mid_start(void); void boss_pulse(void);
u8 play(void);
void boss_ai_(void); void boss_start_(void); void boss_shots_(void); void mid_ai_(void); void mid_start_(void); void boss_pulse_(void);
u8 title(void); void intro(void); void brief(void); void dock(void); void over(void); void ending(void); void chart(void); void rush_end(void); void new_run(void); void save_load(void); void save_run(void);
