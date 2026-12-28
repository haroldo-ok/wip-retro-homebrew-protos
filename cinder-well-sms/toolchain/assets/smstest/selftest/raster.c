/* SPDX-License-Identifier: MIT -- Copyright (c) 2026 Haroldo-OK. See LICENSE. */
/* smstest self-test ROM: raster behaviour the harness must reproduce.
 *
 * 1. HUD split: vertical stripes fill the screen. The frame interrupt sets the
 *    horizontal scroll to the moving camera; a line interrupt at line 95 sets
 *    it back to 0. On the VDP a register-8 write takes effect on the next
 *    line, so lines 0-95 scroll and lines 96-191 stay fixed.
 * 2. Beam timing: every frame, during VBlank, cells (0,2) and (0,20) are set
 *    to the blank tile; once the beam passes line 100 both are set to a red
 *    tile. Row 2 (lines 16-23) has already been drawn, row 20 (lines 160-167)
 *    has not, so on hardware only row 20 shows red. `liverender 1` must show
 *    exactly that; the default end-of-frame renderer shows neither (VBlank has
 *    reset both cells by the time the screenshot is taken).
 * 3. Pacing: all active-display VRAM writes go through SMSlib, so
 *    `expectpace 0` must pass at the default 27-cycle threshold.
 * 4. Sprite magnification (VDP R1 bit 0, SMSlib SPRITEMODE_ZOOMED): one 8x8
 *    red sprite added at (200,120) must cover 16x16 pixels, (200..215, 120..135).
 *    (SMS_addSprite stores y-1 in the SAT, so the sprite starts on line y.)
 * 5. Joypads: the raw I/O ports 0xDC and 0xDD are copied to port_dc/port_dd
 *    every frame, so the script can check that player-1 and player-2 buttons
 *    land on the right (active-low) bits.
 * 6. Harness commands: v2 reads the name table (cell (0,0) = tile 1,
 *    (1,0) = tile 0); pressuntil keeps tapping until frames_done passes a
 *    value; after `reset` the ROM boots again (frames_done starts over).
 *
 * Checked by selftest.sh (build + run + pixel checks). */
#include "SMSlib.h"

#define T_BLANK 0
#define T_WHITE 1
#define T_RED   2

static const unsigned char tiles[3 * 32] = {
    /* 0: colour 0 */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* 1: colour 1 */ 0xFF,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0, 0xFF,0,0,0,
    /* 2: colour 2 */ 0,0xFF,0,0, 0,0xFF,0,0, 0,0xFF,0,0, 0,0xFF,0,0, 0,0xFF,0,0, 0,0xFF,0,0, 0,0xFF,0,0, 0,0xFF,0,0,
};
static const unsigned char pal[16] = { RGB(0,0,0), RGB(3,3,3), RGB(3,0,0) };

unsigned char camera;          /* top-half scroll, advanced by the frame IRQ */
unsigned int  frames_done;     /* main-loop passes completed (for the script) */
unsigned char port_dc, port_dd; /* raw joypad ports, sampled every frame */
__sfr __at 0xDC IO_DC;
__sfr __at 0xDD IO_DD;

static void frame_irq(void) { camera += 3; SMS_setBGScrollX(camera); }
static void line_irq(void)  { SMS_setBGScrollX(0); }

void main(void)
{
    unsigned char x, y;
    SMS_displayOff();
    SMS_loadTiles(tiles, 0, sizeof tiles);
    SMS_loadBGPalette(pal);
    SMS_loadSpritePalette(pal);
    SMS_setBackdropColor(0);
    SMS_useFirstHalfTilesforSprites(1);   /* sprite patterns from tiles 0-255 */
    SMS_setSpriteMode(SPRITEMODE_ZOOMED);
    SMS_initSprites(); SMS_addSprite(200, 120, T_RED); SMS_finalizeSprites(); SMS_copySpritestoSAT();
    for (y = 0; y < 28; y++) {
        SMS_setNextTileatXY(0, y);
        for (x = 0; x < 32; x++) SMS_setTile((x & 1) ? T_BLANK : T_WHITE);
    }
    SMS_setFrameInterruptHandler(frame_irq);
    SMS_setLineInterruptHandler(line_irq);
    SMS_setLineCounter(95);
    SMS_enableLineInterrupt();
    SMS_displayOn();
    for (;;) {
        SMS_waitForVBlank();
        SMS_setTileatXY(0, 2, T_BLANK);
        SMS_setTileatXY(0, 20, T_BLANK);
        while (SMS_getVCount() >= 50) ;                 /* wait for the new frame */
        while (SMS_getVCount() < 100) ;                 /* beam is past line 100 */
        SMS_setTileatXY(0, 2, T_RED);                   /* row 2 already drawn  */
        SMS_setTileatXY(0, 20, T_RED);                  /* row 20 not yet drawn */
        port_dc = IO_DC; port_dd = IO_DD;
        frames_done++;
    }
}

SMS_EMBED_SEGA_ROM_HEADER(9999, 0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(1, 0, "skill", "smstest selftest", "raster and beam-timing checks");
