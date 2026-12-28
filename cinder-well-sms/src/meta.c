/* bank 3: title, the rim, options, vows, seeds, bestiary, PAUSE, story, endings */
#include "game.h"
#include "content_meta.h"

SHARED void page_b(u8 p) {              /* 0 = the next unread journal page, else that page */
	if (p == 0) while (p < 3 && (sv.pages & (1 << p))) ++p;
	sv.pages |= 1 << p; save(); sfx(SFX_MAGIC); tell(page_txt[p]);
}

/* ---- moves */
static const char *const mv_name[6] = { T("CLEAVE: +3, ignores armour"), T("FLURRY: strikes twice"), T("SUNBURST: 2 oil, huge flare"), T("AFTERGLOW: heals, burns on"), T("BULWARK: blocks all, heals 2"), T("PARRY: may stagger any blow") };
static const char *const mv_short[6] = { T("Cleave"), T("Flurry"), T("Sunburst"), T("Afterglow"), T("Bulwark"), T("Parry") };
SHARED void learn_b(void) {
	static const char *const what[3] = { T("Your sword arm has learned something. Which lesson do you keep?"), T("You understand the lantern better now. What do you ask of it?"), T("The shield has saved you often enough to have opinions.") };
	u8 i = rnd(3), n = 0;
	while (n < 3 && mv[i]) { i = i == 2 ? 0 : i + 1; ++n; }
	if (n == 3) return;
	say(what[i]); mitem[0] = mv_name[i << 1]; mitem[1] = mv_name[(i << 1) + 1]; m_id = 19; mv[i] = 1 + menu(2); sfx(SFX_HEAL);
}

/* ---- company */
SHARED void join_b(u8 w) {
	if (ally == w) return;
	if (ally) {
		say(T("Two is company on a narrow stair. Three will not fit. Who walks beside you?"));
		mitem[0] = T("The wisp"); mitem[1] = T("Tam"); m_id = 21; ally = 1 + menu(2);
		tell(ally == w ? T("\"No hard feelings,\" says the look on the other one's face, if it has a face.") : T("The other one nods, and goes on ahead. You will see that light again.")); return;
	}
	ally = w;
	tell(w == ALLY_WISP ? T("THE WISP WALKS WITH YOU\nEvery other round it feeds your lamp or stings.") : T("TAM WALKS WITH YOU\nEvery other round Tam lands a blow, and once will step between you and death."));
}

/* ---- the Keeper's lesson: a first fight with someone talking you through it */
SHARED void guide_b(u8 i) {
	static u8 told;
	if (i == 99) { told = 0; save(); tell(T("\"There,\" says the Keeper, fainter now. \"That is all fighting is. The doors do not lie, if you listen to them.\"")); tell(T("\"And if I ever go on too long, hold button 2 and I will hurry.\" Then the voice is gone, and you are on your own.")); return; }
	if (told & (1 << i)) return; told |= 1 << i;
	switch (i) {
	case I_ATT: tell(T("The Keeper's voice, close to your ear: \"That one means an ordinary blow. Strike back, or Guard: a blocked blow throws sparks, and sparks fill your lamp.\"")); break;
	case I_CHARGE: tell(T("\"See it swell? It is winding up. It will not hurt you this turn. Hit it while it is busy.\"")); break;
	case I_HEAVY: tell(T("\"NOW it hurts. Guard. Do not be clever, just Guard.\"")); break;
	case I_REEL: tell(T("\"Wide open. Anything you do now counts double. This is the whole trick of it.\"")); break;
	case I_SPEC: tell(T("\"And every one of them has a trick of its own. This one spits acid. Behind a shield, it is only rude.\"")); break;
	}
}

/* ---- the last choice */
SHARED u8 below_choice(void) {
	u8 k = kindness();
	music(MUS_UNDERWELL);
	if (k < N_KIND_ENOUGH) { arg_n[0] = k; arg_n[1] = N_KIND_ENOUGH; tell(T("The ashes settle. Under the brazier, something knocks three times and waits. It does not know you well enough to ask.\n(Kindnesses: % of %)")); return 0; }
	tell(T("The ashes settle. Under the brazier, something knocks three times. The stone slides aside by itself, and cold comes up the steps."));
	say(T("You could light the flame now, and go home. Or..."));
	mitem[0] = T("Light the flame"); mitem[1] = T("Follow the cold down"); m_id = 20;
	return menu(2);
}

static void final_score(void) {
	u8 i, k;
	if (seeded) {
		for (i = 0; i < 3; ++i) { for (k = 0; k < 5 && sv.best[i].s[k] == seed[k]; ++k) ; if (k == 5) break; }
		if (i < 3) { if (score > sv.best[i].score) sv.best[i].score = score; }
		else { for (i = 2; i; --i) sv.best[i] = sv.best[i - 1]; for (k = 0; k < 5; ++k) sv.best[0].s[k] = seed[k]; sv.best[0].score = score; }
	}
	save();
}
SHARED void ending(u8 won) {
	u8 e; u16 c = arg_n[0]; static char sd[6];
	final_score();
	for (e = 0; e < 5; ++e) sd[e] = seed[e]; sd[5] = 0;
	if (rush && won) {
		jingle(MUS_VICTORY); hud_on = 0; clear_rows(14, 10); hud(); one_shot(SET_VICTORY, 1); idle();
		tell(T("Four of them, one after another, with nothing between but stairs. The Keeper has stopped knitting to stare at you."));
		arg_n[0] = score; arg_n[1] = c; arg_n[2] = sv.rush_best; tell(T("THE LONG FALL\nScore %   Cinders @%\nBest %")); return;
	}
	if (won) {
		jingle(won == 2 ? MUS_DAWN : MUS_VICTORY); hud_on = 0; clear_rows(14, 10); hud();
		if (won == 2) {
			tell(T("The First Winter kneels. Its ribs open like a door. Inside there is a lamp, and holding the lamp, asleep, a girl in a red cloak."));
			one_shot(SET_DAWN, 1); idle(); music(MUS_DAWN);
			tell(T("You bring up what you went down for, and then you bring up Wren. The Keeper does not say anything. She has been practising for a hundred years, and she does not say anything at all."));
			tell(T("In the morning there is grass. Nobody has to go down tomorrow."));
			tell(T("ENDING: THE THAW\nThank you for being kind.")); e = 4;
		} else {
			one_shot(SET_VICTORY, 1); idle();
			e = crown ? 2 : borrowed ? 3 : wisp ? 1 : 0;       /* money talks louder than wisps */
			tell(T("You tip the last of your lamp into the cold brazier. The flame takes, and climbs, and does not stop."));
			tell(T("Far above, a hundred winters end at once. Snow slides from rooftops. Someone opens a window."));
			if (e == 0) tell(T("You sit with your back against the warm stone and wait for the next lamplighter. It is a good fire. You can stay a while.\nENDING: THE LONG WATCH"));
			else if (e == 1) tell(T("Something small and green settles at the heart of the flame and curls up, like a cat. \"Go home,\" it says. \"I like it here.\" So you do.\nENDING: THE SMALL LIGHT"));
			else if (e == 2) tell(T("The firelight finds the crown in your satchel, and the dead of three levels kneel. You did not mean to be king of this. You are, though.\nENDING: THE CROWNED DARK"));
			else tell(paid ? T("A chair scrapes. \"Nobody pays me back,\" says a voice, warming its bones. \"Nobody. Sit. I'll deal.\"\nENDING: EVEN MONEY") : T("A chair scrapes. \"Forty-five,\" says a voice, warming its bones. \"But for a fire like that? Call it even.\"\nENDING: EVEN MONEY"));
			if (ally == ALLY_TAM) tell(T("Tam puts a kettle on the edge of the brazier, as if it had been made for that."));
		}
		sv.endings |= 1 << e; save();
		arg_n[0] = c; arg_n[1] = score; tell(T("You carry % cinders home.\nSCORE %"));
	} else {
		jingle(MUS_DIRGE); one_shot(SET_DEATH, 0);
		arg_n[0] = c; arg_n[1] = score; say(last[(u8)sv.runs % LAST_N]); ok_still();
	}
	if (seeded) { arg_s = sd; arg_n[0] = score; say(T("MARKED WELL  ~\nSCORE %\nSame letters, same well. Pass it on.")); ok(); }
}

#ifndef HOST
/* ---- options: used at the rim, the title and PAUSE. raw loop, so it works while the picture is frozen */
static void opt_lines(u8 y, u8 sel) {
	put_t(3, y, sv.opt & OPT_INSTANT ? T("Text     instant") : sv.opt & OPT_SLOW ? T("Text     slow   ") : T("Text     normal "));
	put_t(3, y + 1, sv.opt & OPT_MUTE ? T("Music    off") : T("Music    on "));
	put_t(3, y + 2, sv.opt & OPT_CALM ? T("Flashes  soft") : T("Flashes  full"));
	put_t(3, y + 3, T("Back"));
	{ u8 i; for (i = 0; i < 4; ++i) put(1, y + i, i == sel ? ">" : " "); }
}
static void options(u8 lite) {
	u8 s = 0; clear_rows(16, 8); put_t(1, 17, T("OPTIONS"));
	for (;;) {
		opt_lines(19, s);
		do if (lite) frame_lite(); else frame(); while (!pressed);
		if (pressed & PORT_A_KEY_UP) s = (s - 1) & 3;
		if (pressed & PORT_A_KEY_DOWN) s = (s + 1) & 3;
		if (pressed & KEY_B) break;
		if (pressed & (KEY_A | PORT_A_KEY_LEFT | PORT_A_KEY_RIGHT)) {
			if (s == 3) { if (pressed & KEY_A) break; continue; }
			if (s == 0) { if (sv.opt & OPT_INSTANT) sv.opt &= ~(OPT_INSTANT | OPT_SLOW); else if (sv.opt & OPT_SLOW) { sv.opt &= ~OPT_SLOW; sv.opt |= OPT_INSTANT; } else sv.opt |= OPT_SLOW; }
			if (s == 1) { sv.opt ^= OPT_MUTE; apply_mute(); }
			if (s == 2) sv.opt ^= OPT_CALM;
		}
		sfx(SFX_CURSOR);
	}
	save(); clear_rows(16, 8);
}

/* ---- PAUSE */
static void stat(u8 x, u8 y, const char *n, u16 v) { char b[8]; put_t(x, y, n); num(b, v); put_at(x + 10, y, b, 4); }
static void page_stats(void) {
	u8 i, n = 0;
	put_t(1, 14, hero == 0 ? T("THE LAMPLIGHTER") : hero == 1 ? T("THE SEXTON") : T("THE CHANDLER"));
	stat(1, 16, T("Life"), hp); stat(1, 17, T("Life max"), maxhp); stat(1, 18, T("Oil max"), maxoil); stat(1, 19, T("Tonics"), tonics);
	stat(17, 16, T("Might"), might < 0 ? 0 : might); stat(17, 17, T("Wit"), wit < 0 ? 0 : wit); { u16 c = N_CRIT_BASE + ((wit < 0 ? 0 : wit) << 1) + luck + (HAS(R_WING) ? N_RELIC_WING : 0); stat(17, 18, T("Crit %"), c > 100 ? 100 : c); } stat(17, 19, T("Kindness"), kindness());
	put_t(1, 21, T("Moves:")); for (i = 0; i < 3; ++i) if (mv[i]) { put_t(8 + n * 11, 21, mv_short[(i << 1) + mv[i] - 1]); ++n; }
	if (!n) put_t(8, 21, T("nothing special yet"));
	if (ally && !vows) { put_t(1, 22, ally == ALLY_WISP ? T("With you: the wisp") : T("With you: Tam")); }
	if (vows) { put_t(1, 22, T("Vows: cinders +")); { char b[8], *e = num(b, vow_pct()); *e++ = '%'; *e = 0; put(16, 22, b); } }
	if (seeded) { put_t(20, 22, T("Seed")); put_at(25, 22, seed, 5); }
}
static u8 page_relics(u8 top, u8 sel) { /* one relic at a time, with its partner */
	u8 i, n = 0, r = 0, k; char b[8]; (void)top;
	for (i = 0; i < 16; ++i) if (relics & (1u << i)) { if (n == sel) r = i; ++n; }
	put_t(1, 14, T("RELICS"));
	if (!n) { para(17, T("None yet. The well is full of them, if you ask nicely, or dig."), 3); return 0; }
	{ char *e = num(b, sel + 1); *e++ = '/'; num(e, n); put(24, 14, b); }
	put_t(1, 16, relic_name[r]); para(17, relic_text[r], 2);
	for (i = 0; i < 4; ++i) if (duo_mask[i] & (1u << r)) {
		if ((relics & duo_mask[i]) == duo_mask[i]) { for (k = 0; k < 16; ++k) if (k != r && (duo_mask[i] & (1u << k))) { put_t(1, 20, T("Humming with")); put_t(14, 20, relic_name[k]); } }
		else put_t(1, 20, T("It hums, as if calling another"));
	}
	put_t(1, 21, T("Up/down: next relic")); return n;
}
SHARED void pause_menu(void) {
	static u8 pg; u8 n = 0, sel = 0, item = 0;
	v_satn = 0; v_satf = 1;
	if (!hud_on) { options(1); pressed = 0; return; }
	for (;;) {
		clear_rows(14, 10);
		if (pg == 0) page_stats(); else if (pg == 1) n = page_relics(0, sel);
		else { put_t(1, 14, T("PAUSED")); put_t(3, 16, T("Back to the well")); put_t(3, 17, T("Options")); put_t(3, 18, T("Save and quit")); put(1, 16 + item, ">"); para(20, T("Your place is kept exactly: same moment, same luck."), 2); }
		put_t(1, 23, T("Left/right: page    PAUSE: back"));
		do frame_lite(); while (!pressed);
		if (pressed & KEY_B) break;
		if (pressed & PORT_A_KEY_LEFT) pg = pg ? pg - 1 : 2;
		if (pressed & PORT_A_KEY_RIGHT) pg = pg == 2 ? 0 : pg + 1;
		if (pg == 1 && n) { if (pressed & PORT_A_KEY_UP) sel = sel ? sel - 1 : n - 1; if (pressed & PORT_A_KEY_DOWN) sel = sel + 1 >= n ? 0 : sel + 1; }
		if (pg == 2) {
			if (pressed & PORT_A_KEY_UP) item = item ? item - 1 : 2;
			if (pressed & PORT_A_KEY_DOWN) item = item == 2 ? 0 : item + 1;
			if (pressed & KEY_A) { if (item == 0) break; if (item == 1) { clear_rows(14, 10); options(1); } else { save(); reboot(); } }
		} else if (pressed & KEY_A) break;
		sfx(SFX_CURSOR);
	}
	pressed = 0;
}

/* ---- bestiary */
static const char *const clip_name[9] = { T("At rest"), T("Attack"), T("Its trick"), T("Winding up"), T("Blocked"), T("Struck"), T("Critical"), T("Burned"), T("Its end") };
static const u8 clip_id[9] = { CL_IDLE, CL_ATTACK, CL_ATTACK2, CL_CHARGE, CL_GUARD, CL_STRIKE, CL_CRIT, CL_FLARE, CL_DIE };
static void bestiary(void) {
	u8 e = 0, k = 0, known, nw = 1; char b[8];
	trait = 0; phase = 0; imp_who = 2;
	for (;;) {
		known = BEAT(e); look = enemies[e].tint;
		if (nw) {
			clear_rows(15, 9); scene(enemies[e].set, 0); idle(); if (known) fade_in(); else set_pal_level(1);
			if (known) { put_t(1, 16, enemies[e].name); put_t(22, 16, T("slain")); num(b, known); put(28, 16, b); para(17, trick[e], 4); }
			else { put_t(1, 16, T("???")); para(18, T("You have not beaten this one yet. It is waiting."), 2); }
			put_t(1, 23, known ? T("Up/down: next  1:play  2:back") : T("Up/down: next          2:back")); nw = 0;
		}
		if (known) { put_t(3, 22, T("Left/right:")); { static char cb[14]; fetch(cb, clip_name[k], 12); put_at(15, 22, cb, 12); } }
		in_menu = 4;
		do frame(); while (!pressed);
		if (pressed & KEY_B) break;
		if (pressed & PORT_A_KEY_UP) { e = e ? e - 1 : E_N - 1; nw = 1; }
		if (pressed & PORT_A_KEY_DOWN) { e = e == E_N - 1 ? 0 : e + 1; nw = 1; }
		if (pressed & PORT_A_KEY_LEFT) k = k ? k - 1 : 8;
		if (pressed & PORT_A_KEY_RIGHT) k = k == 8 ? 0 : k + 1;
		if ((pressed & KEY_A) && known && k) {
			u8 c = clip_id[k]; if (k == 8 && set_clip[enemies[e].set][CL_FINISH] != NONE) c = CL_FINISH;
			act(c); if (held) { wait(30); scene(enemies[e].set, 0); idle(); fade_in(); } else idle();
			pressed = 0; continue;
		}
		sfx(SFX_CURSOR);
	}
	in_menu = 0;
}

/* ---- who goes down */
static void stats(u8 y, u8 h) {          /* Life 30  Might 5  Wit 2  Oil 3 */
	static const char *const n[4] = { "Life ", "Might ", "Wit ", "Oil " }; char b[8]; const u8 *v = &heroes[h].hp; u8 i, x = 1;
	for (i = 0; i < 4; ++i) { put(x, y, n[i]); num(b, v[i]); put_at(x + 4 + (i == 0) + (i == 1) + (i == 1), y, b, 3); x += i == 0 ? 9 : i == 1 ? 9 : 7; }
}
static u8 pick_hero(void) {
	u8 sel = sv.hero, open;
	for (;;) {
		open = sel == 0 || (sv.unlocks & sel);
		clear_rows(16, 8); scene(SET_HERO0 + sel, 0); idle();
		if (open) { fade_in(); put_t(1, 16, hname[sel]); stats(17, sel); para(18, htext[sel], 3); }
		else { set_pal_level(1); put_t(1, 16, T("???")); para(17, sel == 1 ? T("Someone sits just outside the firelight. Defeat the Hollow Warden and they may come closer.") : T("Someone sits just outside the firelight. Defeat the Cistern Golem and they may come closer."), 4); }
		put_t(1, 22, T("Left/right: who goes down?")); put_t(1, 23, open ? T("Button 1: go   Button 2: back") : T("Button 2: back"));
		in_menu = 3;
		do frame(); while (!(pressed & (PORT_A_KEY_LEFT | PORT_A_KEY_RIGHT | KEY_A | KEY_B)));
		menu_sel = sel; in_menu = 0;
		if (pressed & KEY_B) return 0;
		if (pressed & KEY_A) { if (open) { sfx(SFX_FLAME); sv.hero = sel; return 1; } continue; }
		sel = pressed & PORT_A_KEY_LEFT ? (sel ? sel - 1 : 2) : sel == 2 ? 0 : sel + 1; sfx(SFX_CURSOR);
	}
}
static void swear(void) {
	static const char *const vn[6] = { T("Dry Satchel   no tonics"), T("Half Lamp     half the oil"), T("Glass Bones   wounds +2"), T("Blindfold     no hints"), T("Long Winter   foes stronger"), T("Empty Hands   no relics") };
	static char vb[6][30]; u8 i, c = 0; char *e;
	for (;;) {
		vows = sv.vows; arg_n[0] = vow_pct(); say(T("Vows make it harder, and the cinders brighter.\nBonus now: +%"));
		for (i = 0; i < 6; ++i) { e = vb[i]; *e++ = sv.vows & (1 << i) ? '@' : ' '; *e++ = ' '; fetch(e, vn[i], 27); mitem[i] = vb[i]; }
		mitem[6] = T("Done"); c = menu(7);
		if (c == 6) break;
		sv.vows ^= 1 << c;
	}
	save();
}
static u8 marked_well(void) {           /* five letters choose the whole well */
	u8 p = 0, i, k; char b[8];
	clear_rows(16, 8); if (seed[0] < 'A') for (i = 0; i < 5; ++i) seed[i] = "EMBER"[i];
	put_t(1, 16, T("MARKED WELL: five letters,")); put_t(1, 17, T("the same well for everyone.")); put_t(1, 22, T("No kindling counts here.")); put_t(1, 23, T("Button 1: go   Button 2: back"));
	for (i = 0; i < 3; ++i) if (sv.best[i].score) { put_at(18, 19 + i, sv.best[i].s, 5); num(b, sv.best[i].score); put(24, 19 + i, b); }
	in_menu = 5;
	for (;;) {
		for (i = 0; i < 5; ++i) { b[0] = seed[i]; put_at(4 + (i << 1), 19, b, 1); put_at(4 + (i << 1), 20, i == p ? "^" : " ", 1); }
		do frame(); while (!pressed);
		if (pressed & KEY_B) { in_menu = 0; return 0; }
		if (pressed & KEY_A) { in_menu = 0; return 1; }
		if (pressed & PORT_A_KEY_LEFT) p = p ? p - 1 : 4;
		if (pressed & PORT_A_KEY_RIGHT) p = p == 4 ? 0 : p + 1;
		k = seed[p]; if (pressed & PORT_A_KEY_UP) k = k == 'Z' ? 'A' : k + 1; if (pressed & PORT_A_KEY_DOWN) k = k == 'A' ? 'Z' : k - 1; seed[p] = k;
		sfx(SFX_CURSOR);
	}
}
static void kindle(void) {
	static const char *const nm[5] = { T("Vigor   +5 life      "), T("Edge    +1 Might     "), T("Insight +1 Wit       "), T("Wick    +1 oil       "), T("Keepsake start relic ") };
	const u8 *cost = &N_COST_VIGOR, *maxl = &N_MAX_VIGOR;
	static char b[5][30]; char *e; u8 i, c; u16 p[5];
	for (;;) {
		for (i = 0; i < 5; ++i) {
			e = b[i] + fetch(b[i], nm[i], 22); p[i] = cost[i] * (sv.upg[i] + 1);
			if (sv.upg[i] >= maxl[i]) fetch(e, T("full"), 5); else { *e++ = '@'; num(e, p[i]); }
			mitem[i] = b[i];
		}
		mitem[5] = T("Done");
		arg_n[0] = sv.cinders; say(T("The Keeper holds out both hands. You have % cinders (@)."));
		c = menu(6);
		if (c == 5) return;
		if (sv.upg[c] >= maxl[c]) { tell(T("\"That fire is as high as it goes.\"")); continue; }
		if (sv.cinders < p[c]) { tell(T("\"Not enough. Go down. Come back.\" The Keeper has said this before.")); continue; }
		sv.cinders -= p[c]; ++sv.upg[c]; save(); act(CL_ACT); idle();
	}
}

/* ---- the Keeper */
static void talk_keeper(u8 *fresh, u8 *lore) {
	u8 lim = sv.wins > 4 || sv.runs > 9 ? STORY_N : (u8)sv.runs + sv.wins * 2; if (lim > STORY_N) lim = STORY_N;
	if (sv.endings & 16) { tell(*lore & 1 ? T("\"She sleeps a lot,\" says the Keeper. \"She says it was loud down there. She says to tell you the stag was only cold.\"") : T("There are two cups by the fire now. The Keeper pours you a third.")); ++*lore; return; }
	if (*fresh && sv.story < lim) { *fresh = 0; tell(story[sv.story]); ++sv.story; save(); if (sv.story < STORY_N) tell(T("She looks at the fire for a while. That is all you will get tonight.")); return; }
	tell(talk[*lore % TALK_N]); ++*lore;
}
static void read_pages(void) {
	u8 i, n = 0; for (i = 0; i < 6; ++i) if (sv.pages & (1 << i)) { ++n; tell(page_txt[i]); }
	arg_n[0] = n; tell(n == 6 ? T("That is all of them. You wish there were fewer.") : n ? T("% of 6 pages. The rest are still down there.") : T("You have found no pages yet. Camps, books, and rooms that are not on the map."));
}
SHARED void rim(void) {
	u8 c, lore = 0, fresh = 1, i, n;
	seeded = 0; vows = 0; trait = 0; rush = guide = ally = run_on = 0;
	game_state = 1; hud_on = 0; clear_rows(15, 9); hud(); music(MUS_RIM); show(SET_RIM);
	if (!sv.runs) { tell(T("The well has been cold for a hundred winters. You are the last lamplighter, and tonight is your turn.")); say(T("At the rim a hooded Keeper tends the only fire left. She does not look up. \"Rope is there,\" she says.")); }
	else if (sv.wins) {
		for (n = 0, i = sv.endings; i; i >>= 1) n += i & 1;
		arg_n[0] = sv.depth; arg_n[1] = n; say(sv.endings & 16 ? T("The well is only a well now. You go down anyway, in dreams, to see how else it might have gone.\nDepth %. Endings: % of 5.") : T("The flame gutters again, deeper than before. \"The well has grown,\" says the Keeper.\nDepth %. Endings: % of 5."));
	} else if (sv.runs > 3) say(back[(u8)sv.runs % BACK_N]);
	else say(T("You climb out of the well with no memory of the climb. The Keeper moves over to make room by the fire."));
	if (sv.runs > 3) wait(40); else ok();
	for (;;) {
		arg_n[0] = sv.cinders; say(sv.vows ? T("The rope hangs ready. You are sworn.\nCinders: @%") : T("The rope hangs ready.\nCinders: @%"));
		mitem[0] = T("Descend"); mitem[1] = T("Kindle  (spend cinders)"); mitem[2] = T("Talk to the Keeper"); mitem[3] = T("Swear vows"); mitem[4] = T("A marked well (seed)"); mitem[5] = T("Bestiary"); mitem[6] = T("Found pages"); mitem[7] = T("Options"); mitem[8] = T("The Long Fall (boss rush)");
		m_id = 24; c = menu(sv.endings & 16 ? 9 : 8);
		if (c == 8) { arg_n[0] = sv.rushes; arg_n[1] = sv.rush_best; tell(T("\"All four, one after another? For fun?\" The Keeper looks at you for a long time.\nWon %   Best %")); }
		if (c == 0 || c == 4 || c == 8) {
			if (c == 4 && !marked_well()) continue;
			if (pick_hero()) {
				seeded = c == 4; rush = c == 8; vows = sv.vows;
				if (c == 0 && !sv.guided) {
					show(SET_RIM); say(T("The Keeper stands up, which she never does. \"First time on that rope. Shall I talk you through the first fight?\""));
					mitem[0] = T("Yes, please"); mitem[1] = T("I'll manage"); m_id = 22; if (menu(2)) sv.guided = 1; else guide = 1;
				}
				return;
			}
			game_state = 1; show(SET_RIM);
		} else if (c == 1) kindle(); else if (c == 2) talk_keeper(&fresh, &lore); else if (c == 3) swear();
		else if (c == 5) { bestiary(); show(SET_RIM); clear_rows(15, 9); hud(); } else if (c == 6) read_pages(); else options(0);
	}
}
SHARED u8 title(void) {                /* 1 = pick up the suspended run */
	u8 i = 0, c; u16 g;
	for (;;) {
		game_state = 0; hud_on = 0; zone = 0; run_on = 0; ally = 0; clear_rows(14, 10); hud(); music(MUS_TITLE); show(SET_TITLE);
		put_t(5, 17, T("A lamplighter's descent")); put(12, 23, "v2.2");
		do { frame(); ++i; rnd_s += i; put(6, 20, (i & 32) ? "                    " : "PRESS BUTTON 1 OR 2"); } while (!(pressed & (KEY_A | KEY_B)));
		if (!rnd_s) rnd_s = 1; g = rnd_s;
		sfx(SFX_FLAME); clear_rows(16, 8);
		if (!load_run()) { rnd_s = g; return 0; }
		arg_n[0] = zone + 1; arg_n[1] = room_no; hud_on = 0; say(fight_on ? T("A rope still hangs here. Something at the end of it waits for your move.\nLevel %, room %.") : T("A rope still hangs in the well.\nLevel %, room %."));
		mitem[0] = T("Continue the descent"); mitem[1] = T("Cut the rope (keep cinders)"); c = menu(2);
		if (c == 0) return 1;
		abandon(); tell(T("The rope goes slack. Somewhere, a lamp goes out.\nCinders kept: @%")); rnd_s = g; run_on = fight_on = ally = 0; relics = 0; zone = room_no = 0; return 0;
	}
}
#endif
