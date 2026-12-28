/* Prerendered-animation player.
 *
 * A clip is a chain of records. Each record = { hold, event, tile uploads, name-table cell changes }.
 * Uploads only ever touch slots that are not on screen, then the window's name table (kept in RAM) is
 * blitted whole inside VBlank, so every animation frame appears at once with no tearing. */
#include "SMSlib.h"
#include "PSGlib.h"
#include "video.h"
#include "video_data.h"
#include "audio_data.h"

__sfr __at 0xBF VDPC;
__sfr __at 0xBE VDPD;

volatile u8 v_busy, v_flip, v_palf, v_satf, v_clock;
u8 v_pal[16], v_satn, v_saty[16], v_satx[32];
volatile u16 v_keys; u8 v_fast; u8 v_mbank; u8 v_pal50; u16 v_ticks; static u8 five;
u8 v_map[896];
u8 v_up[1280];
u8 v_state, v_event, v_stop, v_frame, v_shown;
static u8 v_ev, v_loop, v_left, v_hold, v_curhold, v_timer, v_bank, v_bank0, v_n;
static u8 *v_ptr, *v_ptr0;
/* arguments of the assembly helpers */
u8 *a_src, *a_slots; u8 a_cnt, a_hi;
u8 *a_p, *a_e; u8 a_first; u16 a_last;
u8 b_row, b_rows;

enum { ST_DONE, ST_NEXT, ST_UP, ST_WAIT, ST_FLIP };

/* 896 unrolled OUTIs = 14336 cycles: fits the 70-line VBlank (15960) */
static void blit_code(void) __naked { __asm
	.rept 896
	outi
	.endm
	ret
__endasm; }

static void blit(void) __naked { __asm
	ld	a,(_b_row)
	ld	l,a
	ld	h,#0
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl		; row*64
	ld	a,l
	out	(#0xBF),a
	ld	a,h
	or	a,#0x78
	out	(#0xBF),a
	ld	de,#_v_map
	add	hl,de
	ex	de,hl		; de = source
	ld	a,(_b_rows)	; target = code_end - rows*128
	rrca
	ld	b,a
	and	a,#0x7F
	ld	h,a
	ld	a,b
	and	a,#0x80
	ld	l,a		; hl = rows*128
	push	de
	ex	de,hl
	ld	hl,#(_blit_code + 1792)
	or	a,a
	sbc	hl,de
	pop	de
	ex	de,hl		; hl = source, de = target
	push	de
	ld	c,#0xBE
	ret
__endasm; }

/* upload a_cnt tiles from a_src into the slots listed at a_slots; safe while the display is on */
static void up_tiles(void) __naked { __asm
	ld	hl,(_a_src)
	ld	de,(_a_slots)
	ld	a,(_a_cnt)
	ld	b,a
00001$:
	push	bc
	ld	a,(de)
	inc	de
	push	de
	ld	e,a
	ld	a,(_a_hi)
	ld	d,a		; de = slot
	ex	de,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	add	hl,hl
	ex	de,hl
	ld	a,d
	or	a,#0x40
	ld	d,a
	di
	ld	a,e
	out	(#0xBF),a
	ld	a,d
	out	(#0xBF),a
	ei
	ld	c,#0xBE
	.rept 32
	outi
	nop
	nop
	nop
	.endm
	pop	de
	pop	bc
	dec	b
	jp	nz,00001$
	ld	(_a_src),hl
	ld	(_a_slots),de
	ret
__endasm; }

/* apply the cell runs at a_p to v_map; a_first = first run's skip, a_last = end offset */
static void cells(void) __naked { __asm
	ld	hl,(_a_p)
	ld	de,#_v_map
00010$:
	ld	a,(hl)
	inc	hl
	inc	a
	jr	z,00019$
	dec	a
	add	a,a		; skip*2
	jr	nc,00011$
	inc	d
00011$:
	add	a,e
	ld	e,a
	jr	nc,00012$
	inc	d
00012$:
	ld	a,(hl)
	inc	hl
	ld	c,#0
	bit	7,a
	jr	z,00013$
	inc	c
	and	a,#0x7F
00013$:
	or	a,a
	jr	z,00010$
	ld	b,a
	ld	a,c
00014$:
	ld	c,(hl)
	inc	hl
	ex	de,hl
	ld	(hl),c
	inc	hl
	ld	(hl),a
	inc	hl
	ex	de,hl
	djnz	00014$
	jr	00010$
00019$:
	ld	(_a_p),hl
	ld	(_a_e),de
	ret
__endasm; }

static void out_pal(void) {
	u8 i; const u8 *p = v_pal;
	VDPC = 0; VDPC = 0xC0;
	for (i = 16; i; --i) VDPD = *p++;
}
static void out_sat(void) {
	u8 i; const u8 *p = v_saty;
	VDPC = 0x00; VDPC = 0x7F;
	for (i = v_satn; i; --i) VDPD = *p++;
	VDPD = 0xD0;
	p = v_satx;
	VDPC = 0x80; VDPC = 0x7F;
	for (i = v_satn; i; --i) { VDPD = *p++; VDPD = *p++; }
}

void v_isr(void) {
	v_keys |= SMS_getKeysPressed();
	if (!v_busy) {
		if (v_flip) { if (b_rows) blit(); v_flip = 0; if (v_palf == 2) { out_pal(); v_palf = 0; } }
		else {
			if (v_palf) { out_pal(); v_palf = 0; }
			if (v_satf) { out_sat(); v_satf = 0; }
		}
	}
	{
		SMS_saveROMBank();
		SMS_mapROMBank(v_mbank); PSGFrame();
		SMS_mapROMBank(AUDIO_BANK); PSGSFXFrame();
		if (v_pal50 && ++five == 5) { five = 0; SMS_mapROMBank(v_mbank); PSGFrame(); SMS_mapROMBank(AUDIO_BANK); PSGSFXFrame(); if (v_timer < 254) ++v_timer; }
		SMS_restoreROMBank();
	}
	++v_clock;
}

static u8 *u_p; static u8 u_left, u_bank;

static void parse(void) {
	u8 *p = v_ptr, *d = v_up; u8 n, k;
	SMS_mapROMBank(v_bank);
	if (*p == 0xFF) { ++v_bank; SMS_mapROMBank(v_bank); p = (u8 *)0x8000; }
	v_hold = *p++; v_ev = *p++;
	while ((n = *p) != 0) {
		k = (n & 127) + 4;
		__builtin_memcpy(d, p, k); d += k; p += k;
	}
	*d = 0; ++p;
	u_p = v_up; u_left = 0;
	/* rows touched */
	if (*p == 255) { b_rows = 0; a_p = p + 1; }
	else {
		u16 c = p[0]; u8 *q = p;
		while (q[1] == 0) { q += 2; c += q[0]; }
		b_row = c >> 5;
		a_p = p; cells();
		b_rows = (u8)(((u16)(a_e - v_map) + 63) >> 6) - b_row;
	}
	v_ptr = a_p;
}

/* returns 1 when every upload of the record is done */
static u8 upload(u8 budget) {
	u8 k;
	v_busy = 1;
	for (;;) {
		if (!u_left) {
			k = *u_p;
			if (!k) { v_busy = 0; return 1; }
			u_left = k & 127; a_hi = k >> 7;
			u_bank = TILE_BANK0 + u_p[1];
			a_src = (u8 *)(u_p[2] | ((u16)u_p[3] << 8));
			a_slots = u_p + 4;
			u_p += 4 + u_left;
		}
		if (!budget) break;
		k = u_left; if (k > budget) k = budget;
		SMS_mapROMBank(u_bank);
		a_cnt = k; up_tiles();
		u_left -= k; budget -= k;
	}
	v_busy = 0;
	return 0;
}

void v_start(u16 clip, u8 loop) {
	const clip_t *c = &clips[clip];
	v_bank = v_bank0 = c->bank; v_ptr = v_ptr0 = (u8 *)c->addr;
	v_n = v_left = c->n; v_loop = loop; v_stop = 0; v_shown = 0; v_frame = 0;
	v_state = ST_NEXT;
}

void v_load(u16 snap) {
	v_start(snap, 0);
	parse();
	while (!upload(200)) ;
	v_flip = 1;
	while (v_flip) ;
	v_state = ST_DONE; v_event = 0; v_timer = 0; v_curhold = 0;
}

void v_tick(void) {
	if (v_timer != 255) ++v_timer;
	switch (v_state) {
	case ST_DONE: return;
	case ST_FLIP:
		if (v_flip) return;
		if (v_ev) v_event = v_ev;
		if (v_hold > 1) { v_frame = v_shown; ++v_shown; if (v_stop) { v_state = ST_DONE; return; } }
		v_state = ST_NEXT;
	case ST_NEXT:
		if (!v_left) {
			if (!v_loop || v_stop) { v_frame = v_loop ? 0 : v_frame; v_state = ST_DONE; return; }
			v_bank = v_bank0; v_ptr = v_ptr0; v_left = v_n; v_shown = 0;
		}
		parse(); --v_left;
		v_state = ST_UP;
	case ST_UP:
		if (!upload(34)) return;
		v_state = ST_WAIT;
	case ST_WAIT:
		if (v_timer >= (v_fast && v_curhold > 2 ? 2 : v_curhold)) { v_timer = 0; v_curhold = v_hold; v_flip = 1; v_state = ST_FLIP; }
	}
}

void v_sprite(u16 src) {
	static const u8 slots[9] = { 96, 97, 98, 99, 100, 101, 102, 103, 104 };
	u8 *s = a_src, *l = a_slots, h = a_hi;      /* a clip upload may be half done: leave its place marked */
	SMS_saveROMBank(); SMS_mapROMBank(AUDIO_BANK);
	a_src = (u8 *)src; a_slots = (u8 *)slots; a_hi = 0; a_cnt = 9;
	v_busy = 1; up_tiles(); v_busy = 0;
	a_src = s; a_slots = l; a_hi = h;
	SMS_restoreROMBank();
}
