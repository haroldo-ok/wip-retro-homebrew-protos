/* Dual-processor software renderer. World: 512 units = 1 m, wraps at 65536; headings 0..65535 clockwise from +y. */
#pragma once
#include "types.h"
#include "assets.h"
#define FOCAL 204
#define DLWORDS 5000
enum{BG_WORLD,BG_PIC,BG_CLEAR};
typedef struct{s16 x0,x1,dy,pad;}Seg;
typedef struct{const u8*tex;u32 u,v,du,dv;u16 mu,mv;}Row;
typedef struct{
  s32 cx,cy;u16 hd;s16 h;                     /* camera position, heading, height */
  s16 hor,bob,tilt;                           /* horizon row, bounce, lean (1/2048 px per px) */
  s16 y0,y1;const u8*xl;                      /* visible rows; first visible column of each row (mirrored) */
  u8 bg,horcol,nseg,half;s16 lofast,hifast,nseg1;       /* rows (from the horizon) that hold nothing but ground */
  const u8*pic;const u8*pano;
}View;
extern View vw;extern u8*fb;
/* fixed colours */
enum{K_BLACK=1,K_WHITE,K_LIGHT,K_GREY,K_METAL,K_TEAL=21,K_AMBER=27,K_RED=33,K_GREEN=37};
enum{L_DARK,L_GLOW,L_SMOKE,L_PANEL};
enum{TX_WHITE,TX_AMBER,TX_TEAL,TX_RED,TX_DIM};
void render_init(void);
void view_begin(void);                         /* per-frame tables from vw, empties the draw list */
void draw_scene(void);                         /* both processors: queued models, background, draw list */

void flip(void);
extern vu32 vblanks;extern vu16 padlatch;
/* draw list */
void dl_disc(s16 x,s16 y,s16 r,u8 col);         /* 12.4 */
void dl_discl(s16 x,s16 y,s16 r,u8 lut);
void dl_rect(s16 x,s16 y,s16 w,s16 h,u8 col);
void dl_rectl(s16 x,s16 y,s16 w,s16 h,u8 lut);
void dl_sprite(const u8*px,s16 sw,s16 sh,s16 x,s16 y,s16 w,s16 h,u8 mirror);
void dl_text(s16 x,s16 y,const char*s,u8 style);
void dl_big(s16 x,s16 y,const char*s,u8 style);
/* geometry */
typedef struct{s32 x,z;s16 sx,sy;}Proj;         /* view-space right / forward, 12.4 screen */
u8 project_pt(u16 wx,u16 wy,s16 wz,Proj*p);      /* 0 = behind */
s16 scale_of(s32 z,s16 size);                    /* size in units -> 12.4 pixels */
void draw_model(u8 id,u16 wx,u16 wy,s16 wz,u16 h,s16 bank,u8 flags,u8 t);
void draw_shadow(u8 id,u16 wx,u16 wy,u16 h,s16 lift);
void draw_scorch(u16 wx,u16 wy,s16 r);
#define F_WHITE 1
#define F_HOT 8                                /* fully lit: hit flash of the big machines */
#define F_BURST 2
#define F_FILL 4                               /* brighter shadow side */
#define F_OWN 16                               /* brighter still: the player's tank */
extern u8*matlut;extern u8 ground[GROUND_SIZE];extern const u8*fxl;extern s8 sunv[3];
void load_arena(u8 l);
/* palette */
void pal_load(const u8*raw);void pal_set(u8 bright,u8 red);  /* bright 0..32, red 0..16 */
void vsync(void);
extern u16 poly_count;
#include "maths.h"

#ifdef PROF
extern u32 prof[8],pfl;
/* master free-running timer, watchdog clock/4096, in hundredths of a line */
static inline void PF_(int i){u32 n=*(vu8*)0xFFFFFE81;prof[i]+=((u8)(n-pfl))*286;pfl=n;}
#else
#define PF_(i)
#endif
