/* NEWT VOLTAGE - an original action platformer for the Sega Master System.
   Fixed 32 KB: main.c, player.c, libraries.  Banks: 2 hero, 3 sprites/font, 4-5 bosses + effects,
   6 title, 7 city map, 8-20 stages, 21-24 music, 25-27 pictures + final machine,
   28 action.c (enemies, shots, set pieces), 29 boss.c (bosses, drawing), 30 screens.c */
#ifndef GAME_H
#define GAME_H
#include "SMSlib.h"
#include "PSGlib.h"
#include "player.h"
#include "assets.h"
#define WMAX 16
#define NE 7
#define NS 3
#define NB 8
#define NF 5
#define B_ACTION 28
#define B_BOSS 29
#define B_SCREEN 30
#define HEART 17
typedef struct { const u8 *map, *attr, *ents, *cps, *tiles, *pal; const u16 *meta; u16 tsize; u8 w, grav; s8 wind; u8 mini, shaft, brk, dark, zt, z0, z1; } Stage;
typedef struct { u8 type, hp, t, st, flash, dir, frz; u16 x; s16 y, vy; } Ent;
typedef struct { u8 on, dir, t; s8 vx, vy; u16 x; s16 y; } Shot;
typedef struct { u8 on, t; u16 x; s16 y, vx, vy; } Bul;
typedef struct { u8 t, kind, y; u16 x; } Fx;
enum { M_TITLE, M_WIN, M_OVER, M_SELECT, M_BOSS, M_FINAL, M_END };
/* bullets: 1 pellet 2 lob 3 floor flame 4 saw 5 frost lob 6 beam 7 scythe 8 column 9 icicle 10 claw 11 train 12 star 13 junk */
#define SFX(n) PSGSFXPlay((void *)n, n##_CH)
extern Ent en[NE]; extern Shot sh[NS]; extern Bul bu[NB]; extern Fx fx[NF];
extern u16 sframe, fcount, cam, cam_max, cam_min, arena, score, cp_x, chase_x, zone_t; extern u8 cp_y;
extern u8 stage, hp, maxhp, lives, inv, charge, god, shoot_t, state, anim, dead_t, hud_dirty, keys8, old8, diff, pal_mode;
extern u8 weapon, energy[9], done, spire, intro_ok, sel, armor, plates, note_t;
extern u8 ent_i, fast_charge, boss_on, boss_k, boss_q, boss_max, boss_hp, boss_st, boss_mv, boss_i, boss_t, boss_dir, boss_flash, boss_fr, boss_hide, boss_warn, win_t, shake, mini_done, boss_mini;
extern u16 boss_x; extern s16 boss_y, boss_vy; extern s8 boss_vx, heart_off; extern u8 heart, eye_open, eye_dirty;
extern u8 hero_fr, hero_up, font[96], hit_kind, zt, z0, z1, dim_want, flash_t, brk_n, base_grav; extern u16 brk_c;
extern const u8 wcol[9][2]; extern const char *const wname[9];
u8 rnd(void); u8 pad(void); void print(u8 x, u8 y, const char *s); void num(u8 x, u8 y, u16 v, u8 n); u8 pop(u8 v);
void no_sprites(void); void waitn(u8 n); void wait_key(u16 n); void text_mode(void); void put_pim(u8 x, u8 y, u8 f); void shell_colour(void); void song(u8 i);
void gfx(u8 bank, const u8 *src, u16 tile, u16 size); void mapload(u8 bank, const u16 *src, u8 y, u16 size); void bgpal(u8 bank, const u8 *src);
void add_fx(u16 x, u8 y, u8 kind); void add_bul(u16 x, s16 y, s16 bx, s16 by, u8 kind); void aim_bul(u16 x, s16 y, u8 v, u8 kind); Ent *add_ent(u8 type, u16 x, s16 y);
void hurt(u8 n, u8 from_right); u8 touch(u16 x, s16 y, u8 w, u8 h); u8 shot_hit(u16 x, s16 y, u8 w, u8 h); void next_weapon(u8 back); u8 load_game(void);
/* banked entry points: map the bank first */
void upd_ents(void); void upd_buls(void); void upd_shots(u8 pr); void zone_step(void);
void boss_step(void); void pick_frame(void); void draw_all(void); u8 bot(void);
u8 title_screen(void); void card(void); void reward(void); void grid_map(void); void game_over(void); void ending(void); void story(u8 k);
#endif
