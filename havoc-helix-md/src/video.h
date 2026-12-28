#ifndef VIDEO_H
#define VIDEO_H
#include <genesis.h>
/* VRAM: tiles 0..1495, window B000, plane A C000 (two 32-row pages), sprites CC00, hscroll DC00, plane B E000 */
#define T_SOLID 0
#define T_SKY 16
#define T_FONT 64
#define T_HUD 128
#define BANK_TILES 288
#define T_BANK0 920
#define T_BANK1 (T_BANK0+BANK_TILES)
#define V_WIN 0xB000
#define V_A 0xC000
#define V_SAT 0xCC00
#define V_HS 0xDC00
#define V_B 0xE000
#define VIEW_ROWS 22
#define VIEW_H 176
typedef struct{s16 x;u8 y;s8 rx,ry;u8 view;}near_t;
typedef struct{near_t n[12];s16 hy,hs;s8 cv;u8 fl,it;s8 itl;u8 mx,my;s16 ox[8];u8 oy[8];}side_t; /* 112 bytes with padding */
extern volatile u16 vbl;          /* vertical blanks since the last picture change */
extern volatile u16 vticks;       /* free-running */
extern volatile u16 pics;         /* pictures shown */
extern s16 shake;
void video_init(void);
void video_scene(u16 track);      /* load palettes and select a circuit 0..5 */
extern u16 v_tb,v_mir,v_len;
const side_t*side_at(u16 p);
/* one picture: vb_begin .. add uploads and sprites .. vb_show(position) decodes the circuit and hands everything to the interrupt */
void pic_begin(void);
void pic_show(u16 pos,u16 minv);
void pic_flush(void);             /* wait until the last picture is on screen */
void job(const void*src,u16 vram,u16 words);
void spr(s16 x,s16 y,u16 size,u16 attr);
extern volatile u16 klatch; extern u16 pal[64],vhist[8];
void video_dim(u16 on);void fade_in(void);void fade_out(void);void load(const void*src,u16 tile,u16 n);
void sky_plane(void);
u16 sprites_left(void);
void dma(const void*src,u16 vram,u16 words);
#endif
