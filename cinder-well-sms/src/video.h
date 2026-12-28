#ifndef VIDEO_H
#define VIDEO_H
typedef unsigned char u8; typedef unsigned int u16; typedef signed char s8; typedef int s16;
#define NONE 0xFFFFu
extern volatile u8 v_busy;            /* main code is writing VRAM: the ISR must keep off the VDP */
extern volatile u8 v_flip, v_palf, v_satf, v_clock;
extern u8 v_pal[16], v_satn, v_saty[16], v_satx[32];
extern u8 v_mbank; /* bank of the current tune */
extern u8 v_pal50; extern u16 v_ticks; /* 50 Hz console: clips and music run at 6/5 speed per frame */
#define PAL_TICKS 1550
extern volatile u16 v_keys;           /* every button press since last looked at, caught in the interrupt */
extern u8 v_fast;                     /* hurry: footage you have seen, with button 2 held */
extern u8 v_state, v_event, v_stop, v_frame, v_shown;
void v_isr(void);
void v_load(u16 snap_clip);           /* full repaint of the window from a snapshot (palette must be black) */
void v_start(u16 clip, u8 loop);
void v_tick(void);                    /* once per vblank: streams the next frame, flips when due */
void v_sprite(u16 src);               /* load the companion's nine tiles (audio bank) */
#define V_DONE 0
#define TEXT_BANK 6                    /* 6, 7 and, at the far end of the ROM, two more */
#define TEXT_BANK2 254
#endif
