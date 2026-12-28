/* LEVIADRIFT - an original two-way scrolling shooter for the Sega Master System.
 * devkitSMS / SMSlib / PSGlib.
 *
 * PARALLAX: the VDP has one background layer. Sixteen background tiles (240-255)
 * hold a 32x32 pixel star pattern, and all 512 bytes are rewritten every VBlank
 * with the frame that matches the camera (256 frames, 128 KB, banks 2-9).
 * Inside the pattern every pixel row belongs to one of three depth layers, which
 * drift at 1/2, 1/4 and 1/8 of the hull's speed. Any map cell holding 0 is a window
 * onto them, so ribs and gaps in the beasts show depth for free.
 */
#include "SMSlib.h"
#include "PSGlib.h"
#include "assets.h"
#include <string.h>

typedef unsigned char u8;
typedef unsigned int u16;
typedef signed char s8;
typedef int s16;

#define FONT_BASE 224            /* tile 256 is ASCII 32 */
#define SCREEN_Y0 16             /* two HUD rows */
#define CAM_MAX   (LEVEL_W*8-257)
#define NB 6                     /* player shots */
#define NE 5                     /* enemies */
#define NS 5                     /* enemy shots */
#define NX 8                     /* explosions */
#define NQ 20                    /* queued tile changes */

enum { ST_TITLE, ST_INTRO, ST_PLAY, ST_DEAD, ST_CLEAR, ST_TALLY, ST_OVER, ST_STORY };

/* ---- state (plain globals so the test harness can read them by name) ---- */
u8 map[LEVEL_BYTES];
u8 state, level, loop_no, lives, pulses, seals, inv, timer, tick, gate_open, paused;
u16 cam, frames_late; s16 cam16;
u8 cam_col;
struct { s16 x; u8 y; } me;             /* the craft: laid out like every other object */
#define px me.x
#define py me.y
s16 vel; s16 sub;  /* vel in 1/16 px per frame */
u8 face, turn;                    /* face: 0 right, 1 left */
u8 fire_cd, die_x_timer;
u8 score[6], hiscore[6], bonus, hud_dirty, next_life;
u16 keys, pressed;
u16 colbuf[24];

typedef struct { s16 x; u8 y; s8 vx; u8 life; s8 vy; } Shot;
Shot shots_[NB]; Shot eshots[NS];
typedef struct { s16 x; u8 y; u8 by; s8 vx; u8 ph; u8 on; u8 delay; u8 turns; } Enemy;
Enemy en[NE];
u8 esx[NE], esy[NE];               /* enemy screen x/2 + 16 (0 = off), y: cheap 8-bit collision */
u8 rot;
u8 wave_kind, wave_live, wave_kills; u16 wave_timer;
typedef struct { s16 x; u8 y; u8 t; } Boom;
Boom ex[NX]; u8 ex_i;
struct { s16 x; u8 y; u8 on; u8 hp; u16 t; u8 cd; } spore;
struct { u16 addr; u16 nt; } q[NQ]; u8 qn;
extern u8 SpriteTableY[], SpriteTableXN[], SpriteNextFree;   /* SMSlib internals */
u8 pulse_t, fade, shake;
u8 diff = 1;                       /* 0 easy, 1 normal, 2 hard */
u8 pal50, pal_n, pal_s;            /* 50 Hz console: every fifth frame runs the logic twice */
u8 wide, shield, combo, combo_t, mult, item_n;
struct { s16 x; u8 y, kind, t; } item;       /* one capsule at a time; t = 0 when none */
s16 cp_x; u8 cp_y, cp_col;                   /* last beacon passed */
u8 shut_clk, shut_st, shut_up;               /* shuttered seals: 0 closed, 1 half, 2 open */
u8 radar[LEVEL_W / 8];
typedef struct { s16 x; u8 y, tile, harm; } Box;
Box hb[8]; u8 hbn;    /* this frame's hazard sprites, 16x16 each */
u8 spot[2], quill_t, quill_y, quill_dir; s16 quill_x;
struct { s16 x; u8 y, on, hp, t, mode, flash, dir; } boss;
#define BOSS_HP 24
static u16 rng;
static const u8 *cur_pal;

u8 rnd(void) { rng = (rng << 1) ^ ((rng & 0x8000) ? 0x1021 : 0); rng += tick; return (u8)(rng >> 7); }
u8 min8(u8 a, u8 b) { return a < b ? a : b; }

void sfx(void *p) { PSGSFXPlay(p, SFX_CHANNELS2AND3); }
void boom(s16 x, u8 y);
u8 mus_bank;
void sound1(void) { SMS_mapROMBank(mus_bank); PSGFrame(); SMS_mapROMBank(BANK_SOUND); PSGSFXFrame(); }
void sound(void) { sound1(); if (pal50 && ++pal_s >= 5) { pal_s = 0; sound1(); } }   /* keeps the tempo at 50 Hz */

/* ------------------------------------------------------------ parallax ---- */
/* 512 bytes, unrolled OUTIs: only ever called at the start of VBlank. */
void parallax(u8 f) {
    const u8 *p = (const u8 *)(0x8000 + ((u16)(f & 31) << 9));
    SMS_mapROMBank(BANK_PARALLAX + (f >> 5));
    UNSAFE_SMS_VRAMmemcpy128(240 * 32, p);
    UNSAFE_SMS_VRAMmemcpy128(244 * 32, p + 128);
    UNSAFE_SMS_VRAMmemcpy128(248 * 32, p + 256);
    UNSAFE_SMS_VRAMmemcpy128(252 * 32, p + 384);
}

/* --------------------------------------------------------- text and HUD ---- */
void text(u8 x, u8 y, const char *s) {
    SMS_setNextTileatXY(x, y);
    while (*s) SMS_setTile((u8)*s++ + FONT_BASE);
}
void digits(u8 x, u8 y, const u8 *d) {
    u8 i; SMS_setNextTileatXY(x, y);
    for (i = 0; i < 6; i++) SMS_setTile(FONT_BASE + 48 + d[i]);
}
void num2(u8 x, u8 y, u8 v) {
    u8 t = 0; while (v >= 10) { v -= 10; t++; }
    SMS_setNextTileatXY(x, y); SMS_setTile(FONT_BASE + 48 + t); SMS_setTile(FONT_BASE + 48 + v);
}
#define GLYPH(c) (FONT_BASE + (c))
void hud(void) {
    u8 i, k;
    if (hud_dirty & 1) digits(1, 0, score);
    if (hud_dirty & 2) { SMS_setNextTileatXY(20, 0); SMS_setTile(GLYPH('#')); num2(21, 0, seals); }
    if (hud_dirty & 4) {
        SMS_setNextTileatXY(12, 0); SMS_setTile(GLYPH('$')); SMS_setTile(GLYPH(48) + lives);
        SMS_setNextTileatXY(15, 0); SMS_setTile(GLYPH('%')); SMS_setTile(GLYPH(48) + pulses);
        SMS_setTile(GLYPH(wide ? '^' : ' ')); SMS_setTile(GLYPH(shield ? '&' : ' '));
    }
    if (hud_dirty & 16) {
        SMS_setNextTileatXY(8, 0); if (mult > 1) { SMS_setTile(GLYPH('\\')); SMS_setTile(GLYPH(48) + mult); } else { SMS_setTile(256); SMS_setTile(256); }
        SMS_setNextTileatXY(24, 0);
        if (boss.on) for (i = 0, k = 0; i < 6; i++, k += BOSS_HP / 6) SMS_setTile(GLYPH(boss.hp > k ? '[' : ']'));
        else if (gate_open) text(24, 0, " GATE!"); else text(24, 0, "      ");
    }
    if (hud_dirty & 8) {            /* radar: one character per eight map columns */
        SMS_setNextTileatXY(2, 1);
        for (i = 0; i < LEVEL_W / 8; i++) SMS_setTile(GLYPH(i == GATE_COL / 8 ? (gate_open ? '@' : '"') : radar[i] ? ';' : i == cp_col ? '_' : '='));
    }
    hud_dirty = 0;
}
void hud_full(void) { SMS_VRAMmemsetW(SMS_PNTAddress, 256, 128); hud_dirty = 31; hud(); }
/* add n to decimal place d (0 = 100000s .. 5 = units) */
void add_score(u8 d, u8 n) {
    score[d] += n;
    while (score[d] > 9) {
        score[d] -= 10;
        if (!d) { memset(score, 9, 6); break; }
        d--; score[d]++;
    }
    { u8 k = score[0]; k = (k << 3) + (k << 1) + score[1];       /* first extra craft at 20,000, then every 30,000 */
      if (k >= next_life && next_life < 97) { next_life += 3; if (lives < 9) lives++; hud_dirty |= 4; sfx(SFX_WAVE); } }
    hud_dirty |= 1;
}

/* chain kills to raise the multiplier: x2 at 4 kills, up to x5; it lapses after 2.5 s */
void chain(void) {
    u8 m; combo_t = 150; if (combo < 16) combo++;
    m = 1 + (combo >> 2); if (m != mult) { mult = m; hud_dirty |= 16; }
}
void score_kill(u8 d, u8 n) { u8 k, t = 0; chain(); for (k = mult; k; k--) t += n; add_score(d, t); }

/* ------------------------------------------------------- map and columns ---- */
u8 *map_at(u8 c, u8 r) { u16 o = c; o = ((o << 1) + (o << 2) + (o << 4)); return map + o + r; } /* *22 */

const u8 *dc_src; const u16 *dc_sp; u8 dc_n;
/* build one nametable column in RAM: hull cells are tile 319+id, 0 is a parallax cell */
void build_col(void) __naked {
__asm
    push ix
    ld   hl,(_dc_src)
    ld   ix,(_dc_sp)
    ld   de,#_colbuf
    ld   a,(_dc_n)
    ld   b,a
1$: ld   a,(hl)
    inc  hl
    or   a
    jr   z,2$
    add  a,#0x3f
    ld   (de),a
    inc  de
    ld   a,#0x01
    jr   3$
2$: ld   a,0 (ix)
    ld   (de),a
    inc  de
    ld   a,1 (ix)
3$: ld   (de),a
    inc  de
    inc  ix
    inc  ix
    djnz 1$
    pop  ix
    ret
__endasm;
}
void draw_col(u8 c, u8 r0) {
    const u16 *sp = space_nt + (u8)((c & 3) * 24) + r0;
    u8 n = 24 - r0;
    if (c >= LEVEL_W) memcpy(colbuf, sp, n << 1);
    else { dc_src = map_at(c, r0 - 2); dc_sp = sp; dc_n = n; build_col(); }
    SMS_loadTileMapColumnatAddr(XYtoADDR(c & 31, r0), colbuf, n);
}
void draw_screen(u8 r0) {
    u8 i; cam_col = cam >> 3;
    for (i = 1; i <= 32; i++) draw_col(cam_col + i, r0);
}
/* change a map cell and queue the VRAM write if it is on screen */
void set_cell(u8 c, u8 r, u8 v) {
    *map_at(c, r) = v;
    if ((u8)(c - cam_col - 1) < 32 && qn < NQ) {
        q[qn].addr = XYtoADDR(c & 31, r + 2); q[qn].nt = tile_nt[v]; qn++;
    }
}

/* ------------------------------------------------------------ frame end ---- */
static const u8 glow[8][3] = {
 {RGB(3,0,1),RGB(3,1,2),RGB(3,3,3)},{RGB(3,0,1),RGB(3,1,2),RGB(3,3,2)},{RGB(3,1,2),RGB(3,2,2),RGB(3,1,1)},{RGB(3,1,2),RGB(3,3,3),RGB(3,0,1)},
 {RGB(3,3,3),RGB(3,1,2),RGB(3,0,1)},{RGB(3,3,2),RGB(3,0,1),RGB(3,0,1)},{RGB(3,2,2),RGB(3,0,1),RGB(3,1,2)},{RGB(3,1,1),RGB(3,0,1),RGB(3,2,2)}};

void end_frame(void) {
    u8 i, nc = cam >> 3, vc;
    vc = SMS_getVCount(); if (vc >= 192) frames_late++;      /* work ran past the picture */
    SMS_waitForVBlank();
    SMS_setBGScrollX((u8)(0 - (u8)cam));
    if (shake) { shake--; SMS_setBGScrollY(shake & 2 ? (shake > 8 ? 3 : 1) : shake ? 222 : 0); }
    UNSAFE_SMS_copySpritestoSAT();
    parallax((u8)cam);
    /* From here on the beam may reach the HUD rows, so use paced writes only. */
    while (nc != cam_col) {          /* usually one column; two at most on a 50 Hz catch-up frame */
        if ((s8)(nc - cam_col) > 0) draw_col(++cam_col + 32, 2); else draw_col(--cam_col + 1, 2);
    }
    for (i = 0; i < qn; i++) { SMS_setAddr(q[i].addr); SMS_setTile(q[i].nt); }
    qn = 0;
    if (!fade && !(tick & 3)) {
        const u8 *g = glow[(tick >> 2) & 7];
        SMS_setNextBGColoratIndex(13); SMS_setColor(g[0]); SMS_setColor(g[1]); SMS_setColor(g[2]);
    }
    if (pulse_t) { pulse_t--; SMS_setBGPaletteColor(0, pulse_t & 4 ? RGB(0,1,2) : 0); }
    if (shut_up) { shut_up = 0; SMS_VRAMmemcpy((319 + T_SHUT) * 32, shut_pat + ((u16)shut_st << 7), 128); }   /* every shutter at once: rewrite the pattern */
    else if (hud_dirty) hud();
    sound();
    tick++;
}

/* --------------------------------------------------------------- sprites ---- */
/* obj points at { s16 x; u8 y; ... }; ct = columns << 8 | first tile. Writes SMSlib's sprite list directly:
 * world to screen, clipping per column, and no 16-bit stack traffic. */
typedef struct { s16 x; u8 y; } Pos;
Pos ob;
void spr_at(const void *obj, u16 ct) __naked __sdcccall(1) {
    (void)obj; (void)ct;
__asm
    ld   c,(hl)
    inc  hl
    ld   b,(hl)
    inc  hl
    ld   a,(hl)
    sub  a,#2
    cp   #0xD0
    ret  z                      ; would end the list early
    ex   af,af'
    ld   hl,(_cam)
    ld   a,c
    sub  a,l
    ld   c,a
    ld   a,b
    sbc  a,h
    ld   b,a
    jr   z,1$
    inc  a
    ret  nz                     ; more than 256 px away
1$: ld   a,(_SpriteNextFree)
    cp   #61
    ret  nc
    exx
    ld   c,a
    ld   b,#0
    ld   hl,#_SpriteTableY
    add  hl,bc
    ex   de,hl
    ld   hl,#_SpriteTableXN
    add  hl,bc
    add  hl,bc
    exx
2$: ld   a,b
    or   a
    jr   nz,3$
    ld   a,c
    or   a
    jr   z,3$
    ex   af,af'
    exx
    ld   (de),a
    inc  de
    exx
    ex   af,af'
    exx
    ld   (hl),a
    inc  hl
    exx
    ld   a,e
    exx
    ld   (hl),a
    inc  hl
    exx
    ld   hl,#_SpriteNextFree
    inc  (hl)
3$: ld   a,c
    add  a,#8
    ld   c,a
    jr   nc,4$
    inc  b
4$: inc  e
    inc  e
    dec  d
    jr   nz,2$
    ret
__endasm;
}
#define SPR(o, t, n) spr_at((o), ((u16)(n) << 8) | (u8)(t))
void spr(s16 wx, u8 y, u8 tile, u8 cols) { ob.x = wx; ob.y = y; spr_at(&ob, ((u16)cols << 8) | tile); }

/* ------------------------------------------------------------ level setup ---- */
void clear_actors(void) {
    memset(shots_, 0, sizeof shots_); memset(eshots, 0, sizeof eshots);
    memset(en, 0, sizeof en); memset(ex, 0, sizeof ex);
    spore.on = 0; spore.cd = 120; wave_live = 0; wave_timer = 120; item.t = 0; hbn = 0; spot[0] = spot[1] = 255; quill_t = 0;
}
void place_player(void) {
    px = cp_x; py = cp_y; vel = 32; sub = 0; face = 0; turn = 0; inv = 120;
    cam16 = px - 64; if (cam16 < 0) cam16 = 0; if (cam16 > CAM_MAX) cam16 = CAM_MAX; cam = cam16; clear_actors();
    wide = 0; shield = diff < 2; combo = 0;       /* a free shield with every craft, except on hard */ mult = 1; combo_t = 0;
    if (boss.on) { boss.x = px + 200; boss.y = 30; boss.mode = 0; boss.t = 0; }
}
void load_play(void) {               /* sprites that only exist during play, plus this beast's own */
    SMS_mapROMBank(BANK_PLAY);
    SMS_loadTiles(GFX_PLAY, 124, GFX_PLAY_SIZE); SMS_loadTiles(GFX_MARK, SPR_MARK, GFX_MARK_SIZE); SMS_loadTiles((const u8 *)spec_ptr[level], 176, spec_len[level]);
}
void load_tiles(void) {
    SMS_mapROMBank(BANK_GFX);
    SMS_loadTiles(GFX_SPRITES, 0, GFX_SPRITES_SIZE);
    SMS_loadTiles(GFX_FONT, 256, GFX_FONT_SIZE);
    SMS_loadTiles(GFX_HULL, 320, GFX_HULL_SIZE);
}
void set_pal(u8 l) {
    cur_pal = level_pal + ((u16)l << 4); SMS_loadBGPalette(cur_pal); SMS_loadSpritePalette(spr_pal);
}
void load_map(u8 l) {
    u16 i; const u8 *p;
    SMS_mapROMBank(l < 3 ? BANK_LEVELS : BANK_LEVELS + 1);
    p = (const u8 *)0x8000; i = l < 3 ? l : l - 3;
    while (i--) p += LEVEL_BYTES;
    memcpy(map, p, LEVEL_BYTES);
}
void off(void) {
    SMS_waitForVBlank(); SMS_displayOff(); SMS_initSprites(); SMS_copySpritestoSAT(); SMS_setBGScrollX(0);
    SMS_disableLineInterrupt(); qn = 0; fade = 0; hud_dirty = 0; pulse_t = 0; shake = 0; SMS_setBGScrollY(0);
}
void music(void *p, u8 loop) { mus_bank = BANK_SOUND; SMS_mapROMBank(BANK_SOUND); if (loop) PSGPlay(p); else PSGPlayNoRepeat(p); }

void beast_music(u8 i) { mus_bank = mus_banks[i]; SMS_mapROMBank(mus_bank); PSGPlay((void *)mus_ptrs[i]); }

void start_level(void) {
    u8 *p;
    off(); load_tiles(); load_play(); set_pal(level); load_map(level);
    seals = 0; memset(radar, 0, sizeof radar);
    { u8 c, r, a; for (p = map, c = 0; c < LEVEL_W; c++) for (r = 0; r < LEVEL_H; r++) { a = tile_attr[*p++] & 0x3f; if (a == 3 || a == 6) { seals++; radar[c >> 3]++; } } }
    memset(&boss, 0, sizeof boss); shut_clk = 0; shut_st = 0; shut_up = 0; cp_x = 40; cp_y = 96; cp_col = 255;
    gate_open = 0; bonus = 99; place_player();
    SMS_VRAMmemsetW(SMS_PNTAddress, 256, 32 * 28 * 2); draw_screen(2); hud_full(); parallax((u8)cam);
    SMS_VDPturnOnFeature(VDPFEATURE_LOCKHSCROLL);
    SMS_displayOn(); state = ST_PLAY; timer = 0;
}
void respawn(void) {
    off(); place_player(); draw_screen(2); hud_full(); parallax((u8)cam); set_pal(level); SMS_displayOn(); state = ST_PLAY;
}
/* starfield with text on it; the drifting stars are nothing but the tile animation */
void star_screen(void) {
    u8 c; off(); load_tiles(); set_pal(level); cam = 0;
    memset(map, 0, LEVEL_BYTES); draw_screen(2); SMS_VRAMmemsetW(SMS_PNTAddress, 256, 128);
    for (c = 0; c < 32; c++) SMS_setTileatXY(c, 2, space_nt[(u8)((c & 3) * 24) + 2]);
}
const char *const hint[6] = { "GEYSERS", "SPARKS", "TURRETS", "QUILLS", "PISTONS", "BONES" };
void intro(void) {
    star_screen();
    text(12, 7, "BEAST "); SMS_setTile(FONT_BASE + 49 + level);
    text((32 - strlen(level_name[level])) >> 1, 10, level_name[level]);
    text(8, 14, "BEWARE THE"); text(19, 14, hint[level]);
    text(5, 17, "BREAK EVERY RED SEAL,"); text(5, 19, "THEN FLY INTO THE GATE");
    SMS_displayOn(); state = ST_INTRO; timer = 170; beast_music(level);
}
void new_game(void) {
    memset(score, 0, 6); lives = 5 - diff; pulses = 2; level = 0; loop_no = 0; next_life = 2; intro();
}

/* --------------------------------------------------------- story scenes ---- */
/* Picture window on rows 2-16 scrolls over the parallax; a line interrupt pins the
 * caption rows below it. All palette changes go through one component-wise morph. */
u8 split_x, scene;                 /* scene is only read by the tests */
void title_line(void) { INLINE_SMS_setBGScrollX(split_x); }

u8 cutpal[16]; const u8 *pal_to; u8 glow_on, pod;
const char *cap; u8 cap_y;
const u8 gold[4][3] = { {RGB(3,2,0),RGB(3,3,1),RGB(3,3,3)}, {RGB(2,1,0),RGB(3,2,0),RGB(3,3,1)}, {RGB(1,1,0),RGB(2,1,0),RGB(3,2,0)}, {RGB(2,1,0),RGB(3,2,0),RGB(3,3,1)} };

/* picture ids: 0 parallax, 1-128 tiles 320+, 129+ tiles 124+ */
void story_col(u8 c) {
    const u8 *m = map_at(c, 0); const u16 *sp = space_nt + (u8)((c & 3) * 24) + 2; u16 *d = colbuf; u8 r, v;
    for (r = 15; r; r--, sp++) { v = *m++; if (!v) *d++ = *sp; else if (v < 129) *d++ = 319 + v; else *d++ = (u16)v - 5; }
}
void caption_line(void) {           /* centre the next line of the caption */
    const char *p = cap; u8 n = 0;
    while (*p && *p != '|') { p++; n++; }
    SMS_setNextTileatXY((32 - n) >> 1, cap_y);
    while (cap != p) SMS_setTile((u8)*cap++ + FONT_BASE);
    if (*cap) cap++;
    cap_y += 2;
}
void caption(const char *s) {
    cap = s; cap_y = 18;            /* before the clear: SDCC reuses DE across SMS_VRAMmemsetW */
    SMS_waitForVBlank(); parallax((u8)cam); SMS_VRAMmemsetW(XYtoADDR(0, 18), 256, 12 * 32);
    sound();
}
/* one scene frame; returns the buttons newly pressed */
u8 story_frame(void) {
    u8 i, c, nc = cam >> 3, a, b, m, k;
    if (nc != cam_col) story_col(nc + 32);
    SMS_waitForVBlank();
    SMS_setBGScrollX((u8)(0 - (u8)cam));
    UNSAFE_SMS_copySpritestoSAT();
    parallax((u8)cam);
    if (nc != cam_col) { SMS_loadTileMapColumnatAddr(XYtoADDR(nc & 31, 2), colbuf, 15); cam_col = nc; }
    if (!(tick & 7)) {
        SMS_setNextBGColoratIndex(0);
        for (i = 0; i < 16; i++) {
            a = cutpal[i]; b = pal_to[i]; c = 0;
            for (m = 3, k = 1; k < 64; m <<= 2, k <<= 2) {
                u8 x = a & m, y = b & m;
                if (x < y) x += k; else if (x > y) x -= k;
                c |= x;
            }
            cutpal[i] = c;
            if (glow_on && i > 12) c = gold[(tick >> 4) & 3][i - 13];
            SMS_setColor(c);
        }
    }
    if (*cap && !(tick & 31)) caption_line();
    sound(); tick++;
    SMS_initSprites();
    keys = SMS_getKeysStatus(); pressed = SMS_getKeysPressed();
    return (u8)pressed & (PORT_A_KEY_1 | PORT_A_KEY_2);
}
/* load a scene: picture (may be 0) is placed at map column col, row row */
void story_begin(u8 bank, const u8 *tiles, u8 n, const u8 *pm, u8 w, u8 h, u8 col, u8 row, u16 start) {
    u8 i;
    off(); state = ST_STORY; scene++;
    memset(cutpal, 0, 16); SMS_loadBGPalette(cutpal); SMS_loadSpritePalette(spr_pal);
    SMS_VDPturnOffFeature(VDPFEATURE_LOCKHSCROLL);
    SMS_mapROMBank(BANK_GFX);
    SMS_loadTiles(GFX_SPRITES, 0, GFX_SPRITES_SIZE); SMS_loadTiles(GFX_FONT, 256, GFX_FONT_SIZE);
    SMS_mapROMBank(BANK_STORY); SMS_loadTiles(GFX_EXTRA, SPR_BIG, GFX_EXTRA_SIZE);
    memset(map, 0, LEVEL_BYTES);
    if (w) {
        SMS_mapROMBank(bank);
        SMS_loadTiles(tiles, 320, (u16)(n > 128 ? 128 : n) << 5);
        if (n > 128) SMS_loadTiles(tiles + 4096, 124, (u16)(n - 128) << 5);
        for (i = 0; i < w; i++, pm += h) memcpy(map_at(col + i, row), pm, h);
    }
    SMS_VRAMmemsetW(SMS_PNTAddress, 256, 32 * 24 * 2);
    cam = start; cam_col = cam >> 3;
    for (i = 0; i < 32; i++) { story_col(cam_col + 1 + i); SMS_loadTileMapColumnatAddr(XYtoADDR((cam_col + 1 + i) & 31, 2), colbuf, 15); }
    parallax((u8)cam); clear_actors(); cap = ""; glow_on = 0; pod = 0; split_x = 0;
    SMS_setLineInterruptHandler(title_line); SMS_setLineCounter(135); SMS_enableLineInterrupt();
    SMS_displayOn();
}
void story_end(void) {              /* fade to black */
    u8 i; glow_on = 0; pal_to = pal_black; cap = ""; SMS_waitForVBlank(); SMS_VRAMmemsetW(XYtoADDR(0, 18), 256, 12 * 32);
    for (i = 40; i; i--) story_frame();
    off();
}
void story_music(void *p) { PSGStop(); mus_bank = BANK_STORY; SMS_mapROMBank(BANK_STORY); PSGPlay(p); }

void big_ship(u8 x, u8 y) {
    u8 r, c, t = tick & 2 ? SPR_BIG2 : SPR_BIG, sx;
    for (r = 0; r < 2; r++, y += 16) for (c = 0, sx = x; c < 6; c++, sx += 8, t += 2)
        if (sx < 250 && (x < 200 || sx >= x)) SMS_addSprite(sx, y, t);
}
/* where the seals sit on the whale, relative to its top-left corner */
#define WHALE_COL 32
#define WHALE_X (WHALE_COL * 8)
#define WHALE_Y 40
const u8 seal_x[5] = { 34, 62, 90, 118, 48 }, seal_y[5] = { 24, 50, 27, 34, 62 };
void draw_booms(void) { u8 i, t; for (i = 0; i < NX; i++) if (ex[i].t) { t = (20 - ex[i].t) >> 2; if (t < 4) spr(ex[i].x, ex[i].y, SPR_BOOM + (t << 2), 2); ex[i].t--; } }

/* returns early on any button */
void story_intro(void) {
    u16 t; u8 i, n, x, y; s16 sy;
    scene = 0; tick = 0;
    /* 1: a beast swims in, singing */
    story_begin(BANK_WHALE, PIC_WHALE_TILES, PIC_WHALE_N, PIC_WHALE_MAP, PIC_WHALE_W, PIC_WHALE_H, WHALE_COL, 3, 0);
    story_music(MUS_STORY); pal_to = pal_alive; glow_on = 1;
    caption("BETWEEN THE STARS SWIM|SIX BEASTS OLDER THAN WORLDS.|THEIR SONG LIGHTS THE DARK.");
    for (t = 0; t < 420; t++) { if (t & 1) cam++; if (story_frame()) goto done; }
    /* 2: seals rain down, the light goes out, the beast drifts to a halt */
    caption("THEN THE RED SEALS FELL.|ONE BY ONE THE BEASTS|WENT SILENT."); scene++;
    for (t = 0; t < 400; t++) {
        if (t < 80 ? (t & 3) == 0 : t < 160 ? (t & 7) == 0 : 0) cam++;
        if (t == 150) { glow_on = 0; pal_to = pal_silent; memcpy(cutpal + 13, gold[0], 3); }
        if (story_frame()) goto done;
        for (i = 0, n = 20; i < 5; i++, n += 26) if (t > n) {
            sy = (s16)(t - n) * 3 + 8; y = WHALE_Y + seal_y[i];
            if (sy >= y) { if (sy < y + 3) sfx(SFX_HIT); sy = y; }
            spr(WHALE_X + seal_x[i], (u8)sy, sy == y && (tick & 16) ? SPR_SPORE2 : SPR_SPORE, 2);
        }
    }
    story_end();
    /* 3: the craft sets out; empty map, so the stars alone carry the speed */
    story_begin(0, 0, 0, 0, 0, 0, 0, 0, 0); pal_to = pal_alive;
    caption("ONE LANTERNFLY STILL FLIES.|BREAK THE SEALS.|LET THEM SING AGAIN.");
    for (t = 0; t < 380; t++) {
        cam = (cam + (t < 300 ? 3 : 5)) & 1023;
        if (story_frame()) goto done;
        if (t < 100) x = 8 + (u8)t; else if (t < 300) x = 108; else { n = t - 300; x = n < 24 ? 108 + n * 6 : 255; if (n == 1) sfx(SFX_PULSE); }
        y = 62 + (sine[(t >> 1) & 63] >> 2);
        if (x < 250) big_ship(x, y);
    }
done:
    story_end(); PSGStop();
}

const u8 pod_lane[6] = { 20, 56, 74, 20, 56, 74 };
void ending(void) {
    u16 t; u8 i, n, gone = 0; s16 x;
    scene = 10; tick = 0;
    /* 1: the last seals burst and the light returns */
    story_begin(BANK_WHALE, PIC_WHALE_TILES, PIC_WHALE_N, PIC_WHALE_MAP, PIC_WHALE_W, PIC_WHALE_H, WHALE_COL, 3, 200);
    story_music(MUS_ENDING); pal_to = pal_silent;
    caption("THE LAST SEALS CRACK.|A LIGHT STIRS UNDER THE HIDE.");
    for (t = 0; t < 520; t++) {
        if (t == 260) { pal_to = pal_alive; glow_on = 1; sfx(SFX_GATE); caption("AND THE ELDEST BEGINS TO SING."); }
        if (t > 300 && (t < 380 ? (t & 3) == 0 : (t & 1))) cam++;
        if (story_frame() && t > 60) break;
        if (t > 100 && gone < 5 && t == 100 + (u16)gone * 30 + 1) { boom(WHALE_X + seal_x[gone], WHALE_Y + seal_y[gone]); sfx(SFX_SEAL); gone++; }
        for (i = gone; i < 5; i++) spr(WHALE_X + seal_x[i], WHALE_Y + seal_y[i], tick & 16 ? SPR_SPORE2 : SPR_SPORE, 2);
        draw_booms();
    }
    story_end();
    /* 2: all six cross the dawn with the lanternfly in front (they swim left) */
    story_begin(BANK_STORY, PIC_DAWN_TILES, PIC_DAWN_N, PIC_DAWN_MAP, PIC_DAWN_W, PIC_DAWN_H, 2, 0, 0);
    pal_to = pal_dawn;
    caption("SIX VOICES CROSS THE MORNING,|AND FAR AWAY IN THE DARK|SOMETHING ANSWERS.");
    for (t = 0; t < 530; t++) {
        if ((t & 3) == 0) cam++;
        if (story_frame() && t > 60) break;
        /* four lanes 18 lines apart, at most two beasts each: never over 8 sprites on a line */
        n = sine[(t >> 1) & 63] >> 4;
        spr((s16)cam + 256 - (s16)t, 38 + n, tick & 2 ? SPR_SHIP_L2 : SPR_SHIP_L, 3);
        for (i = 0; i < 6; i++) {
            x = (s16)cam + 290 + (s16)i * 34 - (s16)t;
            spr(x, pod_lane[i] + n, ((t >> 4) + i) & 1 ? SPR_POD2 : SPR_POD, 4);
        }
    }
    story_end();
    /* 3: credits */
    story_begin(0, 0, 0, 0, 0, 0, 0, 0, 0); pal_to = pal_alive;
    SMS_waitForVBlank(); text(12, 18, "THE END"); text(9, 20, "SCORE"); digits(16, 20, score); text(2, 22, "BUTTON 1: THE DRIFT GOES ON");
    for (t = 0; ; ) {
        if (t < 3000) t++;
        cam = (cam + 1) & 1023;
        i = story_frame();
        if ((i & PORT_A_KEY_1) && t > 90) break;
        if (t < 340) { x = (s16)t - 40; if (x > 0) big_ship(x < 104 ? (u8)x : 104, 62 + (sine[(t >> 1) & 63] >> 2)); }
        else big_ship(104, 62 + (sine[(t >> 1) & 63] >> 2));
    }
    story_end(); PSGStop();
}

/* ---------------------------------------------------------------- title ---- */
/* Logo rows stay still while a beast swims past underneath: split at line 80. */
static u8 title_dir; u16 title_idle;
const char *const diff_name[3] = { "< EASY   >", "< NORMAL >", "< HARD   >" };
void show_diff(void) { text(5, 8, diff_name[diff]); }
void title(void) {
    u8 x, y; const u8 *lm;
    off(); SMS_VDPturnOffFeature(VDPFEATURE_LOCKHSCROLL);
    SMS_mapROMBank(BANK_GFX);
    SMS_loadTiles(GFX_LOGO, 0, GFX_LOGO_SIZE); SMS_loadTiles(GFX_FONT, 256, GFX_FONT_SIZE); SMS_loadTiles(GFX_HULL, 320, GFX_HULL_SIZE);
    level = 0; set_pal(0); load_map(0); cam = 0; title_dir = 0; title_idle = 1500;
    SMS_VRAMmemsetW(SMS_PNTAddress, 256, 32 * 10 * 2);
    draw_screen(10);
    SMS_mapROMBank(BANK_GFX); lm = LOGO_MAP;
    for (y = 1; y < 6; y++) { SMS_setNextTileatXY(1, y); for (x = 0; x < 30; x++) SMS_setTile(*lm++); }
    text(9, 6, "PRESS BUTTON 1"); show_diff(); text(16, 8, "HIGH"); digits(21, 8, hiscore);
    parallax(0); split_x = 0;
    SMS_setLineInterruptHandler(title_line); SMS_setLineCounter(78); SMS_enableLineInterrupt();
    SMS_displayOn(); state = ST_TITLE; music(MUS_TITLE, 1);
}
void do_title(void) {
    u8 nc;
    if (!title_dir) { if (++cam >= CAM_MAX) title_dir = 1; } else if (--cam == 0) title_dir = 0;
    rng += 7; nc = cam >> 3;
    SMS_waitForVBlank();
    SMS_setBGScrollX(0); split_x = 0 - (u8)cam;
    parallax((u8)cam);
    if (nc != cam_col) { draw_col(title_dir ? nc + 1 : nc + 32, 10); cam_col = nc; }
    if (!(tick & 31)) text(9, 6, tick & 32 ? "PRESS BUTTON 1" : "              ");
    if (pressed & (PORT_A_KEY_LEFT | PORT_A_KEY_RIGHT)) {
        if (pressed & PORT_A_KEY_RIGHT) { if (++diff > 2) diff = 0; } else diff = diff ? diff - 1 : 2;
        show_diff(); title_idle = 1500; sfx(SFX_CLINK);
    }
    sound(); tick++;
    if (pressed & PORT_A_KEY_1) { rng ^= tick; new_game(); }
    else if (!--title_idle) { story_intro(); title(); }     /* left alone: tell the story again */
}

/* ------------------------------------------------------------- game logic ---- */
void boom_in(s16 x, u8 y, u8 wait) { ex[ex_i].x = x; ex[ex_i].y = y; ex[ex_i].t = 20 + wait; ex_i = (ex_i + 1) & (NX - 1); }
void boom(s16 x, u8 y) { boom_in(x, y, 0); }
void big_boom(s16 x, u8 y) { boom(x, y); boom_in(x - 10, y - 6, 4); boom_in(x + 9, y + 5, 7); boom_in(x + 3, y - 9, 11); }

void kill_player(void) {
    if (inv || state != ST_PLAY) return;
    if (shield) { shield = 0; inv = 90; hud_dirty |= 4; shake = 10; sfx(SFX_SHIELD); return; }
    shake = 24; state = ST_DEAD; timer = 80; lives--; hud_dirty |= 4; sfx(SFX_DIE);
    big_boom(px + 4, py); big_boom(px + 8, py + 2);
}

void open_gate(void) {
    u8 i, j, v = T_GATE_OPEN; u8 *p;
    gate_open = 1; hud_dirty |= 26; shake = 20; sfx(SFX_GATE);
    for (j = 0; j < 4; j++) for (i = 0; i < 4; i++) { p = map_at(GATE_COL + i, GATE_ROW + j); *p = v++; }
    /* if the gate is in view, refresh it row by row through the queue */
    v = T_GATE_OPEN; qn = 0; timer = 16;
}
/* repaint the open gate a couple of cells per frame while it is on screen */
void gate_refresh(void) {
    u8 k; if (!timer || qn > NQ - 2) return; timer--; k = timer;
    set_cell(GATE_COL + (k & 3), GATE_ROW + (k >> 2), T_GATE_OPEN + k);
}

u8 cell_attr(s16 x, u8 y) {
    if (y < SCREEN_Y0 || y >= 192 || x < 0 || x >= LEVEL_W * 8) return 0;
    return tile_attr[*map_at((u8)(x >> 3), (y >> 3) - 2)];
}

void boss_start(void);
/* a shot meets the hull; returns 1 if the shot is used up */
u8 shot_hits(s16 x, u8 y) {
    u8 a = cell_attr(x, y), k = a & 15, c, r;
    if (!k || k == 5) return 0;
    if (k == 7) return 0;                                   /* beacons */
    if (k == 1 || k == 4 || (k == 6 && shut_st != 2)) { sfx(SFX_CLINK); return 1; }
    c = (u8)(x >> 3); r = (y >> 3) - 2;
    if (a & 0x10) c--;
    if (a & 0x20) r--;
    a = T_CRATER; if (k == 3 && diff && level + diff > 2) a = T_SECK;   /* two hits: from beast 3 on normal, beast 2 on hard */
    set_cell(c, r, a); set_cell(c + 1, r, a + 1); set_cell(c, r + 1, a + 2); set_cell(c + 1, r + 1, a + 3);
    y = (r << 3) + SCREEN_Y0; x = (s16)c << 3;
    if (a == T_SECK) { boom(x, y); sfx(SFX_CRACK); add_score(4, 5); return 1; }
    if (k == 2) { boom(x, y); add_score(3, mult); sfx(SFX_HIT); }
    else {
        big_boom(x, y); shake = 8; score_kill(3, 5); sfx(SFX_SEAL); hud_dirty |= 2;
        if (!--radar[c >> 3]) hud_dirty |= 8;
        if (!--seals) { if (level == 2 || level == 5) boss_start(); else open_gate(); }
    }
    return 1;
}

void boss_hit(u8 n);
void player(void) {
    u8 want = 0; s16 max = 60 + (level << 1), t; u8 sp;
    /* steering: vel is always along the facing; a reversal bleeds speed, then rolls */
    if (turn) {
        turn--;
        if (turn == 6) { face ^= 1; vel = 20; }
    } else {
        if (keys & PORT_A_KEY_RIGHT) want = face ? 2 : 1;
        if (keys & PORT_A_KEY_LEFT)  want = face ? 1 : 2;
        if (want == 1) { if (vel < max) vel += 2; }
        else if (want == 2) { vel -= 5; if (vel < 18) { turn = 13; vel = 10; } }
        else if (vel > 30) vel--; else if (vel < 26) vel++;
    }
    sub += vel; sp = (u8)(sub >> 4); sub &= 15;
    if (face) px -= sp; else px += sp;
    if (!turn) { if (px > LEVEL_W * 8 - 60 && !face) turn = 13; if (px < 28 && face) turn = 13; }
    if (keys & PORT_A_KEY_UP)   { if (py > SCREEN_Y0 + 2) py -= 2; }
    if (keys & PORT_A_KEY_DOWN) { if (py < 174) py += 2; }
    /* camera leads the ship so there is always more view ahead */
    t = px - (face ? 168 : 64); if (t < 0) t = 0; if (t > CAM_MAX) t = CAM_MAX;
    t -= cam16;
    if (t > 6) t = 4 + (t >> 5) > 6 ? 6 : 4 + (t >> 5); else if (t < -6) { t = -t; t = 4 + (t >> 5) > 6 ? -6 : -(4 + (t >> 5)); }
    cam16 += t; cam = cam16;
    /* weapons */
    if (fire_cd) fire_cd--;
    if ((pressed & PORT_A_KEY_1) || ((keys & PORT_A_KEY_1) && !fire_cd)) {
        u8 i, n = wide ? 2 : 1, dy = wide ? 251 : 0;       /* wide shot: two pairs, 10 lines apart */
        for (i = 0; i < NB && n; i++) if (!shots_[i].life) {
            Shot *s = shots_ + i;
            s->life = 26; s->x = face ? px - 4 : px + 20; s->y = py + dy; if (s->y < 17) s->y = 17; if (s->y > 176) s->y = 176;
            s->vx = face ? -8 : 8; dy += 10; n--; fire_cd = wide ? 11 : 9; sfx(SFX_SHOT);
        }
    }
    if ((pressed & PORT_A_KEY_2) && pulses) {
        u8 i; pulses--; hud_dirty |= 4; pulse_t = 24; shake = 12; sfx(SFX_PULSE);
        for (i = 0; i < NE; i++) if (en[i].on && !en[i].delay) {
            s16 d = en[i].x - (s16)cam; if (d > -16 && d < 256) { en[i].on = 0; wave_live--; boom(en[i].x, en[i].y); score_kill(3, 1); }
        }
        if (boss.on) boss_hit(3);
        memset(eshots, 0, sizeof eshots); if (spore.on) { spore.on = 0; spore.cd = 200; boom(spore.x, spore.y); }
    }
    /* hull contact */
    if (inv) inv--;
    else {      /* a clipped corner shoves the craft aside; only a square hit destroys it */
        const u8 *m = map_at((u8)((px + 4) >> 3), 0); u8 a = (u8)((py + 5) >> 3) - 2, b = (u8)((py + 11) >> 3) - 2, hi, lo;
        hi = tile_attr[m[a]] == 1 || tile_attr[m[a + 22]] == 1; lo = tile_attr[m[b]] == 1 || tile_attr[m[b + 22]] == 1;
        if ((u8)(((px + 19) >> 3) - ((px + 4) >> 3)) == 2) { hi |= tile_attr[m[a + 44]] == 1; lo |= tile_attr[m[b + 44]] == 1; }
        if (hi && lo) kill_player(); else if (hi) { if (py < 172) py += 3; } else if (lo) { if (py > 21) py -= 3; }
    }
    if (combo_t && !--combo_t) { combo = 0; mult = 1; hud_dirty |= 16; }
    /* a beacon lights as the craft crosses its column, at any height */
    if (!(tick & 1)) {
        u8 c = (u8)((px + 12) >> 3), r, a; const u8 *m = map_at(c, 0);
        for (r = 6; r < 15; r++) if (((a = tile_attr[m[r]]) & 0x2f) == 7) {
            if (a & 0x10) c--;
            cp_x = ((s16)c << 3) - 8; cp_y = (r << 3) + SCREEN_Y0; cp_col = c >> 3; hud_dirty |= 8; sfx(SFX_BEACON); add_score(3, 2);
            set_cell(c, r, T_BEACON_ON); set_cell(c + 1, r, T_BEACON_ON + 1); set_cell(c, r + 1, T_BEACON_ON + 2); set_cell(c + 1, r + 1, T_BEACON_ON + 3); break;
        }
    }
    if (gate_open && (cell_attr(px + 12, py + 8) & 15) == 5 && state == ST_PLAY) {
        state = ST_CLEAR; timer = 96; fade = 1; sfx(SFX_PULSE); music(MUS_CLEAR, 0); clear_actors();
    }
}

u8 fire_at(s16 x, u8 y, s8 vx, s8 vy) {
    u8 t; Shot *s; for (t = NS, s = eshots; t; t--, s++) if (!s->life) { s->life = 90; s->x = x; s->y = y; s->vx = vx; s->vy = vy; return 1; }
    return 0;
}
const u8 item_seq[8] = { 0, 1, 2, 0, 1, 0, 3, 1 };           /* W S P W S W 1 S */
void drop_item(s16 x, u8 y) { item.x = x; item.y = y < 28 ? 28 : y > 160 ? 160 : y; item.t = 255; item.kind = item_seq[item_n++ & 7]; }
void item_step(void) {
    s16 d; u8 v;
    if (!item.t) return;
    if (tick & 1) item.t--;
    d = item.x - px;                                         /* drifts along with the craft so it can be caught */
    if (d > 110) item.x -= 3; else if (d < -90) item.x += 3; else item.x += face ? -1 : 1;
    if (d > -14 && d < 24 && (u8)(item.y - py + 14) < 28) {
        v = item.kind; item.t = 0; sfx(SFX_POWER); add_score(3, 5); hud_dirty |= 4;
        if (!v) wide = 1; else if (v == 1) shield = 1; else if (v == 2) { if (pulses < 9) pulses++; } else if (lives < 9) lives++;
    }
}
void shots_step(void) {
    u8 i, j; Shot *s; Enemy *e; s16 d;
    for (i = 0, s = shots_; i < NB; i++, s++) if (s->life) {
        s->life--; s->x += s->vx;
        if (face) { if (vel > 48) s->x -= 1; } else if (vel > 48) s->x += 1;
        d = s->x - (s16)cam; if (d < 0 || d > 255) { s->life = 0; continue; }
        {   /* one column lookup covers both barrels; the slow path runs only on contact */
            s16 hx = s->x + 4; u8 *m, y3 = s->y + 3, y12 = s->y + 12;
            if (hx >= 0 && hx < LEVEL_W * 8) {
                m = map_at((u8)(hx >> 3), 0);
                if (tile_attr[m[(u8)((y3 >> 3) - 2)]] && shot_hits(hx, y3)) { s->life = 0; continue; }
                if (y12 < 192 && tile_attr[m[(u8)((y12 >> 3) - 2)]] && shot_hits(hx, y12)) { s->life = 0; continue; }
            }
        }
        { u8 hx = (u8)((u16)d >> 1) + 16 + 8, sy = s->y + 13;
        for (j = 0; j < NE; j++) {
            if (!esx[j] || (u8)(hx - esx[j] + 4) > 12 + 0) continue;
            if ((u8)(sy - esy[j]) > 26) continue;
            e = en + j; if (!e->on) continue; esx[j] = 0;
            e->on = 0; s->life = 0; boom(e->x, e->y); sfx(SFX_HIT); score_kill(3, 2);
            wave_live--; wave_kills++;
            if (wave_kind == 5 && diff) { fire_at(e->x + 4, e->y, 2, -1); fire_at(e->x + 4, e->y, -2, 1); }   /* puffers burst */
            if (wave_kills == NE) { add_score(2, 1); sfx(SFX_WAVE); if (!item.t) drop_item(e->x, e->y); }
            break;
        } }
        if (s->life && boss.on && !boss.flash) {
            d = boss.x - s->x; if (d > -31 && d < 6 && (u8)(boss.y - s->y + 29) < 42) { s->life = 0; boss_hit(1); }
        }
        if (s->life && spore.on) {
            d = spore.x - s->x;
            if (d >= -17 && d <= 9 && (u8)(spore.y - s->y + 13) <= 26) {
                s->life = 0; sfx(SFX_CLINK);
                if (!--spore.hp) { spore.on = 0; spore.cd = 200; boom(spore.x, spore.y); sfx(SFX_HIT); score_kill(3, 3); }
            }
        }
    }
    for (i = 0, s = eshots; i < NS; i++, s++) if (s->life) {
        s->life--; s->x += s->vx; if (s->vy && (tick & 1)) { s->y += s->vy; if (s->y < 18 || s->y > 178) { s->life = 0; continue; } }
        if ((u8)(s->y - py + 18) < 36 && (u16)((d = s->x - px) + 3) < 23) {
            if (d > -3 && d < 19 && (u8)(s->y - py + 8) < 15) { s->life = 0; kill_player(); }
            else if (s->life > 1 && !inv) { s->life = 1; add_score(3, 1); chain(); sfx(SFX_CLINK); }  /* near miss */
        }
    }
}

/* 0 long wave, 1 stalkers, 2 wall, 3 loops, 4 darts, 5 puffers, 6 serpent, 7 pincer */
const u8 wave_tab[6][4] = { {0,1,2,0}, {0,1,6,2}, {5,1,3,5}, {4,3,6,1}, {7,4,5,6}, {7,4,6,3} };
void spawn_wave(void) {
    u8 i, ahead = (rnd() & 3) != 0, right; Enemy *e; u8 y = 40 + (rnd() & 63) + (rnd() & 31);
    s8 v; s16 x;
    wave_kind = loop_no ? rnd() & 7 : wave_tab[level][rnd() & 3]; wave_kills = 0; wave_live = NE;
    right = face ? !ahead : ahead;
    v = ahead ? 1 + (level > 2) : 4; if (wave_kind == 3 || wave_kind == 6) v++; if (wave_kind == 5) v = 1;
    x = right ? (s16)cam + 264 : (s16)cam - 24;
    if (right) v = -v;
    for (i = 0, e = en; i < NE; i++, e++) {
        e->on = 1; e->x = x; e->vx = v; e->ph = i << 2; e->turns = 2; e->delay = i ? (ahead ? i * 11 : i * 8) : 0;
        e->by = e->y = y;
        if (wave_kind == 4) e->delay = i * 26;
        if (wave_kind == 6) { e->delay = i * 5; e->ph = 0; }
        if (wave_kind == 7) { e->by = e->y = i & 1 ? 172 : 20; e->delay = i * 7; }
        if (wave_kind == 2) { e->delay = 0; e->x = x + (right ? i * 14 : -(s16)(i * 14)); e->by = e->y = 24 + (u8)(i * 32); }
    }
}
void enemies(void) {
    u8 i; Enemy *e; s16 d;
    memset(esx, 0, NE);
    if (!wave_live) {
        if (wave_timer) wave_timer--;
        else if (!boss.on) { spawn_wave(); wave_timer = 200 - level * 12 - min8(loop_no, 3) * 14 - (diff << 4) + (diff ? 0 : 50); }
        return;
    }
    for (i = 0, e = en; i < NE; i++, e++) if (e->on) {
        if (e->delay) { e->delay--; e->x = e->vx < 0 ? (s16)cam + 264 : (s16)cam - 24; continue; }
        e->x += e->vx; e->ph++;
        switch (wave_kind) {
        case 0: e->y = e->by + sine[(e->ph) & 63]; break;                           /* long wave */
        case 1: if (e->ph & 1) { if (e->y < py) e->y++; else if (e->y > py) e->y--; } break;  /* stalkers */
        case 2: e->y = e->by + (sine[(e->ph << 1) & 63] >> 1); break;                /* wall */
        case 4: if (e->ph < 26) { if (e->y < py) e->y += 2; else if (e->y > py) e->y -= 2; }      /* line up, then dash */
                else if (e->ph < 40) e->x += face ? -2 : 2; else e->x += e->vx > 0 ? 4 : -4; break;
        case 5: if (!(e->ph & 7)) { if (e->y < py) e->y++; else e->y--; } break;
        case 6: e->y = e->by + sine[(e->ph << 1) & 63]; break;
        case 7: if (e->by < 96 ? e->y < py : e->y > py) e->y += e->by < 96 ? 1 : -1; break;
        default: e->y = e->by + sine[(e->ph << 1) & 63]; e->x += sine[((e->ph << 1) + 16) & 63] >> 4; /* loops */
        }
        if (e->y < 18) e->y = 18; if (e->y > 174) e->y = 174;
        d = e->x - px;
        if ((u16)(d + 230) > 460) {
          if ((d > 0) == (e->vx > 0)) {
            if (e->turns) { e->turns--; e->vx = -e->vx; }
            else { e->on = 0; wave_live--; continue; }
          } else if (d > 700 || d < -700) { e->on = 0; wave_live--; continue; }
        }
        else if ((u8)(e->y - py + 10) < 21 && (u16)(d + 12) < 33) {
            if (!inv) { e->on = 0; wave_live--; boom(e->x, e->y); kill_player(); continue; }
        }
        d = e->x - (s16)cam; if ((u16)(d + 15) < 271) { esx[i] = (u8)((d + 48) >> 1); esy[i] = e->y; }
        /* aimed shots, one enemy considered per frame */
        if ((tick & 31) == (u8)(i << 2) && (rnd() & (diff ? 7 : 15)) <= level + loop_no + (diff == 2)) {
            d = e->x - (s16)cam;
            if (d > 8 && d < 240) { s8 vy = 0; if (level + diff > 3) { if (py > e->y + 36) vy = 1; else if (e->y > py + 36) vy = -1; } fire_at(e->x + 4, e->y, e->x > px ? -3 : 3, vy); }
        }
    }
}
void spore_step(void) {
    s16 d;
    if (!spore.on) {
        u8 i; const u8 *v;
        if (spore.cd) { spore.cd--; return; }
        if (tick & 7) return;
        v = vent_pos + (u8)(level * 12);
        for (i = vent_n[level]; i; i--, v += 2) {
            d = ((s16)v[0] << 3) - px;
            if (d < 90 && d > -90) { spore.on = 1; spore.hp = 3; spore.t = 300; spore.x = (s16)v[0] << 3; spore.y = (v[1] << 3) + SCREEN_Y0; sfx(SFX_VENT); return; }
        }
        return;
    }
    if (!--spore.t) { spore.on = 0; spore.cd = 240; boom(spore.x, spore.y); return; }
    d = px + 4 - spore.x; if (d > 0) spore.x += d > 120 ? 3 : 2; else if (d < 0) spore.x -= d < -120 ? 3 : 2;
    if (tick & 1) { if (spore.y < py) spore.y++; else if (spore.y > py) spore.y--; }
    d = spore.x - px; if (d > -10 && d < 18 && (u8)(spore.y - py + 9) < 19) { if (!inv) { spore.on = 0; spore.cd = 240; } kill_player(); }
}

/* ---------------------------------------------------- one hazard per beast ---- */
/* Each routine only fills hb[]: up to eight 16x16 boxes, drawn and collided with in one place. */
Box *hbp;
void hz(s16 x, u8 y, u8 tile, u8 harm) { if (hbn < 8 && y > 16 && y < 180) { Box *b = hbp; b->x = x; b->y = y; b->tile = tile; b->harm = harm; hbp = b + 1; hbn++; } }
void hazards(void) {
    u8 i, t, y; s16 x, d; const u8 *p;
    hbn = 0; hbp = hb;
    if (!(tick & 7)) {                                        /* the two spots nearest the view */
        p = haz_pos + (u8)(level << 4); spot[0] = spot[1] = 255; t = 0;
        for (i = 0; i < haz_n[level]; i++, p += 2) { d = ((s16)p[0] << 3) - (s16)cam; if (d > -50 && d < 300) { spot[t] = i; if (++t == 2) break; } }
    }
    if (level == 3) {                                         /* quills: a warning at the edge, then a very fast lance */
        if (!quill_t) { if (!(rnd() & 63) && (tick & 3) == 0) { quill_t = diff ? 90 : 110; quill_y = py < 24 ? 24 : py; quill_dir = face; } return; }
        quill_t--; x = (s16)cam + (quill_dir ? 10 : 228);
        if (quill_t > 45) { if (tick & 4) hz(x, quill_y, SPR_WARN, 0); if (quill_t == 46) { quill_x = (s16)cam + (quill_dir ? -30 : 256); sfx(SFX_VENT); } return; }
        quill_x += quill_dir ? 7 : -7; t = quill_dir ? SPR_QUILL_R : SPR_QUILL_L; hz(quill_x, quill_y, t, 1); hz(quill_x + 16, quill_y, t + 4, 1);
        goto hit;
    }
    for (i = 0; i < 2; i++) if (spot[i] != 255) {
        p = haz_pos + (u8)(level << 4) + (u8)(spot[i] << 1); x = (s16)p[0] << 3; y = (p[1] << 3) + SCREEN_Y0; t = tick + (spot[i] << 5);
        switch (level) {
        case 0: t &= 127;                                     /* geyser: puffs, then a rising jet */
            if (t < 56) break;
            if (t < 80) { if (t & 4) hz(x, y - 4, SPR_PUFFLET, 0); break; }
            hz(x, y - 8, SPR_JET, 1); if (t > 84) hz(x, y - 24, t & 4 ? SPR_JET : SPR_JET2, 1); if (t > 90 && t < 122) hz(x, y - 40, SPR_JET2, 1); break;
        case 1: t = (u8)(tick + (spot[i] << 6)) >> 2; hz(x, 96 + sine[t] + (sine[t] >> 1), tick & 4 ? SPR_SPARK : SPR_SPARK2, 1); break;    /* spark running along a rib */
        case 2: hz(x, y, SPR_TURRET, 0); d = x - px;            /* turret: paired diagonal shots */
            if (!(t & (diff == 2 ? 63 : 127)) && d < 130 && d > -130) { s8 v = d > 0 ? -2 : 2; if (fire_at(x + 4, y, v, 1)) sfx(SFX_VENT); fire_at(x + 4, y, v, -1); } break;
        case 4: t = tick + (spot[i] << 6); y = 80 + sine[t >> 2] + (sine[t >> 2] >> 1);                         /* piston sliding across the hull */
            hz(x, y, SPR_PISTON, 1); hz(x, y + 16, SPR_PISTON + 4, 1); hz(x, y + 32, SPR_PISTON + 8, 1); break;
        default: t >>= 1;                                     /* two bones circling a point */
            hz(x + sine[(t + 16) & 63], y + sine[t & 63], SPR_BONE, 1); hz(x - sine[(t + 16) & 63], y - sine[t & 63], SPR_BONE, 1);
        }
    }
hit:
    { Box *b = hb; for (i = hbn; i; i--, b++) if (b->harm && (u8)(b->y - py + 10) < 21 && (u16)(b->x - px + 10) < 30) { kill_player(); return; } }
}
/* shutters: half a turn open, half closed, all in step (longer on easy, shorter on hard) */
void shutters(void) {
    u8 want;
    if (tick & 1) shut_clk++;
    want = shut_clk < (diff == 0 ? 110 : diff == 1 ? 84 : 64) ? 2 : 0; if (shut_clk >= 128) shut_clk = 0;
    if (want != shut_st && !(tick & 3) && !shut_up) { shut_st += want > shut_st ? 1 : -1; shut_up = 1; }
}

/* ------------------------------------------------------------- guardians ---- */
void boss_start(void) {
    memset(en, 0, sizeof en); wave_live = 0; spore.on = 0;
    boss.on = 1; boss.hp = BOSS_HP; boss.t = 0; boss.mode = 0; boss.flash = 40; boss.y = 24; boss.x = face ? (s16)cam - 30 : (s16)cam + 250;
    if (boss.x > LEVEL_W * 8 - 60) boss.x = (s16)cam - 30; if (boss.x < 20) boss.x = (s16)cam + 250;
    shake = 30; sfx(SFX_ROAR); beast_music(6); hud_dirty |= 16;
}
void boss_hit(u8 n) {
    if (boss.hp > n) { boss.hp -= n; boss.flash = 4; sfx(SFX_CRACK); hud_dirty |= 16; add_score(4, 5); return; }
    boss.on = 0; big_boom(boss.x + 2, boss.y + 2); big_boom(boss.x + 16, boss.y + 14); boom_in(boss.x + 8, boss.y + 8, 24);
    add_score(2, 5); memset(eshots, 0, sizeof eshots); drop_item(boss.x + 8, boss.y + 8); beast_music(level); open_gate(); sfx(SFX_DIE); shake = 40;
}
void boss_step(void) {
    s16 d, tx; u8 ty;
    if (!boss.on) return;
    if (boss.flash) boss.flash--;
    boss.t++; d = boss.x - px;
    if (boss.mode) {                                          /* charge straight through */
        if (boss.t > 24) boss.x += boss.dir ? 5 : -5;
        if (boss.t > 24 && (boss.dir ? d > 120 : d < -120)) { boss.mode = 0; boss.t = 0; }
        if (boss.x < 16 || boss.x > LEVEL_W * 8 - 48) { boss.mode = 0; boss.t = 0; boss.x = boss.x < 16 ? 16 : LEVEL_W * 8 - 48; }
    } else {                                                  /* hold station ahead of the craft */
        tx = px + (face ? -138 : 130); if (tx < 16) tx = 16; if (tx > LEVEL_W * 8 - 48) tx = LEVEL_W * 8 - 48;
        ty = 80 + sine[(boss.t >> 1) & 63] + (sine[boss.t & 63] >> 1);
        if ((d > 0) != (tx > px) && d < 90 && d > -90) ty = py > 96 ? 20 : 156;     /* crossing over: go round, not through */
        if (boss.x < tx - 3) boss.x += tx - boss.x > 60 ? 5 : 3; else if (boss.x > tx + 3) boss.x -= boss.x - tx > 60 ? 5 : 3;
        if (boss.y + 2 < ty) boss.y += 2; else if (boss.y > ty + 2) boss.y -= 2;
        if (!(boss.t & (diff == 2 ? 31 : 63)) && d > -190 && d < 190) {
            s8 v = d > 0 ? -3 : 3; fire_at(boss.x + 12, boss.y + 8, v, 0); if (diff) { fire_at(boss.x + 12, boss.y + 8, v, 1); fire_at(boss.x + 12, boss.y + 8, v, -1); } sfx(SFX_VENT);
        }
        if (boss.t == 250) { boss.mode = 1; boss.t = 0; boss.dir = d < 0; sfx(SFX_ROAR); }
    }
    d = boss.x - px; if (d > -24 && d < 18 && (u8)(boss.y - py + 24) < 34) kill_player();
}

void draw_boom(Boom *b) {
    u8 t = b->t; b->t = t - 1; if (t > 20) return;
    t = (20 - t) & 0x1c; if (t < 16) spr_at(b, 0x200 | (u8)(SPR_BOOM + t));
}
static const u8 enemy_tiles[8][4] = { {SPR_RAY_R, SPR_RAY_R2, SPR_RAY_L, SPR_RAY_L2}, {SPR_MOTH, SPR_MOTH2, SPR_MOTH, SPR_MOTH2},
    {SPR_MITE, SPR_MITE2, SPR_MITE, SPR_MITE2}, {SPR_RAY_R, SPR_RAY_R2, SPR_RAY_L, SPR_RAY_L2},
    {SPR_DART_R, SPR_DART_R2, SPR_DART_L, SPR_DART_L2}, {SPR_PUFF, SPR_PUFF2, SPR_PUFF, SPR_PUFF2}, {SPR_SEG, SPR_SEG2, SPR_SEG, SPR_SEG2}, {SPR_MOTH, SPR_MOTH2, SPR_MOTH, SPR_MOTH2} };

void draw(void) {
    u8 i, t;
    SMS_initSprites(); if (++rot >= NE) rot = 0;
    if (state == ST_PLAY) {
        if (!(inv & 2)) {
            if (turn) t = turn > 9 || turn < 3 ? (face ? SPR_TURN_L : SPR_TURN_R) : SPR_TURN_M;
            else if (keys & (PORT_A_KEY_UP | PORT_A_KEY_DOWN)) t = face ? SPR_BANK_L : SPR_BANK_R;
            else t = (face ? SPR_SHIP_L : SPR_SHIP_R) + ((tick & 2) ? SPR_SHIP_R2 - SPR_SHIP_R : 0);
            SPR(&me, t, 3);
            if (shield && (tick & 1)) spr(face ? px - 9 : px + 25, py, face ? SPR_ARC_L : SPR_ARC_R, 1);
        }
    }
    if (boss.on && !(boss.flash & 2)) {
        t = level == 2 ? SPR_GUARD_A : SPR_GUARD_B; if ((tick >> 3) & 1) t += SPR_GUARD_A2 - SPR_GUARD_A;
        spr(boss.x, boss.y, t, 4); spr(boss.x, boss.y + 16, t + 8, 4);
    }
    { Box *b = hb; for (i = hbn; i; i--, b++) spr_at(b, 0x200 | b->tile); }
    if (item.t > 40 || (item.t & 4)) spr(item.x, item.y, SPR_CAP_W + (item.kind << 2), 2);
    /* rotate drawing order so crowded lines flicker instead of losing sprites */
    if (wave_live) {                                          /* start at a different enemy each frame */
        const u8 *et = enemy_tiles[wave_kind] + ((tick >> 3) & 1); u8 r = et[0], l = et[2];
#define DRAW_E(k) if (en[k].on && !en[k].delay) spr_at(en + k, 0x200 | (en[k].vx < 0 ? l : r))
        switch (rot) {
        case 0: DRAW_E(0); DRAW_E(1); DRAW_E(2); DRAW_E(3); DRAW_E(4); break;
        case 1: DRAW_E(1); DRAW_E(2); DRAW_E(3); DRAW_E(4); DRAW_E(0); break;
        case 2: DRAW_E(2); DRAW_E(3); DRAW_E(4); DRAW_E(0); DRAW_E(1); break;
        case 3: DRAW_E(3); DRAW_E(4); DRAW_E(0); DRAW_E(1); DRAW_E(2); break;
        default: DRAW_E(4); DRAW_E(0); DRAW_E(1); DRAW_E(2); DRAW_E(3);
        }
    }
    if (spore.on) spr(spore.x, spore.y, tick & 4 ? SPR_SPORE : SPR_SPORE2, 2);
#define DRAW_S(k) if (shots_[k].life) spr_at(shots_ + k, shots_[k].vx < 0 ? 0x100 | SPR_SHOT_L : 0x100 | SPR_SHOT_R)
#define DRAW_B(k) if (eshots[k].life) spr_at(eshots + k, 0x100 | SPR_ESHOT)
#define DRAW_X(k) if (ex[k].t) draw_boom(ex + k)
    DRAW_S(0); DRAW_S(1); DRAW_S(2); DRAW_S(3); DRAW_S(4); DRAW_S(5);
    DRAW_B(0); DRAW_B(1); DRAW_B(2); DRAW_B(3); DRAW_B(4);
    DRAW_X(0); DRAW_X(1); DRAW_X(2); DRAW_X(3); DRAW_X(4); DRAW_X(5); DRAW_X(6); DRAW_X(7);
    SMS_addSprite((u8)(px >> 3) + 14, 7, SPR_MARK);          /* you are here, on the radar */
    /* 30 Hz shadow over solid hide only: last in the list, so it never steals a slot */
    if (state == ST_PLAY && (tick & 1) && !turn && py < 160 && *map_at((u8)((px + 16) >> 3), ((py + 14) >> 3) - 2)) spr(px + 8, py + 12, face ? SPR_SHADOW_L : SPR_SHADOW, 2);
}

/* fade only the hide colours: the stars keep drifting through the empty space */
void fade_step(void) {
    u8 i, c, n = (96 - timer) >> 4;
    SMS_setNextBGColoratIndex(5);
    for (i = 5; i < 16; i++) {
        c = i < 13 ? cur_pal[i] : RGB(3,2,3);
        { u8 r = c & 3, g = (c >> 2) & 3, b = (c >> 4) & 3, k = n > 2 ? n - 2 : 0;
          if (n < 2) { r = g = b = 3; }
          r = r > k ? r - k : 0; g = g > k ? g - k : 0; b = b > k ? b - k : 0; SMS_setColor(RGB(r, g, b)); }
    }
}

/* high score lives in cartridge RAM: 'L' 'V' digits checksum. Never written while the bank is in use. */
void save_hi(void) {
    u8 i, c = 0x5A; SMS_enableSRAM(); SMS_SRAM[0] = 'L'; SMS_SRAM[1] = 'V';
    for (i = 0; i < 6; i++) { SMS_SRAM[2 + i] = hiscore[i]; c += hiscore[i] + i; } SMS_SRAM[8] = c; SMS_disableSRAM();
}
void load_hi(void) {
    u8 i, c = 0x5A, ok; SMS_enableSRAM(); ok = SMS_SRAM[0] == 'L' && SMS_SRAM[1] == 'V';
    for (i = 0; i < 6; i++) { colbuf[i] = SMS_SRAM[2 + i]; if (colbuf[i] > 9) ok = 0; c += (u8)colbuf[i] + i; }
    if (SMS_SRAM[8] != c) ok = 0; SMS_disableSRAM();
    if (ok) for (i = 0; i < 6; i++) hiscore[i] = (u8)colbuf[i];
}
void check_hi(void) { if (memcmp(score, hiscore, 6) > 0) { memcpy(hiscore, score, 6); save_hi(); } }
void star_frame(void) {              /* text screens: animate stars only */
    SMS_waitForVBlank(); parallax(tick); sound(); tick++; if (timer) timer--;
}

/* The V counter jumps back once per frame: DA->D5 at 60 Hz, F2->BA at 50 Hz. */
void detect_50hz(void) {
    u8 v, last = 0; u16 n; pal50 = 0;
    for (n = 2500; n; n--) { v = SMS_getVCount(); if (v < last && v > 0x80 && last > 0xE6) { pal50 = 1; return; } last = v; }
}

void step(void) {
    player(); shots_step(); enemies(); if (!boss.on) spore_step(); hazards(); boss_step(); item_step(); shutters();
    if (gate_open && state == ST_PLAY) gate_refresh();
    if (!tick && bonus) bonus -= 3;
}

void main(void) {
    SMS_displayOff();
    SMS_useFirstHalfTilesforSprites(1); SMS_setSpriteMode(SPRITEMODE_TALL);
    SMS_VDPturnOnFeature(VDPFEATURE_LEFTCOLBLANK); SMS_setBackdropColor(0);
    hiscore[1] = 1; rng = 0x5AC3; load_hi();
    detect_50hz();
    story_intro(); title();
    for (;;) {
        keys = SMS_getKeysStatus(); pressed = SMS_getKeysPressed();
        if (SMS_queryPauseRequested()) {
            SMS_resetPauseRequest();
            if (state == ST_PLAY) { paused ^= 1; if (paused) { SMS_waitForVBlank(); PSGSilenceChannels(); } else PSGRestoreVolumes(); }
        }
        if (paused) { SMS_waitForVBlank(); continue; }
        switch (state) {
        case ST_TITLE: do_title(); break;
        case ST_INTRO: star_frame(); if (!timer || (timer < 110 && (pressed & PORT_A_KEY_1))) { timer = 0; start_level(); } break;
        case ST_PLAY:
            step(); if (pal50 && ++pal_n >= 5) { pal_n = 0; if (state == ST_PLAY) { pressed = 0; tick++; step(); } }
            draw(); end_frame(); break;
        case ST_DEAD:
            shots_step(); enemies(); if (state == ST_DEAD) hbn = 0; draw(); end_frame();
            if (!--timer) {
                if (lives) { respawn(); if (gate_open) timer = 0; }
                else { check_hi(); star_screen(); text(11, 9, "GAME  OVER"); text(9, 13, "SCORE"); digits(16, 13, score);
                       SMS_displayOn(); state = ST_OVER; timer = 240; music(MUS_OVER, 0); }
            }
            break;
        case ST_CLEAR:
            draw(); end_frame(); if (!(timer & 15)) fade_step();
            if (!--timer) {
                star_screen(); text((32 - strlen(level_name[level])) >> 1, 7, level_name[level]); text(11, 9, "IS FREE!");
                text(8, 13, "TIME BONUS"); num2(19, 13, bonus); text(21, 13, "00"); text(8, 15, "PULSE CHARGE +1"); if (diff < 2 && lives < 9) { lives++; text(8, 17, "SPARE CRAFT  +1"); }
                { u8 b = bonus; while (b >= 10) { add_score(2, 1); b -= 10; } add_score(3, b); }
                if (pulses < 9) pulses++; check_hi(); hud_dirty = 0;
                SMS_displayOn(); state = ST_TALLY; timer = 220;
            }
            break;
        case ST_TALLY: star_frame();
            if (!timer || (timer < 150 && (pressed & PORT_A_KEY_1))) { if (++level == 6) { ending(); level = 0; if (loop_no < 9) loop_no++; } intro(); } break;
        case ST_OVER: star_frame(); if (!timer || (timer < 160 && (pressed & PORT_A_KEY_1))) title(); break;
        }
    }
}

SMS_EMBED_SEGA_ROM_HEADER(9999, 1);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(2, 0, "Homebrew", "Leviadrift", "Original two-way shooter with tile-animated parallax. devkitSMS + SMSlib + PSGlib");
