/* text, HUD, frame loop, animation control and menus (console build only; the PC bot has its own in host.h) */
#define UI 0x0800                       /* name-table flag: use the sprite (UI) palette */
u8 cur_set, cur_idle, looping, in_pause; u16 pressed; u8 hud_dirty, hud_on;
static u16 exit_base, keys; static u8 hud_wipe, flt_t, flt_x, flt_y, flt_n, flash, bright, tint, raw_text; static char flt_s[6];
static u8 shadow[320];                  /* what the ten text rows show, so PAUSE can put them back */
static void impact(void);
static u16 seen[NSETS]; static u8 seen_now; /* clips already watched may be hurried */
static u8 ax, ay, a_fr, a_tick, a_pose, a_drawn; s8 ally_dx, ally_dy;

u8 rnd(u8 n) {                          /* inside a run the clock plays no part: a resumed run must unfold exactly as it did */
	rnd_s ^= rnd_s << 7; rnd_s ^= rnd_s >> 9; rnd_s ^= rnd_s << 8;
	return (u8)(((u16)(u8)(run_on ? rnd_s >> 3 : rnd_s ^ v_clock) * n) >> 8);
}
void sfx(u8 n) { if (n && !replay) PSGSFXPlay((void *)sfx_tab[n], SFX_CHANNELS2AND3); }
static u8 mus;
static void tune(u8 m, u8 once) {
	mus = m; if (sv.opt & OPT_MUTE) return;
	__asm__("di"); v_mbank = mus_bank[m]; if (once) PSGPlayNoRepeat((void *)mus_addr[m]); else PSGPlay((void *)mus_addr[m]); __asm__("ei");
}
void music(u8 m) { if (m != mus) tune(m, 0); }
void jingle(u8 m) { tune(m, 1); }
void apply_mute(void) { if (sv.opt & OPT_MUTE) PSGStop(); else tune(mus, 0); }

/* ------------------------------------------------------------------ text */
void put_at(u8 x, u8 y, const char *s, u8 n) {
	u8 c, *d;
	if (replay) return;
	d = shadow + (((u16)(y - 14)) << 5) + x;
	v_busy = 1;
	SMS_setNextTileatXY(x, y);
	while (n--) { c = *s; if (c) { c -= 32; ++s; } SMS_setTile((u16)c | UI); if (!raw_text) *d++ = c; }
	v_busy = 0;
}
/* every T("...") is a number, 0xE000 + n. A table at the start of the text bank says where text n is: 2 bits of bank, 14 of place.
 * Anything below 0xE000 is an ordinary pointer. The caller's bank must be saved: reach() changes it */
static const char *reach(const char *s) {
	static const u8 tbank[4] = { TEXT_BANK, TEXT_BANK + 1, TEXT_BANK2, TEXT_BANK2 + 1 }; u16 a;
	if ((u16)s < 0xE000) return s;
	SMS_mapROMBank(TEXT_BANK); a = ((const u16 *)0x8000)[(u16)s - 0xE000];
	SMS_mapROMBank(tbank[a >> 14]); return (const char *)(0x8000u + (a & 0x3FFFu));
}
u8 fetch(char *d, const char *s, u8 max) {
	u8 n = 0; SMS_saveROMBank();
	s = reach(s); while (*s && n < max) { *d++ = *s++; ++n; }
	*d = 0; SMS_restoreROMBank(); return n;
}
static u8 slen(const char *s) { u8 n = 0; while (*s++) ++n; return n; }
void put(u8 x, u8 y, const char *s) { put_at(x, y, s, slen(s)); }
static char tb[40];
void put_t(u8 x, u8 y, const char *s) { fetch(tb, s, 32); put(x, y, tb); }
void redraw_rows(void) {                /* after PAUSE */
	u8 y, x; const u8 *p = shadow;
	v_busy = 1;
	for (y = 14; y < 24; ++y) { SMS_setNextTileatXY(0, y); for (x = 32; x; --x) SMS_setTile((u16)*p++ | UI); }
	v_busy = 0;
}
void clear_rows(u8 y, u8 n) {
	u8 i; for (i = 0; i < n; ++i) put_at(0, y + i, "", 32);
}
char *num(char *d, u16 v) {
	u16 p = 1000; u8 st = 0, c;
	while (p) { c = '0'; while (v >= p) { v -= p; ++c; } if (c != '0' || st || p == 1) { *d++ = c; st = 1; } p = p == 1000 ? 100 : p == 100 ? 10 : p == 10 ? 1 : 0; }
	*d = 0; return d;
}
static void bar(u8 x, u8 y, u8 w, s16 v, s16 m) {
	char b[12]; u8 i; s16 q;
	if (v < 0) v = 0;
	while (m > 800) { m >>= 1; v = (v + 1) >> 1; }      /* big foes must not overflow 16 bits */
	q = v ? (v * (w << 2)) / m : 0; if (v && !q) q = 1;
	for (i = 0; i < w; ++i) { b[i] = (char)(123 + (q > 4 ? 4 : q)); q = q > 4 ? q - 4 : 0; }
	put_at(x, y, b, w);
}
void hud(void) {
	char b[8], *e;
	hud_dirty = 0; if (replay) return;
	if (!hud_on) { hud_wipe = 1; put_at(0, 14, "________________________________", 32); put_at(15, 14, "^", 1); clear_rows(15, 1); return; }
	if (hud_wipe) { hud_wipe = 0; clear_rows(14, 1); }
	put(0, 14, "#"); bar(1, 14, 5, hp, maxhp);
	e = num(b, hp < 0 ? 0 : hp); *e++ = '/'; num(e, maxhp); put_at(6, 14, b, 7);
	put(13, 14, "&"); num(b, oil); put_at(14, 14, b, 2);
	put(16, 14, "$"); num(b, gold); put_at(17, 14, b, 4);
	put(21, 14, "*"); num(b, tonics); put_at(22, 14, b, 3);
	b[0] = 'W'; b[1] = '1' + zone; b[2] = '-'; b[3] = room_no > LAST_ROOM ? '!' : '0' + room_no; b[4] = 0; put(27, 14, b);
	if (game_state == 4) { { u8 k = fetch(tb, trait_name[trait], 9); fetch(tb + k, enemies[en].name, 20); } put_at(0, 15, tb, 22); bar(22, 15, 9, ehp, emax); }
	else { put_at(0, 15, "________________________________", 32); }
}

/* ------------------------------------------------------------------ frame */
static void float_num(u8 who, s16 v) {
	char b[6], *p = flt_s; u8 n;
	*p++ = v < 0 ? '+' : '-'; if (v < 0) v = -v;
	num(b, v); n = slen(b); __builtin_memcpy(p, b, 3); flt_n = n + 1;
	if (!v) { __builtin_memcpy(flt_s, "BLOCK", 5); flt_n = 5; }
	flt_x = v ? 116 : 108; flt_y = who ? 92 : 44; flt_t = 44;
}
static u8 ally_seen(void) {             /* beside you in fights, at doors and in corridors */
	if (!ally || !run_on || bright < 3 || v_state == V_DONE && !looping && game_state != 4) return 0;
	return cur_set <= SET_WINTER ? game_state == 4 : cur_set >= SET_JUN0 && cur_set <= SET_WALK3;
}
static void sprites(void) {
	u8 i, j, y, n = 0; u16 f; if (v_satf) return;
	if (flt_t) {
		--flt_t; y = flt_y - 12 + (flt_t > 32 ? (flt_t - 32) : 0);
		if (flt_t) for (; n < flt_n; ++n) { v_saty[n] = y; v_satx[n << 1] = flt_x + (n << 3); v_satx[(n << 1) + 1] = flt_s[n] - 32; }
		a_drawn = 1;
	}
	if (ally_seen()) {
		if (++a_tick >= 7) {
			a_tick = 0; a_fr = (a_fr + 1) & 7;
			f = ally == ALLY_WISP ? a_fr : a_pose ? 12 + a_pose - 1 : 8 + (a_fr & 3);
			v_sprite(SPRITE_DATA + f * 288u);
		}
		ax = 18 + ally_dx; ay = (ally == ALLY_WISP ? 58 + (a_fr > 4 ? 8 - a_fr : a_fr) : 84) + ally_dy;
		for (i = 0; i < 24; i += 8) for (j = 0; j < 24; j += 8) { v_saty[n] = ay + j - 1; v_satx[n << 1] = ax + i; v_satx[(n << 1) + 1] = 96 + i / 8 * 3 + (j >> 3); ++n; }
		a_drawn = 1;
	}
	if (a_drawn) { v_satn = n; v_satf = 1; if (!n) a_drawn = 0; }
}
static u8 shade(u8 c, u8 d) {           /* elites are the same footage under different light */
	u8 r = c & 3, g = (c >> 2) & 3, b = c >> 4, m;
	m = r > g ? r : g; if (b > m) m = b;
	switch (tint) {
	case TR_FROZEN: r >>= 1; b = m; break;
	case TR_ROTTEN: g = m; r = (r + 1) >> 1; b >>= 1; break;
	case TR_BURNING: r = m; g = (g + b) >> 1; b = m == 3 ? b >> 1 : 0; break;
	case TR_GILDED: r = m; g = m ? m - (m < 3) : 0; b = m == 3 ? 1 : 0; break;
	case 6: r = 0; g = g ? g - 1 : 0; b = m; break;        /* the long night */
	case TR_HOLLOW: r = g = b = (r + g + g + b + 1) >> 2; break;
	}
	r = r > d ? r - d : 0; g = g > d ? g - d : 0; b = b > d ? b - d : 0;
	return r | (g << 2) | (b << 4);
}
void set_pal_level(u8 l) {              /* 0 black .. 3 full */
	const u8 *p = set_pal[cur_set]; u8 i;
	while (v_palf) ;
	for (i = 0; i < 16; ++i) v_pal[i] = shade(p[i], 3 - l);
	bright = l; v_palf = 1;
}
static void impact(void) {
	if (imp_who == 2) return;
	if (!replay) float_num(imp_who, imp_val);
	if (imp_who == 0) { ehp -= imp_val; if (ehp < 0) ehp = 0; }
	else { hp -= imp_val; if (hp < 0) hp = 0; }
	imp_who = 2; hud_dirty = 1; if (!(sv.opt & OPT_CALM) && !replay) flash = 5;
}
static u16 presses(void) { u16 k; __asm__("di"); k = v_keys; v_keys = 0; __asm__("ei"); return k; }
static const u8 made_of[11] = { SFX_HIT_SOFT, SFX_HIT_SHELL, SFX_HIT_METAL, SFX_HIT_GHOST, SFX_HIT_SOFT, SFX_HIT_STONE, SFX_HIT_WOOD, SFX_HIT_SHELL, SFX_HIT_SHELL, SFX_HIT_ICE, SFX_HIT_ICE };
static u8 voice(u8 n) {                 /* every enemy cries out, and rings, in its own way */
	if (cur_set > SET_WINTER) return n;
	return n == SFX_GROWL ? SFX_CRY_MURK + cur_set : n == SFX_HIT ? made_of[cur_set] : n;
}
void frame_lite(void);
void frame(void) {
	u8 i;
	SMS_saveROMBank();
	SMS_waitForVBlank();
	if (SMS_queryPauseRequested()) {
		SMS_resetPauseRequest();
		if (!in_pause) { in_pause = raw_text = 1; BANKED(META_BANK, pause_menu()) raw_text = 0; redraw_rows(); while (keys) frame_lite(); in_pause = 0; }
	}
	keys = SMS_getKeysStatus(); pressed = presses();
	v_fast = seen_now && (keys & KEY_B);
	v_tick();
	if (v_event) { sfx(voice(v_event & 0x7F)); if (v_event & 0x80) impact(); v_event = 0; }
	if (flash) {
		--flash;
		if (flash == 4 && !v_palf) {    /* one step brighter, not a white-out: gentle on the eyes */
			const u8 *p = set_pal[cur_set]; u8 c;
			for (i = 0; i < 16; ++i) { c = shade(p[i], 0); if ((c & 0x03) != 0x03) c += 0x01; if ((c & 0x0C) != 0x0C) c += 0x04; if ((c & 0x30) != 0x30) c += 0x10; v_pal[i] = c; }
			v_palf = 1;
		}
		if (flash == 0) set_pal_level(3);
	}
	sprites();
	if (hud_dirty) hud();
	SMS_restoreROMBank();
}
void frame_lite(void) {                 /* the clock keeps ticking, the animation holds still */
	SMS_waitForVBlank(); keys = SMS_getKeysStatus(); pressed = presses();
	if (SMS_queryPauseRequested()) { SMS_resetPauseRequest(); pressed |= KEY_B; }
}
void wait(u8 n) { if (replay) return; while (n--) { frame(); if ((keys & KEY_B) && n > 2) n -= 2; } }
static void watch(u8 set, u8 clip) { seen_now = (seen[set] >> clip) & 1; seen[set] |= 1u << clip; }

/* ------------------------------------------------------------------ animation control */
static void fade_out(void) { u8 l = bright; flash = 0; while (l) { set_pal_level(--l); wait(2); } }
void fade_in(void) { u8 l; if (replay) return; for (l = 1; l < 4; ++l) { set_pal_level(l); wait(3); } }
static void finish(void) { while (v_state != V_DONE) frame(); }
void to_hub(u8 target) {         /* leave the idle loop at the very next frame, landing on the action pose */
	u16 x;
	if (replay) return;
	if (!looping) { finish(); return; }
	v_stop = 1; finish(); looping = 0;
	if (exit_base == NONE) return;
	if (cur_set >= SET_JUN0 && cur_set <= SET_JUN3) x = set_exit_tab[exit_base + (((cur_idle << 2) + v_frame) * 3) + target];
	else x = set_exit_tab[exit_base + v_frame];
	if (x != NONE) { v_start(x, 0); finish(); }
}
void idle(void) { if (looping || held || replay) return; finish(); v_start(set_clip[cur_set][cur_set >= SET_JUN0 && cur_set <= SET_JUN3 ? CL_LEFT + cur_idle : CL_IDLE], 1); looping = 1; }
void scene(u8 set, u8 snap) {    /* cut to another set: snap 0 = resting pose, 1 = entrance */
	held = 0; if (replay) { cur_set = set; return; }
	fade_out();  if (looping) { v_stop = 1; } finish(); looping = 0;
	tint = set <= SET_WINTER ? (phase && set == SET_WINTER ? 6 : trait ? trait : look) : set == SET_STAIRS && zone == 3 ? TR_FROZEN : 0;
	cur_set = set; cur_idle = 0; exit_base = set_exit[set];
	set_pal_level(0); while (v_palf) ;
	if (set >= SET_JUN0 && set <= SET_JUN3) cur_idle = snap;
	{ SMS_saveROMBank(); v_load(set_snap[set][snap]); SMS_restoreROMBank(); }
}
void act(u8 clip) {
	u8 dim = (sv.opt & OPT_CALM) && cur_set <= SET_WINTER && clip != CL_CHARGE && clip != CL_DIE;
	if (replay) { impact(); held = clip == CL_DIE || clip == CL_FINISH || cur_set == SET_CHEST || cur_set == SET_BLADES || cur_set == SET_RESCUE; return; }
	watch(cur_set, clip); to_hub(0); if (dim) set_pal_level(2); v_start(set_clip[cur_set][clip], 0); finish(); if (dim) set_pal_level(3);
	held = clip == CL_DIE || clip == CL_FINISH || cur_set == SET_CHEST || cur_set == SET_BLADES || cur_set == SET_RESCUE; }
void show(u8 set) { scene(set, 0); idle(); fade_in(); }

void one_shot(u8 set, u8 snap) {
	scene(set, snap); if (replay) return;
	watch(set, CL_ACT); v_start(set_clip[set][CL_ACT], 0);
	set_pal_level(2); wait(2); set_pal_level(3); finish();
}
/* the companion leaps at the enemy and back */
static void leap(void) {
	u8 i; if (replay) return;
	sfx(SFX_ALLY); for (i = 1; i < 11; ++i) { ally_dx = i << 3; ally_dy = ally == ALLY_WISP ? 0 - i : 0 - (i < 6 ? i << 2 : (11 - i) << 2) - i; a_pose = 1 + (i >> 2); a_tick = 7; wait(1); }
	a_pose = 4;
}
static void leap_back(void) { u8 i; if (replay) return; for (i = 9; i; --i) { ally_dx = i << 3; ally_dy = 0 - i; a_pose = 0; wait(1); } ally_dx = ally_dy = 0; }
static void retint(void) { if (replay) return; tint = 6; set_pal_level(3); }
static void tonic_scene(void) { one_shot(SET_TONIC, 0); }
static void enter_fight(u8 set) {
	scene(set, 1); game_state = 4; hud(); if (replay) return;
	watch(set, CL_APPEAR);
	v_start(set_clip[set][CL_APPEAR], 0); set_pal_level(1); wait(4); set_pal_level(2); wait(4); set_pal_level(3); finish();
	idle();
}
static void back_to_fight(u8 set) { scene(set, 0); idle(); fade_in(); }

void loop_scene(u8 set) { scene(set, 0); if (replay) return; watch(set, CL_ACT); v_start(set_clip[set][CL_ACT], 1); looping = 1; fade_in(); }

/* ------------------------------------------------------------------ dialogue & menus */
#define TX 1
#define TW 30
static char sb[240];
void para(u8 y, const char *s, u8 rows) { /* wrapped text at once, no typing */
	static char pb[130]; u8 n = fetch(pb, s, 128), i = 0, k, st;
	while (rows-- && i < n) {
		st = i; for (k = i; k < n && pb[k] != '\n'; ++k) ;
		if (k - st > 30) { k = st + 30; while (pb[k] != ' ') --k; }
		put_at(1, y++, pb + st, k - st); i = k + 1;
	}
}
static void status(void) {              /* afflictions, on the row above the menu */
	char *e = tb; u8 i; for (i = 0; i < 30; ++i) tb[i] = ' '; tb[30] = 0;
	if (st_poison) { e += fetch(e, T("Poison "), 9); e = num(e, st_poison); *e++ = ' '; *e++ = ' '; }
	if (st_burn) { e += fetch(e, T("Burning "), 9); e = num(e, st_burn); *e++ = ' '; *e++ = ' '; }
	if (st_acid) e += fetch(e, T("Acid  "), 9);
	if (st_dark) e += fetch(e, T("Snuffed  "), 9);
	if (st_frost) e += fetch(e, T("Frozen"), 9);
	*e = 0; put_at(1, 19, tb, 30);
}
static const char *last_s;
void say(const char *s) {        /* word-wrapped typewriter; '%' number, '~' name; pages of 4 rows */
	u8 x = 0, y = 0, n, i, fast = sv.opt & OPT_INSTANT, an = 0; char *d = sb; const char *p, *w; SMS_saveROMBank();
	last_s = s; if (replay) return; if (keys & KEY_B) fast = 1;
	p = reach(s);
	for (;;) {                          /* expand into RAM first: the bank window is busy during playback */
		i = *p++;
		if (!i) break;
		if (i == '%') d = num(d, arg_n[an++]);
		else if (i == '~') d += fetch(d, arg_s, 30);
		else *d++ = i;
	}
	*d = 0; w = sb; SMS_restoreROMBank();
	clear_rows(16, 8);
	while (*w) {
		if (*w == '\n') { x = 0; ++y; ++w; continue; }
		if (*w == ' ') { ++x; ++w; continue; }
		n = 0; while (w[n] && w[n] != ' ' && w[n] != '\n') ++n;
		if (x + n > TW) { x = 0; ++y; }
		if (y > 3) {
			i = 0;
			do { frame(); ++i; put(30, 19, (i & 16) ? "<" : " "); } while (!(pressed & (KEY_A | KEY_B)));
			clear_rows(16, 4); y = 0; fast = sv.opt & OPT_INSTANT;
		}
		for (i = 0; i < n; ++i) {
			put_at(TX + x, 16 + y, w + i, 1); ++x;
			if (!fast && ((i & 1) || (sv.opt & OPT_SLOW))) { frame(); if (pressed & (KEY_A | KEY_B)) fast = 1; }
		}
		w += n;
	}
}
void ok(void) {
	u8 i = 0; if (replay) return;
	idle();
	do { frame(); ++i; put(15, 23, (i & 16) ? "<" : " "); } while (!(pressed & (KEY_A | KEY_B)));
	put(15, 23, " "); sfx(SFX_CURSOR);
}
void ok_still(void) {            /* like ok(), for clips that hold their last picture */
	u8 i = 0; if (replay) return;
	do { frame(); ++i; put(15, 23, (i & 16) ? "<" : " "); } while (!(pressed & (KEY_A | KEY_B)));
	put(15, 23, " "); sfx(SFX_CURSOR);
}
/* resuming: the choices made since the last save are played back unseen, then the picture and the question return */
static void replay_show(void) {
	const char *s = last_s; replay = 0; hud_wipe = 1; clear_rows(14, 10); hud();
	if (held || set_clip[cur_set][CL_IDLE] == NONE) loop_scene(SET_WALK0 + zone); else show(cur_set);
	if (s) say(s);
}
u8 menu(u8 n) {
	u8 sel = 0, top = 0, i, dirty = 1;
	if (rp_menu(&sel)) return sel;
	clear_rows(20, 4); in_menu = 1;
	idle();
	for (;;) {
		menu_sel = sel;
		if (dirty) {
			if (sel < top) top = sel; if (sel > top + 3) top = sel - 3;
			for (i = 0; i < 4 && i < n; ++i) { put_at(1, 20 + i, i + top == sel ? ">" : " ", 1); fetch(tb, mitem[i + top], 28); put_at(3, 20 + i, tb, 28); }
			dirty = 0;
		}
		frame();
		if (pressed & PORT_A_KEY_UP) { sel = sel ? sel - 1 : n - 1; dirty = 1; }
		if (pressed & PORT_A_KEY_DOWN) { sel = sel + 1 == n ? 0 : sel + 1; dirty = 1; }
		if (dirty) sfx(SFX_CURSOR);
		if (pressed & (KEY_A | KEY_B)) { sfx(SFX_OK); in_menu = 0; clear_rows(20, 4); rp_log(sel); return sel; }
	}
}

