/* Bank 28: enemies, enemy bullets, Pim's shots, stage set pieces */
#include "game.h"
static const s8 sine[32] = {0,3,6,9,11,13,15,16,16,16,15,13,11,9,6,3,0,-3,-6,-9,-11,-13,-15,-16,-16,-16,-15,-13,-11,-9,-6,-3};
static void kill_ent(Ent *e) {
    u8 r = rnd();
    add_fx(e->x, e->y, 0); SFX(sfx_boom); score += 10; hud_dirty |= 2;
    if ((r & 3) == 0) { e->st = r >> 7; e->type = 7; e->t = 0; e->vy = -20; e->hp = 1; }
    else e->type = 0;
}
static u8 fall(Ent *e) {           /* gravity; 1 while standing */
    e->vy += 4; if (e->vy > 64) e->vy = 64;
    e->y += e->vy >> 4;
    if (e->vy > 0 && (attr_px(e->x + 8, e->y + 16) & 0x82)) { e->y &= ~15; e->vy = 0; return 1; }
    return 0;
}
void upd_ents(void) {
    u8 i, d, blocked; Ent *e = en; u16 x, p = px >> 4;
    for (i = 0; i < NE; i++, e++) {
        if (!e->type) continue;
        x = e->x; if (e->flash) e->flash--;
        if (x + 40 < cam || x > cam + 300 || e->y > 176) { e->type = 0; continue; }
        blocked = 0;
        if (e->frz) { e->frz--; if (e->type == 5) continue; goto hits; }
        e->t++;
        switch (e->type) {
        case 1:
            if (e->t & 1) {
                x = e->dir ? x + 16 : x - 1;
                if (SOLID(attr_px(x, e->y + 8)) || !attr_px(x, e->y + 17)) e->dir ^= 1; else e->x += e->dir ? 1 : -1;
            }
            break;
        case 2: e->x--; e->y = e->vy + sine[(e->t >> 1) & 31]; break;
        case 3:
            if (e->t == 80) e->st = 1;
            if (e->t == 95) add_bul(x + 4, e->y - 2, p < x ? -24 : 24, 0, 1);
            if (e->t == 110) add_bul(x + 4, e->y - 2, p < x ? -20 : 20, -10, 1);
            if (e->t == 130) { e->st = 0; e->t = 0; }
            blocked = !e->st; break;
        case 4:
            if (!e->st) { if (e->t > 36) { e->st = 1; e->vy = -58; e->dir = p > x; } }
            else {
                if (!SOLID(attr_px(e->dir ? x + 16 : x - 1, e->y + 8))) e->x += e->dir ? 1 : -1;
                if (fall(e)) { e->st = 0; e->t = 0; }
            }
            break;
        case 5:
            if (e->t > 130) e->t = 0;
            e->st = e->t > 80;
            if (e->st && touch(x + 4, e->y, 8, 32)) hurt(3, p < x + 8);
            continue;
        case 7:
            if (e->t > 240) { e->type = 0; continue; }
            fall(e);
            /* fall through */
        case 6: case 12: case 14:
            if (touch(x, e->y, 16, 16)) {
                d = e->type == 7 ? 4 : 8;
                if (e->type == 14) { plates |= 1 << stage; maxhp = 16 + pop(plates); d = maxhp; note_t = 150; hud_dirty |= 16; }
                if (e->type == 12 || (e->type == 7 && e->st)) {
                    u8 w = weapon, k;                 /* cells refill the held weapon, or the emptiest */
                    if (!w) for (k = 1, w = 1; k < 9; k++) if ((done & (1 << (k - 1))) && energy[k] < energy[w]) w = k;
                    energy[w] += d; if (energy[w] > WMAX) energy[w] = WMAX; hud_dirty |= 8;
                } else { hp += d; if (hp > maxhp) hp = maxhp; hud_dirty |= 1; }
                e->type = 0; SFX(sfx_item);
            }
            continue;
        case 8:                                        /* roller: homes once, bowls along */
            if (!e->st) { e->st = 1; e->dir = p > x; }
            fall(e); d = (e->t & 1) + 1; x = e->dir ? x + 16 : x - 1;
            if (SOLID(attr_px(x, e->y + 8))) e->dir ^= 1; else e->x += e->dir ? d : -(s8)d;
            break;
        case 9:                                        /* crusher: st 0 wait, 1 drop, 2 rest, 3 rise */
            blocked = 1;
            if (!e->st) { if (p + 26 > x && p < x + 42) { e->st = 1; e->t = 0; } }
            else if (e->st == 1) { if (e->t > 10) { e->y += 6; if (SOLID(attr_px(x + 8, e->y + 16))) { e->y &= ~15; e->st = 2; e->t = 0; shake = 6; SFX(sfx_hit); } } }
            else if (e->st == 2) { if (e->t > 40) e->st = 3; }
            else if (--e->y <= e->vy) { e->st = 0; }
            break;
        case 10:                                       /* shield tank: opens only to shoot */
            e->dir = p > x + 8;
            if (e->t < 90) { if ((e->t & 3) == 0) { x = e->dir ? x + 16 : x - 1; if (!SOLID(attr_px(x, e->y + 8)) && attr_px(x, e->y + 17)) e->x += e->dir ? 1 : -1; } }
            else if (e->t == 100) add_bul(x + 4, e->y - 2, e->dir ? 28 : -28, 0, 1);
            else if (e->t > 125) e->t = 0;
            blocked = e->t < 88; break;
        case 11:                                       /* sentry ball: drifts, aims */
            if ((e->t & 3) == 0) { if (p + 60 < x) e->x--; else if (p > x + 60) e->x++; }
            e->y = e->vy + (sine[(e->t >> 2) & 31] >> 1);
            if (e->t >= 100) { aim_bul(x + 8, e->y + 8, 22, 1); e->t = 0; }
            break;
        }
hits:
        if (!e->flash) {
            d = shot_hit(e->x, e->y, 16, 16);
            if (d) {
                e->flash = 6;
                if (hit_kind == 7 && e->type != 9) e->frz = 110;
                if (blocked && hit_kind != 3 && hit_kind != 8 && hit_kind != 10) SFX(sfx_hit);
                else if (e->type == 9) SFX(sfx_hit);
                else { if (e->hp <= d) { kill_ent(e); continue; } e->hp -= d; SFX(sfx_hit); }
            }
        }
        if (!e->frz && touch(e->x + 2, e->y + 2, 12, 13)) hurt(e->type == 9 ? 4 : 2, p < e->x + 8);
    }
}
/* ---- enemy bullets ---- */
void upd_buls(void) {
    u8 i, k; Bul *b = bu; u16 x; s16 y;
    for (i = 0; i < NB; i++, b++) {
        k = b->on; if (!k) continue;
        if (k > 6 && b->t < 255) b->t++;
        switch (k) {
        case 5:
            if (b->t) {                                /* frozen shard on the floor */
                if (++b->t > 90) b->on = 0;
                else if (touch((b->x >> 4) + 3, (b->y >> 4) + 4, 10, 11)) hurt(2, vx > 0);
                continue;
            }
            break;
        case 7: b->vx += b->vy; b->x += b->vx; x = b->x >> 4; y = b->y >> 4;   /* vy holds the pull home */
            if (b->t > 110) b->on = 0; else if (touch(x + 3, y + 3, 10, 9)) hurt(2, (px >> 4) < x + 8);
            continue;
        case 8: x = b->x >> 4;                         /* column: 34 frames of warning first */
            if (b->t == 34) { SFX(sfx_dash); if (zt == 2) flash_t = 4; }
            if (b->t > 64) b->on = 0; else if (b->t > 34 && touch(x + 4, b->y >> 4, 8, 32)) hurt(3, (px >> 4) < x + 8);
            continue;
        case 9: case 10: x = b->x >> 4;                /* hangs, shivers, drops */
            if (b->t < 28) continue;
            if (b->vy < 90) b->vy += 5; b->y += b->vy; y = b->y >> 4;
            if (y > 170 || SOLID(attr_px(x + 4, y + 14))) { b->on = 0; add_fx(x, y > 170 ? 160 : y, 1); if (k == 10) { shake = 8; SFX(sfx_boom); } }
            else if (touch(x + 1, y, k == 9 ? 6 : 14, 14)) hurt(k == 9 ? 2 : 3, (px >> 4) < x + 4);
            continue;
        case 11:                                       /* metro train, three cars */
            if (b->t == 2) SFX(sfx_horn);
            if (b->t < 46) continue;
            b->x += b->vx; x = b->x >> 4;
            if (b->t > 140) b->on = 0; else if (touch(x + 2, (b->y >> 4) + 3, 44, 12)) hurt(3, b->vx < 0);
            continue;
        case 12: if (b->t == 30) { x = b->x >> 4; y = b->y >> 4; b->on = 0; add_bul(x, y, 22, 18, 1); add_bul(x, y, -22, 18, 1); add_bul(x, y, 22, -18, 1); add_bul(x, y, -22, -18, 1); SFX(sfx_hit); continue; } break;
        case 13: x = b->x >> 4; if (x + 6 > boss_x && x < boss_x + 26) { b->on = 0; add_fx(x, b->y >> 4, 1); continue; } break;
        }
        b->x += b->vx; b->y += b->vy; if (k == 2 || k == 5) b->vy += 2;
        x = b->x >> 4; y = b->y >> 4;
        if (x + 24 < cam || x > cam + 264 || y > 170 || y < -40) { b->on = 0; continue; }
        if (k == 4) {
            u8 l = x < cam + 8, r = x > cam + 238 || SOLID(attr_px(b->vx > 0 ? x + 14 : x + 1, y + 7));
            if (l || r) { b->vx = l ? 30 : x > cam + 238 ? -30 : -b->vx; b->t++; }
            if (SOLID(attr_px(x + 8, b->vy > 0 ? y + 14 : y + 1)) || y < 2) { b->vy = y < 2 ? 24 : -b->vy; b->t++; }
            if (b->t > 4) { b->on = 0; add_fx(x + 4, y > 0 ? y : 0, 1); continue; }
        } else if (k != 3 && k != 13 && SOLID(attr_px(x + 4, y + 7))) {
            if (k == 5) { b->t = 1; b->y = (((y + 7) & ~15) - 16) << 4; continue; }
            b->on = 0; continue;
        }
        if (k > 2 && k != 12) { if (touch(x + 3, y + (k == 6 ? 6 : 4), 10, k == 6 ? 3 : 10)) hurt(2, (px >> 4) < x + 8); }
        else if (touch(x + 1, y + 5, 6, 6)) { hurt(2, b->vx < 0); if (!god) b->on = 0; }
    }
}
/* ---- cracked walls: any copied weapon opens them ---- */
static void break_wall(u16 x, s16 y) {
    u8 c = x >> 4, r = (u8)y >> 4, i; u8 *a = lvl_attr + (u16)c * 11;
    for (i = 0; i < 11; i++) if (a[i] == 0x84) { a[i] = 0; add_fx((u16)c << 4, i << 4, 0); }
    (void)r; brk_c = (u16)c << 1; brk_n = 2; SFX(sfx_boom); shake = 6;
}
/* ---- shots: 1-3 spark sizes, 4-11 copied weapons ---- */
static Shot *fire(u8 kind) {
    u8 i; u16 x = px >> 4; Shot *s = sh;
    for (i = 0; i < NS; i++, s++) if (!s->on) {
        s->on = kind; s->dir = cling ? !facing : facing; s->t = 0; s->y = (py >> 4) - (dash_t ? 13 : 23);
        s->x = s->dir ? x + 5 : x - (kind == 1 ? 13 : 21); s->vx = s->dir ? 6 : -6; s->vy = 0; shoot_t = 12;
        return s;
    }
    return 0;
}
static void fire_weapon(void) {
    u8 i; Shot *s;
    if (!energy[weapon]) { SFX(sfx_hit); return; }
    if (weapon == 3 || weapon == 8) { for (i = 0; i < NS; i++) if (sh[i].on) { if (weapon == 3) return; sh[i].on = 0; } }
    s = fire(weapon + 3); if (!s) return;
    switch (weapon) {
    case 2: s->vx = s->dir ? 3 : -3; SFX(sfx_dash); break;
    case 3: s->vy = -2; s = fire(6); if (s) s->vy = 0; s = fire(6); if (s) s->vy = 2; SFX(sfx_dash); break;
    case 5: s->vx = s->dir ? 3 : -3; s->vy = -5; SFX(sfx_jump); break;
    case 6: s->vx = s->dir ? 4 : -4; SFX(sfx_mid); break;
    case 7: s->vx = s->dir ? 8 : -8; SFX(sfx_mid); break;
    case 8: s = fire(11); if (s) s->t = 11; s = fire(11); if (s) s->t = 21; SFX(sfx_mid); break;
    default: SFX(sfx_shot);
    }
    energy[weapon]--; hud_dirty |= 8;
}
static void seek(Shot *s) {
    u8 i; Ent *e = en; u16 tx = 0; s16 ty = 0;
    if (boss_on && !win_t) { tx = boss_x + 8; ty = boss_y + 8; }
    else for (i = 0; i < NE; i++, e++) if (e->type && e->type != 5 && e->type != 6 && e->type != 7 && e->type != 9 && e->type != 12 && e->type != 14 && e->x < cam + 250) { tx = e->x; ty = e->y; break; }
    if (!tx) return;
    if (tx > s->x) { if (s->vx < 4) s->vx++; } else if (s->vx > -4) s->vx--;
    if (ty > s->y) { if (s->vy < 3) s->vy++; } else if (s->vy > -3) s->vy--;
}
void upd_shots(u8 pr) {
    u8 i, k, a8, full = fast_charge ? 44 : 64; Shot *s = sh;
    if (pr & K_FIRE) {
        if (keys8 & K_DOWN) { if (done) { next_weapon(0); shell_colour(); hud_dirty |= 8; SFX(sfx_ready); } }
        else if (weapon) fire_weapon();
        else if (fire(1)) SFX(sfx_shot);
    }
    if (!weapon) {
        if (keys8 & K_FIRE) {
            if (charge < 200) charge++;
            if (charge == 24 || charge == full) SFX(sfx_ready);
        } else {
            if (charge >= full) { if (fire(3)) SFX(sfx_big); } else if (charge >= 24) { if (fire(2)) SFX(sfx_mid); }
            charge = 0;
        }
    }
    for (i = 0; i < NS; i++, s++) {
        k = s->on; if (!k) continue;
        s->t++;
        if (k == 4) {                                  /* sickle slows, turns, comes home */
            if ((s->t & 3) == 0) s->vx += s->dir ? -1 : 1;
            if (s->t > 60) s->on = 0;
        } else if (k == 5) { if (s->t > 18) s->on = 0; }
        else if (k == 8) { if ((s->t & 3) == 0) s->vy++; }
        else if (k == 9) { if ((s->t & 3) == 0) seek(s); if (s->t > 110) s->on = 0; }
        else if (k == 11) {
            u8 a = s->t & 31;
            s->x = (px >> 4) - 8 + sine[(a + 8) & 31] + (sine[(a + 8) & 31] >> 1); s->y = (py >> 4) - 19 + sine[a] + (sine[a] >> 1);
            if (s->t > 220) s->on = 0;
            continue;
        }
        s->x += s->vx; s->y += s->vy;
        if (s->x + 8 < cam || s->x > cam + 250 || s->y > 176 || s->y < -16) s->on = 0;
        else if ((a8 = attr_px(s->x + 6, s->y + 7)) == 0x84 && k > 3) { break_wall(s->x + 6, s->y + 7); s->on = 0; }
        else if (k != 4 && k != 10 && SOLID(a8)) { s->on = 0; add_fx(s->x, s->y > 0 ? s->y + 2 : 0, 1); }
    }
}
/* ---- one set piece per district ---- */
void zone_step(void) {
    u16 p = px >> 4; u8 t, d = 0, g = base_grav;
    if (!zt || boss_on || dead_t || p < ((u16)z0 << 4) || p > ((u16)z1 << 4) + 15) { if (zone_t) { zone_t = 0; chase_x = 0; dim_want = 0; grav = base_grav; } return; }
    zone_t++; t = (u8)zone_t;
    switch (zt) {
    case 1:                                            /* thresher wall sweeps the field */
        if (zone_t == 1) { chase_x = p > 150 ? p - 150 : 0; SFX(sfx_horn); }
        if (zone_t < 60) break;
        chase_x += (t & 3) ? 1 : 2; if (chase_x + 190 < p) chase_x = p - 190;
        if ((t & 15) == 0) SFX(sfx_hit);
        if (p < chase_x + 20) { hurt(3, 0); if (!inv) px += 32; }
        break;
    case 2: if (t % 100 == 40) { add_bul(p - 8, 112, 0, 0, 8); add_bul(p + (facing ? 52 : -68), 112, 0, 0, 8); } break;
    case 3: if (t % 44 == 20) add_bul(p - 40 + (rnd() & 95), 0, 0, 0, 9); break;
    case 4: if (zone_t & 256) { g = 4; d = 1; } break; /* tide goes out: jumps get short */
    case 5: if (zone_t % 210 == 60) add_bul(cam + 250, 128, -80, 0, 11); break;
    case 6: if (t > 90 && t < 215) d = 2; break;
    case 7: if (t > 140) { g = 2; if ((t & 7) == 0) add_fx(cam + rnd(), 120 + (rnd() & 15), 1); if ((t & 31) == 0) add_bul(p - 60 + (rnd() & 127), 0, 0, 8, 2); } break;
    case 8: if (t % 72 == 30) { add_bul(p + (facing ? 24 : -40), 112, 0, 0, 8); add_bul(p + (facing ? 80 : -96), 112, 0, 0, 8); } break;
    }
    grav = g; dim_want = d;
}
