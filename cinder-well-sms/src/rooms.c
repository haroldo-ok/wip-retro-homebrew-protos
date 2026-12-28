/* bank 2: every room, doors, walking, debts */
#include "game.h"

#include "content_tables.h"
SHARED void boon(u8 big) {              /* pick one of three */
	u8 a[3], i, j, ok_; static const char *const nm[6] = { T("+1 Might"), T("+1 Wit"), T("+4 max life"), T("Refill oil, +1 max oil"), T("A tonic"), T("+6 luck") };
	for (i = 0; i < 3; ++i) do { a[i] = rnd(6); ok_ = 1; for (j = 0; j < i; ++j) if (a[j] == a[i]) ok_ = 0; } while (!ok_);
	for (i = 0; i < 3; ++i) mitem[i] = nm[a[i]];
	say(big ? T("The stair remembers its lamplighters. Take a greater kindling (counts double):") : T("A cinder settles in your palm. What does it kindle?"));
	menu_data = a; m_id = 2; i = a[menu(3)];
	do {
		switch (i) {
		case 0: ++might; break; case 1: ++wit; break; case 2: maxhp += 4; heal(4); break;
		case 3: ++maxoil; oil = maxoil; break; case 4: add_tonic(); break; default: luck += 6;
		}
	} while (big--);
	sfx(SFX_HEAL); hud_dirty = 1; wait(1);
}


SHARED void after_b(void) {             /* the spoils. also runs when a suspended fight is won later */
	if (fctx == FC_ROOM && trait && pct(N_ELITE_RELIC)) { say(T("It was carrying something.")); ok_still(); give_relic(); }
	boon(0); if (fctx == FC_ROOM && kills == 3) learn();
}
static u8 r_fight(void) {
	u8 e = foes[zone][rnd(foes_n[zone])], el;
	fctx = FC_ROOM; if (guide) { if (!fight(E_MURK, 0)) return 0; after_b(); return 1; }
	if (zone >= 2 && rnd(4) == 0) e = E_KNIGHT;
	el = pct(N_ELITE_BASE + zone * N_ELITE_PER_LEVEL + (kills > 2 ? N_ELITE_AFTER_KILLS : 0));
	if (el) { next_trait = 1 + rnd(5); if (e == E_MURK && next_trait == TR_ROTTEN) next_trait = TR_GILDED; if (e == E_CSKULL && next_trait == TR_BURNING) next_trait = TR_FROZEN; if (e == E_KNIGHT && next_trait == TR_HOLLOW) next_trait = TR_BURNING; }
	if (zone == 3 && e != E_LOST) next_trait = TR_FROZEN;      /* old enemies come back in ice */
	if (!fight(e, (zone == 1 && e == E_SPIDER) || (zone >= 2 && e != E_CSKULL && e != E_LOST))) return 0;
	after_b(); return 1;
}
static const char *v3(const char *a, const char *b, const char *c) { u8 k = pick_n(3); return k == 0 ? a : k == 1 ? b : c; }
static u8 r_merch(void) {
	u8 c, sold = 0, b = 0, i; const u8 *pr = &N_PRICE_TONIC; u8 p[3]; static char ln[3][30]; char *e;
	static const char *const nm[3] = { T("Tonic              "), T("Whetstone +1 Might "), T("Curious relic      ") };
	show(SET_MERCH);
	if (pedlar == 2) say(T("\"You.\" The pedlar has put a chain on everything. \"Thief's prices, for a thief.\""));
	else if (pedlar == 1) { add_tonic(); hud_dirty = 1; tell(T("\"My favourite customer!\" A tonic is in your hand before you can speak. \"On the house.\"")); say(T("\"Friend's prices, too. Don't tell the others. There are no others.\"")); }
	else say(v3(T("\"Ah. Custom.\" The pedlar lifts a lamp to see your purse better."), T("\"You look like someone who is about to need something,\" says the pedlar, already unpacking."), T("The pedlar is asleep standing up. One eye opens. \"We're open,\" it says.")));
	for (i = 0; i < 3; ++i) p[i] = pedlar == 2 ? pr[i] + (pr[i] >> 1) : pedlar == 1 ? pr[i] - (pr[i] >> 2) : pr[i];
	if (vows & V_EMPTY) sold = 1; if (vows & V_DRY) p[0] = 250;      /* never sells you a broken vow */
	for (;;) {
		for (i = 0; i < 3; ++i) { e = ln[i] + fetch(ln[i], nm[i], 20); *e++ = '$'; num(e, p[i]); mitem[i] = ln[i]; }
		if (sold) mitem[2] = T("(sold)");
		mitem[3] = pedlar == 2 || b ? T("Farewell") : T("Pocket a tonic, quietly");
		mitem[4] = T("Farewell"); i = pedlar == 2 || b ? 4 : 5; menu_data = p; m_id = 6 + (sold << 6);
		c = menu(i);
		if (c == i - 1) break;
		if (c == 3) {
			pedlar = 2;
			if (skill(N_STEAL_BASE, N_STEAL_PER_WIT)) { add_tonic(); hud_dirty = 1; tell(T("Nobody saw. The pedlar counts the bottles as you leave, and counts them again.")); return 1; }
			harm(6); sfx(SFX_HURT); tell(T("A lamp comes down on your knuckles. \"I have a very good memory,\" says the pedlar.")); return alive();
		}
		if (c == 0 && (vows & V_DRY)) { say(T("\"Not with that vow on you. I have standards.\"")); continue; }
		if (c == 2 && sold) { say(T("\"One of a kind, that was.\"")); continue; }
		if (gold < p[c]) { say(T("\"Looking is free. Only looking.\"")); continue; }
		gold -= p[c]; hud_dirty = 1; ++b; ++bought;
		act(CL_ACT); idle();
		if (c == 0) { add_tonic(); say(T("\"Shake it first. Or don't. Never shake it.\"")); }
		else if (c == 1) { ++might; say(T("\"Mind the edge. That's rather the point.\"")); }
		else { sold = 1; give_relic(); show(SET_MERCH); say(T("\"No refunds. No returns. No questions.\"")); }
	}
	if (bought >= 2 && pedlar == 0) pedlar = 1;
	tell(pedlar == 2 ? T("\"Count your fingers on the way out. I will.\"") : pedlar == 1 ? T("\"I'll remember you,\" says the pedlar, and means it nicely.") : T("\"Mind the wyrm,\" says the pedlar, packing up. \"It minds you.\"")); return 1;
}
static u8 r_vault(void) {
	u8 a[3], i, j, o, r;
	show(SET_VAULT); say(T("A room that is on nobody's map. Three stands, three lights, and more gold than a king could spend down here."));
	if (vows & V_EMPTY) { act(CL_ACT); arg_n[0] = add_gold(60); tell(T("Your vow is heavier than all of it. You take only coins. % gold")); return 1; }
	for (i = 0; i < 3; ++i) { o = 0; r = rnd(16); do { r = (r + 1) & 15; ++o; for (j = 0; j < i; ++j) if (a[j] == r) break; } while (o < 40 && (j < i || (relics & (1u << r)))); a[i] = r; }
	for (i = 0; i < 3; ++i) mitem[i] = relic_name[a[i]];
	mitem[3] = T("Fill your pockets instead"); m_id = 17; menu_data = a; i = menu(4);
	act(CL_ACT); idle();
	if (i == 3) { arg_n[0] = add_gold(45); tell(T("% gold. The three lights go out, one, two, three, like someone tutting.")); return 1; }
	if (relics & (1u << a[i])) { arg_n[0] = add_gold(45); tell(T("It is a twin of one you carry, and crumbles into % gold.")); return 1; }
	take_relic(a[i]); return 1;
}
#include "content_rooms.h"
SHARED u8 enter_room(void) { return rooms[last_type](); }

/* debts and grudges catch up with you between rooms */
SHARED u8 robbed_b(void) {
	if (robbed && --robbed == 0) {
		clear_rows(15, 9); hud();
		tell(crown ? T("The footsteps have caught up. They have come for the crown.") : T("The footsteps have caught up. They have come about the book."));
		fctx = FC_ROBBED; if (!fight(zone ? E_WRAITH : E_SPIDER, 1)) return 0;
		after_b();
	}
	return 1;
}
SHARED u8 debt_b(void) {
	u8 c;
	if (debt && --debt == 0) {
		clear_rows(15, 9); hud(); show(SET_GAMBLE); say(T("The table is in the middle of the corridor. It was not there before. \"Forty-five,\" says the skeleton."));
		mitem[0] = T("Pay 45 gold"); mitem[1] = T("\"I don't have it.\""); m_id = 14; c = menu(2);
		if (c == 0 && gold >= 45) { gold -= 45; luck += 6; paid = 1; hud_dirty = 1; tell(T("\"A pleasure. Honest people are so rare down here.\" It presses a die into your palm, for luck.")); }
		else { stiffed = 1; tell(T("\"Pity.\" It snaps its fingers. The strongbox under the table opens its eyes.")); fctx = FC_DEBT; if (!fight(E_MIMIC, 1)) return 0; }
	}
	return 1;
}




SHARED void make_doors(void) {
	u8 i, j, o;
	for (i = 0; i < 3; ++i) {
		do { door[i] = pct(zone == 3 ? N_FIGHT_DOOR_DEEP : N_FIGHT_DOOR) ? T_FIGHT : 1 + rnd(T_N - 1); o = (door[i] == last_type && last_type != T_FIGHT) || !allowed(door[i]); for (j = 0; j < i; ++j) if (door[j] == door[i]) o = 1; } while (o);
		hintv[i] = rnd(hints_n[door[i]]);
	}
	if (room_no == LAST_ROOM && door[0] != T_CAMP && door[1] != T_CAMP && door[2] != T_CAMP) door[rnd(3)] = T_CAMP;
	if (guide) for (i = 0; i < 3; ++i) { door[i] = T_FIGHT; hintv[i] = i; }
	crack = 0;                          /* a hollow wall: a secret room behind it */
	if (zone < 3 && !guide && !(been & (2 << zone)) && pct(journal > zone ? N_HOLLOW_WALL_MAP : N_HOLLOW_WALL)) crack = (been & 1) || rnd(3) ? T_VAULT : T_BEDROOM;
}
#ifndef HOST
static void two_lines(u8 y, const char *s) { clear_rows(y, 2); para(y, s, 2); }
SHARED u8 pick_door(void) {
	u8 sel = 1, o; static const char *const nm[3] = { "Left arch  ", "Middle arch", "Right arch " };
	rp_skip(); game_state = 2; clear_rows(15, 9); hud();
	scene(SET_JUN0 + zone, 1); idle(); fade_in(); in_menu = 2;
	for (;;) {
		put(1, 16, nm[sel]);
		if (vows & V_BLIND) two_lines(18, T("You swore not to look."));
		else { if (journal > zone) put_t(1, 17, room_name[door[sel]]); else clear_rows(17, 1); two_lines(18, hints[door[sel]][hintv[sel]]); }
		if (journal > zone && !(vows & V_BLIND)) { clear_rows(17, 1); put_t(1, 17, room_name[door[sel]]); }
		clear_rows(21, 2);
		if (crack) put_t(1, 21, T("A draught. This wall is hollow")); else if (robbed) put_t(1, 21, T("Something is following you.")); else if (debt == 1) put_t(1, 21, T("You hear dice."));
		if (crack) put_t(1, 22, T("Up: feel for a way through")); else put_t(1, 22, T("Left/right: hold up the lamp"));
		put_t(1, 23, T("Button 1: go in"));
		o = sel;
		do {
			frame(); menu_sel = sel;
			if (pressed & PORT_A_KEY_LEFT) sel = sel ? sel - 1 : 2;
			if (pressed & PORT_A_KEY_RIGHT) sel = sel == 2 ? 0 : sel + 1;
			if ((pressed & PORT_A_KEY_UP) && crack) { sfx(SFX_CREAK); in_menu = 0; o = crack; been |= 2 << zone; return o; }
			if (pressed & (KEY_A | KEY_B)) { sfx(SFX_OK); in_menu = 0; return force_room ? force_room - 1 : door[sel]; }
		} while (sel == o);
		sfx(SFX_WHOOSH); to_hub(sel); cur_idle = sel; idle();
	}
}
SHARED void walk(void) {
	if (rp_skip()) return;
	clear_rows(16, 8); loop_scene(SET_WALK0 + zone);
	say(robbed == 1 && rnd(2) ? T("Behind you, footsteps. They stop when you stop.") : walk_txt[zone][rnd(walk_n[zone])]); wait(80);
}
SHARED void descend(void) {
	static const u8 zm[4] = { MUS_CRYPT, MUS_CISTERN, MUS_FURNACE, MUS_UNDERWELL };
	music(zm[zone]); if (rp_skip()) return;
	clear_rows(16, 8); hud(); loop_scene(SET_STAIRS);
	say(zone_txt[zone]); if (sv.zones & (1 << zone)) wait(50); else ok_still();      /* no need to wait for you the second time */
	sv.zones |= 1 << zone;
}
#endif
