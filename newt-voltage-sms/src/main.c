#include "game.h"
#define DI __asm__("di")
#define EI __asm__("ei")
typedef struct { const u8 *p; u8 bank; } Song;
const Stage stages[13] = { STAGE_TABLE };
const u8 *const boss_gfx[BOSS_KINDS] = { BOSS_TABLE };
#define SG(n, N) { n, N##_BANK }
const Song tunes[] = { SG(mus_title, MUS_TITLE), SG(mus_win, MUS_WIN), SG(mus_over, MUS_OVER), SG(mus_select, MUS_SELECT), SG(mus_boss, MUS_BOSS), SG(mus_final, MUS_FINAL), SG(mus_end, MUS_END),
    SG(mus_1, MUS_1), SG(mus_2, MUS_2), SG(mus_3, MUS_3), SG(mus_cold, MUS_COLD), SG(mus_dock, MUS_DOCK), SG(mus_metro, MUS_METRO), SG(mus_prism, MUS_PRISM), SG(mus_scrap, MUS_SCRAP),
    SG(mus_intro, MUS_INTRO), SG(mus_spire1, MUS_SPIRE1), SG(mus_spire2, MUS_SPIRE2), SG(mus_spire1, MUS_SPIRE1), SG(mus_spire2, MUS_SPIRE2) };
const char *const wname[9] = { "SPARK ", "SICKLE", "STEAM ", "GUST  ", "FROST ", "ANCHOR", "SIGNAL", "BEAM  ", "SCRAP " };
const u8 wcol[9][2] = { { RGB(3,3,0), RGB(2,2,0) }, { RGB(2,3,1), RGB(1,2,0) }, { RGB(3,1,0), RGB(2,0,0) }, { RGB(2,2,3), RGB(1,1,2) }, { RGB(2,3,3), RGB(1,2,2) },
    { RGB(3,2,1), RGB(2,1,0) }, { RGB(3,0,1), RGB(2,0,0) }, { RGB(3,1,3), RGB(2,0,2) }, { RGB(2,2,2), RGB(1,1,1) } };
const u8 queue[13][5] = { {0,255}, {1,255}, {2,255}, {3,255}, {4,255}, {5,255}, {6,255}, {7,255}, {8,255}, {9,255}, {10,255}, {1,4,6,7,255}, {11,12,HEART,255} };
static const u8 hp_boss[3] = { 22, 28, 32 }, hp_small[3] = { 12, 16, 20 };
static const u8 ehp[15] = {0, 2, 1, 4, 3, 1, 1, 1, 2, 1, 4, 2, 1, 1, 1};
static const u8 sdmg[12] = {0, 1, 3, 5, 3, 2, 2, 1, 4, 2, 2, 2};
Ent en[NE]; Shot sh[NS]; Bul bu[NB]; Fx fx[NF];
u16 sframe, fcount, cam, cam_max, cam_min, arena, score, cp_x, chase_x, zone_t; u8 cp_y;
u8 stage, hp, maxhp, lives, inv, charge, god, shoot_t, state, anim, dead_t, hud_dirty, keys8, old8, diff, pal_mode, pal_n, pal_i;
u8 weapon, energy[9], done, spire, intro_ok, sel, armor, plates, note_t;
u8 ent_i, fast_charge, boss_on, boss_k, boss_q, boss_max, boss_hp, boss_st, boss_mv, boss_i, boss_t, boss_dir, boss_flash, boss_fr, boss_hide, boss_warn, win_t, shake, mini_done, boss_mini;
u16 boss_x; s16 boss_y, boss_vy; s8 boss_vx, heart_off; u8 heart, eye_open, eye_dirty;
u8 hero_fr, hero_up, font[96], rng = 77, hit_kind, song_bank = 21, zt, z0, z1, dim_want, dim_now, flash_t, brk_n, base_grav, paused, mini_c;
u16 brk_c, col_last, col_w, colbuf[22]; u8 col_new, pal_ram[16];
u8 lv_bank, lv_w, lv_brk, lv_dark; const u8 *lv_map, *lv_ents, *lv_cps; const u16 *lv_meta;

static void music_tick(void) { SMS_mapROMBank(song_bank); PSGFrame(); SMS_mapROMBank(5); PSGSFXFrame(); }
/* 50 Hz consoles get a sixth tick every fifth frame, so speed and pitch-in-time match 60 Hz */
void vbl(void) { SMS_saveROMBank(); music_tick(); if (pal_mode && ++pal_i == 5) { pal_i = 0; music_tick(); } SMS_restoreROMBank(); }
void song(u8 i) { PSGStop(); song_bank = tunes[i].bank; if (i == M_WIN || i == M_OVER) PSGPlayNoRepeat((void *)tunes[i].p); else PSGPlay((void *)tunes[i].p); }
void gfx(u8 bank, const u8 *src, u16 tile, u16 size) { SMS_saveROMBank(); SMS_mapROMBank(bank); SMS_loadTiles(src, tile, size); SMS_restoreROMBank(); }
void mapload(u8 bank, const u16 *src, u8 y, u16 size) { SMS_saveROMBank(); SMS_mapROMBank(bank); SMS_loadTileMap(0, y, src, size); SMS_restoreROMBank(); }
void bgpal(u8 bank, const u8 *src) { SMS_saveROMBank(); SMS_mapROMBank(bank); SMS_loadBGPalette(src); SMS_restoreROMBank(); }
u8 pop(u8 v) { u8 n = 0; while (v) { n += v & 1; v >>= 1; } return n; }
u8 rnd(void) { rng ^= rng << 3; rng ^= rng >> 5; rng ^= rng << 4; return rng; }
u8 pad(void) {
    u16 k = SMS_getKeysStatus(); u8 r = 0;
    if (k & PORT_A_KEY_UP) r |= K_UP; if (k & PORT_A_KEY_DOWN) r |= K_DOWN;
    if (k & PORT_A_KEY_LEFT) r |= K_LEFT; if (k & PORT_A_KEY_RIGHT) r |= K_RIGHT;
    if (k & PORT_A_KEY_1) r |= K_FIRE; if (k & PORT_A_KEY_2) r |= K_JUMP;
    return r;
}
void print(u8 x, u8 y, const char *s) {
    SMS_setNextTileatXY(x, y);
    while (*s) SMS_setTile(256 + font[(u8)*s++ - 32]);
}
void num(u8 x, u8 y, u16 v, u8 n) {
    while (n--) { SMS_setTileatXY(x + n, y, 256 + font[16 + v % 10]); v /= 10; }
}
static void clear_screen(void) { SMS_VRAMmemsetW(SMS_PNTAddress, 256, 32 * 28 * 2); SMS_setBGScrollX(0); }
void no_sprites(void) { SMS_initSprites(); SMS_copySpritestoSAT(); }
static void load_common(void) {
    u8 i; SMS_saveROMBank();
    SMS_mapROMBank(3);
    SMS_loadTiles(font_gfx, 256, FONT_SIZE); SMS_loadTiles(spr_gfx, 12, SPR_SIZE);
    SMS_loadSpritePalette(spr_pal);
    for (i = 0; i < 96; i++) font[i] = font_lut[i];
    SMS_restoreROMBank();
}
void shell_colour(void) { SMS_setSpritePaletteColor(5, wcol[weapon][0]); SMS_setSpritePaletteColor(6, wcol[weapon][1]); }
void waitn(u8 n) { while (n--) SMS_waitForVBlank(); }
void wait_key(u16 n) {
    u8 k, o = 0xFF;
    for (;;) {
        SMS_waitForVBlank(); fcount++; k = pad(); rnd(); SMS_resetPauseRequest();
        if ((k & ~o) & (K_FIRE | K_JUMP)) return;
        o = k; if (n && !--n) return;
    }
}
/* ---- battery save. SRAM replaces the ROM bank window, so interrupts stay off ---- */
static u8 sum(void) { return SMS_SRAM[2] ^ SMS_SRAM[3] ^ SMS_SRAM[4] ^ SMS_SRAM[5] ^ SMS_SRAM[6] ^ 0x5A; }
static void save_game(void) {
    DI; SMS_enableSRAM();
    SMS_SRAM[0] = 'N'; SMS_SRAM[1] = '3'; SMS_SRAM[2] = done; SMS_SRAM[3] = spire; SMS_SRAM[4] = intro_ok; SMS_SRAM[5] = plates; SMS_SRAM[6] = diff; SMS_SRAM[7] = sum();
    SMS_disableSRAM(); EI;
}
u8 load_game(void) {
    u8 ok;
    DI; SMS_enableSRAM();
    ok = SMS_SRAM[0] == 'N' && SMS_SRAM[1] == '3' && SMS_SRAM[4] == 1 && SMS_SRAM[3] < 5 && SMS_SRAM[6] < 3 && SMS_SRAM[7] == sum();
    if (ok) { done = SMS_SRAM[2]; spire = SMS_SRAM[3]; intro_ok = 1; plates = SMS_SRAM[5]; diff = SMS_SRAM[6]; }
    SMS_disableSRAM(); EI;
    return ok;
}
/* ---- scrolling ---- */
static void build_col(u16 c) {
    const u8 *m; const u8 *a; const u16 *t; u16 *o = colbuf; u8 r = 11, s = (u8)c & 1, k; u16 mc;
    if (c >= lv_w * 2) c = lv_w * 2 - 1;
    mc = c >> 1; mc = (mc << 3) + (mc << 1) + mc; m = lv_map + mc; a = lvl_attr + mc;
    SMS_mapROMBank(lv_bank);
    while (r--) { k = *m++; if (k == lv_brk && !*a) k = lv_dark; a++; t = lv_meta + ((u16)k << 2) + s; *o++ = t[0]; *o++ = t[2]; }
}
static void put_col(u16 c) { SMS_loadTileMapColumn((u8)c & 31, 2, colbuf, 22); }
static u16 want_cam(void) {
    u16 x = px >> 4, c = x < 120 ? 0 : x - 120, e, k;
    if (boss_on) return arena;
    if (c > cam_max) c = cam_max;
    if (sh_n) {
        e = sh_x0 + ((u16)sh_n << 8);
        if (x < sh_x0) { if (c > sh_x0) c = sh_x0; }
        else if (x < e) { k = sh_x0 + ((x - sh_x0) & 0xFF00); if (k + 256 < e || c < k) c = k; }
        else if (c < e - 256) c = e - 256;
    }
    return c < cam_min ? cam_min : c;
}
static void set_cam(void) {                            /* glides, so arenas do not snap into place */
    u16 w = want_cam();
    if (w > cam + 6) cam += 6; else if (w + 6 < cam) cam -= 6; else cam = w;
}
static void redraw(void) {
    u16 c, b; cam = want_cam(); b = cam >> 3;
    for (c = b; c <= b + 32; c++) { build_col(c); put_col(c); }
    if ((cam & 7) == 0) { build_col(b); put_col(b); }
    col_last = b; SMS_setBGScrollX((u8)(0 - cam));
}
/* ---- HUD ---- */
static void hud_bar(u8 x, u8 y, u8 v, u8 n, u16 t) {
    SMS_setNextTileatXY(x, y);
    while (n--) { SMS_setTile(t + (v >= 2 ? 2 : v)); v = v >= 2 ? v - 2 : 0; }
}
static void hud_weapon(void) {
    print(1, 1, wname[weapon]);
    if (weapon) hud_bar(8, 1, (energy[weapon] + 1) >> 1, 4, T_PIP); else print(8, 1, "    ");
}
static void hud_all(void) {
    print(1, 0, "PIM"); hud_bar(5, 0, hp, (maxhp + 1) >> 1, T_PIP);
    print(18, 0, "X"); num(19, 0, lives, 1);
    num(25, 0, score, 5); SMS_setTileatXY(30, 0, 256 + font[16]); hud_weapon();
}
void next_weapon(u8 back) {
    do { weapon = back ? (weapon ? weapon - 1 : 8) : (weapon == 8 ? 0 : weapon + 1); } while (weapon && !(done & (1 << (weapon - 1))));
    charge = 0;
}

/* ---- effects and pools ---- */
void add_fx(u16 x, u8 y, u8 kind) {
    u8 i; for (i = 0; i < NF; i++) if (!fx[i].t) { fx[i].t = kind ? 10 : 15; fx[i].kind = kind; fx[i].x = x; fx[i].y = y; return; }
}
/* 1 pellet, 2 lobbed pellet, 3 ground flame, 4 bouncing saw, 5 frost lob, 6 beam */
void add_bul(u16 x, s16 y, s16 bx, s16 by, u8 kind) {
    u8 i; for (i = 0; i < NB; i++) if (!bu[i].on) { bu[i].on = kind; bu[i].t = 0; bu[i].x = x << 4; bu[i].y = y << 4; bu[i].vx = bx; bu[i].vy = by; return; }
}
void aim_bul(u16 x, s16 y, u8 v, u8 kind) {
    s16 dx = (s16)((px >> 4) - x), dy = (py >> 4) - 14 - y, a = dx < 0 ? -dx : dx, b = dy < 0 ? -dy : dy, m;
    m = a > b ? a + (b >> 1) : b + (a >> 1); if (m < 8) m = 8;
    add_bul(x - 4, y - 7, dx * v / m, dy * v / m, kind);
}
Ent *add_ent(u8 type, u16 x, s16 y) {
    u8 i; Ent *e = en;
    for (i = 0; i < NE; i++, e++) if (!e->type) {
        e->type = type; e->hp = ehp[type]; e->x = x; e->y = y; e->t = 0; e->st = 0; e->flash = 0; e->vy = 0; e->dir = 0; e->frz = 0;
        return e;
    }
    return 0;
}
static void clear_pools(void) {
    u8 i;
    for (i = 0; i < NE; i++) en[i].type = 0;
    for (i = 0; i < NS; i++) sh[i].on = 0;
    for (i = 0; i < NB; i++) bu[i].on = 0;
    for (i = 0; i < NF; i++) fx[i].t = 0;
}
#ifdef BOT
u8 bhits;
#endif
void hurt(u8 n, u8 from_right) {
#ifdef BOT
    if (god == 2 && !inv && !win_t) { bhits += n; inv = 80; hurt_t = 14; vx = from_right ? -20 : 20; vy = -36; grounded = 0; charge = 0; return; }
#endif
    if (inv || god || dead_t || win_t) return;
    if (!diff) n = (n + 1) >> 1; else if (diff == 2) n++;
    if (armor && n > 1) n--;
    SFX(sfx_hurt); hud_dirty |= 1; charge = 0;
    if (hp <= n) { hp = 0; dead_t = 1; add_fx((px >> 4) - 8, (py >> 4) - 20, 0); return; }
    hp -= n; inv = 80; hurt_t = 14; vx = from_right ? -20 : 20; vy = -36; cling = 0; grounded = 0;
}
u8 touch(u16 x, s16 y, u8 w, u8 h) {
    u16 p = px >> 4; s16 f = py >> 4;
    if (p + 4 < x || p > x + w + 3) return 0;
    if (f < y + 2) return 0;
    return f - (dash_t ? 13 : 20) < y + h;
}
/* damage from the first player shot in this box; piercing kinds are not used up */
u8 shot_hit(u16 x, s16 y, u8 w, u8 h) {
    u8 i, k; Shot *s = sh;
    for (i = 0; i < NS; i++, s++) if (s->on) {
        if (s->x + 14 < x || s->x > x + w) continue;
        if (s->y + 13 < y || s->y + 2 > y + h) continue;
        k = hit_kind = s->on;
        if (!(k == 4 || k == 5 || k == 10 || (k == 3 && h <= 16))) s->on = 0;
        return sdmg[k];
    }
    return 0;
}

/* ---- enemies ---- */
static void spawn(u8 initial) {
    const u8 *p; u16 x; Ent *e;
    if (boss_on) return;
    SMS_mapROMBank(lv_bank);
    for (;;) {
        p = lv_ents + (u16)ent_i * 3;
        if (p[0] == 255) return;
        x = (u16)p[0] << 4;
        if (x > cam + 264) return;
        if (initial && x < cam) { ent_i++; continue; }
        if (p[2] == 14 && (plates & (1 << stage))) { ent_i++; continue; }
        e = add_ent(p[2], x, (s16)p[1] << 4);
        if (!e) return;
        if (e->type == 2 || e->type == 9 || e->type == 11) e->vy = e->y;
        if (e->type == 5) e->y -= 16;
        ent_i++;
    }
}
/* ---- bosses ---- */
static void boss_start(u8 k) {
    u8 i;
    boss_k = k; boss_on = 1; boss_hp = boss_st = boss_t = boss_i = boss_flash = boss_vx = boss_vy = boss_fr = boss_hide = boss_warn = win_t = 0;
    boss_max = k == 8 || k > 12 && k != HEART || stage == 11 ? hp_small[diff] : hp_boss[diff];
    boss_x = arena + 176; boss_y = -32; boss_dir = 0;
    min_x = (u16)(arena + 14) << 4; if (boss_mini) max_x = (arena + 246) << 4;
    for (i = 0; i < NE; i++) if (en[i].type != 7) en[i].type = 0;
    if (k < HEART) { SMS_mapROMBank(4 + k / 10); SMS_loadTiles(boss_gfx[k], T_BOSS, 1536); }
    hud_dirty |= 4;
}
static void hero_vram(void) {
    const u8 *g = hero_gfx + (u16)hero_fr * 384; SMS_saveROMBank();
    SMS_mapROMBank(2);
    UNSAFE_SMS_VRAMmemcpy128(0x0000, g); UNSAFE_SMS_VRAMmemcpy128(0x0080, g + 128); UNSAFE_SMS_VRAMmemcpy128(0x0100, g + 256);
    SMS_restoreROMBank();
}
/* the last room: a plain striped floor lets the scroll register move the machine alone */
static void heart_room(void) {
    u16 i; u8 *o = lvl_attr;
    SMS_displayOff(); clear_pools(); no_sprites();
    gfx(27, heart_gfx, T_LEVEL, HEART_SIZE); mapload(27, heart_map, 2, 1408); bgpal(27, heart_pal);
    SMS_mapROMBank(27); for (i = 0; i < 16; i++) pal_ram[i] = heart_pal[i];
    for (i = 0; i < sizeof(lvl_attr); i++) *o++ = i < 176 && i % 11 > 8 ? 0x80 : 0;
    heart = 1; heart_off = 0; eye_open = 1; eye_dirty = 0; cam = cam_max = cam_min = arena = 0; col_last = 0; sh_n = 0; zt = 0; wind = 0; dim_now = dim_want = 0;
    player_reset(40, 144); max_x = 244 << 4; inv = 60; SMS_setBGScrollX(0); hero_up = 1; SMS_displayOn();
}
/* ---- stage set-up ---- */
static void load_stage(void) {
    u16 i; const Stage *g = &stages[stage]; const u8 *m; u8 *o = lvl_attr;
    SMS_displayOff(); no_sprites(); clear_screen(); load_common();
    lv_bank = 8 + stage; lv_map = g->map; lv_ents = g->ents; lv_cps = g->cps; lv_meta = g->meta; lv_w = g->w; grav = base_grav = g->grav; wind = g->wind;
    lv_brk = g->brk; lv_dark = g->dark; zt = g->zt; z0 = g->z0; z1 = g->z1; mini_c = g->mini; heart = 0;
    sh_n = g->shaft == 255 ? 0 : 3; sh_x0 = (u16)g->shaft << 4;
    cam_max = ((u16)lv_w << 4) - 256;
    SMS_mapROMBank(lv_bank);
    SMS_loadTiles(g->tiles, T_LEVEL, g->tsize); SMS_loadBGPalette(g->pal); for (i = 0; i < 16; i++) pal_ram[i] = g->pal[i];
    m = lv_map; for (i = (u16)lv_w * 11; i; i--) *o++ = g->attr[*m++];
    for (; o < lvl_attr + sizeof(lvl_attr); o++) *o = 0;
}
static void begin_life(void) {
    SMS_displayOff();
    if (heart) load_stage();
    boss_on = boss_mini = win_t = dead_t = inv = charge = shoot_t = shake = boss_hp = brk_n = flash_t = note_t = dim_want = 0; chase_x = zone_t = 0; hp = maxhp; grav = base_grav; heart_off = 0;
    mini_done = mini_c == 255 || cp_x > ((u16)mini_c << 4); cam_min = mini_done && mini_c != 255 ? (u16)mini_c << 4 : 0;
    min_x = (cam_min + 12) << 4; max_x = (u16)(((u16)lv_w << 4) - 6) << 4;
    player_reset(cp_x, cp_y); clear_pools(); redraw(); ent_i = 0; spawn(1);
    hero_fr = 0; hero_vram(); SMS_VRAMmemsetW(XYtoADDR(0, 0), 256, 128); hud_all(); shell_colour();
    SMS_mapROMBank(B_BOSS); draw_all(); SMS_copySpritestoSAT(); song(7 + stage);
    SMS_VDPturnOnFeature(VDPFEATURE_LOCKHSCROLL); SMS_VDPturnOnFeature(VDPFEATURE_HIDEFIRSTCOL);
    SMS_waitForVBlank(); SMS_displayOn();
}
static void checkpoints(void) {
    const u8 *p; u16 x, q = px >> 4;
    SMS_mapROMBank(lv_bank);
    for (p = lv_cps; p[0] != 255; p += 2) {
        x = ((u16)p[0] << 4) + 8;
        if (q >= x && x > cp_x) { cp_x = x; cp_y = (p[1] + 1) << 4; if (x > 100) SFX(sfx_item); }
    }
}
static u8 dim(u8 c) { u8 r = c & 3, g = c & 12, b = c & 48; return (r ? r - 1 : 0) | (g ? g - 4 : 0) | (b ? b - 16 : 0); }
/* one step of game time: 0 carry on, 1 stage cleared, 2 life lost */
static u8 tick(void) {
    u8 pr, k;
    fcount++; sframe++; keys8 = pad();
#ifdef BOT
    SMS_mapROMBank(B_BOSS); if (boss_on) keys8 = bot();
#endif
    if (win_t && !boss_mini) keys8 = 0; pr = keys8 & ~old8; old8 = keys8;
    if (!dead_t) {
        player_step(keys8);
        if (ev_jump) SFX(sfx_jump); if (ev_dash) { SFX(sfx_dash); add_fx((px >> 4) - 4, (py >> 4) - 16, 1); }
        if (dash_t && grounded && (dash_t & 7) == 0) add_fx((px >> 4) - 4, (py >> 4) - 16, 1);
        if (cling && (fcount & 15) == 0) add_fx((px >> 4) + (facing ? 2 : -10), (py >> 4) - 16, 1);
        if (py > (190 << 4)) { if (god) { py = 60 << 4; vy = 0; } else { hp = 0; dead_t = 1; hud_dirty |= 1; SFX(sfx_hurt); } }
        else if (on_spike) hurt(5, facing);
        if (ev_flip) { clear_pools(); redraw(); }
        SMS_mapROMBank(B_ACTION); upd_shots(pr); zone_step();
    } else { if (dead_t == 1) PSGStop(); if (++dead_t > 90) return 2; }
    if (inv) inv--; if (shoot_t) shoot_t--;
    set_cam(); spawn(0); SMS_mapROMBank(B_ACTION); upd_ents(); upd_buls();
    if (!boss_on) {
        if (!dead_t && grounded) {
            if (!mini_done && (px >> 4) > ((u16)mini_c << 4) + 40) { arena = (u16)mini_c << 4; boss_mini = 1; boss_start(13 + (stage & 3)); song(M_BOSS); }
            else if ((px >> 4) > cam_max + 30) {
                arena = cam_max; boss_mini = 0; k = queue[stage][boss_q]; if (k == HEART) heart_room();
                boss_start(k); song(k > 10 ? M_FINAL : M_BOSS);
            }
        }
        if ((fcount & 7) == 0) checkpoints();
    } else if (!win_t) { SMS_mapROMBank(B_BOSS); boss_step(); if (win_t && (boss_mini || queue[stage][boss_q + 1] == 255)) PSGStop(); }
    else {
        win_t++; boss_warn = 0;
        if (win_t < (heart ? 100 : 60) && (win_t & 7) == 0) { add_fx(boss_x + (rnd() & 31) - 8, (u8)(boss_y > 0 ? boss_y + (rnd() & 15) : 0), 0); SFX(sfx_boom); shake = 6; }
        if (boss_mini) {
            if (win_t == 70) { boss_on = win_t = boss_mini = 0; mini_done = 1; cam_min = arena; max_x = (u16)(((u16)lv_w << 4) - 6) << 4; hud_dirty |= 32; add_ent(7, arena + 124, 40); song(7 + stage); }
        } else if (queue[stage][boss_q + 1] != 255) {
            if (win_t == 90) {                         /* next opponent: patch Pim up first */
                k = queue[stage][++boss_q]; hp = maxhp; for (pr = 1; pr < 9; pr++) { energy[pr] += 6; if (energy[pr] > WMAX) energy[pr] = WMAX; } hud_dirty |= 9; SFX(sfx_item);
                if (k == HEART) heart_room(); boss_start(k);
            }
        } else if (win_t == 110) song(M_WIN);
        if (win_t == 250) return 1;
    }
    return 0;
}
static u8 play(void) {
    u8 r, i; u16 c;
    old8 = 0xFF; state = 2; sframe = 0; paused = 0; hud_dirty = 0; dim_now = 0;
    SMS_resetPauseRequest();
    for (;;) {
        if (SMS_queryPauseRequested()) {
            SMS_resetPauseRequest(); paused ^= 1; old8 = 0xFF;
            if (paused) PSGStop(); else { SMS_waitForVBlank(); print(21, 0, "   "); PSGResume(); }
        }
        if (paused) {                                  /* paused: left/right picks a weapon */
            keys8 = pad(); r = keys8 & ~old8; old8 = keys8;
            if (done && (r & (K_LEFT | K_RIGHT))) { next_weapon(r & K_LEFT); hud_dirty |= 8; }
            SMS_waitForVBlank();
            if (hud_dirty & 8) { hud_weapon(); shell_colour(); hud_dirty &= ~8; }
            print(21, 0, fcount & 32 ? "   " : "II "); fcount++;
            continue;
        }
        r = tick(); if (!r && pal_mode && ++pal_n == 5) { pal_n = 0; r = tick(); }
        if (r) return r == 1;
        SMS_mapROMBank(B_BOSS); pick_frame(); draw_all();
        c = cam >> 3; col_new = 0;                     /* at most one new column a frame */
        if (!heart) {
            if (c > col_last) { col_last++; col_w = col_last + 32; col_new = 1; }
            else if (c < col_last) { col_last--; col_w = col_last + 1; col_new = 1; }
            else if (brk_n) { brk_n--; col_w = brk_c + brk_n; if (col_w > col_last && col_w < col_last + 33) col_new = 1; }
            if (col_new) build_col(col_w);
        }
        SMS_waitForVBlank();
        UNSAFE_SMS_copySpritestoSAT();
        if (hero_up) { hero_vram(); hero_up = 0; }
        SMS_setBGScrollX((u8)(0 - cam) + heart_off + ((shake & 2) ? 2 : 0)); if (shake) shake--;
        if (col_new) put_col(col_w);
        if (charge >= 24) {
            r = charge >= (fast_charge ? 44 : 64);
            SMS_setSpritePaletteColor(5, fcount & 4 ? (r ? RGB(3, 3, 3) : RGB(1, 3, 3)) : RGB(3, 3, 0));
        } else SMS_setSpritePaletteColor(5, wcol[weapon][0]);
        if (eye_dirty) {
            eye_dirty = 0; SMS_mapROMBank(27);
            for (i = 0; i < 4; i++) SMS_loadTileMap(14, 11 + i, heart_eye + (i << 2) + (eye_open ? 0 : 16), 8);
        } else if (dim_now != dim_want) {              /* lights down or up, a step at a time */
            dim_now += dim_now < dim_want ? 1 : -1;
            for (i = 4; i < 16; i++) { r = pal_ram[i]; if (dim_now) r = dim(r); if (dim_now == 2) r = dim(r); SMS_setBGPaletteColor(i, r); }
        } else if (flash_t) { flash_t--; SMS_setBGPaletteColor(4, flash_t ? RGB(3, 3, 3) : pal_ram[4]); SMS_setBGPaletteColor(5, flash_t ? RGB(2, 2, 3) : pal_ram[5]); }
        else if (!dim_now && (fcount & 7) == 0) SMS_setBGPaletteColor(9, (fcount & 24) == 24 ? dim(pal_ram[9]) : pal_ram[9]);   /* lamps breathe */
        if (hud_dirty & 1) { hud_bar(5, 0, hp, (maxhp + 1) >> 1, T_PIP); hud_dirty &= ~1; }
        else if (hud_dirty & 2) { num(25, 0, score, 5); hud_dirty &= ~2; }
        else if (hud_dirty & 4) { hud_bar(14, 1, boss_hp, boss_max >> 1, T_BPIP); hud_dirty &= ~4; }
        else if (hud_dirty & 8) { hud_weapon(); hud_dirty &= ~8; }
        else if (hud_dirty & 16) { print(14, 1, "ARMOUR PLATE UP!"); hud_dirty &= ~16; }
        else if (hud_dirty & 32) { print(14, 1, "                "); hud_dirty &= ~32; }
        else if (note_t && !--note_t && !boss_on) hud_dirty |= 32;
    }
}
void text_mode(void) {
    SMS_displayOff(); PSGStop(); no_sprites();
    SMS_VDPturnOffFeature(VDPFEATURE_LOCKHSCROLL); SMS_VDPturnOffFeature(VDPFEATURE_HIDEFIRSTCOL);
    clear_screen(); load_common(); bgpal(3, text_pal); shell_colour();
}
void put_pim(u8 x, u8 y, u8 f) {
    u8 i; hero_fr = f; hero_vram(); SMS_initSprites();
    for (i = 0; i < 12; i += 2) { SMS_addSprite(x, y, i); x += 8; if (i == 4) { x -= 24; y += 16; } }
    SMS_finalizeSprites(); SMS_copySpritestoSAT();
}
static u8 run_stage(void) {
    u8 i, n = pop(done);
    can_airdash = n >= 2; fast_charge = n >= 4; armor = n >= 6; weapon = 0; boss_q = 0; maxhp = 16 + pop(plates);
    for (i = 1; i < 9; i++) energy[i] = WMAX;
    SMS_mapROMBank(B_SCREEN); card(); text_mode(); load_stage(); cp_x = 24; cp_y = 144;
    for (;;) { begin_life(); if (play()) return 1; if (!--lives) { SMS_mapROMBank(B_SCREEN); game_over(); return 0; } }
}
__sfr __at 0x7E vcounter;
/* the line counter first steps back after 0xDA on 60 Hz consoles, after 0xF2 on 50 Hz ones */
static void detect_pal(void) {
    u8 v, last;
    EI; SMS_waitForVBlank(); last = vcounter;
    for (;;) { v = vcounter; if (v < last) break; last = v; }
    pal_mode = last > 0xE4;
}
void main(void) {
    u8 was;
    SMS_displayOff(); SMS_useFirstHalfTilesforSprites(1); SMS_setSpriteMode(SPRITEMODE_TALL); SMS_setBackdropColor(0);
    detect_pal(); SMS_setFrameInterruptHandler(&vbl);
    for (;;) {
        SMS_mapROMBank(B_SCREEN);
        if (!title_screen()) { done = spire = intro_ok = plates = 0; story(0); }
        score = 0; lives = diff ? 3 : 5; sel = 0;
        while (!intro_ok) { stage = 8; if (run_stage()) { intro_ok = 1; save_game(); SMS_mapROMBank(B_SCREEN); story(1); } }
        while (done != 0xFF) {
            SMS_mapROMBank(B_SCREEN); grid_map();
            if (run_stage()) { was = done; done |= 1 << stage; save_game(); SMS_mapROMBank(B_SCREEN); if (was != done) reward(); if (done == 0xFF) story(2); }
        }
        while (spire < 4) { stage = 9 + spire; if (run_stage()) { spire++; if (spire < 4) save_game(); } }
        spire = 3; save_game(); SMS_mapROMBank(B_SCREEN); ending();
    }
}
SMS_EMBED_SEGA_ROM_HEADER(9999, 0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(3, 0, "Claude", "Newt Voltage", "An original robot action platformer. Built with devkitSMS and SMSlib.");
