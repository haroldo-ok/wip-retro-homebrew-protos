/* STORMLAMP RUN - an original interactive film for the Sega Master System */
#include <string.h>
#include "SMSlib.h"
#include "PSGlib.h"
#include "video.h"
#include "assets.h"
#include "music.h"
#include "script.h"
typedef unsigned char u8; typedef unsigned int u16;
#define CELL0 96
#define WY 5
#define SPAL TILE_USE_SPRITE_PALETTE
#define T_ICON 64
#define T_CAR 80
#define T_EMPTY 82
#define T_FULL 83
#define T_TOP 85
#define T_BOT 86
#define T_RAIN 88
#define K_U 1
#define K_D 2
#define K_L 4
#define K_R 8
#define K_1 16
#define K_2 32
#define DI __asm__("di")
#define EI __asm__("ei")
enum { TAP, COMBO, HOLD, MASH, EITHER };            /* kinds of cue */
enum { NORMAL, HARD, NOCUES };                      /* modes */
#define LENS_MAX 8
#define LENS_OK 4                                   /* enough glass left to light the tower */
__sfr __at 0xDC PADA;

volatile u8 vb, press, prevk, musbank;
u16 pos, score;
u8 state, stage, lives, conts, mode, cur, answered, demo, misses, sel, rng = 77;
u8 icon_on, icon_x, shake, flash, bgp = 255, streak, lens, chapno, won, over;
u8 pal50, palc, palp, step, mash, keepcap, demono, alt, practice, route;
u16 calib;
static u8 dbuf[MAXDELTA + 2], fent[4], cap[72];
static u16 shown[352];                              /* tile now in each cell of the picture */

/* ---- battery save ---- */
typedef struct { u8 magic; u16 hs[5]; u8 nm[5][3]; u8 end[5]; u8 unlocked, mode, sum; } save_t;
static save_t sv;
static u8 sumof(void) { u8 i, s = 0x5a; const u8 *p = (const u8 *)&sv; for (i = 0; i < sizeof(sv) - 1; i++) s = (s << 1 | s >> 7) ^ p[i]; return s; }
static void save(void) { sv.sum = sumof(); DI; SMS_enableSRAM(); memcpy(SMS_SRAM, &sv, sizeof sv); SMS_disableSRAM(); EI; }
static void load(void) {
    u8 i;
    DI; SMS_enableSRAM(); memcpy(&sv, SMS_SRAM, sizeof sv); SMS_disableSRAM(); EI;
    if (sv.magic == 0xA7 && sv.sum == sumof()) return;
    memset(&sv, 0, sizeof sv); sv.magic = 0xA7; sv.unlocked = 1;
    for (i = 0; i < 5; i++) { sv.hs[i] = 500 - i * 90; sv.nm[i][0] = "TBMTB"[i]; sv.nm[i][1] = "ARIAR"[i]; sv.nm[i][2] = "VALVA"[i]; }
}

static void music(void) { if (musbank) { SMS_mapROMBank(musbank); PSGFrame(); } PSGSFXFrame(); }
void isr(void) {
    u8 k = (u8)~PADA & 0x3f, b = ROM_bank_to_be_mapped_on_slot2;
    vb++;
    press |= k & (u8)~prevk; prevk = k;
    music();
    if (pal50 && ++palc == 5) { palc = 0; music(); }     /* 50 Hz: six music steps every five frames */
    SMS_mapROMBank(b);
}
static void song(u8 b, void *p, u8 loop) {
    DI; PSGStop(); musbank = 2 + VIDEO_BANKS + b; EI;
    DI; if (loop) PSGPlay(p); else PSGPlayNoRepeat(p); EI;
}
static void sfx(const u8 *p) { DI; PSGSFXPlay((void *)p, SFX_CHANNELS2AND3); EI; }

/* Upload rn tiles listed at rq to VRAM address va. List entries are packed as
 * bank/source bits so decoding is cheap; writes are paced at 28 cycles/byte
 * while the picture is being drawn and go flat out during vertical blank. */
u8 rn; u16 va; const u8 *rq;
static void run(void) __naked {
    __asm
    ld hl,(_rq)
00001$:
    ld a,(hl)
    inc hl
    ld b,a
    and #0xe0
    ld e,a
    ld a,(hl)
    inc hl
    ld c,a
    and #0x3f
    or #0x80
    ld d,a
    ld a,c
    and #0xc0
    rrca
    ld c,a
    ld a,b
    and #0x1f
    or c
    add a,#2
    ld (0xffff),a
    push hl
    ld hl,(_va)
    ld c,#0xbf
    di
    out (c),l
    out (c),h
    ei
    ld bc,#32
    add hl,bc
    ld (_va),hl
    ex de,hl
    ld c,#0xbe
    in a,(0x7e)
    cp #0xc1
    jr c,00002$
    cp #0xf9
    jr nc,00002$
    .rept 32
    outi
    .endm
    jp 00003$
00002$:
    .rept 32
    outi
    nop
    nop
    nop
    .endm
00003$:
    pop hl
    ld a,(_rn)
    dec a
    ld (_rn),a
    jp nz,00001$
    ld (_rq),hl
    ret
    __endasm;
}
/* step rq/old/va past cells whose tile is already right; stop on the first that
 * differs, recording its new tile. left32 = cells left in the row. */
u8 *old; u8 left32;
static void skipsame(void) __naked {
    __asm
    ld a,(_left32)
    ld b,a
    ld hl,(_rq)
    ld de,(_old)
00011$:
    ld a,(de)
    cp (hl)
    jr nz,00012$
    inc hl
    inc de
    ld a,(de)
    cp (hl)
    jr nz,00013$
    inc hl
    inc de
    push hl
    ld hl,(_va)
    ld a,l
    add a,#32
    ld l,a
    jr nc,00014$
    inc h
00014$:
    ld (_va),hl
    pop hl
    djnz 00011$
    xor a
    ld (_left32),a
    ret
00013$:
    dec hl
    dec de
00012$:
    ld a,(hl)
    ld (de),a
    inc hl
    inc de
    ld a,(hl)
    ld (de),a
    dec hl
    inc de
    ld (_rq),hl
    ld (_old),de
    ld a,b
    ld (_left32),a
    ret
    __endasm;
}
#define CELLADDR(c) (0x4000 + CELL0 * 32 + ((c) << 5))
/* frame table: bank, address, flags (bit 7 = a cut: the entry is a whole picture + palette + subtitle) */
static void entry(u16 p) { SMS_mapROMBank(FT_BANK + (u8)(p >> 12)); memcpy(fent, (const u8 *)(0x8000 + ((p & 4095) << 2)), 4); }
static void apply(u16 p) {
    const u8 *q = *(const u8 **)(fent + 1); u8 *d = dbuf; u8 s, c; u16 cell = 0;
    SMS_mapROMBank(fent[0]);
    for (;;) { s = *q++; c = *q++; *d++ = s; *d++ = c; if (!(s | c)) break;
        if (c) { memcpy(d, q, (u16)c << 1); d += (u16)c << 1; q += (u16)c << 1; } }
    q = dbuf;
    for (;;) {
        s = *q++; c = *q++;
        if (!c) { if (!s) break; cell += 254; continue; }
        cell += s; memcpy(shown + cell, q, (u16)c << 1);
        rq = q; rn = c; va = CELLADDR(cell); run(); q = rq; cell += c;
    }
    pos = p;
}
static const u8 zero[16];
static void pal(void) { SMS_loadBGPalette(bg_pals + ((u16)bgp << 4)); }
#define STORM (bgp == 4 || bgp == 7)
static void sprites(void) {
    u8 i, j, x, y;
    SMS_initSprites();
    if (icon_on == 1 || (icon_on && (pos & 1)))
        for (i = 0, y = 42; i < 16; i += 8, y += 16)
            for (j = 0, x = icon_x; j < 8; j += 2, x += 8) SMS_addSprite(x, y, T_ICON + i + j);
    if (STORM && state == 2)
        for (i = 0; i < 14; i++) { rng = rng * 5 + 17; x = rng; rng = rng * 5 + 17;
            SMS_addSprite(x | 1, 40 + (rng >> 1 & 63) + (i & 1 ? 8 : 0), T_RAIN); }
}
/* one step of film: 4 frames at 60 Hz; 3, 3, 4 frames at 50 Hz, so both run at 15 a second */
static void tick(void) {
    u8 need = 4;
    if (pal50) { if (++palp == 3) palp = 0; else need = 3; }
    sprites();
    if (vb >= need && over < 255) over++;
    do { SMS_waitForVBlank(); } while (vb < need);
    vb = 0;
    SMS_copySpritestoSAT();
    if (shake) { shake--; SMS_setBGScrollX(shake & 1 ? 3 : shake ? 253 : 0); }
    if (flash) { flash--; if (flash) { SMS_setBGPaletteColor(1, 0x25); SMS_setBGPaletteColor(2, 0x25); SMS_setBGPaletteColor(3, 0x3a); } else pal(); }
}
static void clr(u8 y0, u8 y1) { u8 x; for (; y0 <= y1; y0++) { SMS_setNextTileatXY(0, y0); for (x = 0; x < 32; x++) SMS_setTile(SPAL); } }
static void caption(void) {             /* one or two centred lines */
    u8 n, y = 18; const u8 *t = cap, *q;
    if (state == 0) return;
    clr(18, 20);
    while (*t) {
        for (n = 0, q = t; *q && *q != '|'; q++) n++;
        SMS_setNextTileatXY((32 - n) >> 1, y); for (; n; n--) SMS_setTile((u16)(*t++ - 32) | SPAL);
        if (*t) t++;
        y += 2;
    }
}
/* A film cut. Cells that already hold the right tile are skipped; if the colours
 * don't change the new shot wipes straight over the old one with no blank. */
static void seek(u16 p) {
    u8 b, np, i; u16 c; const u8 *q;
    entry(p); b = fent[0]; q = *(const u8 **)(fent + 1);
    SMS_mapROMBank(b); np = q[704];
    for (i = 0; i < 71 && (cap[i] = q[705 + i]); i++);
    cap[i] = 0;
    icon_on = 0; sprites();
    SMS_waitForVBlank(); if (np != bgp) SMS_loadBGPalette(zero); SMS_copySpritestoSAT();
    for (c = 0; c < 352; c += 32) {
        SMS_mapROMBank(b); memcpy(dbuf, q + (c << 1), 64);
        rq = dbuf; old = (u8 *)(shown + c); va = CELLADDR(c); left32 = 32;
        do { skipsame(); if (!left32) break; rn = 1; left32--; run(); } while (left32);
    }
    pos = p;
    if (np != bgp) { bgp = np; SMS_waitForVBlank(); pal(); }
    flash = 0; vb = 0;
    if (keepcap) keepcap = 0; else caption();
}
static void advance(void) { u16 p = pos + 1; entry(p); if (fent[3]) seek(p); else apply(p); }

/* ---- text ---- */
static void text(u8 x, u8 y, const char *s) { SMS_setNextTileatXY(x, y); while (*s) { SMS_setTile((u16)(*s++ - 32) | SPAL); } }
static void center(u8 y, const char *s) { u8 n = 0; while (s[n]) n++; clr(y, y); text((32 - n) >> 1, y, s); }
static const u16 tens[5] = {10000, 1000, 100, 10, 1};
static void num(u8 x, u8 y, u16 v) {   /* scores are stored /10 */
    u8 i, d; SMS_setNextTileatXY(x, y);
    for (i = 0; i < 5; i++) { d = 16; while (v >= tens[i]) { v -= tens[i]; d++; } SMS_setTile(d | SPAL); }
    SMS_setTile(16 | SPAL);
}
static void hud(void) {
    u8 i;
    text(1, 1, "SCORE"); num(7, 1, score); text(19, 1, "BEST"); num(24, 1, score > sv.hs[0] && !demo && !practice ? score : sv.hs[0]);
    SMS_setNextTileatXY(1, 3);
    for (i = 0; i < 5; i++) { SMS_setTile(i < lives ? T_CAR | SPAL : SPAL); SMS_setTile(i < lives ? (T_CAR + 1) | SPAL : SPAL); }
    text(13, 3, "LENS"); SMS_setNextTileatXY(18, 3);
    for (i = 0; i < LENS_MAX; i++) SMS_setTile((i < lens ? T_FULL : T_EMPTY) | SPAL);
    text(28, 3, "CH"); SMS_setTile((16 + chapno) | SPAL);
}
static void hudclr(void) { clr(0, 3); clr(17, 23); }
static void bar(u8 n) { u8 i; SMS_setNextTileatXY(8, 20); for (i = 0; i < 16; i++) SMS_setTile((i < n ? T_FULL : 0) | SPAL); }
static u8 waitkey(u16 t) { press = 0; while (t--) { tick(); if (press) return press; } return 0; }
static void frames(u8 t) { while (t--) tick(); }
static void hurt(u8 n) { while (n-- && lens) lens--; }

/* ---- cues ---- */
static const char *const cues[6] = {"", "LEFT", "RIGHT", "BRAKE - DOWN", "BOOST - 2", "LAMP - 1"};
static const char *const holds[6] = {"", "", "", "HOLD BRAKE - DOWN", "", "HOLD LAMP - 1"};
static const u8 keys[6] = {0, K_L, K_R, K_D, K_2, K_1};
static const u8 iconx[6] = {0, 32, 192, 112, 112, 112};
static const char *const oops[4] = {"STILL BREATHING.", "THE LENS HELD.", "AGAIN.", "NOT LIKE THIS."};
static void cue(u8 cmd, const char *t) {
    SMS_loadTiles(icons_t + ((u16)(cmd - 1) << 9), T_ICON, 512);
    if (mode == NOCUES && !demo) { sfx(sfx_tick); return; }
    icon_x = iconx[cmd]; icon_on = 2; sfx(sfx_prompt); center(18, t); bar(16);
}
static void show(const char *t) { icon_on = 0; clr(20, 20); center(18, t); }
static void act(u8 cmd) { if (cmd == 4) sfx(sfx_boost); if (cmd == 5) sfx(sfx_lamp); }

static void crash(const ev_t *e) {
    const st_t *s = &sts[stage];
    icon_on = 0; streak = 0; misses++; hurt(2);
    seek(e->fs); while (pos < e->fe) { tick(); advance(); }
    seek(e->fall ? s->fall : s->hit); sfx(sfx_crash); if (!e->fall) shake = 8;
    do { tick(); advance(); } while (pos < (e->fall ? s->fall : s->hit) + 15);
    seek(s->dz); center(18, lens ? oops[misses & 3] : "SOMETHING BROKE BACK THERE.");
    while (pos < s->dz1) { tick(); advance(); }
    frames(6);
}
static void paused(void) {
    u8 st = state;
    SMS_resetPauseRequest(); DI; PSGStop(); PSGSFXStop(); EI; center(23, "PAUSED"); state = 5;
    while (!SMS_queryPauseRequested()) SMS_waitForVBlank();
    SMS_resetPauseRequest(); clr(23, 23); DI; PSGResume(); EI; state = st; vb = 0; press = 0;
}
/* judge one step of an open cue: sets answered to 1 (made it) or 2 (did not) */
static void judge(const ev_t *e, u8 left) {
    u8 k = press & 0x3e, want = keys[step ? e->in2 : e->in1], good = 0; press = 0;
    if (demo) { k = 0; if (left < 9 || e->kind == MASH || (e->kind == COMBO && !step && left < 18)) k = want; }
    switch (e->kind) {
    case MASH:
        if (k & want) { mash++; sfx(sfx_blip); }
        if (mode != NOCUES || demo) bar(mash << 1);
        good = mash >= (mode == HARD ? 11 : 8);
        break;
    case HOLD:
        if (!step) { if (k & want) { step = 1; mash = left; sfx(sfx_blip); } else if (k || left < 6) { answered = 2; } else if (mode != NOCUES) bar(left - 5); }
        else if (!demo && !(prevk & keys[e->in1])) { answered = 2; show("LET GO TOO SOON."); sfx(sfx_bad); return; }
        else { if (mode != NOCUES) bar(16 - left); if (left <= 1) { good = 1; left = mash - 6; } }
        break;
    default:
        if (k & want) {
            if (e->kind == COMBO && !step) { step = 1; cue(e->in2, cues[e->in2]); return; }
            good = 1;
        } else if (e->kind == EITHER && (k & keys[e->in2])) { good = 1; alt = 1; }
        else if (k) answered = 2;
        else if (mode != NOCUES || demo) bar(left);
    }
    if (answered == 2) { show("WRONG."); sfx(sfx_bad); }
    if (!good) return;
    answered = 1; streak++; sfx(sfx_ok);
    score += 10 + left + (mode ? 10 : 0) + (streak > 5 ? 5 : 0);
    if (alt) { score += 30; hurt(1); show("FASTER. THE LENS FELT IT."); }
    else if (e->kind == MASH) show("FREE.");
    else if (left > (mode == HARD ? 5 : 9)) show("CLEAN.");
    else if (left > (mode == HARD ? 1 : 3)) show("GOOD.");
    else { hurt(1); show("BARELY. THE LENS SHIFTED."); }
    hud();
}
/* returns 1 when the chapter is finished, 0 when the run ends / demo aborted */
static u8 drive(void) {
    const st_t *s = &sts[stage]; const ev_t *e; u16 p, op;
    cur = 0; misses = 0; state = 2; icon_on = 0; keepcap = 0;
    hudclr(); hud();
    switch (stage) {
    case 0: case 3: song(SONG_DRIVEA, 1); break;
    case 1: case 5: song(SONG_DRIVEB, 1); break;
    case 6: song(SONG_BOSS, 1); break;
    default: song(SONG_DRIVEC, 1);
    }
    if (!demo && !(sv.unlocked >> stage & 1)) { sv.unlocked |= 1 << stage; save(); }
    seek(s->start);
    if (demo) center(22, "DEMO - PRESS 1 TO START");
    press = 0;
    while (pos < s->end) {
        e = &evs[s->first + cur];
        if (cur < s->n && pos + 1 == e->open && mode == NOCUES && !demo) keepcap = 1;
        tick(); advance(); p = pos;
        if (demo && (press & (K_1 | K_2))) return 0;
        if (SMS_queryPauseRequested()) paused();
        if (STORM) { rng = rng * 5 + 17; if (rng > 251 && !flash) { flash = 2; if (!icon_on) sfx(sfx_thunder); } }
        if (alt && p == evs[s->first + cur - 1].ae) { tick(); alt = 0; seek(evs[s->first + cur - 1].re); continue; }
        if (cur >= s->n) continue;
        op = e->open;
        if (mode == HARD && !demo) { if (e->kind == TAP || e->kind == EITHER) op += 7; else if (e->kind == COMBO) op += 6; }
        if (p == op) {
            answered = 0; press = 0; step = 0; mash = 0; alt = 0;
            cue(e->in1, e->kind == HOLD ? holds[e->in1] : e->kind == MASH ? "HAMMER BOOST - 2 2 2" : e->kind == EITHER ? "LEFT OR RIGHT" : cues[e->in1]);
            if (e->kind == MASH) { bar(0); if (stage == 6) sfx(sfx_claw); }
            if (e->kind == EITHER) icon_x = 112;
        } else if (p > op && p <= e->dead) {
            if (e->kind == EITHER && !answered && !(p & 3)) SMS_loadTiles(icons_t + ((p & 4) ? 512 : 0), T_ICON, 512);
            if (!answered) judge(e, (u8)(e->dead - p));
            if (p == e->dead) {
                if (answered == 1) {
                    cur++; act(e->kind == COMBO ? e->in2 : e->in1);
                    if (alt) { tick(); seek(e->as); }
                } else {
                    crash(e); if (demo) return 0;
                    lives--; hud();
                    if (!lives) return 0;
                    alt = 0; seek(e->cp);
                }
            }
        }
    }
    return 1;
}
static u8 cont(void) {
    u8 n, i;
    song(SONG_OVER, 0); state = 3; clr(17, 23); icon_on = 0;
    if (conts) {
        center(18, "PRESS 1 TO CONTINUE"); text(11, 22, "CREDITS"); SMS_setNextTileatXY(19, 22); SMS_setTile((16 + conts) | SPAL);
        frames(8);
        for (n = 10; n--;) {
            SMS_setNextTileatXY(15, 20); SMS_setTile((16 + n) | SPAL); press = 0;
            for (i = 0; i < 15; i++) { tick(); if (press & K_1) { conts--; lives = 3; score = 0; streak = 0; return 1; } }
        }
    }
    center(18, "GAME OVER"); clr(20, 22); waitkey(75);
    return 0;
}
static void clearstage(void) {
    song(SONG_CLEAR, 0); state = 4; clr(17, 22);
    center(18, "CHAPTER END"); frames(12);
    if (!misses) { score += 100; center(20, "UNTOUCHED   1000"); sfx(sfx_ok); if (lives < 5) lives++; if (lens < LENS_MAX) lens++; }
    else { score += 30; center(20, "SURVIVED   300"); }
    hud(); waitkey(45);
}
/* plays a stretch of film; a button skips it */
static void film(u16 a, u16 b) {
    clr(23, 23); text(12, 23, "1 - SKIP"); seek(a); press = 0;
    while (pos < b) { tick(); if (press & (K_1 | K_2)) return; advance(); }
    waitkey(20);
}
static const char *const names[7] = {"SALT FLATS", "CLIFF ROAD", "THE OLD TUNNEL", "IRON HARBOR", "THE VIADUCT", "STORM CAUSEWAY", "THE DREDGE"};
/* a fork in the road: returns 0 for left, 1 for right; left if she dithers */
static u8 fork(u8 n) {
    const fork_t *f = &forks[n]; u8 t, r = 0;
    state = 7; hudclr(); hud(); seek(f->st);
    center(18, "WHICH WAY?"); center(20, n ? "< HARBOR       VIADUCT >" : "< COAST         TUNNEL >");
    press = 0;
    for (t = 0; t < 150; t++) { tick(); if (pos < f->en) advance(); if (press & (K_L | K_R)) break; press = 0; }
    r = press & K_R ? 1 : 0; route = r; sfx(sfx_ok);
    seek(r ? f->r : f->l); center(18, names[(n ? 3 : 1) + r]);
    for (t = 0; t < 7; t++) { tick(); advance(); }
    frames(6);
    return r;
}
static void row(u8 y, u8 i) {
    u8 j; text(6, y, " "); SMS_setNextTileatXY(6, y); SMS_setTile((17 + i) | SPAL); SMS_setNextTileatXY(9, y);
    for (j = 0; j < 3; j++) SMS_setTile((u16)(sv.nm[i][j] - 32) | SPAL);
    num(15, y, sv.hs[i]); text(23, y, sv.end[i] == 1 ? "LIT" : sv.end[i] == 2 ? "KEPT" : "    ");
}
static void table(void) { u8 i; clr(17, 23); for (i = 0; i < 5; i++) row(18 + i, i); waitkey(120); }
/* a place in the table: three initials with the pad */
static void enter(u8 e) {
    u8 i, j, c = 0; u16 t = 0;
    for (i = 0; i < 5 && score <= sv.hs[i]; i++);
    if (i == 5) return;
    for (j = 4; j > i; j--) { sv.hs[j] = sv.hs[j - 1]; memcpy(sv.nm[j], sv.nm[j - 1], 3); sv.end[j] = sv.end[j - 1]; }
    sv.hs[i] = score; sv.end[i] = e; memset(sv.nm[i], 'A', 3); state = 8;
    clr(17, 23); center(17, "BEST RUN - SIGN IT"); press = 0;
    while (c < 3 && t++ < 900) {
        for (j = 0; j < 5; j++) row(18 + j, j);
        SMS_setNextTileatXY(9 + c, 18 + i); if (t & 2) SMS_setTile(SPAL);
        tick();
        if (press & K_U) sv.nm[i][c] = sv.nm[i][c] == 'Z' ? 'A' : sv.nm[i][c] + 1;
        if (press & K_D) sv.nm[i][c] = sv.nm[i][c] == 'A' ? 'Z' : sv.nm[i][c] - 1;
        if ((press & K_L) && c) c--;
        if (press & (K_R | K_1 | K_2)) { c++; sfx(sfx_blip); }
        press = 0;
    }
    save(); table();
}
static void ending(void) {
    u8 good = lens >= LENS_OK;
    state = 6; hudclr(); song(SONG_ENDING, 1);
    if (good) film(ENDA0, ENDA1); else film(ENDB0, ENDB1);
    won = good ? 1 : 2; waitkey(45);
    clr(17, 23); center(18, "STORMLAMP RUN"); center(20, "ORIGINAL STORY, ART AND MUSIC"); center(22, "THANK YOU FOR PLAYING"); waitkey(90);
    clr(17, 23); center(18, "FINAL SCORE"); num(13, 20, score);
    center(22, good ? "THE LENS SURVIVED THE ROAD." : "THE LENS DID NOT. YOU DID."); waitkey(150);
    enter(won);
}
static const char *const modes[3] = {"NORMAL ", "HARD   ", "NO CUES"};
static void menu(void) {
    u8 i;
    for (i = 0; i < 4; i++) text(9, 17 + (i << 1), i == sel ? ">" : " ");
    text(11, 17, "START"); text(11, 19, "MODE"); text(16, 19, modes[sv.mode]); text(11, 21, "CHAPTERS"); text(11, 23, "SCORES");
}
/* pick any chapter already reached; returns 255 to go back */
static u8 chapters(void) {
    u8 i, c = 0;
    clr(17, 23);
    for (;;) {
        for (i = 0; i < 7; i++) { text(6, 17 + i, i == c ? ">" : " "); text(8, 17 + i, sv.unlocked >> i & 1 ? names[i] : "- - -"); }
        press = 0; while (!press) tick();
        sfx(sfx_blip);
        if (press & K_U) c = c ? c - 1 : 6;
        if (press & K_D) c = c == 6 ? 0 : c + 1;
        if (press & K_2) return 255;
        if ((press & K_1) && (sv.unlocked >> c & 1)) return c;
    }
}
/* 1 = play, 2 = one chapter, 0 = nobody there: run the demo */
static u8 title(void) {
    u16 t = 0;
    state = 0; hudclr(); song(SONG_TITLE, 1); seek(TITLE0); press = 0;
    text(10, 1, "BEST"); num(15, 1, sv.hs[0]); center(3, "AN ORIGINAL HOMEBREW  2026"); menu();
    for (;;) {
        tick(); if (pos < TITLE1) advance();
        rng += 13; t++;
        if (press) {
            t = 0;
            if (press & K_U) sel = sel ? sel - 1 : 3;
            if (press & K_D) sel = sel == 3 ? 0 : sel + 1;
            if (sel == 1 && (press & (K_L | K_R | K_1 | K_2))) { sv.mode = sv.mode == 2 ? 0 : sv.mode + 1; save(); }
            else if (press & (K_1 | K_2)) {
                sfx(sfx_ok);
                if (sel == 0) return 1;
                if (sel == 2) { stage = chapters(); if (stage != 255) return 2; }
                if (sel == 3) table();
                clr(17, 23);
            }
            menu(); sfx(sfx_blip); press = 0;
        }
        if (t > 330) return 0;
    }
}
static void newrun(void) { mode = sv.mode; lives = mode == HARD ? 3 : 4; conts = mode == HARD ? 1 : 3; score = 0; streak = 0; won = 0; lens = LENS_MAX; alt = 0; }
static u8 play(u8 st) {                 /* one chapter with its retries; 0 = the run is over */
    stage = st;
    while (!drive()) if (!cont()) return 0;
    clearstage(); chapno++;
    return 1;
}
static const u8 demos[4] = {0, 3, 1, 5};
void main(void) {
    u8 x, y, m; u16 t = CELL0;
    SMS_displayOff();
    SMS_useFirstHalfTilesforSprites(1); SMS_setSpriteMode(SPRITEMODE_TALL);
    SMS_VDPturnOffFeature(VDPFEATURE_LEFTCOLBLANK);
    SMS_loadTiles(font_t, 0, font_t_size); SMS_loadTiles(misc_t, T_CAR, misc_t_size); SMS_loadTiles(rain_t, T_RAIN, rain_t_size);
    SMS_loadSpritePalette(spr_pal); SMS_loadBGPalette(zero); SMS_setBackdropColor(0);
    clr(0, 23);
    SMS_setNextTileatXY(0, WY - 1); for (x = 0; x < 32; x++) SMS_setTile(T_TOP | SPAL);
    for (y = 0; y < 11; y++) for (x = 0; x < 32; x++) SMS_setTile(t++);
    for (x = 0; x < 32; x++) SMS_setTile(T_BOT | SPAL);
    memset(shown, 0xff, sizeof shown); load(); sprites(); SMS_copySpritestoSAT();
    SMS_setFrameInterruptHandler(isr);
    SMS_displayOn();
    vb = 0; while (!vb); vb = 0; while (!vb) calib++;       /* how long is a frame? */
    pal50 = calib > CALIB_PAL;
    for (;;) {
        demo = 0; practice = 0; chapno = 1;
        m = title();
        if (!m) { demo = 1; newrun(); mode = NORMAL; stage = demos[demono++ & 3]; drive(); alt = 0; continue; }
        newrun();
        if (m == 2) { practice = 1; chapno = stage < 3 ? (stage ? 2 : 1) : stage < 5 ? 3 : stage - 1; play(stage); continue; }
        state = 1; hudclr(); song(SONG_DRIVEB, 1); film(OPENING0, OPENING1);
        if (!play(0)) goto dead;
        if (!play(fork(0) ? 2 : 1)) goto dead;
        state = 1; hudclr(); song(SONG_QUIET, 1); film(QUIET0, QUIET1);
        if (!play(fork(1) ? 4 : 3)) goto dead;
        if (!play(5) || !play(6)) goto dead;
        ending(); continue;
dead:   enter(0);
    }
}
SMS_EMBED_SEGA_ROM_HEADER(9999, 0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(2, 0, "Homebrew", "Stormlamp Run", "Original interactive anime film");
