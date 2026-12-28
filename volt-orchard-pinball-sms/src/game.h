/* Shared types, constants and variables. Numbers you may want to change are in settings/game.ini. */
typedef unsigned char u8; typedef unsigned int u16; typedef signed char s8;

/* ---- what one table looks like to the game (filled in from tables/NAME/table.ini) ---- */
typedef struct { u8 type,x0,x1; u16 y0,y1; int up; } zone_t;             /* up: least upward speed */
typedef struct { u16 events; u8 count; const char *text; } goal_t;
typedef struct { u8 x; u16 y; const char *a,*b,*c; } stop_t;               /* one stop of the guided tour */
typedef struct {
    const char *name1,*name2,*item,*item2,*hole,*hole_lit,*prize,*lanes_done,*visitor,*bonus;
    const char *storm_title,*storm_now,*storm_hint,*multi_title,*multi_now,*multi_hint,*storm_tip;
    const char *fin_text,*fin_text2,*ramp_title[2],*ramp_tip[2];
    u8 ramp_n[2],ramp_next[2],first_multi,music[4];
    u8 hold_x,hold_y,out_x,out_y; int out_speed; u8 out_random,out_either;
    u8 fin_kind,fin_count,fin_secs; u16 fin_events;
    goal_t goals[5]; const zone_t *zones;
    u8 kind; goal_t orders[5]; u8 stops; stop_t tour[8];
} table_t;
enum { Z_LANE1=1,Z_LANE2,Z_LANE3,Z_LOOPR,Z_HOLE,Z_UNUSED,Z_OUTLANE,Z_INLANE,Z_LOOPL,Z_RAMP1,Z_RAMP2 };
/* events that goals and finales can count; several can be added together */
#define EV_LOOPL 1
#define EV_LOOPR 2
#define EV_RAMP1 4
#define EV_RAMP2 8
#define EV_HOLE 16
#define EV_BUMP 32
#define EV_VISITOR 64
#define EV_LANES 128
#define EV_TARGETS 256
#define EV_SPIN 512
#define EV_COMBO 1024
enum { FIN_EVERY, FIN_COUNT, FIN_CHARGE };
enum { MODE_TRIPLE, MODE_HURRY, MODE_ORDERS, MODE_BANK };                  /* "kind" in table.ini */
enum { EASY, NORMAL, HARD, TOURNEY, DIFFS };
#include "config.h"
#include "banks.h"
extern const signed char cosq[256], sinq[256];

enum { ST_TITLE, ST_PLAY, ST_BONUS, ST_OVER, ST_NAME, ST_SCORES, ST_HELP, ST_TOUR };
enum { B_LANE, B_FREE, B_RAMP, B_HELD, B_DRAIN };                           /* what a ball is doing */
/* solid parts, as numbered in the collision maps */
enum { K_WALL=1,K_SL0,K_SL1,K_B0,K_B1,K_B2,K_T0,K_T1,K_T2,K_T3,K_S0,K_S1,K_S2,K_S3,K_GATE,K_GATE2 };

#define PX(v) ((u16)(v)<<7)                       /* pixels to ball position units (1/128 pixel) */
#define DATA() SMS_mapROMBank(b_data)              /* make the current table's data readable */
#define KEY_BTN (PORT_A_KEY_1|PORT_A_KEY_2)
#define SPR_BASE 400
#define SP(n) ((SPR_BASE-256)+(n))
#define POP_BUMPER SP(22)
#define POP_TARGET SP(26)
#define POP_LOOP SP(30)
#define POP_10K SP(34)
#define POP_COMBO SP(38)
#define POP_JACKPOT SP(42)
#ifdef DEMO_SOUND                                 /* recording build: the self-playing demo is audible */
#define QUIET 0
#else
#define QUIET demo
#endif

/* ---- table and machine ---- */
u8 tbl; const table_t *T; u8 b_tiles,b_data,b_title,bo[21],ba[21],co[21],ca[21];      /* bank and column of each 64x64 collision chunk */
u8 zrow[56];                                        /* first sensor that can matter in each 8-pixel row, 255 none */
u8 up_on,up_right,up_col,up_row,up_x,up_y0;         /* upper flipper: collision origin and drawing cell */
u8 state,demo,frame,diff=1; u16 rng=0xACE1,idle; u16 keys,pressed; u8 keyL,keyR;

/* ---- the ball being simulated, and the second one during multiball ---- */
typedef struct { u16 x,y; int sx,sy; u16 ypix,still; u8 mode,step,side,xpix,zone,wait; } ball_t;
ball_t b1,b2; u8 mb;
#define bx b1.x
#define by b1.y
#define vx b1.sx
#define vy b1.sy
#define py_ b1.ypix
#define px_ b1.xpix
#define bmode b1.mode
#define path_i b1.step
#define path_r b1.side
#define lane_in b1.zone
#define held_t b1.wait
#define stuck b1.still

/* ---- flippers, camera, panel ---- */
u8 fl_pos,fr_pos,fl_draw,fr_draw,fu_draw,fl_mv,fr_mv,plunge,grav;
int cam; u8 top_row,shake; u16 map[56*24];
u8 hud_score,hud_all,hud_st,msg_t,msg_dirty; const char *msg1,*msg2,*msg3; char nbuf[9];
u8 obj_on[N_OBJ],obj_dirty[N_OBJ],obj_t[N_OBJ],dirty_n,timed_n;                    /* timed_n: lamps with a running timer */
u8 pop_t,pop_x,pop_tile; u16 pop_y; u8 spk_t,spk_x0; u16 spk_y0;
u8 fly_x,fly_on,fly_ph,fly_wait; u16 fly_y;

/* ---- things each player owns ---- */
typedef struct { u8 pts[8],ball,gnum,gcount,kb,xtra,nmode,luckn; } player_t;
player_t pl[2]; u8 players,cur;                     /* pl[cur] is copied in and out of the names below */
player_t me;
#define score me.pts
#define ball_no me.ball
#define goal me.gnum
#define goal_n me.gcount
#define kick me.kb
#define extra me.xtra
#define next_mode me.nmode
#define luck_n me.luckn

/* ---- things that last one ball ---- */
u8 balls,mult,fruit,bonus_x,hole_lit,storm,storm_sec,save_t,ramps,bump_hits,bump_val,skill,combo_t,combo_r,combos,xtra_given;
u16 mode_k; u8 mode_i,mode_n,spoke;                  /* the special mode: value in thousands, order, count */
u8 nudge_t,oldL,oldR,page;
u8 finale,fin_n,fin_won,spawn_t; u16 fin_left;
u8 timer,tilt,tilted,bank_reset,spin_t,spin_v;

/* ---- counters read by the automatic tests ---- */
u16 lag,drains,launches,stucks,mbs,storms,rampn,barns,lost[NTAB],secs[NTAB]; u8 goals_done,finales,fin_wins;
