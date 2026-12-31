/* Bank 29: bosses, sprite drawing */
#include "game.h"
static const s8 sine[32] = {0,3,6,9,11,13,15,16,16,16,15,13,11,9,6,3,0,-3,-6,-9,-11,-13,-15,-16,-16,-16,-15,-13,-11,-9,-6,-3};
static const u8 run_fr[6] = {2, 15, 3, 4, 16, 5}, run_sh[6] = {13, 13, 17, 14, 18, 17};
static const u8 weak[18] = { 2, 4, 5, 1, 6, 7, 8, 3, 0, 7, 4, 8, 1, 0, 0, 0, 0, 5 };
enum { WALK, CHARGE, LEAP, SPREAD, AIM, LOB, HOVER, SWOOP, RAIN, WARP, PULL, WAVE, RICO, BEAMS, ICE, SCYTHE, GEYSER, GALE, ICEFALL, CLAW, TRAIN, STAR, JUNK, LOOP = 255 };
static const u8 script[17][9] = {
    { WALK, SCYTHE, CHARGE, WALK, RICO, LOOP }, { LEAP, WALK, GEYSER, WALK, LOB, LOOP }, { HOVER, SWOOP, GALE, HOVER, SPREAD, LOOP }, { WALK, ICE, LEAP, ICEFALL, LOOP },
    { LOB, WALK, CLAW, CHARGE, LOOP }, { BEAMS, WALK, TRAIN, AIM, LOOP }, { WARP, STAR, WARP, BEAMS, WARP, STAR, RAIN, LOOP }, { WALK, PULL, JUNK, LEAP, RICO, LOOP },
    { WALK, SPREAD, WALK, CHARGE, LOOP }, { HOVER, AIM, HOVER, STAR, LOOP }, { RICO, CHARGE, WALK, LEAP, LOB, LOOP },
    { WARP, AIM, WAVE, WARP, RAIN, BEAMS, LOOP }, { HOVER, SWOOP, STAR, HOVER, RICO, AIM, LOOP },
    { WALK, SPREAD, CHARGE, LOOP }, { HOVER, SWOOP, SPREAD, LOOP }, { LEAP, WALK, LOB, LOOP }, { WALK, RICO, WALK, BEAMS, LOOP } };
static const u8 flies[17] = { 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0 };
static u8 rage(void) { return boss_hp < (boss_max >> 1); }
static void drag(s8 v) {               /* push Pim sideways, but never into a wall */
    if (hurt_t) return;
    px += v; if (px < min_x) px = min_x; if (px > max_x) px = max_x;
    if (SOLID(attr_px((px >> 4) + 5, (py >> 4) - 8)) || SOLID(attr_px((px >> 4) - 6, (py >> 4) - 8))) px -= v;
}
static void boss_damage(u8 d) {
    if (hit_kind > 3 && weak[boss_k] == hit_kind - 3) { d += 3; shake = 4; }
    boss_flash = 14; SFX(sfx_hit); hud_dirty |= 4;
    if (boss_hp > d) { boss_hp -= d; return; }
    boss_hp = 0; win_t = 1; score += boss_mini ? 30 : 100; hud_dirty |= 2; for (d = 0; d < NB; d++) bu[d].on = 0;
}
/* the Spire Heart: drawn in the background layer, slid about with the scroll register */
static void heart_step(void) {
    u16 p = px >> 4; u8 r = rage(), d, o = 0; s8 lim;
    boss_t++; boss_warn = 0;
    if (!boss_st) { if (boss_t > 30 && (boss_t & 1)) { boss_hp++; hud_dirty |= 4; if (boss_hp >= boss_max) { boss_st = 1; boss_t = 0; boss_mv = 0; } } return; }
    lim = 56;
    if ((boss_t & 1) || r) { if (boss_dir) { if (++heart_off >= lim) boss_dir = 0; } else if (--heart_off <= -lim) boss_dir = 1; }
    boss_x = 112 + heart_off; boss_y = 72;
    switch (boss_mv) {
    case 0: o = 1; if ((boss_t & 31) == 20) { aim_bul(boss_x + 16, 92, r ? 32 : 25, 1); SFX(sfx_shot); } break;
    case 1: if (boss_t % 40 == 10) { add_bul(p - 8, 112, 0, 0, 8); if (r) add_bul(p + (facing ? 40 : -56), 112, 0, 0, 8); } break;
    case 2: o = 1; if (boss_t == 30 || boss_t == 90) { add_bul(boss_x - 8, 128, -28, 0, 3); add_bul(boss_x + 24, 128, 28, 0, 3); shake = 8; SFX(sfx_boom); } break;
    case 3: if ((boss_t & 15) == 6) add_bul(16 + (rnd() % 216), 0, 0, 0, r ? 10 : 9); break;
    default: o = 1; if (boss_t == 30 || boss_t == 80) { aim_bul(boss_x + 16, 92, 24, 12); SFX(sfx_mid); }
    }
    if (o != eye_open) { eye_open = o; eye_dirty = 1; }
    if (boss_t > 140) { boss_t = 0; if (++boss_mv > 4) boss_mv = 0; }
    if (!boss_flash && (d = shot_hit(boss_x + 2, 76, 28, 26))) { if (o) boss_damage(d); else SFX(sfx_hit); if (win_t) return; }
    if (touch(boss_x + 2, 60, 28, 48)) hurt(3, p < boss_x + 16);
}
static void boss_next(void) { boss_t = 0; boss_mv = script[boss_k][boss_i++]; if (boss_mv == LOOP) { boss_mv = script[boss_k][0]; boss_i = 1; } boss_dir = (px >> 4) > boss_x + 16; }
void boss_step(void) {
    u16 p = px >> 4, c = boss_x + 16; u8 d, lt = p < c, fl = flies[boss_k], home = fl ? 46 : 112; s16 v;
    if (boss_flash) boss_flash--;
    if (boss_k == HEART) { heart_step(); return; }
    boss_t++; boss_warn = 0;
    if (!boss_st) {
        if (boss_y < (s16)home) boss_y += 3; if (boss_y > (s16)home) boss_y = home;
        if (boss_t > 40 && (boss_t & 1)) { boss_hp++; hud_dirty |= 4; if (boss_hp >= boss_max) { boss_st = 1; boss_next(); } }
        return;
    }
    switch (boss_mv) {
    case WALK:
        boss_fr = (boss_t >> 3) & 1; if (boss_t & 1) boss_x += lt ? -1 : 1;
        if (boss_t > (rage() ? 30 : 55)) boss_next(); break;
    case CHARGE:
        boss_fr = 2;
        if (boss_t < 30) { boss_warn = 1; boss_x += (boss_t & 2) ? 1 : -1; boss_dir = !lt; }
        else {
            boss_x += boss_dir ? 3 : -3; if ((boss_t & 7) == 0) add_fx(c - 4, 128, 1);
            if (boss_x < arena + 10 || boss_x > arena + 206) { boss_next(); SFX(sfx_boom); shake = 10; }
        }
        break;
    case LEAP:
        d = rage() ? 26 : 40;
        if (boss_t < d) { boss_warn = boss_t > 10; boss_fr = 1; break; }
        if (boss_t == d) { boss_vy = -88; boss_vx = p + 32 < c ? -3 : p > c + 32 ? 3 : lt ? -1 : 1; }
        boss_fr = 2; boss_vy += 4; boss_y += boss_vy >> 4; boss_x += boss_vx;
        if (boss_y >= 112 && boss_vy > 0) { boss_y = 112; shake = 12; SFX(sfx_boom); add_bul(boss_x - 4, 128, -25, 0, 3); add_bul(boss_x + 20, 128, 25, 0, 3); boss_next(); }
        break;
    case SPREAD:
        boss_fr = boss_t > 12 ? 2 : 0;
        if (boss_t == 24 || (rage() && boss_t == 50)) { v = lt ? -24 : 24; d = fl ? 12 : 0; add_bul(c - 4, boss_y + 6, v, d, 1); add_bul(c - 4, boss_y + 6, v, d - 12, 1); add_bul(c - 4, boss_y + 6, v, d + 8, 1); SFX(sfx_shot); }
        if (boss_t > 66) boss_next(); break;
    case AIM:
        boss_fr = boss_t & 16 ? 2 : 0;
        if (boss_t == 24 || boss_t == 48 || boss_t == 72) { aim_bul(c, boss_y + 14, rage() ? 32 : 26, 1); SFX(sfx_shot); }
        if (boss_t > 88) boss_next(); break;
    case LOB:
        boss_fr = 2;
        if ((boss_t & 15) == 8 && boss_t < 64) { v = 6 * ((boss_t >> 4) + 1); add_bul(c - 4, boss_y - 6, lt ? -v : v, -58, 2); SFX(sfx_shot); }
        if (boss_t > 80) boss_next(); break;
    case HOVER:
        boss_fr = (boss_t >> 3) & 1; boss_y = 46 + sine[(boss_t >> 1) & 31]; boss_x += boss_dir ? 2 : -2;
        if ((boss_t & 31) == 16) { add_bul(c - 4, boss_y + 24, 0, 8, 2); if (rage()) { add_bul(c - 4, boss_y + 24, -14, 0, 2); add_bul(c - 4, boss_y + 24, 14, 0, 2); } SFX(sfx_shot); }
        if (boss_t > 120) boss_next(); break;
    case SWOOP:
        boss_fr = 2;
        if (boss_t < 32) { boss_warn = 1; boss_x += (boss_t & 2) ? 1 : -1; boss_dir = !lt; }
        else if (boss_t < 92) { if (boss_t == 32) SFX(sfx_dash); if (boss_y < 104) boss_y += 4; boss_x += boss_dir ? 3 : -3; }
        else { boss_y -= 3; if (boss_y <= 46) { boss_y = 46; boss_next(); } }
        break;
    case RAIN:
        boss_fr = 2;
        if ((boss_t & 15) == 4 && boss_t < 90) { add_bul(arena + 20 + (((boss_t >> 4) * 88 + (rnd() & 31)) % 208), 0, 0, 10, 2); SFX(sfx_shot); }
        if (boss_t > 110) boss_next(); break;
    case WARP:
        boss_fr = boss_t & 1; if (boss_t == 1) SFX(sfx_ready);
        boss_hide = boss_t > 16 && boss_t < 44;
        if (boss_t == 30) { boss_x = p < arena + 128 ? arena + 150 + (rnd() & 31) : arena + 40 + (rnd() & 31); }
        if (boss_t > 60) boss_next(); break;
    case PULL:                                         /* magnet drags Pim in: dash away */
        boss_fr = 2; boss_warn = boss_t < 18;
        if (boss_t > 16 && boss_t < 90) { drag(lt ? 14 : -14); if ((boss_t & 7) == 0) add_fx(lt ? c - 40 : c + 32, 110 + (rnd() & 15), 1); }
        if (boss_t > 100) boss_next(); break;
    case WAVE:
        boss_fr = 2; if (boss_t == 30 || (rage() && boss_t == 60)) { add_bul(boss_x - 4, 128, -26, 0, 3); add_bul(boss_x + 20, 128, 26, 0, 3); SFX(sfx_dash); shake = 6; }
        if (boss_t > 80) boss_next(); break;
    case RICO:
        boss_fr = 2; if (boss_t == 24) { add_bul(c - 8, boss_y + 2, lt ? -30 : 30, fl ? 24 : -24, 4); SFX(sfx_dash); }
        if (rage() && boss_t == 48) add_bul(c - 8, boss_y + 2, lt ? -20 : 20, fl ? 28 : -30, 4);
        if (boss_t > 76) boss_next(); break;
    case BEAMS:                                        /* low, high, low: jump then stay down */
        boss_fr = (boss_t & 31) > 12 ? 2 : 0; boss_warn = (boss_t & 31) > 9 && (boss_t & 31) < 24;
        if ((boss_t & 31) == 24) { d = (boss_t >> 5) & 1; if (fl) aim_bul(c, boss_y + 14, 36, 1); else add_bul(c - 8, d ? 104 : 126, lt ? -52 : 52, 0, 6); SFX(sfx_mid); }
        if (boss_t > 96) boss_next(); break;
    case ICE:
        boss_fr = 2; if (boss_t == 24 || boss_t == 44 || boss_t == 64) { v = 10 + (boss_t >> 3); add_bul(c - 8, boss_y, lt ? -v : v, -40, 5); SFX(sfx_shot); }
        if (boss_t > 84) boss_next(); break;
    /* signature moves, one per district robot */
    case SCYTHE:                                       /* two sickles go out low, then high, and come back */
        boss_fr = 2; boss_warn = boss_t < 26;
        if (boss_t == 26) { add_bul(c - 8, 126, lt ? -58 : 58, lt ? 1 : -1, 7); SFX(sfx_dash); }
        if (boss_t == 60) { add_bul(c - 8, 94, lt ? -58 : 58, lt ? 1 : -1, 7); SFX(sfx_dash); }
        if (boss_t > 130) boss_next(); break;
    case GEYSER:
        boss_fr = 2; if (boss_t == 10 || boss_t == 44 || boss_t == 78) { add_bul(p - 8, 112, 0, 0, 8); if (rage()) add_bul(p + (facing ? 40 : -56), 112, 0, 0, 8); shake = 4; }
        if (boss_t > 120) boss_next(); break;
    case GALE:                                         /* leans on Pim while grit blows past */
        boss_fr = (boss_t >> 1) & 1; boss_warn = boss_t < 24; if (boss_t == 1) boss_dir = lt;
        if (boss_t > 24 && boss_t < 120) {
            drag(boss_dir ? -12 : 12);
            if ((boss_t & 15) == 0) add_bul(boss_dir ? arena + 244 : arena + 4, 84 + (rnd() & 47), boss_dir ? -38 : 38, 0, 1);
        }
        if (boss_t > 130) boss_next(); break;
    case ICEFALL:
        boss_fr = 2; if (boss_t < 100 && (boss_t & 15) == 6) add_bul((boss_t & 16) ? p - 4 : arena + 16 + (rnd() % 208), 0, 0, 0, 9);
        if (boss_t > 120) boss_next(); break;
    case CLAW:
        boss_fr = 2; if (boss_t == 10 || boss_t == 46 || boss_t == 82) add_bul(p - 8, 0, 0, 0, 10);
        if (boss_t > 116) boss_next(); break;
    case TRAIN:
        boss_fr = 2; if (boss_t == 6) add_bul(arena + 250, 128, -80, 0, 11);
        if (boss_t == 100 && rage()) add_bul(arena - 48, 128, 80, 0, 11);
        if (boss_t > (rage() ? 200 : 110)) boss_next(); break;
    case STAR:
        boss_fr = boss_t > 12 ? 2 : 0; if (boss_t == 24 || (rage() && boss_t == 60)) { aim_bul(c, boss_y + 14, 24, 12); SFX(sfx_mid); }
        if (boss_t > 80) boss_next(); break;
    case JUNK:                                         /* scrap flies in from both edges */
        boss_fr = 2; boss_warn = boss_t < 20;
        if (boss_t > 20 && boss_t < 120 && (boss_t & 31) == 0) { add_bul(arena + 2, 126, 34, 0, 13); add_bul(arena + 236, (boss_t & 32) ? 126 : 100, -34, 0, 13); SFX(sfx_shot); }
        if (boss_t > 150) boss_next(); break;
    }
    if (boss_x < arena + 8) { boss_x = arena + 8; boss_dir = 1; }
    if (boss_x > arena + 208) { boss_x = arena + 208; boss_dir = 0; }
    if (boss_hide) return;
    d = boss_flash ? 0 : shot_hit(boss_x + 4, boss_y + 2, 24, 28);
    if (d) {
        boss_damage(d); return;
    }
    if (touch(boss_x + 5, boss_y + 4, 22, 26)) hurt(3, lt);
}

/* ---- drawing ---- */
static void spr(s16 x, s16 y, u8 t) {
    if (x < 0 || x > 255 || y < 8 || y > 191) return;
    SMS_addSprite((u8)x, (u8)y, t);
}
static void spr2(s16 x, s16 y, u8 t) { spr(x, y, t); spr(x + 8, y, t + 2); }
static void draw_ent(Ent *e) {
    s16 x = e->x - cam, y = e->y + 16; u8 a = (e->t >> 3) & 1, t;
    if (e->flash & 1) return;
    if (e->frz && (fcount & 7) < 3) { spr2(x, y, T_FROST); return; }
    switch (e->type) {
    case 1: t = e->dir ? (a ? T_BEETLER1 : T_BEETLER0) : (a ? T_BEETLE1 : T_BEETLE0); break;
    case 2: t = (e->t >> 1) & 1 ? T_MOTH1 : T_MOTH0; break;
    case 3: t = e->st ? T_POD1 : T_POD0; break;
    case 4: t = e->st ? T_HOP1 : T_HOP0; break;
    case 5:
        if (e->st) { t = (e->t >> 1) & 1 ? T_VENT1 : T_VENT0; spr2(x, y, t); spr2(x, y + 16, t + 4); }
        else if (e->t > 50) spr(x + 4 + (rnd() & 3), y + 18 - (e->t & 7), T_MOTE0 + (e->t & 2));
        return;
    case 7: if (e->t > 180 && (e->t & 2)) return; t = e->st ? T_CELL : T_BATT; break;
    case 8: t = (e->t >> 2) & 1 ? T_ROLL1 : T_ROLL0; break;
    case 9: t = T_CRUSH; if (e->st == 1 && e->t < 10) x += e->t & 1; break;
    case 10: t = (e->dir ? T_SHIELDR0 : T_SHIELD0) + (a ? 4 : 0); if (e->t >= 88) y += 2; break;
    case 11: t = a ? T_GUN1 : T_GUN0; break;
    case 12: t = T_CELL; break;
    case 14: t = T_PLATE; if (fcount & 16) y--; break;
    default: t = T_BATT;
    }
    spr2(x, y, t);
}
void pick_frame(void) {
    u8 f, t;
    if (hurt_t) f = 10;
    else if (dash_t) f = 8;
    else if (cling) f = 9;
    else if (!grounded) f = shoot_t ? 12 : vy < 8 ? 6 : 7;
    else if (vx) { anim++; t = (anim >> 2) % 6; f = shoot_t ? run_sh[t] : run_fr[t]; }
    else { anim = 0; f = shoot_t ? 11 : (fcount & 127) > 122 ? 1 : 0; }
    if (!facing) f += HERO_N;
    if (f != hero_fr) { hero_fr = f; hero_up = 1; }
}
void draw_all(void) {
    s16 x = (px >> 4) - cam - 12, y = (py >> 4) + 16 - 32; u8 i, t; Ent *e; Shot *s; Bul *b; Fx *f;
    SMS_initSprites();
    if (!dead_t && !((inv & 2) && !hurt_t)) {
        if (!facing) x++;
        for (i = 0; i < 12; i += 2) { spr(x, y, i); x += 8; if (i == 4) { x -= 24; y += 16; } }
        if (charge >= 24 && (fcount & 1)) spr((px >> 4) - cam - 14 + (rnd() & 23), (py >> 4) - 12 + (rnd() & 15), T_MOTE0 + (fcount & 2));
    }
    for (i = 0, s = sh; i < NS; i++, s++) if (s->on) {
        x = s->x - cam; y = s->y + 16;
        switch (s->on) {
        case 1: spr(x + 4, y, T_SMALL); continue;
        case 2: t = s->dir ? T_MID : T_MIDL; break;
        case 3: t = fcount & 2 ? T_BIG0 : T_BIG1; break;
        case 4: t = fcount & 2 ? T_SAW0 : T_SAW1; break;
        case 5: t = fcount & 2 ? T_FLAME0 : T_FLAME1; break;
        case 6: t = T_SWIRL; break;
        case 7: t = T_FROST; break;
        case 8: t = T_ANCHOR; break;
        case 9: t = T_PULSE; break;
        case 10: t = T_BEAM; break;
        default: t = T_NUT;
        }
        spr2(x, y, t);
    }
    if (fcount & 1) { for (i = 0, e = en; i < NE; i++, e++) if (e->type) draw_ent(e); }
    else { for (i = 0, e = en + NE - 1; i < NE; i++, e--) if (e->type) draw_ent(e); }
    for (i = 0, b = bu; i < NB; i++, b++) if (b->on) {
        x = (b->x >> 4) - cam; y = (b->y >> 4) + 16;
        switch (b->on) {
        case 3: spr2(x, y, fcount & 4 ? T_FLAME0 : T_FLAME1); break;
        case 4: spr2(x, y, fcount & 2 ? T_SAW0 : T_SAW1); break;
        case 5: spr2(x, y, T_FROST); break;
        case 6: spr2(x, y, T_BEAM); break;
        case 7: spr2(x, y, fcount & 2 ? T_SAW0 : T_SAW1); break;
        case 8: if (b->t < 34) { if (b->t & 4) spr(x + 4, y + 16, T_ALERT); } else { t = b->t & 2 ? T_VENT1 : T_VENT0; spr2(x, y, t); spr2(x, y + 16, t + 4); } break;
        case 9: spr(x + ((b->t < 28 && b->t & 2) ? 1 : 0), y, T_ICICLE); break;
        case 10: if (b->t < 28 && (b->t & 4)) spr(x + 4, y + 18, T_ALERT); spr2(x, y, T_CRUSH); break;
        case 11: if (b->t < 46) { if (b->t & 8) spr(b->vx < 0 ? 240 : 12, y, T_ALERT); } else { spr2(x, y, T_CAR); spr2(x + 16, y, T_CAR); spr2(x + 32, y, T_CAR); } break;
        case 12: spr2(x, y, T_PULSE); break;
        case 13: spr2(x, y, T_NUT); break;
        default: spr(x, y, T_SEED);
        }
    }
    for (i = 0, f = fx; i < NF; i++, f++) if (f->t) {
        f->t--; x = f->x - cam; y = (s16)f->y + 16;
        if (f->kind) spr(x, y - (10 - f->t) / 2, T_PUFF);
        else spr2(x, y, f->t > 10 ? T_BOOM0 : f->t > 5 ? T_BOOM1 : T_BOOM2);
    }
    if (chase_x) { x = chase_x - cam; for (y = 24; y < 160; y += 17) spr2(x + ((y & 1) ? 0 : 3), y, (fcount + y) & 2 ? T_SAW0 : T_SAW1); }
    if (boss_on && boss_warn && (fcount & 4)) spr(boss_x - cam + 12, boss_y - 1, T_ALERT);
    if (boss_on && !heart && !boss_hide && !(boss_flash & 1) && win_t < 60) {
        t = T_BOSS + (boss_fr << 4); x = boss_x - cam; y = boss_y + 16;
        for (i = 0; i < 8; i++) { spr(x, y, t); t += 2; x += 8; if (i == 3) { x -= 32; y += 16; } }
    }
    SMS_finalizeSprites();
}

#ifdef BOT
/* test-only auto-player for the boss rooms (not in the shipped ROM) */
u8 autow;
u8 bot(void) {
    u8 k = 0, i, dang = 0, tow; u16 p = px >> 4, c = boss_x + 16; s16 d = c - p, a = d < 0 ? -d : d, q;
    if (!boss_on) return autow ? K_RIGHT : 0;
    tow = d > 0 ? K_RIGHT : K_LEFT;
    if (a < 76) {
        if (boss_y > 70 && !heart) dang = 1;
        if (p < arena + 50) k |= K_RIGHT; else if (p > arena + 206) k |= K_LEFT; else if (!grounded && a < 40) k |= tow;
        else k |= tow ^ (K_LEFT | K_RIGHT);
    } else if ((d > 0) != (facing != 0) || a > 170) k |= tow;
    if (grounded && (py >> 4) < 140 && boss_y > 90) k = tow;               /* perched on a platform: hop down */
    for (i = 0; i < NB; i++) if (bu[i].on) { q = (bu[i].x >> 4) - p; if (q > -40 && q < 40 && (bu[i].y >> 4) > (py >> 4) - 60) dang = 1; }
    if ((boss_y < 84 || heart) && charge > 50 && a < 120) dang = 1;
    q = (py >> 4) - 17 - (boss_y + 16);
    if (!(charge >= 66 && !(k & (tow ^ (K_LEFT | K_RIGHT))) && ((d > 0) == (facing != 0)) && q > -16 && q < 16 && (!heart || eye_open))) k |= K_FIRE;
    if (dang && !(grounded && (old8 & K_JUMP))) k |= K_JUMP;
    if (cling && (old8 & K_JUMP)) k &= ~K_JUMP;
    return k;
}
#endif
