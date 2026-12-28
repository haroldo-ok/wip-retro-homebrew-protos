#ifndef GAME_H
#define GAME_H
#include "video.h"
#include "gfx.h"
#include "scene_res.h"
#include "audio.h"
/* ---- VRAM ---- */
#define T_PANEL T_HUD
#define T_DIG (T_PANEL+PANEL_TILES)
#define T_BARS (T_DIG+66)
#define T_MMAP (T_BARS+36)
#define T_FX (T_MMAP+30)
#define T_MSG (T_FX+FX_TILES)
#define T_CNT (T_MSG+40)
#define T_SKYO (T_CNT+80)
#define T_CARS (T_SKYO+SKYOBJ_TILES)
#define LAPS 3
#define NR 5
#define K1 1
#define K2 2
#define KL 4
#define KR 8
#define KD 16
#define KU 32
#define KS 64
#define KB 128   /* menu back */
#define KA 256   /* menu confirm */
#define SFX(n,ch) XGM2_playPCM(sfx_##n,sizeof(sfx_##n),ch)
#define GMAX 640
typedef struct{u16 lap,race,glen;u8 lcar,rcar,gsum,sum;}rec_t;
extern volatile u8 game_state;
extern u8 trk,carsel,cup,cup_round,mode,level,demo,finished,frank,newrec,cash,up[3],pts[NR+1],paused,ttauto; extern u16 demot,rnd,N,keys,rpos[NR]; extern rec_t recs[6];
extern u8 eng_on;
u8 rand8(void);
char*ftime(u16 t);
/* panel (window plane) */
extern u16 wmap[6][40]; void wdirty(u16 r); void win_menu(void); void win_race(void); void win_flush(void); void wputs(u16 x,u16 y,const char*s);
void panel_now(void);
/* sprite text */
void tline(u16 l,const char*s,u16 gold); void tshow(u16 l,s16 x,s16 y); void tcenter(u16 l,s16 y);
void sky_sprites(const side_t*s); void sky_load(void);
void race(void);
void recs_read(void);void recs_write(void);
u16 readkeys(void);
void music(u16 m);
void bspr(s16 x,s16 y,u16 w,u16 h,u16 attr,u16 flip);  /* picture made of up-to-4x4 blocks */
#endif
