/* Pim's movement. Platform-clean: also compiled on the host by tools/reach.c
   to prove that every stage can be finished. */
#include "player.h"
u16 px; s16 py, vx, vy;
u8 facing, grounded, cling, dash_t, air_dash, boost, lock_t, hurt_t, on_spike, ev_jump, ev_dash;
u8 can_airdash; u16 min_x, max_x;
u8 lvl_attr[LEVEL_COLS*11];
u8 grav = 4; s8 wind;
static u8 ground_a;
u16 sh_x0; u8 sh_n, ev_flip;
u8 tap_t, tap_dir, prev_keys;

#define WALK 24
#define DASH 54
#define JUMPV (-80)
#define HALF 5

u8 attr_px(u16 x, s16 y) {
    u16 c; u8 r;
    if (y < 0 || y >= 176) return 0;
    c = x >> 4; r = (u8)y >> 4;
    return lvl_attr[(c << 3) + (c << 1) + c + r];
}
void player_reset(u16 x, s16 y) {
    px = x << 4; py = y << 4; vx = vy = 0; facing = 1; grounded = 1;
    cling = dash_t = air_dash = boost = lock_t = hurt_t = on_spike = tap_t = 0; prev_keys = 0xFF;
}
/* side test for a body whose leading edge is at x */
static u8 wall_at(u16 x, s16 fy, u8 low) {
    if (SOLID(attr_px(x, fy - 1))) return 1;
    if (SOLID(attr_px(x, fy - 13))) return 1;
    if (!low && SOLID(attr_px(x, fy - 21))) return 1;
    return 0;
}
static void start_dash(void) { dash_t = 22; boost = 1; ev_dash = 1; }

void player_step(u8 keys) {
    u8 pr = keys & ~prev_keys, low, a, near = 0;
    u16 x; s16 fy, ny, t;
    prev_keys = keys; ev_jump = ev_dash = ev_flip = 0;
    if (tap_t) tap_t--;
    x = px >> 4; fy = py >> 4;
    if (hurt_t) { hurt_t--; keys = 0; pr = 0; dash_t = 0; boost = 0; }

    /* which wall is within reach? */
    if (!grounded && !hurt_t) {
        if (SOLID(attr_px(x + HALF + 2, fy - 10))) near = 1;
        else if (SOLID(attr_px(x - HALF - 3, fy - 10))) near = 2;
    }
    /* double tap = dash */
    a = pr & (K_LEFT | K_RIGHT);
    if (a) {
        if (tap_t && tap_dir == a && !dash_t) {
            if (grounded) start_dash();
            else if (can_airdash && !air_dash && !near) { start_dash(); air_dash = 1; dash_t = 14; }
        }
        tap_dir = a; tap_t = 14;
    }
    /* horizontal intent */
    if (lock_t) lock_t--;
    else if (!hurt_t) {
        s16 want = 0;
        if (keys & K_LEFT) { facing = 0; want = boost ? -DASH : -WALK; }
        else if (keys & K_RIGHT) { facing = 1; want = boost ? DASH : WALK; }
        if (grounded && ground_a == 0x81) {            /* ice: slow to start, slow to stop */
            if (vx < want) { vx += 2; if (vx > want) vx = want; }
            else if (vx > want) { vx -= 2; if (vx < want) vx = want; }
        } else vx = want;
    }
    if (dash_t) {
        dash_t--;
        vx = facing ? DASH : -DASH;
        if (!dash_t) {
            /* under a low ceiling: keep scooting until there is headroom */
            if (grounded && (SOLID(attr_px(x - HALF, fy - 21)) || SOLID(attr_px(x + HALF - 1, fy - 21)))) dash_t = 1;
            else if (grounded) boost = 0;
        }
    }
    /* jumping */
    if (pr & K_JUMP) {
        if (grounded) {
            if ((keys & K_DOWN) && !dash_t) start_dash();
            else if (!SOLID(attr_px(x - HALF, fy - 23)) && !SOLID(attr_px(x + HALF - 1, fy - 23))) {
                vy = JUMPV; grounded = 0; ev_jump = 1; if (dash_t) { dash_t = 0; boost = 1; }
            }
        } else if (near) {
            vy = JUMPV + 4; ev_jump = 1; dash_t = 0; air_dash = 0; boost = 0;
            vx = near == 1 ? -28 : 28; lock_t = 8; facing = near == 1; cling = 0;
        }
    }
    if (vy < -24 && !(keys & K_JUMP) && !hurt_t) vy = -24;

    /* horizontal move */
    low = dash_t != 0;
    t = vx;
    if (grounded) { if (ground_a == 0x82) vx += 10; else if (ground_a == 0x83) vx -= 10; }
    else if (!near && !dash_t) vx += wind;
    if (vx) {
        px += vx;
        if (px < min_x) px = min_x;
        if (px > max_x) px = max_x;
        x = px >> 4;
        if (vx > 0) {
            if (wall_at(x + HALF - 1, fy, low)) {
                px = (((x + HALF - 1) & 0xFFF0) - HALF) << 4; vx = 0; if (!low) boost = 0; else { dash_t = 0; boost = 0; }
            }
        } else if (wall_at(x - HALF, fy, low)) {
            px = (((x - HALF) & 0xFFF0) + 16 + HALF) << 4; vx = 0; dash_t = 0; boost = 0;
        }
        x = px >> 4;
        if (vx) vx = t;                                /* drift is not momentum */
    }
    /* wall cling */
    cling = 0;
    if (dash_t && !grounded) vy = 0;               /* air dash flies level */
    else {
        vy += grav; if (vy > (grav < 4 ? 36 : 76)) vy = grav < 4 ? 36 : 76;
        if (near && vy > 0 && !lock_t && ((near == 1 && (keys & K_RIGHT)) || (near == 2 && (keys & K_LEFT)))) {
            cling = 1; air_dash = 0; boost = 0; if (vy > 14) vy = 14;
        }
    }
    /* vertical move */
    ny = py + vy; t = ny >> 4;
    if (vy >= 0) {
        u8 l = attr_px(x - HALF + 1, t), r = attr_px(x + HALF - 2, t);
        grounded = 0;
        if (SOLID(l | r) || ((l == 2 || r == 2) && fy <= (t & ~15))) {
            if (fy <= (t & ~15) || SOLID(l | r)) {
                ny = (t & ~15) << 4; grounded = 1; vy = 0; air_dash = 0; ground_a = SOLID(l) ? l : r;
                if (!dash_t) boost = 0;
            }
        }
    } else {
        if (SOLID(attr_px(x - HALF + 1, t - 22)) || SOLID(attr_px(x + HALF - 2, t - 22))) {
            if (t > 22) { ny = (((t - 22) & ~15) + 16 + 22) << 4; vy = 0; }
        }
        grounded = 0;
    }
    py = ny;
    fy = py >> 4;
    on_spike = attr_px(x, fy - 4) == 3 || attr_px(x - 4, fy - 1) == 3 || attr_px(x + 3, fy - 1) == 3;
    /* only the pointed lower part of the cell bites */
    if (on_spike && ((u8)fy & 15) < 7 && ((u8)fy & 15) != 0) on_spike = 0;
    if (sh_n) {                                        /* climbing out of the top leads one screen up */
        x = px >> 4;
        if (x >= sh_x0 && x < sh_x0 + ((u16)sh_n << 8)) {
            u8 k = (x - sh_x0) >> 8; u16 s = sh_x0 + ((u16)k << 8);
            if (k && x < s + 21) px = (s + 21) << 4;
            if (k < sh_n - 1 && x > s + 235) px = (s + 235) << 4;
            if (py < 0 && k < sh_n - 1) { px += 4096; py += 176 << 4; ev_flip = 1; }
            else if (py > (180 << 4) && k) { px -= 4096; py -= 176 << 4; ev_flip = 1; }
        }
    }
}
