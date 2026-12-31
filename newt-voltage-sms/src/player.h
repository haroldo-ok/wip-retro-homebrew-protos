#ifndef PLAYER_H
#define PLAYER_H
#ifdef HOST
#include <stdint.h>
typedef int16_t s16; typedef uint16_t u16; typedef uint8_t u8; typedef int8_t s8;
#else
typedef int s16; typedef unsigned int u16; typedef unsigned char u8; typedef signed char s8;
#endif
#define K_UP 1
#define K_DOWN 2
#define K_LEFT 4
#define K_RIGHT 8
#define K_FIRE 16
#define K_JUMP 32
#define LEVEL_COLS 255
/* positions are 12.4 fixed point: 16 units per pixel */
extern u16 px; extern s16 py, vx, vy;      /* centre x, feet y */
extern u8 facing, grounded, cling, dash_t, air_dash, boost, lock_t, hurt_t, on_spike, ev_jump, ev_dash;
extern u8 can_airdash; extern u16 min_x, max_x;
extern u8 lvl_attr[LEVEL_COLS*11];         /* 0 empty, 2 one-way, 3 spikes, 0x80 solid, 0x81 ice, 0x82/0x83 conveyor right/left, 0x84 cracked */
extern u8 grav; extern s8 wind;             /* per-stage environment */
extern u16 sh_x0; extern u8 sh_n, ev_flip;    /* three-screen climb: start x, screens, just changed screen */
extern u8 tap_t, tap_dir, prev_keys;
#define SOLID(a) ((a) & 0x80)
u8 attr_px(u16 x, s16 y);
void player_reset(u16 x, s16 y);
void player_step(u8 keys);
#endif
