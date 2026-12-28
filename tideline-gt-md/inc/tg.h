#ifndef TG_H
#define TG_H
#include <genesis.h>
#include "data.h"
/* video memory map: 0-899 picture slots, 904- skyline, then the sprite cache, the player's car last */
#define VA 0xE000
#define VB 0xC000
#define VW 0xD000
#define VH 0xF000
#define VS 0xF400
#define SKYT 904
#define T_SM 1            /* glyph numbers: small font white, yellow; + three panel colours (menus) */
#define T_TALL (T_SM+2*N_CH)
#define T_HUD (T_TALL+2*N_CH)
#define T_END (T_HUD+N_HUDT)
#define TREND 1536        /* first tile taken by the tables */
#define HUDV 1664         /* HUD canvas, 128 tiles behind plane B */
#define FXT 1972          /* smoke and flame, then the message canvas */
#define MSGV 2004
#define H_REV 60
#define H_PAN 75
#define H_DOT 79
#define H_ARW 82
#define AT(p,pr,t) ((pr)<<15|(p)<<13|(t))
/* video.c */
extern volatile u8 vready;extern u16 pal[64];extern u8 paldirty;extern u16 cram_fade;
extern u16 sprn;extern u16*satp;extern volatile u16 vbn;extern u16 missed;
extern u16 win[8][40];extern u8 windirty;
void vid_init(void);void vid_race(u8 on);void frame_end(void);void frame_wait(void);
bool dmaq(const void*src,u16 bytes,u16 vram);extern u16 dmabytes;
void dma_now(const void*src,u16 bytes,u16 vram);void vfill(u16 vram,u16 bytes,u8 v);
void spr_begin(void);void hud_reset(void);bool spr_frame(u16 f,s16 x,s16 y,u16 attr,u8 flip);
void cache_init(u16 first,u16 last);void cache_begin(void);bool cache_draw(const u16*row,u8 k,s16 x,s16 y,u16 attr,u8 flip);
bool draw_at(u16 f,u16 tile,s16 x,s16 y,u16 attr,u8 flip);
u16 pad_read(void);
void set_pal(const u16*p,u8 first,u8 n);void fade_to(u8 level);void fade_step(u8 target);
#ifdef PROFILE
extern u32 prof_t[12];extern u16 prof_l;
static inline u16 prof_now(void){u16 a,v;do{a=vbn;v=(*(vu16*)0xC00008)>>8;}while(a!=vbn);v=v>=224?v-224:v+38;return a*262+v;}
#define PROF(i) {u16 t_=prof_now();prof_t[i]+=(s16)(t_-prof_l);prof_l=t_;}
#else
#define PROF(i)
#endif
/* road.c */
extern const Stage*S;extern u16 hs_tab[448];extern u8 hs_dirty;extern s16 vs_sky;
void road_load(u8 st);
void road_step(u16 pos,s8 side,s16 cam_u);   /* play the terrain stream towards pos; cam_u Q7 m: how far the view leans after the car */
bool road_point(s32 z,s16 u,s8 br,s16*x,s16*y,u16*P);     /* z Q8 nodes ahead of the camera, u Q7 metres from the road centre */
extern s16 road_hor;bool road_seen(u16 nodes);bool road_work(void);
#define FORKLEN 88
/* game.c */
enum{M_TOUR,M_DUEL,M_TIME};
extern u8 mode,level,course,car,track,demo,demo_route,leg,finished,rwin,gm,gl,forks,route[4],timer,secs,hits,overs,close_calls,best_combo,stage;extern u32 score;extern u16 total_t,ta[8],sram_ok;
u8 race(void);         /* 1 finished, 2 out of time, 3 quit, 4 demo ended */
u8 rnd(void);
/* sound.c */
enum{MUS_TITLE,MUS_SALT,MUS_LANT,MUS_FIN,MUS_SUN,MUS_RED,MUS_NONE=255};
enum{FX_COUNT,FX_GO,FX_MOVE,FX_OK,FX_HIT,FX_SKID,FX_ROUGH,FX_CLOSE,FX_CHECK,FX_TICK,FX_BLOW,FX_N};
void snd_init(void);void music(u8 n);void sfx(u8 n);void sfx_loop(u8 n);void engine(u16 speed,u8 gear,u8 load);void engine_off(void);void snd_pause(u8 on);void snd_frame(void);
/* screens.c */
void screens(void);
extern const char*const lv_name[3];
/* text */
static inline s32 mul16(s16 a,s16 b){s32 r=a;__asm__("muls.w %1,%0":"+d"(r):"d"(b):"cc");return r;}
char*num(u32 v,u8 w);u8 slen(const char*s);
#endif
