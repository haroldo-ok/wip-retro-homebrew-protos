/* Bank 30: title, story, city map and other still screens */
#include "game.h"
static const u8 nodes[8][2] = { NODES };
static const char *const mode[3] = { "EASY  ", "NORMAL", "HARD  " };
static const char *const stage_name[13] = { "THE GLASS FARM", "THE BOILER DEEP", "THE STORM ROOFS", "THE COLD STORE", "THE SUNK DOCKS", "THE NIGHT METRO", "THE STAR DOME", "THE SCRAP FIELD",
    "THE EXPRESSWAY", "SPIRE 1  THE GATE", "SPIRE 2  THE LINE", "SPIRE 3  ECHO HALL", "SPIRE 4  THE CROWN" };
static const char *const boss_name[8] = { "HARROW", "OLD BOILER", "VANE", "CHILLER", "DREDGE", "SEMAPHORE", "PRISMA", "MAGNA" };
static const char *const wdesc[9] = { "", "FLIES OUT AND COMES BACK", "SHORT RANGE, BIG HEAT", "THREE BLADES OF WIND", "FREEZES SMALL MACHINES", "HEAVY LOB", "SEEKS A TARGET", "CUTS THROUGH WALLS", "THREE NUTS ORBIT PIM" };
static void centre(u8 y, const char *s) { u8 n = 0; while (s[n]) n++; print((32 - n) >> 1, y, s); }
static const char *const st_open[] = { "THE CITY OF GLASS RAN ITSELF.", "ONE STORMY NIGHT THE GOVERNOR,", "THE MACHINE ATOP THE SPIRE,", "GAVE EVERY ROBOT ONE ORDER:", "KEEP THE PEOPLE OUT.", "PIM, A LAMP REPAIR NEWT,", "WAS SWITCHED OFF THAT NIGHT.", "PIM NEVER GOT THE ORDER." };
static const char *const st_grid[] = { "THE EXPRESSWAY IS OPEN.", "EIGHT DISTRICT ROBOTS HOLD", "THE CITY POWER GRID.", "BEAT ONE AND PIM CAN COPY", "ITS TOOL. EVERY DISTRICT", "ROBOT FEARS ANOTHER ONE'S." };
static const char *const st_spire[] = { "EIGHT DISTRICTS ARE FREE.", "THE GRID GOES QUIET, AND", "THE SPIRE UNLOCKS ITS GATE.", "FOUR FLOORS UP, THE GOVERNOR", "IS STILL GIVING ORDERS." };
static const char *const st_end1[] = { "THE LAST ORDER IS CANCELLED.", "HARROW GOES BACK TO THE FARM.", "CHILLER MAKES ICE CREAM.", "SEMAPHORE WAVES THE FIRST", "TRAIN HOME IN A LONG WHILE.", "ON THE SPIRE, ONE SMALL NEWT", "CHANGES A LIGHT BULB." };

/* picture on top, four typed lines per page below */
void story(u8 k) {
    const char *const *l = k == 0 ? st_open : k == 1 ? st_grid : k == 2 ? st_spire : st_end1;
    u8 n = k == 0 ? 8 : k == 1 ? 6 : k == 2 ? 5 : 7, i, j, q, o = 0xFF, t;
    state = k == 3 ? 4 : 7; text_mode();
    switch (k) {
    case 0: gfx(25, scene0_gfx, 16, SCENE0_SIZE); mapload(25, scene0_map, 1, 896); bgpal(25, scene0_pal); break;
    case 1: gfx(25, scene1_gfx, 16, SCENE1_SIZE); mapload(25, scene1_map, 1, 896); bgpal(25, scene1_pal); break;
    case 2: gfx(26, scene2_gfx, 16, SCENE2_SIZE); mapload(26, scene2_map, 1, 896); bgpal(26, scene2_pal); break;
    default: gfx(26, scene3_gfx, 16, SCENE3_SIZE); mapload(26, scene3_map, 1, 896); bgpal(26, scene3_pal);
    }
    put_pim(k == 2 ? 72 : 40, 88, 0); SMS_displayOn(); song(k == 0 ? M_OVER : k == 3 ? M_END : M_SELECT);
    for (i = 0; i < n; i++) {
        j = i & 3;
        if (i && !j) { wait_key(300); SMS_waitForVBlank(); for (q = 16; q < 24; q += 2) print(0, q, "                                "); }
        SMS_waitForVBlank(); centre(16 + j * 2, l[i]);
        for (t = 0; t < 40; t++) { SMS_waitForVBlank(); q = pad(); if ((q & ~o) & (K_FIRE | K_JUMP)) t = 40; o = q; }
    }
    wait_key(900);
}
static void title_pic(void) { text_mode(); gfx(6, title_gfx, 0, TITLE_SIZE); mapload(6, title_map, 0, 1536); bgpal(3, title_pal); }
/* returns 1 for continue */
u8 title_screen(void) {
    u8 k, o = 0xFF, has, c, pr;
    state = 0; weapon = 0; diff = 1; title_pic(); has = load_game(); c = has;
    print(9, 21, "NEW GAME"); if (has) print(9, 22, "CONTINUE"); print(9, 23, "MODE"); print(14, 23, mode[diff]); print(21, 23, "L/R");
    SMS_displayOn(); song(M_TITLE);
    for (;;) {
        SMS_waitForVBlank(); fcount++; k = pad(); rnd(); SMS_resetPauseRequest(); pr = k & ~o; o = k;
        if (has && (pr & (K_UP | K_DOWN))) { c ^= 1; SFX(sfx_ready); }
        if (pr & (K_LEFT | K_RIGHT)) { diff = (diff + (pr & K_LEFT ? 2 : 1)) % 3; print(14, 23, mode[diff]); SFX(sfx_ready); }
        print(7, 21, !c && (fcount & 16) ? "+" : " "); print(7, 22, c && (fcount & 16) ? "+" : " ");
        if (pr & (K_FIRE | K_JUMP)) return c;
    }
}
void card(void) {
    state = 1; text_mode(); centre(5, stage_name[stage]);
    if (stage == 8) {
        print(3, 9, "D-PAD      WALK"); print(3, 11, "1          SPARK"); print(3, 12, "HOLD 1     CHARGE");
        print(3, 14, "2          JUMP"); print(3, 15, "2 ON WALL  KICK OFF"); print(3, 17, "TAP TAP    DASH"); print(3, 18, "DOWN+2     DASH");
        print(3, 21, "DASH THEN JUMP TO FLY FAR");
    } else {
        if (stage < 8) centre(8, boss_name[stage]);
        print(4, 13, "DOWN+1   CHANGE WEAPON"); print(4, 15, "PAUSE    PICK WITH L/R");
    }
    put_pim(116, stage == 8 ? 60 : 144, 0); if (stage == 8) no_sprites(); SMS_displayOn(); wait_key(400);
}
void reward(void) {
    u8 n = pop(done);
    state = 5; weapon = stage + 1; text_mode(); centre(4, "PIM COPIED"); centre(6, wname[weapon]); centre(9, wdesc[weapon]);
    if (n == 2) { centre(13, "NEW PART: AIR DASH"); centre(15, "TAP TAP WHILE JUMPING"); }
    if (n == 4) { centre(13, "NEW PART: HOT COIL"); centre(15, "SPARKS CHARGE FASTER"); }
    if (n == 6) { centre(13, "NEW PART: THICK SHELL"); centre(15, "HITS HURT LESS"); }
    put_pim(116, 144, 11); SMS_displayOn(); song(M_SELECT); waitn(30); wait_key(0); weapon = 0;
}
static void face(u8 i) {
    u8 c = nodes[i][0], r = nodes[i][1], x, y; u16 t = T_FACES + ((u16)i << 4);
    for (y = 0; y < 4; y++) { SMS_setNextTileatXY(c, r + y); for (x = 0; x < 4; x++) { SMS_setTile(done & (1 << i) ? 256 : t | TILE_USE_SPRITE_PALETTE); t++; } }
    if (done & (1 << i)) { print(c, r + 1, "FREE"); print(c, r + 2, "    "); }
}
/* the city power grid: eight districts wired to the Spire */
void grid_map(void) {
    u8 k, o = 0xFF, pr, i, b, x, y; s16 dx, dy, m, best;
    state = 6; weapon = 0; text_mode();
    gfx(7, city_gfx, 0, CITY_SIZE); mapload(7, city_map, 0, 1536); gfx(7, faces_gfx, T_FACES, 4096); bgpal(3, map_pal); gfx(3, spr_gfx + (T_MOTE1 - 12) * 32, 124, 64);
    for (i = 0; i < 8; i++) face(i);
    centre(0, "CITY POWER GRID"); song(M_SELECT);
    for (i = 0; i < 8 && (done & (1 << sel)); i++) sel = (sel + 1) & 7;
    b = 1;
    for (;;) {
        if (b) { print(4, 21, "                        "); print(4, 22, "                        "); centre(21, stage_name[sel]); centre(22, done & (1 << sel) ? (plates & (1 << sel)) ? "RESTORED, PLATE FOUND" : "RESTORED, PLATE MISSING" : boss_name[sel]); b = 0; }
        x = nodes[sel][0] * 8; y = nodes[sel][1] * 8; i = (fcount >> 3) & 1;
        SMS_initSprites(); SMS_addSprite(x - 8 + i, y - 12 + i, 124); SMS_addSprite(x + 33 - i, y - 12 + i, 124); SMS_addSprite(x - 8 + i, y + 29 - i, 124); SMS_addSprite(x + 33 - i, y + 29 - i, 124);
        SMS_finalizeSprites(); SMS_waitForVBlank(); SMS_copySpritestoSAT(); SMS_displayOn();
        fcount++; rnd(); SMS_resetPauseRequest(); k = pad(); pr = k & ~o; o = k;
        if (pr & 15) {                                 /* nearest district in that direction */
            best = 999; m = sel;
            for (i = 0; i < 8; i++) if (i != sel) {
                dx = (s16)nodes[i][0] - nodes[sel][0]; dy = (s16)nodes[i][1] - nodes[sel][1];
                if (pr & (K_UP | K_DOWN)) { s16 t = dx; dx = dy; dy = t; }
                if (pr & (K_LEFT | K_UP)) dx = -dx;
                if (dx <= 0) continue;
                if (dy < 0) dy = -dy;
                dx += dy * 2; if (dx < best) { best = dx; m = i; }
            }
            if (m != sel) { sel = m; b = 1; SFX(sfx_ready); }
        }
        if (pr & (K_FIRE | K_JUMP)) { SFX(sfx_big); waitn(20); stage = sel; return; }
    }
}
void game_over(void) {
    state = 3; weapon = 0; text_mode(); centre(8, "POWER DOWN"); centre(12, "PRESS 1 TO REBOOT"); print(9, 15, "SCORE"); num(16, 15, score, 5); SMS_setTileatXY(21, 15, 256 + font[16]);
    put_pim(116, 144, 10); SMS_displayOn(); song(M_OVER); waitn(40); wait_key(0); score = 0; lives = diff ? 3 : 5;
}
void ending(void) {
    story(3);
    title_pic(); centre(21, "THE CITY IS LIT AGAIN"); centre(22, "THANKS FOR PLAYING"); if (plates == 255) centre(23, "ALL EIGHT PLATES FOUND!"); SMS_displayOn(); song(M_END); waitn(120); wait_key(0);
}
