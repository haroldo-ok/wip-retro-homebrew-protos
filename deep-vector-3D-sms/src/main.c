/* DEEP VECTOR 3-D - Sega Master System. SegaScope 3-D glasses / red-cyan / 2D.
   Two name tables + two sprite tables, one per eye; the frame interrupt flips eyes.
   Levels are streams of prerendered polygon frames; mirror symmetry lets both eyes share tiles. */
#include "SMSlib.h"
#include "PSGlib.h"
#include "data.h"
typedef signed char s8; typedef int s16;
__sfr __at 0xBF VDPC; __sfr __at 0xBE VDPD; __sfr __at 0x7E VCNT;
volatile __at (0xFFF8) u8 SHUTTER;

/* ---------- state ---------- */
volatile u8 eye, vb, isr_vdp;       /* eye currently shown: 0 left, 1 right */
u8 mode, swapeye;                   /* mode 0 = LCD glasses, 1 = red/cyan, 2 = 2D */
u8 pals[2][32];                     /* CRAM image per eye */
u8 mus_bank;
u8 satY[66]; u8 xnL[130], xnR[130]; u8 nsp;
u8 upbuf[720]; u8 *up_ptr; volatile u8 up_left;
u8 *nt_src; u8 nt_xor;
u8 *cp_src; u16 cp_dst; u8 cp_n;
u8 world, state, lives_dummy;
u8 clip, cf, clip_len, pairt, swapping, second, rec_b, paused;
u8 *nt_a; u8 *nt_b; u16 rec;
u8 script_pos, frames_shown;
u16 pairs, score, hiscore; u8 shield, inv, dead_t, overrun, ovA, need;
s16 px, py, vx, vy; u8 bank_pose, ship_buf, ship_pose, firecd;
u8 msg_t, boss_on, boss_hp, boss_in, boss_t, boss_flash, win_t, orb_on; s16 bx, by; u8 orb_d; s8 orb_x, orb_y;
u16 rng; u8 kills, god;
typedef struct { u8 on, t, type, hp; u8 d; s8 x, y, x0, y0; u8 ph; } Enemy;
typedef struct { u8 on, d; s8 x, y; } Shot;
typedef struct { u8 on; u8 d; s16 x, y, vx, vy; } EShot;
Enemy en[4]; Shot sh[4]; EShot es[4];

/* ---------- interrupt ---------- */
void isr(void) {
    if (isr_vdp) {
        __asm
        ld   a,(_mode)
        cp   a,#2
        ld   a,(_eye)
        jr   z,1$            ; 2D: the pair is just a double buffer
        ld   hl,#_swapeye
        xor  a,(hl)
        ld   (0xFFF8),a      ; a = OLD eye: old right(1) -> now show left, bit0=1 opens left
1$:     ld   a,(_eye)
        xor  a,#1
        ld   (_eye),a
        ld   bc,#0xFFFF      ; R2,R5 for left
        ld   hl,#_pals
        jr   z,2$
        ld   bc,#0xFDEF
        ld   hl,#_pals+32
2$:     ld   a,b
        out  (0xBF),a
        ld   a,#0x82
        out  (0xBF),a
        ld   a,c
        out  (0xBF),a
        ld   a,#0x85
        out  (0xBF),a
        xor  a,a
        out  (0xBF),a
        ld   a,#0xC0
        out  (0xBF),a
        ld   bc,#0x20BE
3$:     outi
        jp   nz,3$
        __endasm;
    }
    vb++;
    {
        u8 b = ROM_bank_to_be_mapped_on_slot2;
        ROM_bank_to_be_mapped_on_slot2 = mus_bank;
        PSGFrame();
        PSGSFXFrame();
        ROM_bank_to_be_mapped_on_slot2 = b;
    }
}

/* ---------- VDP helpers: each unit runs with interrupts off, display-safe pacing ---------- */
void vcopy_raw(void) __naked {   /* cp_n bytes from cp_src to cp_dst */
    __asm
    ld   hl,(_cp_src)
    ld   de,(_cp_dst)
    ld   a,(_cp_n)
    ld   b,a
    ld   c,#0xBE
    di
    ld   a,e
    out  (0xBF),a
    ld   a,d
    out  (0xBF),a
    nop
1$: outi
    nop
    jp   nz,1$
    ei
    ret
    __endasm;
}
void vcopy(u16 dst, const u8 *src, u16 n) {
    cp_dst = dst | 0x4000;
    while (n) { u8 k = n > 64 ? 64 : (u8)n; cp_src = (u8*)src; cp_n = k; vcopy_raw(); src += k; cp_dst += k; n -= k; }
}
void upload(void) __naked {      /* tiles from up_ptr until done or the beam nears VBlank */
    __asm
1$: ld   a,(_up_left)
    or   a,a
    ret  z
    ld   a,(_isr_vdp)
    or   a,a
    jr   z,2$
    in   a,(0x7E)
    cp   a,#180
    jr   c,2$
    cp   a,#193
    ret  c
2$: ld   hl,(_up_ptr)
    ld   a,(hl)
    ld   (0xFFFF),a
    inc  hl
    ld   e,(hl)
    inc  hl
    ld   d,(hl)
    inc  hl
    ld   a,(hl)
    inc  hl
    ld   b,(hl)
    inc  hl
    ld   (_up_ptr),hl
    ex   de,hl
    ld   c,#0xBF
    di
    out  (0xBF),a
    out  (c),b
    dec  c
    .rept 32
    outi
    nop
    nop
    nop
    .endm
    ei
    ld   hl,#_up_left
    dec  (hl)
    jp   1$
    __endasm;
}
void nt_left(void) __naked {     /* runs, as rendered; nt_xor=8 writes them to the right eye's table */
    __asm
    ld   hl,(_nt_src)
1$: ld   a,(hl)
    inc  hl
    or   a,a
    jr   z,3$
    add  a,a
    ld   b,a
    ld   e,(hl)
    inc  hl
    ld   a,(_nt_xor)
    xor  a,(hl)
    inc  hl
    ld   d,a
    ld   c,#0xBE
    di
    ld   a,e
    out  (0xBF),a
    ld   a,d
    out  (0xBF),a
    nop
2$: outi
    nop
    jp   nz,2$
    ei
    jp   1$
3$: ld   (_nt_src),hl
    ret
    __endasm;
}
void nt_right(void) __naked {    /* same runs mirrored: column 31-c, tile flip toggled */
    __asm
    ld   hl,(_nt_src)
1$: ld   a,(hl)
    inc  hl
    or   a,a
    jr   z,3$
    ld   b,a
    ld   a,(hl)
    inc  hl
    xor  a,#0x3E
    ld   e,a
    ld   a,(hl)
    inc  hl
    xor  a,#0x08
    ld   d,a
    di
2$: ld   a,e
    out  (0xBF),a
    ld   a,d
    out  (0xBF),a
    ld   a,(hl)
    inc  hl
    nop
    nop
    out  (0xBE),a
    ld   a,(hl)
    inc  hl
    xor  a,#2
    nop
    out  (0xBE),a
    dec  de
    dec  de
    djnz 2$
    ei
    jp   1$
3$: ld   (_nt_src),hl
    ret
    __endasm;
}

/* ---------- text (sprite palette, both eyes, screen depth) ---------- */
static u8 line[64];
u8 glyph(char c) {
    if (c >= 'A' && c <= 'Z') return 100 + (c - 'A');
    if (c >= '0' && c <= '9') return 126 + (c - '0');
    if (c == '-') return 137; if (c == '.') return 138; if (c == '#') return 139;
    return 136;
}
void put_line(u8 x, u8 y, u8 n) {
    u16 a = 0x3800 + ((u16)y << 6) + (x << 1);
    vcopy(a, line, n << 1); vcopy(a ^ 0x0800, line, n << 1);
}
void text(u8 x, u8 y, const char *s) {
    u8 n = 0; u8 *p = line;
    while (*s) { *p++ = glyph(*s++); *p++ = 0x08; n++; }
    put_line(x, y, n);
}
void number(u8 x, u8 y, u16 v) {   /* 5 digits plus a trailing zero */
    u8 i = 5, d; static const u16 pw[5] = {10000, 1000, 100, 10, 1}; u8 *p = line;
    for (i = 0; i < 5; i++) { d = 126; while (v >= pw[i]) { v -= pw[i]; d++; } *p++ = d; *p++ = 0x08; }
    *p++ = 126; *p = 0x08; put_line(x, y, 6);
}
void bar(u8 x, u8 y, u8 v, u8 max) {
    u8 i; u8 *p = line; for (i = 0; i < max; i++) { *p++ = i < v ? 139 : 137; *p++ = 0x08; } put_line(x, y, max);
}

/* ---------- palettes ---------- */
void set_pal(const u8 *bg, u8 fade) {   /* fade 0..3 (3 = full) */
    u8 i, c, r, g, b, y; 
    for (i = 0; i < 32; i++) {
        c = i < 16 ? bg[i] : spr_pal[i - 16];
        r = c & 3; g = (c >> 2) & 3; b = c >> 4;
        y = 3 - fade; r = r > y ? r - y : 0; g = g > y ? g - y : 0; b = b > y ? b - y : 0;
        if (mode == 1) {                          /* red/cyan: left eye red, right eye cyan */
            y = (r + g + b + 1) / 3;
            pals[0][i] = r > y ? r : y;
            pals[1][i] = ((g > y ? g : y) << 2) | ((b > y ? b : y) << 4);
        } else pals[0][i] = pals[1][i] = r | (g << 2) | (b << 4);
    }
}
void wait_vb(u8 n) { while (n--) { u8 v = vb; while (vb == v); } }
void fade_in(const u8 *p) { u8 i; for (i = 0; i < 4; i++) { set_pal(p, i); wait_vb(4); } }
void fade_out(const u8 *p) { u8 i = 4; while (i--) { set_pal(p, i); wait_vb(4); } }

/* ---------- sound ---------- */
void music(u8 n) {
    __asm__("di"); PSGStop(); mus_bank = (u8)mus_tab[n << 1];
    if (n == MUS_WIN || n == MUS_OVER) PSGPlayNoRepeat((void*)mus_tab[(n << 1) + 1]); else PSGPlay((void*)mus_tab[(n << 1) + 1]);
    __asm__("ei");
}
#define SFX(s) do { __asm__("di"); PSGSFXPlay((void*)(s), SFX_CHANNELS2AND3); __asm__("ei"); } while (0)

/* ---------- screens ---------- */
void screen_off(void) {
    u16 i; 
    wait_vb(1); isr_vdp = 0; SMS_displayOff(); SHUTTER = 1;
    line[0] = 136; line[1] = 0x08; for (i = 2; i < 64; i++) line[i] = line[i - 2];
    for (i = 0; i < 28; i++) { vcopy(0x3000 + (i << 6), line, 64); vcopy(0x3800 + (i << 6), line, 64); }
    line[0] = 0xD0; vcopy(0x3F00, line, 1); vcopy(0x3700, line, 1);
    SMS_mapROMBank(SPR_BANK); vcopy(100*32, (u8*)A_FONT, 40 * 32);
}
void screen_on(void) {
    set_pal(world_pal, 0); eye = 1; wait_vb(1);
    __asm__("di"); VDPC = 0x00; VDPC = 0xC0; { u8 i; for (i = 0; i < 32; i++) VDPD = 0; } __asm__("ei");
    SMS_displayOn(); isr_vdp = 1; wait_vb(2);
}
static u16 keys, keyp;
void read_keys(void) { u16 k = SMS_getKeysStatus(); keyp = k & ~keys; keys = k; }

void title_text(void) {
    static const char *const m[3] = {"SEGA 3-D GLASSES", "RED-CYAN GLASSES", "2D - NO GLASSES "};
    text(8, 21, m[mode]); text(8, 22, swapeye ? "SWAPPED" : "NORMAL ");
}
static u8 menu;
void title_load(void) {
    u16 n, i; u8 *p; u8 j;
    screen_off();
    SMS_mapROMBank((u8)title_loc[0]); p = (u8*)title_loc[1]; n = *(u16*)p; p += 2;
    for (i = 0; i < n; ) {           /* list is in ROM: copy a slice to RAM, then upload */
        u8 k = n - i > 100 ? 100 : (u8)(n - i); u16 z = (u16)k * 5, q;
        SMS_mapROMBank((u8)title_loc[0]); for (q = 0; q < z; q++) upbuf[q] = p[q];
        p += z; up_ptr = upbuf; up_left = k; upload(); i += k;
    }
    SMS_mapROMBank((u8)title_loc[2]); p = (u8*)title_loc[3];
    for (j = 0; j < 18; j++) { vcopy(0x3840 + ((u16)j << 6), p + ((u16)j << 6), 64);
        vcopy(0x3040 + ((u16)j << 6), p + (mode == 2 ? 0 : 1152) + ((u16)j << 6), 64); }
}
void title_eye2(void) {      /* 2D mode shows the left picture in both tables */
    u8 j; u8 *p = (u8*)title_loc[3] + (mode == 2 ? 0 : 1152);
    SMS_mapROMBank((u8)title_loc[2]);
    for (j = 0; j < 18; j++) vcopy(0x3040 + ((u16)j << 6), p + ((u16)j << 6), 64);
}
void title(void) {
    u8 t = 0;
    title_load();
    text(3, 20, "START GAME"); text(3, 21, "VIEW"); text(3, 22, "EYES");
    text(18, 20, "HI"); number(21, 20, hiscore); title_text(); menu = 0;
    screen_on(); music(MUS_TITLE); fade_in(title_pal); read_keys(); state = 0;
    for (;;) {
        wait_vb(1); t++; rng += 77 + VCNT; read_keys();
        if (keyp & PORT_A_KEY_UP) { menu = menu ? menu - 1 : 2; SFX(sfx_tick); }
        if (keyp & PORT_A_KEY_DOWN) { menu = menu == 2 ? 0 : menu + 1; SFX(sfx_tick); }
        text(1, 20, menu == 0 && (t & 16) ? "#" : " "); text(1, 21, menu == 1 && (t & 16) ? "#" : " "); text(1, 22, menu == 2 && (t & 16) ? "#" : " ");
        if (keyp & (PORT_A_KEY_1 | PORT_A_KEY_2 | PORT_A_KEY_LEFT | PORT_A_KEY_RIGHT)) {
            if (menu == 0) { if (keyp & (PORT_A_KEY_1 | PORT_A_KEY_2)) break; }
            else {
                if (menu == 1) { if (keyp & PORT_A_KEY_LEFT) mode = mode ? mode - 1 : 2; else mode = mode == 2 ? 0 : mode + 1; title_eye2(); set_pal(title_pal, 3); }
                else swapeye ^= 1;
                SFX(sfx_tick); title_text();
            }
        }
    }
    fade_out(title_pal);
}

/* ---------- prerendered stream player ---------- */
static const u8 script0[] = {0,0,0,0x10,0,0,0,3,0x20,0,0,0,1,0x10,0,0,2,0x82,0x30,0,0,0,4,0x20,0,0,5,0x40,0,0,0,3,0x81,0x10,0,0,4,0x30,0,0,0,0xFF};
static const u8 script1[] = {0,0,0,0x20,0,0,5,0x40,0,0,1,0x14,0x82,0x30,0,0,0,3,0x45,0,0x21,0x10,0,0,0x84,0x32,0,0x40,0,0,3,0x25,0,0x11,0,0,0x44,0,0,0xFF};
static const u8 script2[] = {0,0,0,0x30,0,0,3,0x44,0x82,0x20,0,0,5,0x41,0x13,0,0x30,0,0,0x84,0x42,0x25,0,0x40,0,0,0x33,0x14,0x81,0x40,0,0,0x25,0x43,0x32,0x14,0,0,0,0xFF};
static const u8 *const scripts[3] = {script0, script1, script2};
static const u8 pace[3] = {3, 2, 2};        /* eye pairs per prerendered frame */

void spawn_wave(u8 w);
void next_clip(void) {
    u8 op;
    if (boss_on || win_t || dead_t) op = 0;
    else {
        op = scripts[world][script_pos];
        if (op == 0xFF) { op = 0; boss_in = 1; }
        else script_pos++;
        if (op & 0x80) { orb_on = 1; orb_d = 47; orb_x = (s8)((rng & 63) - 32); orb_y = 0; }
        else if (op & 0x70) spawn_wave(op >> 4);
        op &= 7;
    }
    clip = op; cf = 0; clip_len = op ? 36 : 6; rec = clip_first[world * 6 + op];
}
void copy_ram(void) __naked {   /* cp_dst bytes from cp_src into upbuf */
    __asm
    ld   hl,(_cp_src)
    ld   de,#_upbuf
    ld   bc,(_cp_dst)
    ldir
    ret
    __endasm;
}
void load_rec(void) {
    u8 n; u16 z; u8 *p;
    if (cf == clip_len) next_clip();
    rec_b = rec_bank[rec]; SMS_mapROMBank(rec_b); p = (u8*)rec_ptr[rec];
    n = *p++; z = (u16)n * 5;
    if (z) { cp_src = p; cp_dst = z; copy_ram(); p += z; }
    nt_a = p; nt_b = 0; up_ptr = upbuf; up_left = n; rec++;
}

void load_world(void) {
    u8 *p; u16 z; u8 b;
    screen_off();
    b = (u8)snap[world << 1]; SMS_mapROMBank(b); p = (u8*)snap[(world << 1) + 1];
    z = (u16)(*p) * 5; up_left = *p++; cp_src = p; cp_dst = z; copy_ram(); up_ptr = upbuf; upload();
    SMS_mapROMBank(b); nt_src = p + z; nt_xor = 0; nt_left();
    nt_src = p + z; if (mode == 2) { nt_xor = 8; nt_left(); nt_xor = 0; } else nt_right();
    SMS_mapROMBank(SPR_BANK);
    { static const u16 ea[3] = {A_EN0, A_EN1, A_EN2}; vcopy(16 * 32, (u8*)ea[world], 48 * 32); }
    vcopy(72 * 32, (u8*)A_COMMON, 28 * 32);
    vcopy(0, (u8*)A_SHIP + 7 * 256, 256); ship_pose = 7; ship_buf = 0;
}

/* ---------- sprites ---------- */
static u8 sp_cols, sp_pat; static s16 sp_x; static u8 sp_y; static s8 sp_d;
static u8 sp_la, sp_rb;
void spr_emit(void) __naked {      /* append sp_cols sprites to both eyes' tables */
    __asm
    ld   a,(_nsp)
    ld   e,a
    ld   d,#0
    ld   hl,#_satY
    add  hl,de
    ld   a,(_sp_cols)
    ld   b,a
    ld   a,(_sp_y)
    dec  a
1$: ld   (hl),a
    inc  hl
    djnz 1$
    ld   hl,#_xnL
    add  hl,de
    add  hl,de
    push de
    ld   a,(_sp_la)
    ld   c,a
    call 5$
    pop  de
    ld   hl,#_xnR
    add  hl,de
    add  hl,de
    ld   a,(_sp_rb)
    ld   c,a
    call 5$
    ld   hl,#_nsp
    ld   a,(_sp_cols)
    add  a,(hl)
    ld   (hl),a
    ret
5$: ld   a,(_sp_cols)
    ld   b,a
    ld   a,(_sp_pat)
    ld   d,a
    ld   a,c
6$: ld   (hl),a
    inc  hl
    ld   (hl),d
    inc  hl
    inc  d
    inc  d
    add  a,#8
    djnz 6$
    ret
    __endasm;
}
void spr(void) {     /* one 16-pixel row of sp_cols sprites at sp_x,sp_y, disparity sp_d */
    s16 a = sp_x - sp_d, b = mode == 2 ? a : sp_x + sp_d;
    s16 lim = 255 - (sp_cols << 3);
    if (a >= 0 && b >= 0 && a <= lim && b <= lim) {
        if (nsp + sp_cols <= 60) { sp_la = (u8)a; sp_rb = (u8)b; spr_emit(); }
    } else {                           /* clipped at an edge: column by column */
        u8 n = sp_cols, p = sp_pat; sp_cols = 1;
        for (; n; n--) {
            if (nsp < 60 && a >= 0 && b >= 0 && a < 249 && b < 249) { sp_la = (u8)a; sp_rb = (u8)b; spr_emit(); }
            a += 8; b += 8; sp_pat += 2;
        }
        sp_pat = p;
    }
}
s16 proj(s8 v, u8 s) __naked {     /* (v * s) >> 8, sign-symmetric; v in A, s in L, result in DE */
    (void)v; (void)s;
    __asm
    ld   e,l
    ld   d,#0
    ld   l,d
    or   a,a
    jp   m,2$
    ld   h,a
    call 3$
    ld   e,h
    ret
2$: neg
    ld   h,a
    call 3$
    ld   a,h
    or   a,a
    ld   e,a
    ret  z
    neg
    ld   e,a
    ld   d,#0xFF
    ret
3$: .rept 8
    add  hl,hl
    jr   nc,.+3
    add  hl,de
    .endm
    ret
    __endasm;
}
static const u8 en_cols[5] = {1, 2, 2, 3, 4}, en_off[5] = {0, 2, 6, 10, 16}, en_off2[5] = {32, 34, 38, 42, 16}, en_half[5] = {4, 8, 8, 12, 16};
void draw_enemy(Enemy *e) {
    u8 d = e->d, k, s; s16 x, y;
    s = sc[d]; x = 128 + proj(e->x, s); y = 96 + proj(e->y, s);
    sp_d = dispt[d]; 
    if (e->on == 2) { sp_cols = 2; sp_pat = 72 + ((e->t >> 2) << 2); sp_x = x - 8; sp_y = (u8)y - 8; spr(); return; }
    k = d < 3 ? 4 : d < 8 ? 3 : d < 15 ? 2 : d < 26 ? 1 : 0;
    sp_cols = en_cols[k]; sp_x = x - en_half[k]; 
    sp_pat = 16 + ((e->t & 8) ? en_off2[k] : en_off[k]);
    if (k == 4) { sp_y = (u8)y - 16; spr(); sp_y += 16; sp_pat += 8; spr(); }
    else { sp_y = (u8)y - 8; spr(); }
}
void sat_send(u8 r) {
    u16 base = r ? 0x7700 : 0x7F00;
    cp_src = satY; cp_dst = base; cp_n = nsp + 1; vcopy_raw();
    if (nsp) { cp_src = r ? xnR : xnL; cp_dst = base | 0x80; cp_n = nsp << 1; vcopy_raw(); }
}

/* ---------- game logic: runs once per eye pair (30 Hz) ---------- */
#define SIN(a) ((s8)sint[(a) & 63])
u8 rnd(void) { rng = (rng >> 1) ^ ((rng & 1) ? 0xB400 : 0); return (u8)rng; }
u8 absd(s8 a, s8 b) { s16 d = a - b; return (u8)(d < 0 ? -d : d); }
void hud_score(void) { number(8, 1, score); }
void hud_shield(void) { bar(9, 22, shield, 5); }
void addscore(u8 n) { score += n; if (score > hiscore) hiscore = score; hud_score(); }
void hurt(void) {
    if (inv || dead_t || win_t) return;
    if (!god) shield--; inv = 45; hud_shield();
    if (!shield) { dead_t = 1; SFX(sfx_bigboom); } else SFX(sfx_hurt);
}
u8 blocked(u8 k, s8 x, s8 y, u8 mx, u8 my) {   /* obstacle solid at x,y grown by mx,my? */
    u8 ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
    switch (k) {
    case 1: return y + (s8)my > 0;
    case 2: return y - (s8)my < 0;
    case 3: return ax < 32 + mx;
    case 4: return ax + mx > 37;
    case 5: return ay < 17 + my;
    }
    return 0;
}
void spawn_wave(u8 w) {
    u8 i; Enemy *e = en; static const s8 wx[4][4] = {{-55, -18, 18, 55}, {-50, 50, -50, 50}, {0, 0, 0, 0}, {-60, 60, 0, 0}};
    static const s8 wy[4][4] = {{0, 0, 0, 0}, {-28, 28, 28, -28}, {0, 0, 0, 0}, {-20, -20, 20, -32}};
    for (i = 0; i < 4; i++, e++) {
        if (e->on) continue;
        e->on = 1; e->t = 0; e->type = w; e->d = 47; e->x0 = wx[w - 1][i]; e->y0 = wy[w - 1][i]; e->x = e->x0; e->y = e->y0; e->hp = i * 6; e->ph = i << 4;
    }
}
void fire_at(s8 x, s8 y, u8 d, s8 spread) {
    u8 i, t; EShot *s = es; s16 tx, ty;
    for (i = 0; i < 4; i++, s++) if (!s->on) {
        s->on = 1; s->d = d; t = d; if (!t) t = 1;
        s->x = (s16)x << 6; s->y = (s16)y << 6;
        tx = px >> 4; ty = py >> 4; tx += spread; 
        s->vx = ((tx - x) << 6) / (s16)t; s->vy = ((ty - y) << 6) / (s16)t; return;
    }
}
void game_logic(void) {
    u8 i, j, od, sx8; s16 a; s8 X, Y; Enemy *e; Shot *s; EShot *q;
    pairs++; rnd(); nsp = 0;
    /* ship */
    if (!dead_t) {
        a = win_t > 40 ? 0 : keys;
        if (a & PORT_A_KEY_LEFT) { if (vx > -56) vx -= 14; } else if (vx < 0) vx += 7;
        if (a & PORT_A_KEY_RIGHT) { if (vx < 56) vx += 14; } else if (vx > 0) vx -= 7;
        if (a & PORT_A_KEY_UP) { if (vy > -48) vy -= 12; } else if (vy < 0) vy += 6;
        if (a & PORT_A_KEY_DOWN) { if (vy < 48) vy += 12; } else if (vy > 0) vy -= 6;
        px += vx; py += vy;
        if (px > 78 * 16) { px = 78 * 16; vx = 0; } if (px < -78 * 16) { px = -78 * 16; vx = 0; }
        if (py > 46 * 16) { py = 46 * 16; vy = 0; } if (py < -48 * 16) { py = -48 * 16; vy = 0; }
    }
    X = (s8)(px >> 4); Y = (s8)(py >> 4);
    od = clip && cf <= 31 && cf ? obd[cf] : 255;      /* depth of the wall on screen */
    if (inv) inv--;
    if (dead_t) {
        dead_t++;
        if (dead_t < 40) { sp_cols = 2; sp_d = 0; sp_pat = 72 + (((dead_t >> 2) % 3) << 2); sp_x = 120 + X + (s8)((rng & 15) - 8); sp_y = 88 + Y + (s8)(((rng >> 4) & 7) - 4); spr(); }
    } else {
        i = vx < -40 ? 0 : vx < -12 ? 1 : vx > 40 ? 4 : vx > 12 ? 3 : 2;
        bank_pose = i + (vy < -20 ? 10 : vy > 20 ? 0 : 5);
        if (!(inv & 4)) { sp_cols = 4; sp_d = 0; sp_pat = ship_buf; sp_x = 112 + X; sp_y = 88 + Y; spr(); }
        /* aiming mark, floating at mid depth */
        i = sc[14]; sp_cols = 1; sp_pat = 92; sp_d = dispt[14]; sp_x = 124 + proj(X, i); sp_y = 89 + (u8)proj(Y, i); spr();
        if (clip && cf >= 30 && cf <= 31 && blocked(clip, X, Y, 9, 4)) hurt();
        if (firecd) firecd--;
        if ((keys & (PORT_A_KEY_1 | PORT_A_KEY_2)) && !firecd && !win_t) {
            s = sh; for (i = 0; i < 4; i++, s++) if (!s->on) { s->on = 1; s->d = 1; s->x = X; s->y = Y; firecd = 5; SFX(sfx_shot); break; }
        }
    }
    /* player's shots */
    s = sh;
    for (i = 0; i < 4; i++, s++) if (s->on) {
        s->d += 3; 
        if (s->d > 44 || (od != 255 && s->d + 1 >= od && s->d < od + 4 && blocked(clip, s->x, s->y, 0, 0))) { s->on = 0; continue; }
        if (boss_on == 2 && s->d >= 5 && s->d <= 9) {
            if (absd(s->x, (s8)bx) < 32 && absd(s->y, (s8)by) < 27) {
                s->on = 0; boss_flash = 3; addscore(1);
                if (boss_hp) { boss_hp--; if (!(boss_hp & 3)) bar(23, 22, boss_hp >> 2, 7); 
                    if (!boss_hp) { boss_on = 3; boss_t = 0; addscore(200); SFX(sfx_bigboom); for (j = 0; j < 4; j++) es[j].on = 0; } else SFX(sfx_tick); }
                continue;
            }
        }
        sx8 = sc[s->d]; sp_cols = 1; sp_pat = s->d < 10 ? 84 : 86; sp_d = dispt[s->d]; sp_x = 124 + proj(s->x, sx8); sp_y = 88 + (u8)proj(s->y, sx8); spr();
    }
    /* enemies */
    e = (pairs & 1) ? en : en + 3;
    for (i = 0; i < 4; i++) {
        if (e->on == 2) { if (++e->t >= 12) e->on = 0; else draw_enemy(e); }
        else if (e->on) {
            if (e->hp) e->hp--;                  /* staggered entry */
            else {
                e->t++;
                switch (e->type) {
                case 1: e->y = e->y0 + (SIN(e->t + e->ph) >> 2); break;
                case 2: if (e->t & 1) { if (e->x < X) e->x++; else e->x--; if (e->y < Y) e->y++; else e->y--; } break;
                case 3: e->x = SIN(e->t + e->ph) >> 1; e->y = SIN(e->t + e->ph + 16) >> 2; break;
                default: e->x = e->x0 + (SIN((e->t << 1) + e->ph) >> 3);
                }
                if (e->type == 4 && e->d == 14 && e->t < 90) { if ((e->t & 31) == 20) fire_at(e->x, e->y, 14, 0); }
                else {
                    e->d--; if (world && (e->t & 1) && e->d) e->d--;
                    if (e->type == 4 && e->d == 13 && e->t < 60) e->d = 14;
                    if (e->d == 28 && (world || (rng & 1))) fire_at(e->x, e->y, 28, 0);
                }
                if (e->d <= 1) {
                    if (!dead_t && absd(e->x, X) < 24 && absd(e->y, Y) < 14) { e->on = 2; e->t = 0; e->d = 2; hurt(); }
                    else e->on = 0;
                } else {
                    s = sh;
                    for (j = 0; j < 4; j++, s++) if (s->on && s->d + 2 >= e->d && s->d <= e->d + 3 && absd(s->x, e->x) < 19 && absd(s->y, e->y) < 16) {
                        s->on = 0; e->on = 2; e->t = 0; kills++; addscore(10); SFX(sfx_boom); break; }
                    draw_enemy(e);
                }
            }
        }
        if (pairs & 1) e++; else e--;
    }
    /* enemy fire */
    q = es;
    for (i = 0; i < 4; i++, q++) if (q->on) {
        q->x += q->vx; q->y += q->vy; q->d--;
        if (od != 255 && q->d + 1 >= od && q->d < od + 2 && blocked(clip, (s8)(q->x >> 6), (s8)(q->y >> 6), 0, 0)) { q->on = 0; continue; }
        if (q->d == 0) { q->on = 0; if (!dead_t && absd((s8)(q->x >> 6), X) < 15 && absd((s8)(q->y >> 6), Y) < 9) hurt(); continue; }
        sx8 = sc[q->d]; sp_cols = 1; sp_pat = q->d < 12 ? 88 : 90; sp_d = dispt[q->d]; sp_x = 124 + proj((s8)(q->x >> 6), sx8); sp_y = 88 + (u8)proj((s8)(q->y >> 6), sx8); spr();
    }
    /* energy orb */
    if (orb_on) {
        orb_d--; sx8 = sc[orb_d]; sp_d = dispt[orb_d];
        if (orb_d == 0) { orb_on = 0; if (!dead_t && absd(orb_x, X) < 26 && absd(orb_y, Y) < 20) { if (shield < 5) shield++; hud_shield(); addscore(50); SFX(sfx_orb); } }
        else { if (orb_d < 12) { sp_cols = 2; sp_pat = 96; } else { sp_cols = 1; sp_pat = 94; }
               sp_x = 128 - (sp_cols << 2) + proj(orb_x, sx8); sp_y = 88 + (u8)proj(orb_y, sx8); spr(); }
    }
    /* boss */
    if (boss_on >= 2) {
        u8 yy; boss_t++;
        if (boss_on == 2) {
            a = (SIN(boss_t) * 6) >> 3; if (bx < a) bx++; if (bx > a) bx--;
            a = SIN(boss_t + (boss_t >> 1)) >> 2; if (by < a) by++; if (by > a) by--;
            j = world == 2 ? 15 : world ? 23 : 31;
            if ((boss_t & j) == 8 && !dead_t) { fire_at((s8)bx, (s8)by, 9, 0); if (world) fire_at((s8)bx, (s8)by, 9, (boss_t & 32) ? 40 : -40); if (world == 2) fire_at((s8)bx, (s8)by, 9, (boss_t & 32) ? -40 : 40); }
        } else {
            if (boss_t < 48) { u8 k; for (k = 0; k < 2; k++) { rnd(); sp_cols = 2; sp_d = 2; sp_pat = 72 + (((boss_t >> 2) % 3) << 2); sp_x = 104 + (bx >> 1) + (rng & 31); sp_y = 76 + (s8)(by >> 1) + ((rng >> 6) & 23); spr(); }
                if ((boss_t & 15) == 1) SFX(sfx_boom); }
            else { boss_on = 0; win_t = 1; }
        }
        if (boss_on && !(boss_flash & 1) && (boss_t & 1 || boss_on == 2)) {
            i = sc[8]; sp_cols = 5; sp_d = dispt[8]; sp_pat = 16 + ((boss_t & 8) ? 20 : 0); sp_x = 108 + proj((s8)bx, i);
            yy = 80 + (u8)proj((s8)by, i); sp_y = yy; spr(); sp_y = yy + 16; sp_pat += 10; spr();
        }
        if (boss_flash) boss_flash--;
    }
    if (win_t) win_t++;
    satY[nsp] = 0xD0;
}
static u16 boss_src; static u8 boss_ld;
void boss_step(void) {      /* swap the enemy art for the boss once the screen is clear, 4 tiles at a time */
    u8 i; static const u16 ba[3] = {A_BOSS0, A_BOSS1, A_BOSS2};
    if (boss_on == 0) { for (i = 0; i < 4; i++) if (en[i].on) return; boss_on = 1; boss_ld = 0; text(23, 22, "WARNING"); music(MUS_BOSS); return; }
    if (boss_on == 1) {
        SMS_mapROMBank(SPR_BANK); vcopy((16 + boss_ld) * 32, (u8*)ba[world] + ((u16)boss_ld << 5), 128); boss_ld += 4;
        if (boss_ld == 40) { boss_on = 2; boss_in = 0; boss_hp = 28; if (world) boss_hp = 28 ; bx = 0; by = -48; boss_t = 0; bar(23, 22, 7, 7); }
    }
}
u8 play(void) {             /* returns 1 = world cleared, 0 = destroyed */
    u8 i, sw, last;
    static const char *const nm[3] = {"WORLD 1", "WORLD 2", "WORLD 3"};
    load_world();
    for (i = 0; i < 4; i++) { en[i].on = 0; sh[i].on = 0; es[i].on = 0; }
    px = 0; py = 20 * 16; vx = vy = 0; inv = 0; dead_t = 0; win_t = 0; boss_on = boss_in = 0; orb_on = 0; script_pos = 0; firecd = 0;
    text(2, 1, "SCORE"); text(18, 1, "HI"); number(21, 1, hiscore); hud_score(); text(2, 22, "SHIELD"); hud_shield(); text(23, 22, nm[world]);
    cf = clip_len = 0; clip = 0; pairt = 0; second = 0; up_left = 0; nsp = 0; satY[0] = 0xD0;
    keys = 0; need = 0; game_logic(); load_rec();
    screen_on(); music(MUS_W1 + world); fade_in(world_pal + (world << 4)); state = 1;
    while (eye != 0);
    for (;;) {
        /* --- left eye on screen: prepare the right eye's tables --- */
        last = vb;
        sat_send(1);
        pairt++; sw = 0;
        if (second) { SMS_mapROMBank(rec_b); nt_src = nt_b; if (mode == 2) { nt_xor = 8; nt_left(); nt_xor = 0; } else nt_right(); }
        else if (!need && !up_left && pairt >= pace[world]) {
            sw = 1; pairt = 0; SMS_mapROMBank(rec_b); nt_src = nt_a;
            if (mode == 2) { nt_xor = 8; nt_left(); nt_xor = 0; } else nt_right();
            nt_b = nt_src;
        } else { if (need) { load_rec(); need = 0; } upload(); }
        while (eye == 0); if ((u8)(vb - last) > 1) { overrun++; ovA++; }
        /* --- right eye on screen: prepare the left eye's tables --- */
        last = vb;
        sat_send(0);
        if (second) { SMS_mapROMBank(rec_b); nt_src = nt_b; nt_left(); second = 0; need = 1; }
        else if (sw) {
            SMS_mapROMBank(rec_b); nt_src = nt_a; nt_left(); cf++; frames_shown++;
            if (*nt_b) second = 1; else need = 1;
        }
        /* ship attitude: fill the hidden art buffer, switch next pair */
        read_keys(); game_logic();
        if (!sw && bank_pose != ship_pose && !dead_t) {
            ship_buf ^= 8; ship_pose = bank_pose; SMS_mapROMBank(SPR_BANK);
            vcopy((u16)ship_buf << 5, (u8*)A_SHIP + ((u16)bank_pose << 8), 256);
            for (i = 0; i < 4 && nsp > 3; i++) if (!(inv & 4)) { xnL[(i << 1) + 1] = xnR[(i << 1) + 1] = ship_buf + (i << 1); }
        }
        if (boss_in) boss_step();
        if (!second && !need) upload();
        if (dead_t > 70) { fade_out(world_pal + (world << 4)); return 0; }
        if (win_t == 2) { text(20, 22, " CLEAR    "); music(MUS_WIN); }
        if (win_t > 130) { fade_out(world_pal + (world << 4)); return 1; }
        if (SMS_queryPauseRequested()) {
            SMS_resetPauseRequest(); while (eye == 1); PSGStop(); PSGSFXStop(); paused = 1;
            text(12, 23, "PAUSED"); while (!SMS_queryPauseRequested()); SMS_resetPauseRequest(); text(12, 23, "      "); PSGResume(); paused = 0;
        }
        while (eye == 1); if ((u8)(vb - last) > 1) overrun++;
    }
}
u8 card(const char *a, const char *b, u8 mus) {   /* text over the title scene */
    u8 t = 0;
    title_load(); text(16 - 5, 20, a); text(5, 21, b); text(9, 22, "SCORE"); number(15, 22, score);
    screen_on(); music(mus); fade_in(title_pal); read_keys(); state = 3;
    for (;;) { wait_vb(1); read_keys(); if (t < 60) { t++; continue; } if (keyp & PORT_A_KEY_1) { t = 1; break; } if (keyp & PORT_A_KEY_2) { t = 0; break; } }
    fade_out(title_pal); return t;
}
void main(void) {
    isr_vdp = 0; mus_bank = 2; rng = 0xACE1; hiscore = 1000;
    SMS_displayOff(); SMS_VDPturnOnFeature(VDPFEATURE_USETALLSPRITES);
    SMS_useFirstHalfTilesforSprites(1); SMS_setBackdropColor(0);
    SMS_setBGScrollX(0); SMS_setBGScrollY(0);
    SMS_setFrameInterruptHandler(isr);
    for (;;) {
        title(); world = 0; score = 0; shield = 5;
        for (;;) {
            if (play()) {
                if (shield < 5) shield++;
                if (++world == 3) { card("YOU MADE IT", "THE CORE IS SILENT AGAIN", MUS_WIN); break; }
            } else {
                if (!card("GAME OVER ", "1 CONTINUE    2 TITLE", MUS_OVER)) break;
                score = 0; shield = 5;
            }
        }
    }
}
SMS_EMBED_SEGA_ROM_HEADER(9999, 0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(1, 0, "Claude", "Deep Vector 3-D", "Prerendered stereo rail shooter for 3-D glasses");
