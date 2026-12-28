/* VIADUCT ZERO - an original vertical road shooter for the Sega Master System.
 *
 * Parallax: the VDP has one scrolling layer. The deck uses the hardware scroll.
 * Every "void" cell shows a tile out of two small looping sets (far 32x32, mid
 * 16x32, mirrored). Those tiles' PATTERNS are rewritten each frame, shifted by
 * the distance the hardware scroll moved too far, so each layer appears to move
 * at its own speed (1/4 and 1/2). The art is stored column by column, twice in
 * a row, so "shift by n lines" is only "start reading 4*n bytes later".        */
#include "SMSlib.h"
#include "PSGlib.h"
#include "data.h"
typedef unsigned char u8; typedef signed char s8; typedef unsigned int u16;

#define COLS 24
#define MAXE 9
#define MAXS 10
#define MAXB 9
#define MAXX 5
#define SPR 256
#define TXT(c) ((u16)(FONT_T-32+(c))|TILE_USE_SPRITE_PALETTE|TILE_PRIORITY)
#define PNL(t) ((u16)(t)|TILE_USE_SPRITE_PALETTE|TILE_PRIORITY)
#define SHIELD_MAX 6
#define LEFT_X 2
#define RIGHT_X 174

enum { E_NONE, E_DRONE, E_TRIKE, E_HAUL, E_TUR, E_SWOOP, E_ITEM, E_CRATE, E_SPA, E_BOSS, E_SPB,   /* SPA / SPB: two kinds that differ in every zone */
       EV_TUN = 20, EV_TUNX, EV_CHASE, EV_CHASEX, EV_WIND, EV_WINDX };
enum { W_PULSE, W_SEEK, W_LANCE, W_REAR };
#define ART 13                     /* bank with all the common artwork */
/* positions are 8.8: the high byte is the pixel. y wraps, so 216..255 means "just above the screen" */
typedef struct { u8 type, hp, t, st; u16 x, y; int vx, vy; } Ent;
typedef struct { u8 on; u16 x, y; int vx, vy; } Bul;
typedef struct { u8 y, x; s8 v; u8 tile; } Shot;
#define HI(v) (((u8*)&(v))[1])
#define PX(n) ((u16)(n) << 8)
#define V(n)  ((int)(n) * 16)      /* speeds are written in 1/16 px */

/* ---- state (plain globals so the test scripts can see them) ---- */
u8 game_state;            /* 0 title 1 card 2 play 3 over 4 ending 5 intro 6 continue? 7 options 8 scores 9 tally */
u8 scene_n;               /* which picture of the intro / ending is up */
u8 stage, lives, shield, power, bombs, inv, dead_t, fall_t, hover, edge_t, falls, paused, clear_t;
u8 px, py, fire_t, tick, on_deck, hurt_flash, bomb_t, item_seq, loop_no, bank_now;
u16 kills, late_frames;
u8 opt_diff = 1, opt_flash = 1, conts;            /* 0 easy 1 normal 2 hard */
u8 wtype, chain, chain_t, mult, max_chain, zone_dmg, zone_falls, soft_fall; u16 zone_kills;
u16 spd_base; u8 air, skid_t, last_dir;           /* air: pixels of road left to fly over */
u8 warn_t, warn_x, warn_y, tgt_x;
u8 ev_tun, pq; const u8 *pq_src;
u8 wind_on, wind_t, chase_on, ch_x, ch_y, ch_t, ch_n;
u8 pod_hp[2], bload, cr_pend, cr_row, hit_l, hit_y;
#define MAXO 3
u8 ox[MAXO], oy[MAXO];                            /* things drifting past above the road, faster than it */
u8 digits[6], hidig[6];
u8 boss_on, boss_hp, boss_max, boss_t, boss_ph, boss_hit; int boss_x, boss_y; s8 boss_vx;
Ent ents[MAXE]; Bul ebul[MAXB];
__at(0xD6C0) Shot shot[MAXS];          /* aligned: the assembly below only steps the low byte */
u8 xx[MAXX], xy[MAXX], xt[MAXX];

/* scrolling */
u8 sy, dy, dlow, spd_acc, offF, offM, row_dirty, row_addr_row, trow;
u16 spd, accF, accM, row_n, n_in_stage;
u8 map[28][COLS];                 /* RAM copy of the deck cells: 0 = void */
u16 voidw[4][COLS];               /* name table words for void cells, per row & 3 */
u16 rowbuf[COLS];
u8 farb[1024], midb[512];         /* parallax art, every column stored twice */
const u8 *rows_p; const u16 *ids_p; const u8 *wave_p; u16 wave_row;
volatile u8 isr_n;

/* sprites: own table, same layout as the VDP's */
__at(0xD700) u8 satX[128]; __at(0xD780) u8 satY[64]; u8 spn, eb_t, hb_w;

/* hud */
u8 hud_i, hud_dirty; u8 h_sh, h_rd, h_lv, h_pw, h_bm, h_co, h_sp, h_ch, h_wt, h_wi;
#define HD_SCORE 1

u16 rng = 0xACE1;
u8 rnd(void) { rng ^= rng << 7; rng ^= rng >> 9; rng ^= rng << 8; return (u8)rng; }

u8 mus_bank = 5;
void isr(void) {                  /* music runs from the line interrupt, mid-screen */
    u8 b = SMS_getROMBank();
    SMS_mapROMBank(mus_bank); PSGFrame(); SMS_mapROMBank(5); PSGSFXFrame(); SMS_mapROMBank(b);
    isr_n++;
}
void bank(u8 b) { bank_now = b; SMS_mapROMBank(b); }
void music(const void *s, u8 b, u8 loop) { PSGStop(); mus_bank = b; if (loop) PSGPlay((void*)s); else PSGPlayNoRepeat((void*)s); }
#define MUSIC(s) music(s, B_##s, 1)
u8 shot_n;
#define SFX2(s) PSGSFXPlay((void*)(s), SFX_CHANNEL2)
#define SFX3(s) PSGSFXPlay((void*)(s), SFX_CHANNEL3)
#define SFXB(s) PSGSFXPlay((void*)(s), SFX_CHANNELS2AND3)
u8 sfx_pri;                       /* small shots never cut off something important */
void shot_sfx(void) { if ((++shot_n & 1) && PSGSFXGetStatus() == PSG_STOPPED) SFX2(sfx_shot); }
/* Starting a stream reads its first bytes only inside the ISR, so no bank juggling here. */

/* ================= sprites ================= */
void spr16(u8 x, u8 y, u8 t) __naked __sdcccall(1) {   /* 16x16 = two 8x16 sprites */
    x; y; t;
__asm
    ld h,a
    pop de
    dec sp          ; one byte below the argument, so SP never passes the data of the caller:
    pop bc          ; an interrupt here must not be able to overwrite it
    ld c,b
    push de
    ld a,(_spn)
    cp a,#63
    ret nc
    ld b,a
    or a,#0x80
    ld e,a
    ld d,#0xD7
    ld a,l
    dec a
    ld (de),a
    inc e
    ld (de),a
    ld a,b
    add a,a
    ld e,a
    ld a,h
    ld (de),a
    inc e
    ld a,c
    ld (de),a
    inc e
    ld a,h
    add a,#8
    ld (de),a
    inc e
    ld a,c
    add a,#2
    ld (de),a
    ld a,b
    add a,#2
    ld (_spn),a
    ret
__endasm;
}
void draw_shots(void) __naked {
__asm
    ld a,(_spn)
    ld c,a
    ld d,#0xD7
    ld hl,#_shot
    ld b,#10
00001$:
    ld a,(hl)
    or a,a
    jr z,00002$
    ld a,c
    cp a,#64
    jr nc,00003$
    or a,#0x80
    ld e,a
    ld a,(hl)
    dec a
    ld (de),a
    ld a,c
    add a,a
    ld e,a
    inc l
    ld a,(hl)
    ld (de),a
    inc e
    inc l
    inc l
    ld a,(hl)
    ld (de),a
    inc c
    inc l
    djnz 00001$
    jr 00003$
00002$:
    ld a,l
    add a,#4
    ld l,a
    djnz 00001$
00003$:
    ld a,c
    ld (_spn),a
    ret
__endasm;
}
void draw_ebul(void) __naked {
__asm
    ld a,(_spn)
    ld c,a
    ld d,#0xD7
    ld hl,#_ebul
    ld b,#9
00001$:
    push hl
    ld a,(hl)
    or a,a
    jr z,00002$
    inc hl
    inc hl
    push hl
    ld a,c
    add a,a
    ld e,a
    ld a,(hl)
    ld (de),a
    inc e
    ld a,(_eb_t)
    ld (de),a
    pop hl
    inc hl
    inc hl
    ld a,c
    or a,#0x80
    ld e,a
    ld a,(hl)
    dec a
    ld (de),a
    inc c
00002$:
    pop hl
    ld a,l
    add a,#9
    ld l,a
    jr nc,00003$
    inc h
00003$:
    djnz 00001$
    ld a,c
    ld (_spn),a
    ret
__endasm;
}
/* first shot with (u8)(y-ey) < h and (u8)(x-ex) < hb_w is removed; returns 1 if there was one */
u8 hit_find(u16 eyx, u8 *dummy_h) __naked __sdcccall(1) {   /* HL = ey:ex, E = h */
    eyx; dummy_h;
__asm
    ld c,h
    ld d,e
    ld e,l
    ld hl,#_shot
    ld b,#10
00001$:
    ld a,(hl)
    or a,a
    jr z,00002$
    sub a,c
    cp a,d
    jr nc,00002$
    inc l
    ld a,(hl)
    dec l
    sub a,e
    push hl
    ld hl,#_hb_w
    cp a,(hl)
    pop hl
    jr c,00003$
00002$:
    ld a,l
    add a,#4
    ld l,a
    djnz 00001$
    xor a,a
    ret
00003$:
    ld a,(hl)
    ld (_hit_y),a
    ld a,l
    ld (_hit_l),a
    ld (hl),#0
    ld a,#1
    ret
__endasm;
}
#define FIND(ex,ey,h) hit_find(((u16)(u8)(ey) << 8) | (u8)(ex), (u8*)(u16)(h))
void sat_copy(void) {             /* copy only the used part, VBlank is short */
    if (spn < 32) { UNSAFE_SMS_VRAMmemcpy32(0x7F00, satY); UNSAFE_SMS_VRAMmemcpy64(0x7F80, satX); }
    else if (spn < 48) { UNSAFE_SMS_VRAMmemcpy64(0x7F00, satY); UNSAFE_SMS_VRAMmemcpy96(0x7F80, satX); }
    else { UNSAFE_SMS_VRAMmemcpy64(0x7F00, satY); UNSAFE_SMS_VRAMmemcpy128(0x7F80, satX); }
}

/* ================= text ================= */
void text(u8 x, u8 y, const char *s) { SMS_setNextTileatXY(x, y); while (*s) { SMS_setTile(TXT(*s)); s++; } }
void digs(u8 x, u8 y, const u8 *d) { u8 i; SMS_setNextTileatXY(x, y); for (i = 0; i < 6; i++) SMS_setTile(TXT('0' + d[i])); }
void clear_screen(void) { u16 i; SMS_setNextTileatXY(0, 0); for (i = 0; i < 32*28; i++) SMS_setTile(TXT(' ')); }
void screen_off(void) {
    SMS_waitForVBlank(); SMS_displayOff();
    spn = 0; satY[0] = 0xD0; sat_copy(); SMS_setBGScrollY(0); sy = 0;
    SMS_VDPturnOffFeature(VDPFEATURE_LOCKVSCROLL);
}
void add_score(u8 tens, u8 pos) { /* add `tens` at decimal digit pos (5 = units) */
    u8 p = pos;
    digits[p] += tens;
    for (; p; p--) while (digits[p] > 9) { digits[p] -= 10; digits[p-1]++; }
    if (digits[0] > 9) digits[0] = 9;
    hud_dirty |= HD_SCORE;
}

void add_kill(u8 tens, u8 pos) {  /* chained kills multiply the score */
    if (chain < 99) chain++; chain_t = 110; if (chain > max_chain) max_chain = chain;
    mult = (chain >= 20) ? 5 : (chain >= 13) ? 4 : (chain >= 8) ? 3 : (chain >= 4) ? 2 : 1;
    kills++; zone_kills++; add_score(tens * mult, pos);
}

/* ================= parallax ================= */
void load_layers(u8 z) {          /* copy a zone's looping art to RAM, each column doubled */
    u8 c, i; const u8 *s = far_gfx + ((u16)z << 9); u8 *d = farb; bank(ART);
    for (c = 0; c < 4; c++) { for (i = 0; i < 128; i++) { d[i] = s[i]; d[i+128] = s[i]; } s += 128; d += 256; }
    s = mid_gfx + ((u16)z << 8); d = midb;
    for (c = 0; c < 2; c++) { for (i = 0; i < 128; i++) { d[i] = s[i]; d[i+128] = s[i]; } s += 128; d += 256; }
}
void push_far(void) {             /* 512 bytes, inside VBlank */
    const u8 *p = farb + ((u16)offF << 2);
    UNSAFE_SMS_VRAMmemcpy128(0x4000 + FAR_T*32,       p);
    UNSAFE_SMS_VRAMmemcpy128(0x4000 + FAR_T*32 + 128, p + 256);
    UNSAFE_SMS_VRAMmemcpy128(0x4000 + FAR_T*32 + 256, p + 512);
    UNSAFE_SMS_VRAMmemcpy128(0x4000 + FAR_T*32 + 384, p + 768);
}
void push_mid(void) {             /* 256 bytes: fast while VBlank lasts, otherwise paced (safe with the beam drawing) */
    const u8 *p = midb + ((u16)offM << 2); u8 v = SMS_getVCount();
    if (v >= 0xC0 && v < 0xF2) UNSAFE_SMS_VRAMmemcpy128(0x4000 + MID_T*32, p); else SMS_VRAMmemcpy(0x4000 + MID_T*32, p, 128);
    p += 256; v = SMS_getVCount();
    if (v >= 0xC0 && v < 0xF2) UNSAFE_SMS_VRAMmemcpy128(0x4000 + MID_T*32 + 128, p); else SMS_VRAMmemcpy(0x4000 + MID_T*32 + 128, p, 128);
}
const u8 mid_col[4] = { 10, 10, 10, 10 };
const u8 far_ph[4] = { 2, 0, 0, 0 };
void make_void(u8 z) {
    u8 r, c, g, rr; u16 w;
    for (r = 0; r < 4; r++) for (c = 0; c < COLS; c++) {
        g = c - mid_col[z];
        if (g < 4) { w = (g < 2) ? MID_T + (g << 2) + r : (MID_T + ((3 - g) << 2) + r) | TILE_FLIPPED_X; }
        else { g = c & 7; rr = (r + ((c & 8) ? far_ph[z] : 0)) & 3;
               w = (g < 4) ? FAR_T + (g << 2) + rr : (FAR_T + ((7 - g) << 2) + rr) | TILE_FLIPPED_X; }
        voidw[r][c] = w;
    }
}

/* ================= deck streaming ================= */
const u8 *br_s; u8 *br_m; const u16 *br_v;
void row_asm(void) __naked {      /* copy 24 cells to the RAM map; 0 cells take the parallax tile for that place */
__asm
    ld hl,(_br_s)
    ld de,(_br_m)
    ld bc,#24
    ldir
    ld de,(_br_m)
    ld hl,(_br_v)
    ld bc,#_rowbuf
00001$:
    ld a,(de)
    inc de
    or a,a
    jr z,00002$
    ld (bc),a
    inc bc
    xor a,a
    ld (bc),a
    inc bc
    inc hl
    inc hl
    jr 00003$
00002$:
    ld a,(hl)
    ld (bc),a
    inc hl
    inc bc
    ld a,(hl)
    ld (bc),a
    inc hl
    inc bc
00003$:
    ld a,c
    cp a,#<(_rowbuf + 48)
    jr nz,00001$
    ret
__endasm;
}
#define WL (H_WALL)
#define WR (H_WALL + 1)
const u16 tunv[COLS] = { WL,WL,WL,WL,WR,WL,WL,WL,WL,WL,WL,WL,WL,WL,WL,WL,WL,WL,WL,WR,WL,WL,WL,WL };
void build_row(u8 r) {            /* next stage row -> RAM map row r and the name table buffer */
    u16 id;
    bank((stage < 2) ? 3 + stage : 12 + stage);
    id = ids_p[n_in_stage]; id <<= 3;
    br_s = rows_p + id + (id << 1); br_m = map[r]; br_v = ev_tun ? tunv : voidw[r & 3];
    row_asm();
    n_in_stage++; row_n++;
    if (n_in_stage >= stage_len[stage] + 16) n_in_stage = stage_len[stage];   /* endless deck for the boss */
}
#define IS_CRU(v) ((u8)((v) - H_CRU) < 2)
#define IS_BAR(v) ((u8)((v) - H_BAR) < 3)
void crumble(void) {              /* cracked road drops away once it reaches the middle of the screen */
    u8 c; u8 *p = map[cr_row];
    cr_pend = 0; if (!IS_CRU(p[15])) return;
    for (c = 10; c < 21; c++) if (IS_CRU(p[c])) p[c] = 0;
    br_s = br_m = p; br_v = voidw[cr_row & 3]; row_asm(); row_addr_row = cr_row; row_dirty = 1;
    if (cr_row & 1) SFX3(sfx_crack);
}

/* ================= entities ================= */
void boom(u8 x, u8 y) { u8 i; for (i = 0; i < MAXX; i++) if (!xt[i]) { xx[i] = x; xy[i] = y; xt[i] = 16; return; } }
Ent *new_ent(void) { u8 i; Ent *e = ents; for (i = MAXE; i; i--, e++) if (!e->type) return e; return 0; }
void zone_music(void) { if (stage == 0) MUSIC(mus_z1); else if (stage == 1) MUSIC(mus_z2); else if (stage == 2) MUSIC(mus_z3); else MUSIC(mus_z4); }
void warn(u8 x, u8 y) { if (!warn_t) SFX2(sfx_warn); warn_t = 3; warn_x = x; warn_y = y; }
void spawn(u8 type, u8 x) {
    Ent *e;
    if (type >= EV_TUN) {
        switch (type) {
        case EV_TUN: ev_tun = 1; pq = 0; pq_src = pal_tun + (stage << 4); break;
        case EV_TUNX: ev_tun = 0; pq = 0; pq_src = pal_bg + (stage << 4); break;
        case EV_CHASE: chase_on = 1; ch_x = 80; ch_y = 191; ch_t = 0; SFX2(sfx_alert); MUSIC(mus_boss); break;
        case EV_CHASEX: chase_on = 2; zone_music(); add_score(2, 2); break;
        case EV_WIND: wind_on = 1; wind_t = 0; break;
        default: wind_on = 0;
        }
        return;
    }
    if (type == E_BOSS) {
        boss_on = 1; boss_x = 80 << 4; boss_y = -(60 << 4); boss_t = 0; boss_ph = 0; boss_vx = 14; bload = 4; chase_on = 0; wind_on = 0;
        boss_max = 84 + stage * 18; if (opt_diff == 0) boss_max -= 24; if (opt_diff == 2) boss_max += 40; if (loop_no) boss_max += 30;
        boss_hp = boss_max; pod_hp[0] = pod_hp[1] = 12 + (stage << 2); SFX2(sfx_alert);
        MUSIC(mus_boss); return;
    }
    e = new_ent(); if (!e) return;
    e->type = type; e->x = PX(x); e->y = PX(240); e->t = 0; e->st = 0; e->vx = 0; e->vy = 0; e->hp = 1;
    switch (type) {
    case E_DRONE: e->vy = V(22 + stage * 2); break;
    case E_TRIKE: e->hp = 3; break;
    case E_HAUL:  e->hp = 12 + stage * 2; e->y = PX(224); break;
    case E_TUR:   e->hp = 4; e->y = PX((u8)(240 + ((u8)(0 - sy) & 7))); break;
    case E_CRATE: e->hp = 2; e->y = PX((u8)(240 + ((u8)(0 - sy) & 7))); break;
    case E_SWOOP: e->vy = V(34); e->vx = (x < 88) ? 1 : -1; break;
    case E_SPA:
        if (stage == 0) { e->hp = 4; e->vy = V(20); } else if (stage == 1) { e->hp = 4; e->y = PX((u8)(240 + ((u8)(0 - sy) & 7))); }
        else if (stage == 2) { e->hp = 3; } else { e->hp = 7; e->vy = V(26); e->vx = (x < 88) ? V(20) : V(-20); } break;
    case E_SPB:
        if (stage == 0) { e->hp = 2; e->y = PX(170); } else if (stage == 1) { e->hp = 3; e->vy = V(14); }
        else if (stage == 2) { e->hp = 4; e->y = PX((u8)(240 + ((u8)(0 - sy) & 7))); } else { e->hp = 5; e->vy = V(12); } break;
    }
}
void shoot_dir(u8 x, u8 y, u8 d) {
    u8 i; Bul *b = ebul; if (y >= 186) return;
    if (!opt_diff && (rnd() & 1)) return;           /* easy: half of the shots never come */
    for (i = MAXB; i; i--, b++) if (!b->on) { b->x = PX(x); b->y = PX(y); b->vx = V(dir_x[d & 15]); b->vy = V(dir_y[d & 15]);
        if (opt_diff == 0) { b->vx -= b->vx >> 2; b->vy -= b->vy >> 2; } else if (opt_diff == 2) { b->vx += b->vx >> 2; b->vy += b->vy >> 2; }
        b->on = 1; return; }
}
void shoot_at(u8 x, u8 y) {       /* aimed bullet, 16 directions, no division */
    u8 d, q; int ax, ay;
    ax = (int)px + 4 - x; ay = (int)py + 8 - y; q = 0;
    if (ax < 0) { q = 1; ax = -ax; } if (ay < 0) { q |= 2; ay = -ay; }
    if (ax > (ay << 2)) d = 4; else if (ax > ay + (ay >> 1)) d = 3; else if (ax + (ax >> 1) > ay) d = 2; else if ((ax << 2) > ay) d = 1; else d = 0;
    if (q & 2) d = 8 - d; if (q & 1) d = (16 - d) & 15;
    shoot_dir(x, y, d);
}
const u8 item_order[8] = { 0, 4, 0, 5, 4, 0, 6, 5 };   /* 0 = weapon: its letter keeps changing, take the one you want */
void drop_item(u16 x, u16 y) {
    Ent *e = new_ent(); if (!e) return;
    e->type = E_ITEM; e->x = x; e->y = y; e->vx = 0; e->vy = V(12); e->t = 0; e->hp = 1;
    e->st = item_order[item_seq & 7]; item_seq++;
}
u8 drone_kills;
void kill_ent(Ent *e) {
    u8 t = e->type, x = HI(e->x), y = HI(e->y);
    if (y > 191) y = 0;
    boom(x, y); SFX3(sfx_expl);
    e->type = E_NONE;
    switch (t) {
    case E_HAUL: boom(x, y + 14); add_kill(5, 3); drop_item(e->x, e->y + PX(8)); break;
    case E_CRATE: add_score(1, 3); drop_item(e->x, e->y); break;
    case E_TUR: add_kill(2, 3); break;
    case E_TRIKE: add_kill(15, 4); break;
    case E_SPA: case E_SPB: add_kill(3, 3); if (t == E_SPA && stage == 2) { shoot_dir(x + 4, y + 6, 14); shoot_dir(x + 4, y + 6, 2); } break;
    default: add_kill(5, 4); if (++drone_kills == 12) { drone_kills = 0; drop_item(e->x, e->y); }
    }
}
const u8 inv_t[3] = { 100, 75, 55 };
#ifdef AUTOPILOT
u8 why, whys[24];                 /* test builds count what does the damage */
#define WHY(n) why = n
#else
#define WHY(n)
#endif
void hurt(void) {
    if (inv || dead_t || clear_t) return;
#ifdef AUTOPILOT
    whys[why]++;
#endif
    inv = inv_t[opt_diff]; hurt_flash = 6; zone_dmg++; chain = 0; mult = 1;
    if (shield) shield--;
    if (!shield) { dead_t = 90; soft_fall = 0; boom(px, py); boom(px, py + 14); SFXB(sfx_bomb); }
    else SFXB(sfx_hurt);
}
void use_bomb(void) {
    u8 i; Ent *e = ents;
    if (!bombs || bomb_t) return;
    bombs--; bomb_t = 32; SFXB(sfx_bomb);
    for (i = 0; i < MAXB; i++) ebul[i].on = 0;
    for (i = MAXE; i; i--, e++) if (e->type && e->type != E_ITEM && e->type != E_CRATE && (u8)(HI(e->y) + 10) < 202) {
        if (e->hp > 12) e->hp -= 12; else kill_ent(e); }
    if (boss_on == 1 && boss_y > 0) { boss_hp = (boss_hp > 14) ? boss_hp - 14 : 1; for (i = 0; i < 2; i++) pod_hp[i] = (pod_hp[i] > 8) ? pod_hp[i] - 8 : pod_hp[i] ? 1 : 0; }
}

u8 fired;
void add_shot(u8 x, s8 v, u8 t) {
    u8 i; Shot *s = shot; for (i = MAXS; i; i--, s++) if (!s->y) { s->x = x; s->y = py - 6; s->v = v; s->tile = t; return; }
}
/* deck cell under a screen position: map row = (y + scroll) mod 224 */
u8 deck_at(u8 x, u8 y) __naked __sdcccall(1) {   /* A = x, L = y */
    x; y;
__asm
    ld c,a
    ld a,(_sy)
    add a,l
    jr nc,00001$
    add a,#32
    jr 00002$
00001$:
    cp a,#224
    jr c,00002$
    sub a,#224
00002$:
    and a,#0xF8
    ld l,a
    ld h,#0
    ld e,l
    ld d,h
    add hl,hl
    add hl,de
    ld a,c
    rrca
    rrca
    rrca
    and a,#31
    ld e,a
    add hl,de
    ld de,#_map
    add hl,de
    ld a,(hl)
    ret
__endasm;
}
void fall(void) {
    u8 cost = 2 + opt_diff;       /* easy and normal: a fall costs shield while there is enough of it. hard: always the rig */
    fall_t = 40; dead_t = 90; falls++; zone_falls++; chain = 0; mult = 1; SFX2(sfx_fall);
    if (opt_diff < 2 && shield > cost) { shield -= cost; soft_fall = 1; dead_t = 56; } else { shield = 0; soft_fall = 0; }
}
#ifdef AUTOPILOT                  /* test builds only: drives by looking at the road ahead, never cheats */
u8 ap_off, ap_c, ap_best, ap_new, ap_x;
const u8 * const line_t[4] = { line0, line1, line2, line3 };
u8 ap_ok(u8 x) { u8 v = deck_at(x, py + 6); return v && !IS_BAR(v) && !IS_CRU(v); }
u8 ap_danger(u8 x) {              /* how bad is it to be at x soon */
    u8 i, y, s = 0; Ent *e = ents; Bul *q = ebul;
    if (tick & 1) { for (i = MAXB; i; i--, q++) if (q->on) { y = py + 16 - HI(q->y); if (y < 64 && (u8)(HI(q->x) + 14 - x) < 32) s += (y < 36) ? 6 : 3; } }
    else for (i = MAXE; i; i--, e++) if (e->type && e->type != E_ITEM && e->type != E_CRATE) { y = py + 24 - HI(e->y); if (y < 80 && (u8)(HI(e->x) + 20 - x) < 40) s += 5; }
    return s;
}
u16 autopilot(void) {
    static u8 bad[3]; u8 i, x; u16 k = PORT_A_KEY_1, r = n_in_stage - 3 - ((u8)(py - 14) >> 3);
    bank((stage < 2) ? 3 + stage : 12 + stage);
    x = (r < stage_len[stage]) ? line_t[stage][r] : 88;
    if (boss_on == 1) x = (u8)(boss_x >> 4) + 8;
    i = tick & 7;                 /* three lanes, bullets and machines on alternate ticks */
    if (i < 6) { u8 l = i >> 1, d = ap_danger(ap_x + ((l == 0) ? 0 : (l == 1) ? 18 : -18)); if (i & 1) bad[l] += d; else bad[l] = d; }
    else if (i == 7) {
        for (i = 1; i < 3; i++) if (!ap_ok(ap_x + ((i == 1) ? 18 : -18)) || !ap_ok(ap_x + ((i == 1) ? 32 : -18))) bad[i] = 200;
        ap_off = 0; if (bad[0] > 2) { if (bad[1] < bad[0] && bad[1] <= bad[2]) ap_off = 18; else if (bad[2] < bad[0]) ap_off = -18; }
    }
    ap_x = x; x += ap_off; if (x > 200) x = 4; if (x > 172) x = 172;
    if (px + 1 < x) k |= PORT_A_KEY_RIGHT; else if (px > x + 1) k |= PORT_A_KEY_LEFT;
    x = chase_on ? 84 : boss_on ? 146 : 126;
    if (py > x + 2) k |= PORT_A_KEY_UP; else if (py + 2 < x) k |= PORT_A_KEY_DOWN;
    return k;
}
#endif
void fire(void) {
    u8 l = px, r = px + 8, m = px + 4;
    fire_t = 7;
    switch (wtype) {
    case W_PULSE:
        if (power == 0) add_shot(m, 0, S_SHOT);
        else { add_shot(l, 0, S_SHOT); add_shot(r, 0, S_SHOT); if (power > 1 && (tick & 8)) { add_shot(l, -2, S_SPREAD); add_shot(r, 2, S_SPREAD); } } break;
    case W_SEEK:                  /* seekers steer by themselves but hit no harder */
        if (power == 2 || !(tick & 8)) add_shot(m, 0, S_SHOT);
        if (tick & 8) { add_shot(l, -1, S_SEEK); if (power) add_shot(r, 1, S_SEEK); } break;
    case W_LANCE:                 /* slow, goes through everything */
        fire_t = (power == 2) ? 9 : 12; if (power) { add_shot(l, 0, S_LANCE); add_shot(r, 0, S_LANCE); } else add_shot(m, 0, S_LANCE); break;
    default:                      /* covers your back */
        if (power) { add_shot(l, 0, S_SHOT); add_shot(r, 0, S_SHOT); } else add_shot(m, 0, S_SHOT);
        if (py < 150 && (power == 2 || (tick & 8))) { add_shot(m, 0, S_REAR); if (power == 2) { add_shot(l, -3, S_SPREAD); add_shot(r, 3, S_SPREAD); } }
    }
    shot_sfx();
}
void step_left(void)  { if (px > LEFT_X + 1  && (air || !on_deck || deck_at(px, py + 14))) px--; }
void step_right(void) { if (px < RIGHT_X - 1 && (air || !on_deck || deck_at(px + 15, py + 14))) px++; }
void player(u16 k) {
    u8 v; u16 want;
    if (dead_t) { if (fall_t) { if (!--fall_t) { boom(px, py + 8); SFX3(sfx_expl); } } else if (!soft_fall && dead_t == 60) boom(px + 4, py + 6); return; }
    on_deck = deck_at(px + 8, py + 14);
    /* rails: the rig cannot be steered over an edge, only back towards the road */
    if (skid_t) { skid_t--; if (last_dir) { step_right(); step_right(); } else { step_left(); step_left(); } }     /* oil: keeps sliding the way it was going */
    else {
        if (k & PORT_A_KEY_LEFT)  { step_left(); step_left(); last_dir = 0; }
        if (k & PORT_A_KEY_RIGHT) { step_right(); step_right(); last_dir = 1; }
    }
    if ((k & PORT_A_KEY_UP)   && py > 40  && (air || !on_deck || deck_at(px + 8, py + 12))) py -= 2;
    if ((k & PORT_A_KEY_DOWN) && py < 158 && (air || !on_deck || deck_at(px + 8, py + 16))) py += 2;
    /* where the rig sits is the throttle: near the top it races, near the bottom it brakes */
    want = spd_base + (110 - (int)py) * 3; if (spd < want) spd += 6; else if (spd > want + 6) spd -= 6;
    if (hover) hover--;
    if (air) { if (air > dy) air -= dy; else { air = 0; edge_t = 0; SFX3(sfx_hit); } }
    else {
        on_deck = v = deck_at(px + 8, py + 10);
        if (v >= HAZ_T) {
            if ((u8)(v - H_RAMP) < 2) { air = 140; SFX2(sfx_jump); }
            else if (v < H_BAR && !skid_t && !inv) { skid_t = 22; SFXB(sfx_skid); }
        }
        if (!inv && (IS_BAR(deck_at(px + 3, py + 7)) || IS_BAR(deck_at(px + 12, py + 7)))) { WHY(20); hurt(); }
        if (!v) on_deck = deck_at(px + 8, py + 14);
        if (on_deck || hover || clear_t || air) edge_t = 0;
        else if (++edge_t > 9) { fall(); return; }      /* the road went another way */
    }
    if (wind_on) {
        wind_t++; if ((wind_t & 127) > 40 && (tick & 1)) { if (wind_t & 128) step_left(); else step_right(); }
    }
    if (fire_t) fire_t--;
    if ((k & PORT_A_KEY_1) && !fire_t) fire();
}
#define HIT_SHOT ((Shot*)(0xD600 | hit_l))
void shots(void) {
    u8 i, y, x, t; Ent *e; Shot *s = shot;
    for (i = MAXS; i; i--, s++) { y = s->y; if (y) {
        t = s->tile;
        if (t == S_REAR) { y += 7; if (y > 184) y = 0; }
        else if (y < 9) y = 0;
        else {
            y -= 7;
            if (t == S_SEEK && tgt_x) { x = s->x; s->v = (x + 3 < tgt_x) ? 4 : (x > tgt_x + 3) ? -4 : 0; }
            if (s->v) { s->x += s->v; if (s->x > 186) y = 0; }
        }
        s->y = y; } }
    if (boss_on == 1 && boss_y > 0) {
        x = (u8)(boss_x >> 4); y = (u8)(boss_y >> 4);
        hb_w = 12;
        for (i = 0; i < 2; i++) if (pod_hp[i] && FIND(i ? x + 30 : x - 12, y + 6, 22)) {
            boss_hit = 2; if (!--pod_hp[i]) { boom(i ? x + 28 : x - 12, y + 8); SFX3(sfx_expl); add_kill(10, 3); } else SFX3(sfx_hit); }
        hb_w = 34;
        if (FIND(x - 5, y, 28)) {
            t = 1; if (HIT_SHOT->tile == S_LANCE) { HIT_SHOT->y = hit_y; t = !(tick & 3); }
            if (t) { boss_hit = 2; if (boss_hp) boss_hp--; }
        }
    }
    /* half of the enemies each frame: a shot moves 7px and boxes are 16+ tall, so none is skipped */
    hb_w = 20; e = ents; i = MAXE; if (tick & 1) { e++; i--; }
    for (;;) {
        t = e->type;
        if (t && t != E_ITEM) { y = HI(e->y);
            if (y < 192 && FIND(HI(e->x) - 6, y - 10, (t == E_HAUL) ? 40 : 26)) {
                if (HIT_SHOT->tile == S_LANCE) HIT_SHOT->y = hit_y;
                if (t >= E_SPA && e->st == 0 && ((t == E_SPA) ? stage == 1 : (stage == 0 || stage == 3))) { SFX3(sfx_hit); }   /* buried, still coming, or shut tight */
                else if (!--e->hp) kill_ent(e); else SFX3(sfx_hit); } }
        if (i < 3) break; i -= 2; e += 2;
    }
}
void ent_move(Ent *e) __sdcccall(1);
void special(Ent *e, u8 a, u8 n, u8 x, u8 y) {      /* the two kinds that belong to each zone */
    switch ((stage << 1) + (a ? 0 : 1)) {
    case 0:                       /* lamp warden: stops, charges, fires a fan, leaves */
        if (y >= 40 && y < 192 && !e->st) { e->st = 1; e->t = 0; e->vy = 0; }
        else if (e->st == 1) { if (n > 24 && n < 48) warn(x + 4, y + 16); if (n == 50) { shoot_dir(x + 4, y + 12, 14); shoot_dir(x + 4, y + 12, 0); shoot_dir(x + 4, y + 12, 2); } if (n == 80) { e->vy = V(-26); e->st = 2; } }
        break;
    case 1:                       /* scooter: overtakes from behind after a warning */
        if (!e->st) { warn(x + 4, 172); if (n == 44) { e->st = 1; e->y = PX(188); e->vy = V(-34); } } break;
    case 2:                       /* burrower: hides in the road */
        HI(e->y) += dy; if (!e->st && y > 44 && y < 192) { e->st = 1; e->t = 0; } if (e->st && n == 26 && y < 150) { shoot_dir(x + 4, y + 4, 2); shoot_dir(x + 4, y + 4, 14); shoot_dir(x + 4, y + 4, 4); shoot_dir(x + 4, y + 4, 12); } break;
    case 3:                       /* sail: wide slow curves, drops as it goes */
        e->vx = sin_w[n & 63] + (sin_w[n & 63] >> 1); if ((n & 31) == 20 && y < 120) shoot_dir(x + 4, y + 10, 0); break;
    case 4:                       /* bell: swims in pulses */
        e->vy = (n & 32) ? V(8) : V(34); e->vx = (x < px) ? V(5) : V(-5); break;
    case 5:                       /* harpooner: clings to the side, fires straight across */
        HI(e->y) += dy; e->st = ((u8)(y + 40 - py) < 60); if (e->st && (n & 31) == 16) shoot_dir((x < 88) ? 14 : 162, y + 6, (x < 88) ? 4 : 12); break;
    case 6:                       /* slag ball: rolls and bounces off the rails */
        if (y < 192 && !deck_at((e->vx < 0) ? x : x + 15, y + 8)) { e->vx = -e->vx; e->x += e->vx; } break;
    default:                      /* smith: only hurt while its doors are open */
        e->st = (n & 64) ? 1 : 0; e->vx = e->st ? 0 : sin_w[n & 63] >> 1;
        if ((n & 63) == 20 && e->st && y < 140) { shoot_at(x + 4, y + 12); shoot_dir(x + 4, y + 12, 0); }
    }
}
void enemies(void) {
    u8 i, t, x, y, n, tg = 0; Ent *e = ents;
    for (i = MAXE; i; i--, e++) {
        t = e->type; if (!t) continue;
        n = ++e->t; x = HI(e->x); y = HI(e->y);
        switch (t) {
        case E_DRONE: e->vx = sin_w[(n + n) & 63]; if (stage && n == 40) shoot_at(x + 4, y + 8); break;
        case E_TRIKE:
            e->vy = (int)(spd - 128);
            if (!(n & 7)) { if (x < px) { if (e->vx < V(14)) e->vx += V(3); } else if (e->vx > V(-14)) e->vx -= V(3); }
            if (y < 192 && !deck_at((e->vx < 0) ? x : x + 15, y + 8)) e->vx = 0;    /* trikes keep to the road too */
            if ((n & 63) == 40 && y < 112) shoot_dir(x + 4, y + 10, 0);
            break;
        case E_HAUL: e->vy = (int)(spd - 96); if ((n & 63) == 48 && y < 160) { shoot_dir(x, y + 25, 15); shoot_dir(x + 8, y + 25, 1); } break;
        case E_ITEM: e->vx = (x + 2 < px) ? V(14) : (x > px + 2) ? V(-14) : 0; break;   /* drifts over to the rig */
        case E_CRATE: HI(e->y) += dy; break;
        case E_TUR: HI(e->y) += dy; if ((n & 63) == 32 && y < 110) shoot_at(x + 4, y + 4); break;
        case E_SWOOP: if (n > 12 && !(n & 1)) { if (e->st == 0) e->st = (e->vx > 0) ? 1 : 2;
                if (e->st == 1) { if (e->vx < V(34)) e->vx += V(2); } else if (e->vx > V(-34)) e->vx -= V(2); }
            if (stage > 1 && n == 30) shoot_at(x + 4, y + 8); break;
        default: special(e, t == E_SPA, n, x, y);
        }
        ent_move(e); x = HI(e->x); y = HI(e->y);
        if ((u8)(y - 192) < 24 || (u8)(x - 188) < 60) { e->type = E_NONE; continue; }
        if (y >= 192) continue;
        if (y < py && t != E_ITEM && t != E_CRATE) tg = x + 4;
        if (dead_t) continue;
        x += 11 - px; if (x >= 24) continue; y += 13 - py;
        if (t == E_ITEM) {
            if (y < 34) {
                e->type = E_NONE; SFX2(sfx_pick); add_score(1, 3);
                switch (e->st) {
                case 0: t = (n >> 5) & 3; if (t == wtype) { if (power < 2) power++; else add_score(5, 3); } else { wtype = t; if (!power) power = 1; } break;
                case 4: shield += 2; if (shield > SHIELD_MAX) shield = SHIELD_MAX; break;
                case 5: if (bombs < 5) bombs++; break;
                default: if (lives < 6) lives++;
                }
            }
        } else if (t == E_CRATE) { if (y < 32 && !air) kill_ent(e); }
        else if (!inv && !air && (u8)(x - 3) < 17) {
            if (t >= E_SPA && !e->st && ((t == E_SPA) ? stage == 1 : stage == 0)) continue;
            if (t == E_HAUL) y += 14; if ((u8)(y - 4) < ((t == E_HAUL) ? 40 : 25)) { WHY(t); hurt(); if (t != E_HAUL) kill_ent(e); } }
    }
    tgt_x = (boss_on == 1) ? (u8)(boss_x >> 4) + 12 : tg;
}
void chase(void) {                /* the Thresher: stay ahead of it, and out of its lane when it lunges */
    u8 x, t = ++ch_t;
    if (chase_on == 2) { if (ch_y < 191) ch_y++; else chase_on = 0; }
    else if (t < 100) { if (ch_y > 172) ch_y--; else if (ch_y < 172) ch_y++; if (tick & 1) { if (ch_x + 8 < px) ch_x++; else if (ch_x + 8 > px && ch_x > 2) ch_x--; } }
    else if (t < 140) warn(ch_x + 12, 156);
    else if (t < 170) ch_y -= 3;
    else if (t < 230) { if (ch_y < 172) ch_y += 2; }
    else ch_t = 0;
    if (!inv && !dead_t && !air) { x = ch_x + 27 - px; if (x < 38 && (u8)(py + 22) > (u8)(ch_y + 4)) { WHY(21); hurt(); } }
}
u8 eb_hit, eb_safe;
void ebul_asm(void) __naked {     /* moves the bullets, drops those that leave, flags one that hits the rig */
__asm
    ld hl,#_ebul
    ld b,#9
00001$:
    ld a,(hl)
    or a,a
    jp z,00009$
    push bc
    push hl
    inc hl          ; x
    ld e,l
    ld d,h          ; de -> x
    inc hl
    inc hl
    inc hl
    inc hl          ; hl -> vx
    ld a,(de)
    add a,(hl)
    ld (de),a
    inc de
    inc hl
    ld a,(de)
    adc a,(hl)
    ld (de),a
    ld c,a          ; c = x pixel
    inc de
    inc hl          ; de -> y, hl -> vy
    ld a,(de)
    add a,(hl)
    ld (de),a
    inc de
    inc hl
    ld a,(de)
    adc a,(hl)
    ld (de),a
    ld b,a          ; b = y pixel
    cp a,#188
    jr nc,00007$
    ld a,c
    cp a,#188
    jr nc,00007$
    ld a,(_eb_safe)
    or a,a
    jr nz,00008$
    ld hl,#_px
    ld a,c          ; only the body of the rig counts, not its outline
    sub a,#2
    sub a,(hl)
    cp a,#8
    jr nc,00008$
    ld hl,#_py
    ld a,b
    sub a,#3
    sub a,(hl)
    cp a,#14
    jr nc,00008$
    ld a,#1
    ld (_eb_hit),a
    ld (_eb_safe),a
00007$:
    pop hl
    pop bc
    ld (hl),#0
    jr 00009$
00008$:
    pop hl
    pop bc
00009$:
    ld de,#9
    add hl,de
    dec b
    jp nz,00001$
    ret
__endasm;
}
void ebullets(void) { eb_safe = inv | dead_t; eb_hit = 0; ebul_asm(); if (eb_hit) { WHY(0); hurt(); } }
void ent_move(Ent *e) __naked __sdcccall(1) {        /* x += vx, y += vy */
    e;
__asm
    inc hl
    inc hl
    inc hl
    inc hl
    ld e,l
    ld d,h          ; de -> x
    inc hl
    inc hl
    inc hl
    inc hl          ; hl -> vx
    ld a,(de)
    add a,(hl)
    ld (de),a
    inc de
    inc hl
    ld a,(de)
    adc a,(hl)
    ld (de),a
    inc de
    inc hl
    ld a,(de)
    add a,(hl)
    ld (de),a
    inc de
    inc hl
    ld a,(de)
    adc a,(hl)
    ld (de),a
    ret
__endasm;
}
void boss(void) {
    u8 t, x, y, bx, cx, cy, two, spin;
    if (boss_on == 2) {                       /* dying */
        boss_t--; if (!(boss_t & 7)) { boom((u8)(boss_x >> 4) + (rnd() & 15), (u8)(boss_y >> 4) + (rnd() & 15)); SFX3(sfx_expl); }
        if (!boss_t) { boss_on = 3; clear_t = 150; MUSIC(mus_win); }
        return;
    }
    if (boss_on != 1) return;
    if (boss_hit) boss_hit--;
    if (!boss_hp) { boss_on = 2; boss_t = 96; boss_hit = 0; for (t = 0; t < MAXB; t++) ebul[t].on = 0; for (t = 0; t < MAXE; t++) if (ents[t].type && ents[t].type != E_ITEM) kill_ent(ents + t);
        add_kill(5, 2); if (pod_hp[0] | pod_hp[1]) ; else add_score(3, 2); return; }
    boss_t++; t = boss_t; bx = (u8)(boss_x >> 4); cx = bx + 12; cy = (u8)(boss_y >> 4) + 26;
    if (boss_y < (20 << 4)) { boss_y += 12; return; }
    two = boss_hp < (boss_max >> 1);
    if (two && !boss_ph) { boss_ph = 1; boss_t = 0; SFXB(sfx_bomb); boom(bx, cy - 12); boom(bx + 16, cy - 20); }       /* second phase */
    spin = 14 + stage * 3 + (two ? 8 : 0);
    if (!(stage == 1 && t < 128)) boss_x += boss_vx;
    if (boss_x < (14 << 4)) boss_vx = spin; else if (boss_x > (146 << 4)) boss_vx = -spin;
    /* while the side pods live they add their own fire */
    if ((t & 63) == 10 && pod_hp[0]) shoot_dir(bx - 6, cy, 0);
    if ((t & 63) == 42 && pod_hp[1]) shoot_dir(bx + 34, cy, 0);
    switch (stage) {
    case 0:                       /* warden: aimed lamps, then a warned fan. phase 2: a wider one, twice as often */
        if ((t & 31) == 16) shoot_at((t & 32) ? bx + 2 : bx + 25, cy);
        x = t & (two ? 63 : 127); y = two ? 63 : 127;
        if (x > y - 22) warn(cx, cy + 4);
        if (x == y) { shoot_dir(cx, cy, 14); shoot_dir(cx, cy, 0); shoot_dir(cx, cy, 2); if (two) { shoot_dir(cx, cy, 13); shoot_dir(cx, cy, 3); } }
        break;
    case 1:                       /* dredger: marks a lane, then charges down it. phase 2: throws rubble on the way back */
        if (t < 32) warn(cx, cy + 4); else if (t < 80) boss_y += 38; else if (t < 128) { boss_y -= 38; if (two && (t & 15) == 0) { shoot_dir(cx, cy, 4); shoot_dir(cx, cy, 12); } }
        else if ((t & 31) == 0) { shoot_dir(cx, cy, 13); shoot_dir(cx, cy, 15); shoot_dir(cx, cy, 1); shoot_dir(cx, cy, 3); } break;
    case 2:                       /* the ray: sweeps. phase 2: calls bells and aims */
        boss_y = (36 << 4) + ((int)sin_v[(t >> 1) & 63] << 3);
        if ((t & 15) == 0) shoot_dir(cx, cy, 14 + ((t >> 4) & 3) + ((t >> 6) & 1));
        if (two) { if ((t & 63) > 26 && (t & 63) < 48) warn(cx, cy + 4); if ((t & 63) == 48) { shoot_at(cx, cy); shoot_at(bx, cy); } if (t == 128) { spawn(E_SPA, 20); spawn(E_SPA, 150); } }
        break;
    default:                      /* the smelter: spiral and aimed pairs. phase 2: longer spiral, slag on the road */
        if ((t & 7) == 0 && ((t & 64) || (two && (t & 32)))) shoot_dir(cx, cy, 12 + ((t >> 3) & 7));
        else if (!(t & 64) && (t & 31) == 8) { shoot_at(bx, cy); shoot_at(bx + 24, cy); }
        if ((t & 63) > 44 && !(t & 64)) warn(cx, cy + 4);
        if (two && t == 200) spawn(E_SPA, 60);
    }
    if (!inv && !dead_t) { x = bx + 27 - px; y = cy + 1 - py; if (x < 38 && y < 46) { WHY(22); hurt(); } }
}

u8 rot;
void SPR8(u8 x, u8 y, u8 t) { satY[spn] = y - 1; satX[(u8)(spn + spn)] = x; satX[(u8)(spn + spn + 1)] = t; spn++; }
/* ================= drawing ================= */
void over_step(void) {            /* what flies past above the road moves faster than the road: the nearest layer */
    u8 i, y, gust = wind_on && (wind_t & 127) > 30, fall_ = dy + (dy >> 1) + 1;
    for (i = 0; i < MAXO; i++) {
        y = oy[i];
        if (y == 200) {           /* idle */
            if ((tick & 15) == i && (!i || wind_on) && !ev_tun && ((rnd() & 3) == 0 || wind_on)) { ox[i] = rng >> 8; if (ox[i] > 175) ox[i] -= 80; oy[i] = 240; }
            continue;
        }
        y += fall_; if (y >= 192 && y < 224) y = 200; oy[i] = y;
        if (gust) { if (wind_t & 128) ox[i] -= 3; else ox[i] += 3; if (ox[i] > 200) ox[i] = (ox[i] > 228) ? 176 : 0; }
    }
}
void draw(void) {
    u8 i, j, x, y, t; Ent *e; int yy;
    spn = 0;
    if (warn_t) { warn_t--; if (tick & 4) SPR8(warn_x, warn_y, S_WARN); }
    if (fall_t) { if (fall_t > 28) { spr16(px, py, S_RIG1); spr16(px, py + 16, S_RIG1 + 4); } else spr16(px, py + 8, (fall_t > 14) ? S_FALL0 : S_FALL1); }
    if (!dead_t && !(inv & 2)) {
        t = SMS_getKeysStatus() & (PORT_A_KEY_LEFT | PORT_A_KEY_RIGHT); y = py;
        if (skid_t) t = (skid_t & 4) ? PORT_A_KEY_LEFT : PORT_A_KEY_RIGHT;
        if (air) { x = (air > 70) ? 140 - air : air; x >>= 1; if (x > 18) x = 18; y -= x; }
        if (t == PORT_A_KEY_LEFT) t = S_RIGL; else if (t == PORT_A_KEY_RIGHT) t = S_RIGR; else t = (tick & 4) ? S_RIG0 : S_RIG1;
        spr16(px, y, t); spr16(px, y + 16, t + 4);
        if (air) spr16(px, py + 14, S_SHAD);
    }
    eb_t = (tick & 4) ? S_EB0 : S_EB1; draw_ebul();
    if (boss_on && boss_on < 3 && !(boss_hit & 1) && !(boss_on == 2 && (tick & 2)) && boss_y > -496) {
        x = (u8)(boss_x >> 4); yy = boss_y >> 4; y = (u8)yy;
        if (yy > -16) { spr16(x, y, S_BOSS); spr16(x + 16, y, S_BOSS + 4); }
        spr16(x, y + 16, S_BOSS + 8); spr16(x + 16, y + 16, S_BOSS + 12);
        if (yy > -8 && boss_on == 1) { if (pod_hp[0]) SPR8(x - 8, y + 10, S_POD); if (pod_hp[1]) SPR8(x + 32, y + 10, S_POD + 2); }
    }
    if (chase_on) { x = ch_x; y = ch_y; if (y < 191) { spr16(x, y, S_BOSS); spr16(x + 16, y, S_BOSS + 4); if (y < 175) { spr16(x, y + 16, S_BOSS + 8); spr16(x + 16, y + 16, S_BOSS + 12); } } }
    /* start at a different entity every frame: past 8 sprites a line, everything flickers instead of one thing vanishing */
    if (++rot == MAXE) rot = 0; j = rot; e = ents + j;
    for (i = MAXE; i; i--) {
        t = e->type;
        if (t && (x = HI(e->x)) < 200) {
            y = HI(e->y);
            switch (t) {
            case E_DRONE: t = (e->t & 4) ? S_DRONE : S_DRONE1; break;
            case E_TRIKE: t = S_TRIKE; break;
            case E_HAUL: if (y < 176 || y > 224) spr16(x, y + 16, S_HAUL + 4); if (y >= 192 && y <= 240) goto next; t = S_HAUL; break;
            case E_TUR: t = S_TUR; break;
            case E_CRATE: t = S_CRATE; break;
            case E_SWOOP: t = (e->t & 4) ? S_SWOOP : S_SWOOP1; break;
            case E_ITEM: t = S_ITEM + ((e->st ? e->st : (e->t >> 5) & 3) << 2); break;
            case E_SPA: t = S_SPA; if (stage == 0) { if (e->st == 1 && (e->t & 4)) t += 4; } else if (stage == 1) { if (e->st) t += 4; } else if (e->t & ((stage == 2) ? 32 : 8)) t += 4; break;
            default: if (!stage && !e->st) goto next; t = S_SPB; if (stage < 2) { if (e->t & 4) t += 4; } else if (e->st) t += 4;
            }
            spr16(x, y, t);
        }
    next:
        e++; if (++j == MAXE) { j = 0; e = ents; }
    }
    draw_shots();
    for (i = 0; i < MAXX; i++) if (xt[i]) { xt[i]--; if (xy[i] < 185) spr16(xx[i], xy[i], S_EXPL + ((3 - (xt[i] >> 2)) << 2)); xy[i] += dy; }
    for (i = 0; i < MAXO; i++) if (oy[i] < 186) spr16(ox[i], oy[i], (tick & 8) ? S_OVER : S_OVER + 4);
    if (spn < 64) satY[spn] = 0xD0;
}

/* ================= side panel ================= */
void gauge(u8 y, u8 v, u8 base) { /* 0..48 */
    u8 i; SMS_setNextTileatXY(25, y);
    for (i = 0; i < 6; i++) { if (v >= 8) { SMS_setTile(PNL(base + 8)); v -= 8; } else { SMS_setTile(PNL(base + v)); v = 0; } }
}
void icons(u8 y, u8 n, u16 t, u16 off) { u8 i; SMS_setNextTileatXY(25, y); for (i = 0; i < 6; i++) SMS_setTile(PNL(i < n ? t : off)); }
void hud_step(void) {             /* at most one gauge per frame */
    u8 v;
    if (hud_dirty) { hud_dirty = 0; digs(25, 2, digits); return; }
    if (++hud_i == 9) hud_i = 0;
    switch (hud_i) {
    case 0: if (shield != h_sh) { h_sh = shield; icons(10, h_sh, T_SH1, T_SH0); } break;
    case 1: v = (n_in_stage > 1000) ? 48 : (u8)((n_in_stage * 3) >> 6); if (v > 48 || boss_on) v = 48; if (v != h_rd) { h_rd = v; gauge(12, v, T_LIFT); } break;
    case 2: if (lives != h_lv) { h_lv = lives; icons(18, h_lv, T_RIG, T_NIL); } break;
    case 3: if (power != h_pw || wtype != h_wt) { h_pw = power; h_wt = wtype; icons(16, h_pw + 1, T_GUN, T_NIL); SMS_setNextTileatXY(30, 16); SMS_setTile(TXT("PHXR"[h_wt])); } break;
    case 4: if (bombs != h_bm) { h_bm = bombs; icons(17, h_bm, T_BOMB, T_NIL); } break;
    case 5: if (boss_on == 1) { v = (boss_hp >= 192) ? 48 : boss_hp >> 2; if (v != h_co) { if (h_co == 99) text(25, 21, "CORE  "); h_co = v; gauge(22, v, T_CORE); } }
            else if (boss_on > 1 && h_co) { h_co = 0; gauge(22, 0, T_CORE); } break;
    case 6: v = (u8)((spd + 150 - spd_base) >> 3); if (v > 48) v = 48; if ((u8)(v + 1 - h_sp) > 2) { h_sp = v; gauge(14, v, T_SPD); } break;
    case 7: if (mult != h_ch) { h_ch = mult; if (mult > 1) { text(25, 20, "CHAIN"); SMS_setTile(TXT('0' + mult)); } else text(25, 20, "      "); } break;
    case 8: v = wind_on ? ((wind_t & 128) ? 1 : 2) : chase_on == 1 ? 3 : 0; if (v != h_wi) { h_wi = v; if (v == 0) { text(25, 7, "ZONE "); SMS_setTile(TXT('1' + stage)); } else text(25, 7, v == 1 ? "< WIND" : v == 2 ? "WIND >" : "HURRY!"); } break;
    }
}
void panel(void) {
    u8 y, i;
    for (y = 0; y < 24; y++) { SMS_setNextTileatXY(24, y); SMS_setTile(PNL(T_EDGE)); for (i = 0; i < 7; i++) SMS_setTile(TXT(' ')); }
    text(25, 1, "SCORE"); text(25, 4, "BEST"); digs(25, 5, hidig); text(25, 7, "ZONE "); SMS_setTile(TXT('1' + stage));
    for (y = 8; y < 20; y += 11) { SMS_setNextTileatXY(25, y); for (i = 0; i < 6; i++) SMS_setTile(PNL(T_RULE)); }
    text(25, 9, "SHIELD"); text(25, 11, "ROAD"); text(25, 13, "SPEED");
    h_sh = h_rd = h_lv = h_pw = h_bm = h_sp = 255; h_ch = 1; h_wi = 0; h_wt = 9; h_co = 99; hud_dirty = HD_SCORE;
    digs(25, 2, digits);
}

/* ================= zone ================= */
const char * const zone_name[4] = { "NEON BASIN", "DUST REACH", "GREY TIDE", "THE FOUNDRY" };
const char * const zone_tip[4] = { "WARDEN SIGNAL GANTRY AHEAD", "DREDGER ON THE ROAD", "SOMETHING FLIES LOW", "SHUT DOWN THE SMELTER" };
const char * const zone_hint[4] = { "PUSH UP TO RACE, DOWN TO BRAKE", "RAMPS CARRY YOU OVER GAPS", "RISKY LANES HIDE CRATES", "CRACKED ROAD WILL NOT HOLD" };
void wait_frames(u16 n, u8 skip) {
    while (n--) { SMS_waitForVBlank(); SMS_getKeysStatus(); if (skip && (SMS_getKeysPressed() & (PORT_A_KEY_1 | PORT_A_KEY_2))) return; }
}
void card(void) {
    game_state = 1; screen_off(); clear_screen();
    text(12, 8, "ZONE "); SMS_setTile(TXT('1' + stage)); text(11, 10, zone_name[stage]); text(4, 14, zone_tip[stage]);
    text(11, 17, "RIGS X "); SMS_setTile(TXT('0' + lives)); text(6, 20, "1 FIRE       2 BOMB"); text(3, 22, zone_hint[stage]); SMS_displayOn(); wait_frames(130, 1);
}
void clear_actors(void) {
    u8 i; for (i = 0; i < MAXE; i++) ents[i].type = 0; for (i = 0; i < MAXB; i++) ebul[i].on = 0;
    for (i = 0; i < MAXS; i++) shot[i].y = 0; for (i = 0; i < MAXX; i++) xt[i] = 0;
}
const u8 * const rows_t[4] = { rows0, rows1, rows2, rows3 };
const u16 * const ids_t[4] = { ids0, ids1, ids2, ids3 };
const u16 spd_t[4] = { 420, 455, 490, 530 };
void start_zone(void) {
    u8 r, i;
    screen_off();
    SMS_loadBGPalette(pal_bg + (stage << 4)); SMS_setBackdropColor(15);
    load_layers(stage); make_void(stage);
    bank(2); SMS_loadTiles(chase_gfx, SPR + S_BOSS, 512);
    bank(ART); SMS_loadTiles(deck_gfx, DECK_T, sizeof(deck_gfx)); SMS_loadTiles(haz_gfx, HAZ_T, sizeof(haz_gfx));
    SMS_loadTiles(zspr_gfx + (u16)stage * (ZSPR_N * 32), SPR + S_SPA, ZSPR_N * 32);
    ev_tun = 0; pq = 16; wind_on = 0; chase_on = 0; bload = 0; cr_pend = 0; warn_t = 0; air = 0; skid_t = 0; soft_fall = 0;
    chain = 0; mult = 1; chain_t = 0; max_chain = 0; zone_dmg = zone_falls = 0; zone_kills = 0;
    for (i = 0; i < MAXO; i++) oy[i] = 200;
    rows_p = rows_t[stage]; ids_p = ids_t[stage];
    n_in_stage = 0; row_n = 0; sy = 0; dlow = 0; accF = accM = 0; offF = offM = 0; spd_acc = 0; row_dirty = 0;
    r = 23;
    for (i = 0; i < 26; i++) { build_row(r); SMS_loadTileMapArea(0, r, rowbuf, COLS, 1); r = r ? r - 1 : 27; }
    trow = r;
    wave_p = wave_data + wave_off[stage]; wave_row = wave_p[0];
    clear_actors(); boss_on = 0; boss_hit = 0; clear_t = 0; dead_t = 0; bomb_t = 0; inv = 90;
    px = 88; py = 140; fall_t = 0; hover = 0; edge_t = 0; shield = SHIELD_MAX; spd = spd_base = spd_t[stage] + (loop_no ? 40 : 0); paused = 0; hurt_flash = 0;
    panel(); push_far(); push_mid();
    SMS_VDPturnOnFeature(VDPFEATURE_LOCKVSCROLL);
    zone_music();
    SMS_resetPauseRequest(); SMS_displayOn(); game_state = 2;
}
void scroll_step(void) {
    u16 a = (u16)spd_acc + spd; u8 o;
    dy = a >> 8; spd_acc = (u8)a;
    o = dlow; dlow += dy;
    accF += spd >> 2; accM += spd >> 1;       /* apparent distance of each layer, 8.8 */
    offF = (dlow - (u8)(accF >> 8)) & 31;     /* how far the hardware scroll overshoots it */
    offM = (dlow - (u8)(accM >> 8)) & 31;
    if (sy < dy) sy += 224; sy -= dy;
    if ((o ^ dlow) & 0xF8) {                  /* crossed a cell: stream one new row above the screen */
        build_row(trow); row_addr_row = trow; row_dirty = 1; trow = trow ? trow - 1 : 27;
        cr_row = trow + 16; if (cr_row >= 28) cr_row -= 28; cr_pend = 1;
        if (spd > spd_base + 90 && !dead_t) add_score(1, 4);                 /* racing pays */
        while (row_n >= wave_row) {           /* scripted enemy waves, keyed to road rows */
            if (wave_p[0] == 255) { wave_row = 0xFFFF; break; }
            if (wave_p[1]) spawn(wave_p[1], wave_p[2]);
            wave_p += 3; if (wave_p[0] == 255) { wave_row = 0xFFFF; break; } wave_row += wave_p[0];
        }
    } else if (cr_pend) crumble();
}
u8 safe_at(u8 x, u8 y) { u8 v = deck_at(x, y); return v && v < HAZ_T; }
void place_rig(void) {            /* come back on the longest clear stretch of road, nearest the middle */
    u8 c, i, y, run, best = 0;
    py = 140; px = 88;
    for (c = 2; c < 22; c++) {
        y = py + 14;
        for (run = 0; run < 17; run++, y -= 8) if (!safe_at((c - 1) << 3, y) || !safe_at(c << 3, y) || !safe_at((c + 1) << 3, y)) break;
        i = (run << 1) + ((c > 11) ? 22 - c : c); if (run && i > best) { best = i; px = (c << 3) - 4; }
    }
}
u8 lose_life(void) {
    lives--; if (!lives) return 1;
    shield = SHIELD_MAX; air = 0; skid_t = 0; if (power) power--; if (bombs < 2) bombs = 2; inv = 150; dead_t = 0; fall_t = 0; edge_t = 0; hover = 60;
    place_rig(); return 0;
}
u8 glow(u8 c, u8 l) {             /* bombs light the depths with one slow swell, never a strobe */
    u8 r = (c & 3) + l, g = ((c >> 2) & 3) + l, b = ((c >> 4) & 3) + l;
    if (r > 3) r = 3; if (g > 3) g = 3; if (b > 3) b = 3; return r | (g << 2) | (b << 4);
}
u8 play(void) {                   /* 1 = zone cleared, 0 = game over */
    u16 k; u8 n0;
    start_zone();
    for (;;) {
        k = SMS_getKeysStatus(); n0 = isr_n;
        if (SMS_queryPauseRequested()) { SMS_resetPauseRequest(); paused ^= 1; if (paused) { PSGStop(); PSGSFXStop(); } else PSGResume();
            SMS_waitForVBlank(); if (paused) text(25, 7, "PAUSED"); else h_wi = 9; }
        if (paused) { SMS_waitForVBlank(); continue; }
        tick++;
        if (chain_t && !--chain_t) { chain = 0; mult = 1; }
        if (inv) inv--; if (bomb_t) bomb_t--; if (hurt_flash) hurt_flash--;
        scroll_step();
#ifdef AUTOPILOT
        k = autopilot();
#endif
        if (SMS_getKeysPressed() & PORT_A_KEY_2) if (!dead_t) use_bomb();
        player(k); shots(); enemies(); ebullets(); if (boss_on) boss(); if (chase_on) chase();
        over_step();
        if (dead_t) { if (!--dead_t) {
            if (soft_fall) { soft_fall = 0; fall_t = 0; edge_t = 0; air = 0; skid_t = 0; inv = 110; hover = 60; place_rig(); }
            else if (lose_life()) return 0; } }
        if (clear_t) { if (!--clear_t) return 1; }
        draw();
        SMS_waitForVBlank();
        /* ---- VBlank: sprites, scroll and the far layer first, everything after that is paced ---- */
        sat_copy(); SMS_setBGScrollY(sy); push_far();
        push_mid();
        if (row_dirty) { row_dirty = 0; SMS_VRAMmemcpy_brief(XYtoADDR(0, row_addr_row), rowbuf, COLS * 2); }
        else if (bload) { bank(2); SMS_VRAMmemcpy(0x4000 + (SPR + S_BOSS) * 32 + ((u16)(4 - bload) << 7), boss_gfx + ((u16)stage << 9) + ((u16)(4 - bload) << 7), 128); bload--; }
        else hud_step();
        if (pq < 16) { SMS_setBGPaletteColor(pq, pq_src[pq]); pq++; }
        SMS_setBackdropColor(hurt_flash ? 9 : 15);
        if (bomb_t && opt_flash) { SMS_setBGPaletteColor(7, glow(pal_bg[(stage << 4) + 7], (bomb_t > 26 || bomb_t < 3) ? 0 : (bomb_t > 21 || bomb_t < 11) ? 1 : 2)); }
        if ((u8)(isr_n - n0) > 1) late_frames++;
    }
}

/* ================= title / endings ================= */
u8 near_acc;
/* columns: far | mid | far | deck, mirrored about the middle */
void layers_map(u8 y, u8 y1) {
    u8 x, g; u16 k;
    for (; y < y1; y++) { SMS_setNextTileatXY(0, y); for (x = 0; x < 32; x++) {
        g = x; if (x > 15) g = 31 - x;
        if (g >= 12) k = DECK_T + ((g - 12) << 2) + (y & 3);
        else if (g == 5 || g == 6) k = MID_T + ((g - 5) << 2) + (y & 3);
        else if (g == 7 || g == 8) k = (MID_T + ((8 - g) << 2) + (y & 3)) | TILE_FLIPPED_X;
        else { g &= 7; k = (g < 4) ? FAR_T + (g << 2) + (y & 3) : (FAR_T + ((7 - g) << 2) + (y & 3)) | TILE_FLIPPED_X; }
        if (x > 15) k ^= TILE_FLIPPED_X; SMS_setTile(k); } }
}
void layers_push(u8 with_far) {   /* no hardware scroll here: all three layers, deck included, are animated tiles */
    u8 y, a = near_acc << 2; const u8 *p = near_gfx; u16 d = 0x4000 + DECK_T*32;
    bank(2);
    for (y = 0; y < 4; y++) { SMS_VRAMmemcpy(d, p + a, 128 - a); if (a) SMS_VRAMmemcpy(d + 128 - a, p, a); d += 128; p += 128; }
    push_mid();
    if (with_far) { p = farb + ((u16)offF << 2); d = 0x4000 + FAR_T*32; for (y = 0; y < 4; y++) { SMS_VRAMmemcpy(d, p, 128); p += 256; d += 128; } }
}


/* ================= intro and ending: pictures, typed text, palette tricks ================= */
u8 pal[16];                       /* the picture's colours before fading */
const char *ty_s; u8 ty_x, ty_y;
void load_common(void) { bank(ART); SMS_loadTiles(panel_gfx, FONT_T + 59, sizeof(panel_gfx)); SMS_loadTiles(spr_gfx, SPR, sizeof(spr_gfx)); }
void pal_push(u8 lv) {            /* lv 0 = full colour .. 3 = black */
    static u8 out[16]; u8 i, c, o, v;
    for (i = 0; i < 16; i++) {
        c = pal[i]; o = 0;
        v = c & 3;        if (v > lv) o = v - lv;
        v = (c >> 2) & 3; if (v > lv) o |= (u8)(v - lv) << 2;
        v = (c >> 4) & 3; if (v > lv) o |= (u8)(v - lv) << 4;
        out[i] = o;
    }
    SMS_loadBGPalette(out);
}
void pal_from(const u8 *p) { u8 i; for (i = 0; i < 16; i++) pal[i] = p[i]; }
u8 fade_lv(u16 t, u16 len) {      /* fade in over the first 24 frames, out over the last 24 */
    if (t < 24) return 3 - ((u8)t >> 3);
    if (t + 24 > len) return 3 - ((u8)(len - t) >> 3);
    return 0;
}
void type_start(const char *s) { ty_s = s; ty_x = 2; ty_y = 18; }
void type_step(void) {            /* one letter; \n starts the next line */
    if (!*ty_s) return;
    if (*ty_s == '\n') { ty_x = 2; ty_y += 2; }
    else { SMS_setNextTileatXY(ty_x, ty_y); SMS_setTile(TXT(*ty_s)); ty_x++; }
    ty_s++;
}
enum { P_SKY, P_CORE, P_CAB, P_DAWN };
#define SCENE_SPR 176             /* 16 sprite tiles kept free above the picture's own */
void picture(u8 id) {
    screen_off(); clear_screen(); pal_from(pal_dead); pal_push(3);
    bank(8 + id);
    switch (id) {
    case P_SKY:  SMS_loadTiles(pic_sky, PIC_T, sizeof(pic_sky));   SMS_loadTileMap(0, 2, map_sky, 896); break;
    case P_CORE: SMS_loadTiles(pic_core, PIC_T, sizeof(pic_core)); SMS_loadTileMap(0, 2, map_core, 896); break;
    case P_CAB:  SMS_loadTiles(pic_cab, PIC_T, sizeof(pic_cab));   SMS_loadTileMap(0, 2, map_cab, 896); break;
    default:     SMS_loadTiles(pic_dawn, PIC_T, sizeof(pic_dawn)); SMS_loadTileMap(0, 2, map_dawn, 896);
    }
    bank(ART);
    if (id == P_SKY) SMS_loadTiles(spr_gfx + S_SHOT * 32, SPR + SCENE_SPR, 256);
    else SMS_loadTiles(spr_gfx + S_EXPL * 32, SPR + SCENE_SPR, 512);
    scene_n++; SMS_displayOn();
}
enum { M_BLACKOUT, M_EYE, M_CAB, M_SHUTDOWN, M_RELIGHT, M_ROAD };
const u8 ex_x[8] = { 84, 150, 112, 98, 142, 120, 88, 156 }, ex_y[8] = { 40, 88, 60, 96, 36, 76, 72, 56 };
void scene_fx(u8 mode, u16 t) {   /* RAM only: sets pal[] and the sprites for this frame */
    u8 i, x, k, b = (u8)t, pow; 
    spn = 0;
    switch (mode) {
    case M_BLACKOUT:              /* three circuits flicker and fail one by one */
        pow = 7; if (t > 170) pow = 3; if (t > 200) pow = 1; if (t > 230) pow = 0;
        if (t > 160 && t < 230 && (b & 2) && (b & 31) > 20) pow >>= 1;
        goto city;
    case M_RELIGHT:
        pow = 0; if (t > 60) pow = 1; if (t > 95) pow = 3; if (t > 130) pow = 7;
    city:
        pal_from(pow ? pal_night : pal_dead);
        if (mode == M_RELIGHT && t > 200) { k = (t > 264) ? 16 : (u8)(t - 200) >> 2; for (i = 0; i < k; i++) pal[i] = pal_morn[i]; }   /* dawn, colour by colour */
        for (i = 0; i < 3; i++) if (!(pow & (1 << i))) pal[9 + i] = pal[7];
        if (pow) for (i = 0; i < 5; i++) {       /* traffic on the viaduct */
            if (i & 1) { x = b + b + i * 53; SPR8(x, 99, (u8)(SCENE_SPR + (S_SPREAD - S_SHOT))); }
            else { x = i * 47 - b; SPR8(x, 96, (u8)(SCENE_SPR + (S_SPREAD - S_SHOT))); }
        }
        break;
    case M_EYE:                   /* heat pulses through the turbine */
        pal_from(pal_core); i = (b >> 3) & 7; if (i > 3) i = 7 - i;
        for (x = 0; x < 5; x++) if (x > (u8)(i + 1)) pal[6 + x] = pal_core[5 + x];
        pal[15] = (b & 16) ? pal_core[15] : pal_core[8];
        break;
    case M_SHUTDOWN:
        pal_from(pal_core);
        if (t > 60) {
            k = (t > 156) ? 8 : (u8)(t - 60) / 12;
            for (x = 0; x < k; x++) pal[6 + x] = (x > 5) ? pal_core[1] : 0;       /* goes dark from the rim inwards */
            if (t > 156) pal[15] = pal_core[2]; else if (b & 8) pal[15] = pal_core[9];
            if (t < 160) for (i = 0; i < 4; i++) {
                x = b + (i << 3); k = ((x >> 5) + i + i) & 7; spr16(ex_x[k], ex_y[k], SCENE_SPR + (((x & 31) >> 3) << 2));
            }
        }
        if (t > 152 && t < 160) for (i = 0; i < 16; i++) pal[i] = 0x3F;
        break;
    case M_CAB:                   /* lights pass the window and slide across the visor */
        pal_from(pal_cab); i = b >> 2; for (x = 0; x < 4; x++) pal[12 + x] = pal_cab[12 + ((x + i) & 3)]; break;
    default:                      /* road marks run towards you */
        pal_from(pal_dawn); i = b >> 1; for (x = 0; x < 4; x++) pal[8 + x] = pal_dawn[8 + ((x + i) & 3)];
    }
    if (spn < 64) satY[spn] = 0xD0;
}
u8 skip_pressed(void) { return (SMS_getKeysPressed() & (PORT_A_KEY_1 | PORT_A_KEY_2)) != 0; }
u8 scene(u8 id, u8 mode, const char *s, u16 len) {   /* returns 1 if a button cut it short */
    u16 t; u8 cut = 0;
    picture(id); type_start(s);
    for (t = 0; t < len && !cut; t++) {
        SMS_getKeysStatus(); SMS_resetPauseRequest();
        scene_fx(mode, t);
        SMS_waitForVBlank(); sat_copy(); pal_push(fade_lv(t, len));
        SMS_setBGScrollX((mode == M_SHUTDOWN && t > 60 && t < 160 && (t & 2)) ? 2 : 0);
        if (t > 30 && !(t & 1)) type_step();
        if (t > 20) cut = skip_pressed();
    }
    SMS_setBGScrollX(0); return cut;
}
void launch(void) {               /* the rig pulls out: three animated layers pick up speed, no hardware scroll */
    u16 t, d = 0; u8 v = 0, y;
    screen_off(); clear_screen(); load_common(); load_layers(0); pal_from(pal_bg); pal_push(3); bank(2); SMS_loadTiles(near_gfx, DECK_T, 512);
    layers_map(2, 16); scene_n++; type_start("DESTINATION: THE FOUNDRY.\nCARGO: ONE CHANCE."); SMS_displayOn();
    for (t = 0; t < 260; t++) {
        SMS_getKeysStatus(); SMS_resetPauseRequest();
        if (v < 6 && !((u8)t & 31)) v++;
        d += v;
        near_acc = (0 - (u8)d) & 31; offM = (0 - (u8)(d >> 1)) & 31; offF = (0 - (u8)(d >> 2)) & 31;
        y = 92; if (t > 190) y = (t < 208) ? 92 - (u8)(t - 190) * 5 : 0;
        spn = 0; if (y) { spr16(120, y, (t & 2) ? S_RIG0 : S_RIG1); spr16(120, y + 16, ((t & 2) ? S_RIG0 : S_RIG1) + 4); }
        satY[spn] = 0xD0;
        SMS_waitForVBlank(); sat_copy(); pal_push(fade_lv(t, 260));
        layers_push(t & 1);
        if (t > 30 && !(t & 1)) type_step();
        if (t > 20 && skip_pressed()) return;
    }
}
void intro(void) {
    game_state = 5; scene_n = 0; MUSIC(mus_intro);
    if (scene(P_SKY, M_BLACKOUT, "THE BASIN LIVES ON ITS ROADS.\nTONIGHT, THE LIGHTS WENT OUT.", 360)) return;
    if (scene(P_CORE, M_EYE, "AT THE FOUNDRY, THE MACHINES\nHAVE SEALED EVERY VIADUCT.", 330)) return;
    if (scene(P_CAB, M_CAB, "ONE COURIER STILL HAS A RIG,\nA RESTART CORE, AND A ROUTE.", 330)) return;
    launch();
}
void best(void) {
    u8 i; for (i = 0; i < 6; i++) { if (digits[i] > hidig[i]) break; if (digits[i] < hidig[i]) return; }
    for (i = 0; i < 6; i++) hidig[i] = digits[i];
}
void ending(void) {               /* a button only skips the picture that is showing */
    u16 t;
    game_state = 4; best(); scene_n = 0; MUSIC(mus_end);
    scene(P_CORE, M_SHUTDOWN, "THE RESTART CORE DROPS IN.\nTHE FOUNDRY GOES QUIET.", 340);
    scene(P_SKY, M_RELIGHT, "STREET BY STREET, THE BASIN\nCOMES BACK ON.", 420);
    scene(P_CAB, M_CAB, "NO PARADE. JUST A SIGNED\nRECEIPT AND A FULL TANK.", 330);
    scene(P_DAWN, M_ROAD, "        VIADUCT ZERO\n   AN ORIGINAL ROAD STORY", 300);
    scene(P_DAWN, M_ROAD, "THANK YOU FOR DRIVING.\nBUILT WITH DEVKITSMS.", 300);
    picture(P_DAWN); text(12, 18, "THE END"); text(9, 20, "SCORE "); digs(15, 20, digits); text(2, 22, "BUTTON 1: DRIVE THE NEXT LAP");
    for (t = 0; ; ) {
        SMS_getKeysStatus(); SMS_resetPauseRequest(); scene_fx(M_ROAD, t); if (++t > 6000) t = 104;
        SMS_waitForVBlank(); sat_copy(); pal_push(fade_lv(t, 9999));
        if (t > 60 && (SMS_getKeysPressed() & PORT_A_KEY_1)) break;
    }
    screen_off(); load_common();
}
void game_over(void) {
    game_state = 3; best(); screen_off(); clear_screen();
    text(11, 8, "RIG LOST"); text(2, 11, "THE ROAD GOES ON WITHOUT YOU");
    text(9, 18, "SCORE "); digs(15, 18, digits);
    music(mus_over, 5, 0); SMS_displayOn(); wait_frames(40, 0); wait_frames(600, 1);
}
/* ================= saved data: best scores and options, in cartridge RAM ================= */
typedef struct { u8 name[3], d[6]; } Rec;
Rec recs[5];
u8 sv_ok(const u8 *p) { return p[0] == 'V' && p[1] == 'Z' && p[2] == '2'; }
u8 sv_sum(const u8 *p) { u8 i, s = 0x5A; for (i = 0; i < 50; i++) s += p[i] ^ i; return s; }
void sv_store(void) {             /* the music interrupt uses the same memory window, so it waits outside */
    u8 i; u8 *p = SMS_SRAM; const u8 *r = (const u8*)recs;
    SMS_disableLineInterrupt(); SMS_enableSRAM();
    p[0] = 'V'; p[1] = 'Z'; p[2] = '2'; p[3] = opt_diff; p[4] = opt_flash;
    for (i = 0; i < 45; i++) p[5 + i] = r[i];
    p[50] = sv_sum(p);
    SMS_disableSRAM(); SMS_enableLineInterrupt();
}
void sv_defaults(void) {
    u8 i, j; for (i = 0; i < 5; i++) { recs[i].name[0] = 'V'; recs[i].name[1] = 'Z'; recs[i].name[2] = '1' + i; for (j = 0; j < 6; j++) recs[i].d[j] = 0; recs[i].d[1] = 5 - i; }
}
void sv_load(void) {
    u8 i, ok; u8 *p = SMS_SRAM; u8 *r = (u8*)recs;
    SMS_disableLineInterrupt(); SMS_enableSRAM();
    ok = sv_ok(p) && p[50] == sv_sum(p);
    if (ok) { opt_diff = (p[3] < 3) ? p[3] : 1; opt_flash = p[4] & 1; for (i = 0; i < 45; i++) r[i] = p[5 + i]; }
    SMS_disableSRAM(); SMS_enableLineInterrupt();
    if (!ok) sv_defaults();
    for (i = 0; i < 6; i++) hidig[i] = recs[0].d[i];
}
s8 cmp6(const u8 *a, const u8 *b) { u8 i; for (i = 0; i < 6; i++) { if (a[i] > b[i]) return 1; if (a[i] < b[i]) return -1; } return 0; }
void num2(u8 v) { u8 t = 0; while (v > 9) { v -= 10; t++; } SMS_setTile(TXT('0' + t)); SMS_setTile(TXT('0' + v)); }
u16 frame_keys(void) { SMS_waitForVBlank(); SMS_getKeysStatus(); SMS_resetPauseRequest(); return SMS_getKeysPressed(); }

void scores_screen(u8 mark) {     /* mark: 0..4 = a new entry whose name is being typed, 255 = just look */
    u8 i, j, pos = 0, t = 0; u16 k, n = 0;
    game_state = 8; screen_off(); clear_screen(); text(10, 3, "BEST COURIERS");
    for (i = 0; i < 5; i++) { SMS_setNextTileatXY(8, 7 + i + i); SMS_setTile(TXT('1' + i)); for (j = 0; j < 3; j++) { SMS_setNextTileatXY(11 + j, 7 + i + i); SMS_setTile(TXT(recs[i].name[j])); } digs(17, 7 + i + i, recs[i].d); }
    text(4, 20, (mark < 5) ? "UP/DOWN LETTER   1 NEXT" : "     PRESS BUTTON 1"); SMS_displayOn();
    for (;;) {
        k = frame_keys(); t++;
        if (mark < 5) {
            u8 *c = &recs[mark].name[pos];
            if (k & PORT_A_KEY_UP) { if (++*c > 'Z') *c = 'A'; SFX2(sfx_blip); }
            if (k & PORT_A_KEY_DOWN) { if (--*c < 'A') *c = 'Z'; SFX2(sfx_blip); }
            SMS_setNextTileatXY(11 + pos, 7 + mark + mark); SMS_setTile(TXT((t & 8) ? *c : ((k & (PORT_A_KEY_1 | PORT_A_KEY_2)) ? *c : ' ')));
            if ((k & PORT_A_KEY_1) || ++n > 1800) { SMS_setNextTileatXY(11 + pos, 7 + mark + mark); SMS_setTile(TXT(*c)); SFX2(sfx_pick); if (++pos == 3 || n > 1800) { mark = 255; n = 0; sv_store(); text(4, 20, "     PRESS BUTTON 1    "); } }
        } else if ((k & (PORT_A_KEY_1 | PORT_A_KEY_2)) || ++n > 900) return;
    }
}
void check_record(void) {
    u8 i, j;
    for (i = 0; i < 5; i++) if (cmp6(digits, recs[i].d) > 0) break;
    if (i == 5) return;
    for (j = 4; j > i; j--) recs[j] = recs[j-1];
    for (j = 0; j < 6; j++) recs[i].d[j] = digits[j];
    recs[i].name[0] = recs[i].name[1] = recs[i].name[2] = 'A';
    scores_screen(i);
}
const char * const diff_n[3] = { "EASY  ", "NORMAL", "HARD  " };
void sound_test(u8 n) {
    switch (n) {
    case 0: MUSIC(mus_title); break; case 1: MUSIC(mus_z1); break; case 2: MUSIC(mus_z2); break; case 3: MUSIC(mus_z3); break; case 4: MUSIC(mus_z4); break;
    case 5: MUSIC(mus_boss); break; case 6: MUSIC(mus_win); break; case 7: music(mus_over, 5, 0); break; case 8: MUSIC(mus_intro); break; default: MUSIC(mus_end);
    }
}
void options(void) {
    u8 sel = 0, snd = 0, i, wipe = 0; u16 k;
    game_state = 7; screen_off(); clear_screen(); text(12, 3, "OPTIONS");
    text(5, 7, "DIFFICULTY"); text(5, 10, "BOMB GLOW"); text(5, 13, "SOUND TEST"); text(5, 16, "ERASE SCORES"); text(5, 19, "BACK"); SMS_displayOn();
    for (;;) {
        k = frame_keys();
        for (i = 0; i < 5; i++) { SMS_setNextTileatXY(3, 7 + i * 3); SMS_setTile(TXT(i == sel ? '>' : ' ')); }
        text(19, 7, diff_n[opt_diff]); text(19, 10, opt_flash ? "ON " : "OFF"); SMS_setNextTileatXY(19, 13); num2(snd + 1); text(19, 16, wipe == 2 ? "DONE " : wipe ? "SURE?" : "     ");
        if (k & PORT_A_KEY_DOWN) { sel = (sel == 4) ? 0 : sel + 1; wipe = 0; SFX2(sfx_blip); }
        if (k & PORT_A_KEY_UP) { sel = sel ? sel - 1 : 4; wipe = 0; SFX2(sfx_blip); }
        i = (k & (PORT_A_KEY_RIGHT | PORT_A_KEY_1)) ? 1 : (k & PORT_A_KEY_LEFT) ? 2 : 0;
        if (k & PORT_A_KEY_2) break;
        if (i) {
            if (sel == 0) { if (i == 1) opt_diff = (opt_diff == 2) ? 0 : opt_diff + 1; else opt_diff = opt_diff ? opt_diff - 1 : 2; SFX2(sfx_blip); }
            else if (sel == 1) { opt_flash ^= 1; SFX2(sfx_blip); }
            else if (sel == 2) { if (k & PORT_A_KEY_1) sound_test(snd); else if (i == 1) snd = (snd == 9) ? 0 : snd + 1; else snd = snd ? snd - 1 : 9; }
            else if (sel == 3) { if (k & PORT_A_KEY_1) { if (wipe == 1) { sv_defaults(); for (i = 0; i < 6; i++) hidig[i] = recs[0].d[i]; wipe = 2; } else wipe = 1; } }
            else if (k & PORT_A_KEY_1) break;
        }
    }
    sv_store();
}
void menu_line(u8 sel) { text(3, 21, sel == 0 ? ">START   OPTIONS   SCORES " : sel == 1 ? " START  >OPTIONS   SCORES " : " START   OPTIONS  >SCORES "); }
u8 title(void) {             /* 1 = start, 0 = left alone: show the intro again, 2 options, 3 scores */
    static u8 sel; u8 y, x, t = 0; u16 idle = 0, k; const u16 *m;
    game_state = 0; screen_off();
    clear_screen(); load_layers(0); SMS_loadBGPalette(pal_bg); SMS_setBackdropColor(15);
    bank(ART); SMS_loadTiles(spr_gfx, SPR, 1024);
    bank(2); SMS_loadTiles(logo_gfx, LOGO_T, sizeof(logo_gfx)); SMS_loadTiles(near_gfx, DECK_T, 512);
    m = logo_map; for (y = 0; y < LOGO_H; y++) { SMS_loadTileMap(4, y, m, LOGO_W * 2); m += LOGO_W; }
    layers_map(11, 20);
    for (y = 20; y < 24; y++) { SMS_setNextTileatXY(0, y); for (x = 0; x < 32; x++) SMS_setTile(TXT(' ')); }
    text(10, 23, "BEST"); digs(15, 23, hidig);
    MUSIC(mus_title); SMS_displayOn(); px = 120; sy = 0; menu_line(sel);
    for (;;) {
        SMS_getKeysStatus(); rnd(); t++;
        SMS_resetPauseRequest();
        x = 120 + (sin_v[(t >> 2) & 63] >> 2); spn = 0; y = (t & 4) ? S_RIG0 : S_RIG1; spr16(x, 110, y); spr16(x, 126, y + 4); satY[spn] = 0xD0;
        offF = (0 - (t >> 2)) & 31; offM = (0 - (t >> 1)) & 31; near_acc = (0 - (u8)(t + t)) & 31;
        SMS_waitForVBlank(); sat_copy();
        layers_push(!(t & 3));
        k = SMS_getKeysPressed();
        if (k & (PORT_A_KEY_RIGHT | PORT_A_KEY_LEFT)) { if (k & PORT_A_KEY_RIGHT) sel = (sel == 2) ? 0 : sel + 1; else sel = sel ? sel - 1 : 2; menu_line(sel); SFX2(sfx_blip); idle = 0; }
        if (k & PORT_A_KEY_1) { rng ^= t; if (!rng) rng = 1; return sel ? sel + 1 : 1; }
        if (++idle == 1500) return 0;
    }
}
void tally(void) {                /* what the zone was worth */
    u8 y = 11;
    game_state = 9; screen_off(); clear_screen();
    text(9, 4, "ZONE "); SMS_setTile(TXT('1' + stage)); text(16, 4, "CLEARED");
    text(6, 8, "MACHINES STOPPED"); SMS_setNextTileatXY(23, 8); num2(zone_kills > 99 ? 99 : (u8)zone_kills);
    text(6, y, "LONGEST CHAIN"); SMS_setNextTileatXY(23, y); num2(max_chain); y += 2; add_score(max_chain, 3);
    if (!zone_falls) { text(6, y, "NEVER FELL      +5000"); y += 2; add_score(5, 2); }
    if (!zone_dmg) { text(6, y, "NOT A SCRATCH  +10000"); y += 2; add_score(1, 1); }
    text(9, 20, "SCORE "); digs(15, 20, digits); SMS_displayOn(); wait_frames(50, 0); wait_frames(240, 1);
}
u8 ask_continue(void) {
    u8 s, f; u16 k;
    if (!conts) return 0;
    game_state = 6; screen_off(); clear_screen(); text(11, 8, "CONTINUE?"); text(4, 14, "BUTTON 1: BACK ON ZONE "); SMS_setTile(TXT('1' + stage)); text(12, 17, "LEFT: "); SMS_setTile(TXT('0' + conts)); SMS_displayOn();
    for (s = 9; ; s--) {
        SMS_setNextTileatXY(15, 11); SMS_setTile(TXT('0' + s)); SFX2(sfx_blip);
        for (f = 0; f < 60; f++) { k = frame_keys(); if (k & PORT_A_KEY_1) { conts--; return 1; } if ((k & PORT_A_KEY_2) && f > 10) break; }
        if (!s) return 0;
    }
}
void main(void) {
    u8 i, t, replay = 0;
    SMS_displayOff(); bank(ART);
    SMS_setSpriteMode(SPRITEMODE_TALL);
    SMS_loadTiles(font_gfx, FONT_T, sizeof(font_gfx)); SMS_loadTiles(panel_gfx, FONT_T + 59, sizeof(panel_gfx));
    SMS_loadSpritePalette(pal_spr); SMS_loadBGPalette(pal_bg); SMS_setBackdropColor(15);
    SMS_setLineInterruptHandler(isr); SMS_setLineCounter(110); SMS_enableLineInterrupt();
    sv_load();
    for (;;) {
        SMS_displayOff();
        if (!replay) intro();             /* after a game over, straight to the title */
        while ((t = title()) != 1) { if (t == 2) options(); else if (t == 3) scores_screen(255); else intro(); }
        SMS_displayOff(); load_common();
        for (i = 0; i < 6; i++) digits[i] = 0;
        lives = opt_diff ? 3 : 5; conts = 3; power = 0; wtype = 0; bombs = 3; stage = 0; kills = 0; item_seq = 0; loop_no = 0; drone_kills = 0; late_frames = 0; falls = 0;
        for (;;) {
            PSGStop(); card();
            if (!play()) {
                PSGStop();
                if (ask_continue()) { for (i = 0; i < 6; i++) digits[i] = 0; lives = opt_diff ? 3 : 5; power = 0; wtype = 0; bombs = 3; continue; }
                game_over(); check_record(); replay = 1; break;
            }
            tally(); if (bombs < 3) bombs = 3;
            if (++stage == 4) { ending(); check_record(); load_common(); stage = 0; loop_no = 1; }
        }
    }
}
SMS_EMBED_SEGA_ROM_HEADER(9999, 0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(1, 0, "Homebrew", "Viaduct Zero", "Original vertical road shooter with animated-tile parallax. Built with devkitSMS.");
