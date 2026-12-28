/* CINDERWELL - a roguelite choose-your-own-adventure for the Sega Master System
 * Fixed 32K: engine, combat, saves, the run loop. Rooms live in rooms.c (bank 2), menus and story in meta.c (bank 3). */
#define AUDIO_TABLES
#include "game.h"
#ifndef HOST
#include "ui_data.h"
#endif

#ifdef HOST
#include "content_main.h"          /* on the console: src/content.c, so changing game/ does not recompile the engine */
#endif
/* ------------------------------------------------------------------ state */
save_t sv;
s16 hp, maxhp; s8 might, wit; u8 oil, maxoil, tonics, luck, hero;
u16 relics, gold;
u8 zone, room_no, last_type, kills;
/* things the well remembers during a run */
u8 robbed, crown, debt, wisp, pedlar, bought, mouth, journal, stiffed, paid, returned, respect, been;
u8 mv[3], vows, seeded, run_depth, went_below; char seed[5];
u8 ally, ally_t, tam, borrowed;         /* who walks with you; tam: 1 met, 2 hurt and resting at the next camp */
u8 guide, gstep, rush;                  /* the Keeper's lesson; the boss rush */
u8 stage, run_on, replay;               /* where the run stands, and whether a resumed one is being played back */
/* enemy */
u8 en; s16 ehp, emax; u8 intent, first_blow, armour, en_burn, braced; u16 eaten;
u8 memo[8], look;
u8 st_poison, st_burn, st_acid, st_dark, st_frost;
u8 phase, fight_on, fctx, fhard; s16 fatk;
u8 next_trait, trait;                   /* elites */
u8 door[3], hintv[3], crack, force_room;/* force_room: test hook, 0 = off, else type+1 */
u8 game_state;                          /* 0 title 1 rim 2 doors 3 event 4 fight 5 end */
u8 in_menu, menu_sel, m_id;
u16 rnd_s = 0xACE1, score;
u16 arg_n[3]; const char *arg_s; const char *mitem[10]; const u8 *menu_data;
u8 held;                                /* the last clip ended on a picture of its own (corpse, open chest...): no idle to return to */
u8 imp_who; s16 imp_val;                /* applied when the animation reaches its impact frame */

/* what a suspended run consists of */
typedef struct { void *p; u8 n; } field_t;
static const field_t run_fields[] = {
	{ &hp, 2 }, { &maxhp, 2 }, { &might, 1 }, { &wit, 1 }, { &oil, 1 }, { &maxoil, 1 }, { &tonics, 1 }, { &luck, 1 }, { &hero, 1 }, { &relics, 2 }, { &gold, 2 },
	{ &zone, 1 }, { &room_no, 1 }, { &last_type, 1 }, { &kills, 1 }, { &robbed, 1 }, { &crown, 1 }, { &debt, 1 }, { &wisp, 1 }, { &pedlar, 1 }, { &bought, 1 }, { &mouth, 1 },
	{ &journal, 1 }, { &stiffed, 1 }, { &paid, 1 }, { &returned, 1 }, { &respect, 1 }, { &been, 1 }, { mv, 3 }, { &vows, 1 }, { &seeded, 1 }, { &run_depth, 1 }, { &went_below, 1 }, { seed, 5 },
	{ door, 3 }, { hintv, 3 }, { &crack, 1 }, { &rnd_s, 2 }, { &next_trait, 1 }, { &ally, 1 }, { &ally_t, 1 }, { &tam, 1 }, { &borrowed, 1 }, { &guide, 1 }, { &gstep, 1 }, { &rush, 1 }, { &stage, 1 },
	/* and the fight, if there is one */
	{ &fight_on, 1 }, { &en, 1 }, { &ehp, 2 }, { &emax, 2 }, { &intent, 1 }, { &first_blow, 1 }, { &armour, 1 }, { &en_burn, 1 }, { &braced, 1 }, { &eaten, 2 }, { &st_poison, 1 }, { &st_burn, 1 }, { &st_acid, 1 },
	{ &st_dark, 1 }, { &st_frost, 1 }, { &trait, 1 }, { &phase, 1 }, { &fctx, 1 }, { &fhard, 1 }, { &fatk, 2 }, { memo, 8 },
};
#define N_FIELDS (sizeof(run_fields) / sizeof(field_t))
#define RUN_MAX 120

#define SR_RUN 128
#define SR_LOG 256
#define SR_SEEN 384
#ifndef HOST
extern void boon(u8 big); extern u8 enter_room(void); extern u8 robbed_b(void); extern u8 debt_b(void); extern void after_b(void); extern void join_b(u8 w); extern void guide_b(u8 i); extern void make_doors(void); extern u8 pick_door(void); extern void walk(void); extern void descend(void);
extern void rim(void); extern u8 title(void); extern void ending(u8 won); extern u8 below_choice(void); extern void pause_menu(void); extern void learn_b(void); extern void page_b(u8 p); 
/* interrupts are off while battery RAM is mapped, so let a pending flip land first: it only just fits its VBlank.
 * battery RAM: 0 progress, 128 the run at its last save, 256 the choices made since, 384 footage already seen */
static void sr_write(u16 at, const void *p, u8 n) { while (v_flip || v_palf) ; SMS_saveROMBank(); __asm__("di"); SMS_enableSRAM(); __builtin_memcpy((u8 *)SMS_SRAM + at, p, n); SMS_disableSRAM(); __asm__("ei"); SMS_restoreROMBank(); }
static void sr_read(u16 at, void *p, u8 n) { while (v_flip || v_palf) ; SMS_saveROMBank(); __asm__("di"); SMS_enableSRAM(); __builtin_memcpy(p, (u8 *)SMS_SRAM + at, n); SMS_disableSRAM(); __asm__("ei"); SMS_restoreROMBank(); }
#include "engine.h"
#else
#include "rooms.c"
#endif
/* the choice log. a run is its last save plus every choice since: replaying them gives back the exact moment */
#define LOG_MAX 100
static u8 rp_n, rp_i;
u8 rp_menu(u8 *out) {
	if (!replay) return 0;
	if (rp_i < rp_n) { sr_read(SR_LOG + 1 + rp_i, out, 1); ++rp_i; return 1; }
	replay_show(); return 0;
}
void rp_log(u8 v) { if (!run_on || rp_n >= LOG_MAX) return; sr_write(SR_LOG + 1 + rp_n, &v, 1); ++rp_n; rp_i = rp_n; sr_write(SR_LOG, &rp_n, 1); }
/* scene changes with no choice in them: skip while choices are still pending, otherwise playback is over */
u8 rp_skip(void) { if (!replay) return 0; if (rp_i < rp_n) return 1; replay = 0; return 0; }
u8 pick_n(u8 n) { return (u8)(room_no + zone + zone + kills + (u8)sv.runs) % n; }   /* varies the telling without touching the dice */
void join(u8 w) { BANKED(META_BANK, join_b(w)) }
void after_fight(void) { BANKED(ROOMS_BANK, after_b()) }
u8 vow_pct(void) { u8 i, n = 0; for (i = 0; i < 6; ++i) if (vows & (1 << i)) n += (&N_VOW_DRY)[i]; return n; }
void find_page(u8 p) { BANKED(META_BANK, page_b(p)) }
void learn(void) { BANKED(META_BANK, learn_b()) }

/* ------------------------------------------------------------------ helpers */
u8 pct(u8 p) { return rnd(100) < p; }
u8 skill(u8 base, u8 per) { u16 v = base + (u16)per * (wit > 0 ? wit : 0); return pct(v > 95 ? 95 : (u8)v); }
void heal(u8 n) { hp += n; if (hp > maxhp) hp = maxhp; hud_dirty = 1; }
void harm(u8 n) { hp = hp > n ? hp - n : 0; hud_dirty = 1; }
void add_oil(u8 n) { oil += n; if (oil > maxoil) oil = maxoil; hud_dirty = 1; }
u16 add_gold(u8 n) { u16 g = n; if (HAS(R_TOOTH)) g += n >> 1; gold += g; if (gold > 999) gold = 999; hud_dirty = 1; return g; }
void lose_max(u8 n) { maxhp -= n; if (maxhp < 8) maxhp = 8; if (hp > maxhp) hp = maxhp; hud_dirty = 1; }
void tell(const char *s) { say(s); ok(); }
u8 alive(void) {                 /* the cracked hourglass gives one second chance */
	if (hp > 0) return 1;
	if (guide) { hp = maxhp >> 1; hud_dirty = 1; tell(T("A hand closes on your collar and hauls you upright. \"Not tonight,\" says the Keeper. \"Again.\"")); return 1; }
	if (HAS(R_GLASS)) {
		relics &= ~R_GLASS; hp = maxhp >> 1; sfx(SFX_HEAL); hud_dirty = 1;
		tell(T("Darkness closes over you. Then the cracked hourglass shatters, and the last minute never happened."));
		return 1;
	}
	return 0;
}
/* pairs that do more together */
const u16 duo_mask[4] = { R_BELL | R_WING, R_HEART | R_WICK, R_THORN | R_FIST, R_FANG | R_LENS };
const char *const trait_name[6] = { "", "Frozen ", "Rotten ", "Burning ", "Gilded ", "Hollow " };
void add_tonic(void) { if (vows & V_DRY) add_gold(6); else ++tonics; hud_dirty = 1; }
void take_relic(u8 r) {
	u8 i, st = game_state; u16 m = relics;
	game_state = 3; relics |= 1u << r;
	clear_rows(16, 8); show(SET_RELIC0 + r); sfx(SFX_MAGIC); hud();
	wait(10); arg_s = relic_name[r]; tell(T("You claim a relic:\n~"));
	tell(relic_text[r]);
	for (i = 0; i < 4; ++i) if ((relics & duo_mask[i]) == duo_mask[i] && (m & duo_mask[i]) != duo_mask[i]) { sfx(SFX_HEAL); tell(duo_text[i]); }
	clear_rows(16, 8); game_state = st;
}
u8 give_relic(void) {                   /* returns 0 if there is none to give */
	u8 r = rnd(16), i;
	for (i = 0; i < 16 && (relics & (1u << r)); ++i) r = (r + 1) & 15;
	if (i == 16 || (vows & V_EMPTY)) { arg_n[0] = add_gold(25); say(i == 16 ? T("Nothing here you do not already carry. You pocket % gold instead.") : T("A relic. You keep your vow, leave it where it lies, and take % gold.")); ok_still(); return 0; }
	take_relic(r); return 1;
}
/* how many gentle things you have done on the way down; three open the last stair */
u8 kindness(void) { return (wisp ? 1 : 0) + ((mouth & 1) ? 1 : 0) + returned + paid + respect + (pedlar == 1 ? 1 : 0); }
static void drink(void) {               /* the tonic has its own footage */
	u8 n = N_TONIC_HEAL + (u8)(maxhp >> 2);
	--tonics; tonic_scene(); heal(n); st_poison = 0; if (HAS(R_BOTTLE)) add_oil(2);
	float_num(1, -(s16)n); wait(20);
}

/* ------------------------------------------------------------------ combat */
static u16 scale(u16 v) { return v + ((v * run_depth) >> 2); }
static void next_intent(void) {
	u8 r;
	if (intent == I_CHARGE) { intent = I_HEAVY; return; }
	if (guide && gstep < 3) { static const u8 lesson[3] = { I_ATT, I_CHARGE, I_SPEC }; intent = lesson[gstep++]; return; }
	r = rnd(100);
	if ((enemies[en].restless || trait == TR_HOLLOW) && (trait == TR_HOLLOW || ehp < (emax >> 1))) { intent = r < 40 ? I_ATT : r < 66 ? I_CHARGE : I_SPEC; return; }
	intent = r < 42 ? I_ATT : r < 64 ? I_CHARGE : r < 84 ? I_SPEC : I_REST;
}
static void hurt_player(s16 d) {
	if (HAS(R_RIB)) d -= N_RELIC_RIB; if (vows & V_GLASS) d += 2; if (d < 1) d = 1; if (d > 99) d = 99;
	if (ally == ALLY_TAM && d >= hp) {      /* he only does this once */
		ally = ALLY_NONE; tam = 2; d = 0; sfx(SFX_CLANG); put_t(1, 18, T("Tam steps in front of you!"));
	}
	imp_who = 1; imp_val = d;
}
static void enemy_loses(u8 n, u8 snd) { imp_who = 0; imp_val = n; impact(); sfx(snd); wait(22); }
static void line(u8 y, const char *s) { para(y, s, 2); }

/* your companion acts every other round */
static void ally_act(void) {
	if (!ally) return;
	ally_t ^= 1; if (ally_t) return;
	clear_rows(16, 3);
	if (ally == ALLY_WISP && oil < maxoil && rnd(2)) { line(16, T("The wisp spits a spark into your lamp. +1&")); add_oil(1); sfx(SFX_ALLY); wait(26); return; }
	line(16, ally == ALLY_WISP ? T("The wisp goes for its eyes!") : T("Tam: \"Mind yourself!\""));
	leap(); enemy_loses(ally == ALLY_WISP ? N_WISP_HIT + zone * N_WISP_PER_LEVEL : N_TAM_HIT + zone * N_TAM_PER_LEVEL, SFX_HIT); leap_back();
}
/* the enemy's signature move; c = what you did this round (0 strike 1 flare 2 guard 3 tonic). returns 1 if it ends up reeling */
static u8 special(u8 c, s16 atk) {
	u8 tk = enemies[en].trick, g = c == 2, reel = 0, n; const char *t = 0; s16 d = 0;
	clear_rows(16, 4);
	if (tk == TK_RIPOSTE) {
		if (c) { line(16, T("You do not take the bait.")); wait(40); return 0; }
		hurt_player(atk + (atk >> 1)); t = T("RIPOSTE! It was not an opening.");
	} else if (HAS(R_VEIL) && rnd(2)) { line(16, T("The veil stirs. Whatever it did, it did to someone else.")); wait(50); return 0; }
	else switch (tk) {
	case TK_ACID:
		if (g) t = T("Acid hisses on your shield."); else { d = atk >> 1; if (!HAS(R_KNOT)) st_acid = 1; t = T("Acid! It eats at your blade. Fire would clean it."); }
		break;
	case TK_VENOM:
		if (g) t = T("Fangs scrape iron."); else { d = atk >> 1; if (!HAS(R_KNOT)) st_poison = 3; t = T("Venom! A tonic would stop it."); }
		break;
	case TK_DRINK:
		if (c == 1) { line(16, T("She drinks the blaze whole, and chokes on it.")); wait(50); return 1; }
		n = oil > 2 ? 2 : oil;
		if (n) { oil -= n; ehp += (u8)(n * 5); if (ehp > emax) ehp = emax; t = T("She drinks the light out of your lamp. A shield is no use."); }
		else { d = atk; t = T("The lamp is empty. She drinks from you instead."); }
		break;
	case TK_GAZE:
		if (c == 1) { line(16, T("The flare catches it wide open. It is blind!")); wait(50); return 1; }
		if (g) { d = atk * 2; t = T("The gaze pours through your shield. Never hide from it."); } else { d = atk >> 1; t = T("You keep moving. It only grazes you."); }
		break;
	case TK_QUAKE: d = g ? atk >> 1 : atk + 3; t = g ? T("The floor bucks. You keep your feet.") : T("The floor itself hits you."); break;
	case TK_EAT:
		n = gold > 12 ? 12 : (u8)gold;
		if (n) { gold -= n; eaten += n; t = T("It eats your gold! Get it back out."); } else { d = atk; t = T("No gold? It settles for you."); }
		break;
	case TK_FIRE:
		if (g) t = T("You smother the flames against the shield."); else { d = atk >> 1; if (!HAS(R_KNOT)) st_burn = 3; t = T("You are on fire! Guard to smother it."); }
		break;
	case TK_SNUFF:
		if (g) t = T("You bend over the lamp and keep it lit."); else { d = atk >> 1; st_dark = 2; t = T("SNUFFED. The lamp will not light for a while."); }
		break;
	case TK_WHITEOUT:
		if (c == 1) { line(16, T("Fire meets snow. The snow loses.")); wait(50); return 1; }
		if (oil) --oil; d = g ? atk >> 2 : atk >> 1; if (!HAS(R_KNOT)) st_frost = 2; t = T("WHITEOUT. Your arms go stiff with cold.");
		break;
	default:
		if (g) d = atk / 3; else { d = atk - 3; if (!HAS(R_KNOT)) st_burn = 2; }
		t = g ? T("Embers drum on the shield.") : T("It rains fire. Some of it stays.");
	}
	if (tk != TK_RIPOSTE) { if (d) hurt_player(d); else imp_who = 2; }
	say(t); act(CL_ATTACK2); hud_dirty = 1;
	return reel;
}
static u8 rounds(u8 resumed);
static void fight_music(void) { music(en == E_WINTER ? MUS_WINTER : BOSS_FIGHT ? MUS_BOSS : MUS_BATTLE); }
u8 fight(u8 e, u8 elite) {              /* 1 = won, 0 = died */
	const enemy_t *t = &enemies[e];
	en = e; look = t->tint; fhard = elite; emax = scale(t->hp); if (elite) emax += zone << 2; ehp = emax; fatk = scale(t->atk); if (elite && e != E_MIMIC) fatk += 2; if (e == E_MIMIC) fatk += zone;
	if (elite && e == E_KNIGHT) fatk += 2;
	trait = next_trait; next_trait = 0; phase = 0;
	if (trait) { emax += emax >> 2; if (trait == TR_GILDED) emax += emax >> 2; ehp = emax; }
	if (guide) { emax = ehp = 44; gstep = 0; }
	first_blow = 1; intent = I_REST; imp_who = 2; armour = trait == TR_FROZEN && t->armour < 3 ? 3 : t->armour; en_burn = braced = 0; eaten = 0; st_poison = st_burn = st_acid = st_dark = st_frost = 0; ally_t = 0;
	fight_music();
	clear_rows(15, 9);
	enter_fight(t->set);
	if (!BEAT(e)) tell(t->intro);        /* old acquaintances skip the introductions */
	if (trait && !(sv.met & (1 << trait))) { static const char *const tt[5] = { T("Its hide is rimed with ice. Blades will skid. A guarded great blow, or fire, gets through."), T("It is rotting where it stands. Every wound it gives will fester."), T("It has caught fire and does not seem to mind. You will."), T("Someone has gilded it, badly, and at great expense."), T("There is nothing behind its eyes. It will not rest, and it has no weak spot.") }; sv.met |= 1 << trait; tell(tt[trait - 1]); }
	next_intent();
	if (BOSS_FIGHT && wisp) { sfx(SFX_MAGIC); intent = I_REEL; tell(T("A small light darts past you and straight into its eyes. The wisp you freed. Go, now!")); }
	return rounds(0);
}
static u8 rounds(u8 resumed) {
	u8 e = en, c, back, n, crit, hits, total; s16 d; const enemy_t *t = &enemies[e]; u8 boss = BOSS_FIGHT;
	look = t->tint; if (resumed) { game_state = 4; imp_who = 2; fight_music(); scene(t->set, 0); }
	fight_on = 1;
	for (;;) {
		if (!resumed) save_run(); resumed = 0;
		if (guide) BANKED(META_BANK, guide_b(intent))
		if (intent == I_HEAVY) sfx(SFX_WARN);
		if (intent == I_REEL) say(T("It is reeling! Hit it now."));
		else say(intent == I_ATT ? t->t_att : intent == I_CHARGE ? t->t_charge : intent == I_HEAVY ? T("Here it comes!") : intent == I_SPEC ? t->t_spec : t->t_rest);
again:
		if (st_poison | st_burn | st_acid | st_dark | st_frost) status();
		mitem[0] = mv[0] == 1 ? T("Cleave") : mv[0] ? T("Flurry") : T("Strike"); mitem[1] = mv[1] == 1 ? T("Sunburst (2 oil)") : mv[1] ? T("Afterglow (1 oil)") : T("Flare   (1 oil)"); mitem[2] = mv[2] == 1 ? T("Bulwark") : mv[2] ? T("Parry") : T("Guard"); mitem[3] = T("Drink tonic");
		m_id = 1; c = menu(4);
		if (c == 1 && !oil) { say(T("The lantern is dry. Guarding catches sparks to feed it.")); goto again; }
		if (c == 1 && st_dark) { say(T("The wick only smokes. Give it a moment.")); goto again; }
		if (c == 3 && !tonics) { say(T("Your satchel holds no tonic.")); goto again; }
		clear_rows(16, 8);
		if (c < 2) {
			hits = c == 0 && mv[0] == 2 ? 2 : 1; total = 0;
			for (n = 0; n < hits && ehp > 0; ++n) {
				crit = trait != TR_HOLLOW && pct((u8)(N_CRIT_BASE + (wit << 1) + luck + (HAS(R_WING) ? N_RELIC_WING : 0)));
				if (c == 0) {
					d = might + rnd(4);
					if (mv[0] == 1) d += N_CLEAVE;
					if (HAS(R_COIN) && gold >= 30) d += N_RELIC_COIN;
					if (HAS(R_LENS)) { back = (u8)((maxhp - hp) >> 3); d += back > 6 ? 6 : back; }
					if (first_blow && HAS(R_BELL)) crit = DUO(R_BELL, R_WING) ? 2 : 1;
					first_blow = 0;
					if (st_acid) d -= 3;
				} else {
					d = N_FLARE_BASE + (wit << 1) + rnd(4) + (HAS(R_HEART) ? N_RELIC_HEART : 0); st_acid = 0; st_frost = 0;
					if (t->flare == 2) d += d >> 1; if (t->flare == 0) d = (d + 1) >> 1;
					total = 1; if (mv[1] == 1 && oil > 1) { total = 2; d += d - (d >> 2); }
					if (!(HAS(R_WICK) && rnd(3) == 0)) oil -= total;
					if (mv[1] == 2) { heal(N_AFTERGLOW_HEAL); en_burn = 3; }
					if (DUO(R_HEART, R_WICK)) en_burn = 3;
				}
				if (braced && HAS(R_FIST)) d += N_RELIC_FIST; braced = 0;
				if (c == 0 && intent != I_REEL && mv[0] != 1) d -= armour;
				if (c && phase && armour) { armour = armour > 3 ? armour - 3 : 0; d >>= 1; line(18, armour ? T("The ice shell cracks!") : T("The shell falls away!")); }
				if (st_frost) d >>= 1;
				if (hits == 2) d = (d * 5 + 4) >> 3;
				if (d < 1) d = 1;
				if (crit) d += crit == 2 ? d + d : d;
				if (intent == I_REEL) d += d; else if (intent == I_REST) d += d >> 1; else if (intent == I_SPEC && t->trick == TK_RIPOSTE) d = c ? d + (d >> 1) : (d + 1) >> 1;
				if (crit) { if (HAS(R_FANG)) add_oil(N_RELIC_FANG); if (DUO(R_FANG, R_LENS)) heal(4); }
				imp_who = 0; imp_val = d;
				clear_rows(16, 2);
				line(16, c ? (total == 2 ? T("The lamp becomes a small sun!") : T("You open the lantern wide!")) : hits == 2 ? (n ? T("And back again!") : T("You swing!")) : T("You swing!"));
				if (crit) line(17, T("A critical hit!"));
				else if (c && t->flare != 1) line(17, t->flare ? T("It burns beautifully.") : T("Fire barely troubles it."));
				else if (!c && armour && mv[0] != 1 && intent != I_REEL) line(17, e == E_GOLEM ? T("The blade skids off stone.") : T("The blade skids off ice."));
				hud_dirty = 1;
				act(c ? CL_FLARE : crit ? CL_CRIT : CL_STRIKE);
			}
			if (ehp <= 0) break;
			if (c && intent == I_HEAVY && (total == 2 || (t->flare == 2 && rnd(2)))) { line(18, T("The blaze breaks its charge!")); intent = I_REEL; }
		} else if (c == 3) {
			drink(); back_to_fight(t->set);
			if (HAS(R_BOTTLE)) { enemy_loses(N_RELIC_BOTTLE, SFX_BOOM); if (ehp <= 0) break; }
		}
		idle();
		ally_act(); if (ehp <= 0) break;
		if (e == E_WINTER && !phase && ehp <= (emax >> 1)) {    /* the long night */
			phase = 1; armour = N_WINTER_SHELL; st_frost = 0; fatk += N_WINTER_RAGE; ehp += emax >> 3; hud_dirty = 1; clear_rows(16, 8);
			act(CL_ACT); retint(); idle();
			tell(T("Its ribs snap shut around the little lamp. The antlers catch fire, and the fire is cold. THE LONG NIGHT. Burn the ice off it, and keep your own lamp lit!"));
			intent = I_REST; next_intent(); continue;
		}
		/* enemy turn */
		back = 0;
		if (intent == I_ATT || intent == I_HEAVY) {
			d = fatk + rnd(3); if (intent == I_HEAVY) d += d;
			if (c == 2) {
				d = intent == I_HEAVY && mv[2] != 1 ? d >> 2 : 0; braced = 1; if (mv[2] == 1) heal(2);
				line(16, T("You brace behind the shield."));
				if (d) hurt_player(d); else { imp_who = 1; imp_val = 0; }
				act(CL_GUARD);
				n = heroes[hero].sparks; add_oil(n); { static char sp[32]; char *q = sp + fetch(sp, T("Sparks feed the lantern. +"), 27); q = num(q, n); *q++ = '&'; *q = 0; line(17, sp); }
				back = intent == I_HEAVY || (mv[2] == 2 && rnd(2));
				if (back && intent != I_HEAVY) line(18, T("PARRIED! It staggers."));
				if (back && armour) { armour = armour > 2 ? armour - 2 : 0; line(18, T("A plate of its armour cracks!")); }
				if (HAS(R_THORN)) { idle(); enemy_loses(DUO(R_THORN, R_FIST) ? N_RELIC_THORN << 1 : N_RELIC_THORN, SFX_HIT); if (ehp <= 0) break; }
			} else { clear_rows(16, 3); line(16, intent == I_HEAVY ? T("The great blow lands!") : T("It strikes!")); hurt_player(d); act(CL_ATTACK); if (!HAS(R_KNOT)) { if (trait == TR_ROTTEN && st_poison < 2) st_poison = 2; if (trait == TR_BURNING && st_burn < 2) st_burn = 2; } }
			idle(); wait(12);
		} else if (intent == I_SPEC) { back = special(c, fatk); idle(); wait(34); }
		else {
			if (c == 2) { line(16, T("You hold your guard.")); if (intent != I_CHARGE) line(17, T("Nothing comes.")); }
			if (intent == I_CHARGE) act(CL_CHARGE);
			idle(); wait(8);
		}
		if (st_dark) --st_dark; if (st_frost) --st_frost;
		if (phase && !back && hp > 0 && rnd(100) < N_WINTER_CLAW) {
			clear_rows(16, 3); line(16, T("It does not stop. The other claw follows!"));
			if (c == 2) { imp_who = 1; imp_val = 0; act(CL_GUARD); } else { hurt_player(fatk >> 1); act(CL_ATTACK); }
			idle(); wait(12);
		}
		if (phase && oil && (ally_t ^= ally ? 0 : 1)) { --oil; hud_dirty = 1; clear_rows(16, 3); line(16, T("The dark leans on your lamp. -1&")); wait(24); }
		if (e == E_WINTER && !oil && hp > 0) { clear_rows(16, 3); line(16, T("The lamp is dry. The cold gets in.")); imp_who = 1; imp_val = 3; impact(); wait(30); }
		if (c == 2 && st_burn) { st_burn = 0; line(18, T("The flames on you go out.")); wait(20); }
		if (hp > 0 && (st_poison || st_burn)) {
			n = 0; if (st_poison) { --st_poison; n = 2 + zone; } if (st_burn) { --st_burn; n += 3; }
			clear_rows(16, 3); line(16, T("It is still working on you...")); imp_who = 1; imp_val = n; impact(); sfx(SFX_HURT); wait(30);
		}
		if (!alive()) return 0;
		if (en_burn) { --en_burn; enemy_loses(4, SFX_FLAME); if (ehp <= 0) break; }
		if (back) intent = I_REEL; else { if (intent != I_CHARGE) intent = I_REST; next_intent(); }
	}
	/* victory */
	fight_on = 0; ++kills; if (BEAT(e) < 99) ++BEAT(e); clear_rows(15, 9);
	act(boss && set_clip[t->set][CL_FINISH] != NONE ? CL_FINISH : CL_DIE); game_state = 3;
	if (HAS(R_LEECH)) heal(N_RELIC_LEECH); heal(heroes[hero].heal);
	if (boss && zone < 2) sv.unlocks |= 1 + zone;
	st_poison = st_burn = st_acid = st_dark = st_frost = 0;
	if (guide) { guide = 0; sv.guided = 1; BANKED(META_BANK, guide_b(99)) }
	if (boss && zone > 1) { wait(60); return 1; }
	c = t->gold + rnd(6); if (trait) c += c; if (trait == TR_GILDED) c += c >> 1; arg_n[0] = add_gold(c); arg_s = t->name; gold += eaten + eaten;
	{ static const u8 zm[4] = { MUS_CRYPT, MUS_CISTERN, MUS_FURNACE, MUS_UNDERWELL }; music(zm[zone]); }
	if (!eaten) {
		say(gone[pick_n(GONE_N)]);
	} else { arg_n[1] = eaten + eaten; say(T("~ is no more.\nYou gather % gold, and shake % more out of its throat.")); }
	ok_still();
	return 1;
}
/* ------------------------------------------------------------------ saves */
static u8 sum_of(const u8 *p, u8 n) { u8 s = 0x5A; while (n--) s = (u8)((s << 1) | (s >> 7)) ^ *p++; return s; }
static const u8 old_size[4] = { 14, 17, 53, 59 }; /* older saves were shorter: same fields, checksum right after */
static void fix_save(void) {
	u8 i, v, *p = (u8 *)&sv;
	if (sv.magic[0] == 'C' && sv.magic[1] == 'W') {
		v = sv.magic[2];
		if (v == 5 && sv.sum == sum_of(p, sizeof(sv) - 1)) return;
		if (v && v < 5 && p[old_size[v - 1]] == sum_of(p, old_size[v - 1])) {
			for (i = old_size[v - 1]; i < sizeof(sv); ++i) p[i] = 0;
			if (v == 1 && sv.wins) { sv.unlocks = 3; sv.endings = 1; }
			if (v < 4) sv.guided = sv.runs > 1; sv.magic[2] = 5; return;
		}
	}
	for (i = 0; i < sizeof(sv); ++i) p[i] = 0;
	sv.magic[0] = 'C'; sv.magic[1] = 'W'; sv.magic[2] = 5;
}
static u8 rbuf[RUN_MAX];
void save_run(void) {
	u8 i, k, *d = rbuf; const u8 *p;
	*d++ = RUN_TAG; for (i = 0; i < N_FIELDS; ++i) { p = run_fields[i].p; for (k = run_fields[i].n; k; --k) *d++ = *p++; }
	rbuf[RUN_MAX - 1] = sum_of(rbuf, RUN_MAX - 1);
	rp_n = rp_i = 0; sr_write(SR_LOG, &rp_n, 1); sr_write(SR_RUN, rbuf, RUN_MAX);
}
void drop_run(void) { u8 z = 0; sr_write(SR_RUN, &z, 1); }
u8 load_run(void) {
	u8 i, k; const u8 *d = rbuf + 1; u8 *p;
	sr_read(SR_RUN, rbuf, RUN_MAX);
	if (rbuf[0] != RUN_TAG || rbuf[RUN_MAX - 1] != sum_of(rbuf, RUN_MAX - 1)) return 0;
	for (i = 0; i < N_FIELDS; ++i) { p = run_fields[i].p; for (k = run_fields[i].n; k; --k) *p++ = *d++; }
	sr_read(SR_LOG, &rp_n, 1); if (rp_n > LOG_MAX) rp_n = 0; rp_i = 0;
	return 1;
}
#ifndef HOST
void save(void) {
	sv.sum = sum_of((u8 *)&sv, sizeof(sv) - 1);
	sr_write(0, &sv, sizeof(sv)); sr_write(SR_SEEN, seen, sizeof(seen));
}
void reboot(void) { PSGStop(); PSGSFXStop(); PSGSilenceChannels(); __asm__("di\n jp 0"); }
#endif

/* ------------------------------------------------------------------ the run */
static void begin_run(void) {
	const hero_t *h = &heroes[sv.hero]; u8 i, *u = sv.upg; static u8 none[5];
	hero = sv.hero; if (seeded) u = none;            /* marked wells are the same for everybody */
	maxhp = h->hp + u[0] * N_VIGOR_LIFE; hp = maxhp; might = h->might + u[1]; wit = h->wit + u[2]; maxoil = h->oil + u[3]; if (vows & V_HALF) maxoil = (maxoil + 1) >> 1; oil = maxoil;
	gold = 0; tonics = vows & V_DRY ? 0 : h->tonics; relics = 0; luck = 0; kills = 0; last_type = 255; zone = 0; room_no = 0; next_trait = trait = 0;
	robbed = crown = debt = wisp = pedlar = bought = mouth = journal = stiffed = paid = returned = respect = been = went_below = 0;
	for (i = 0; i < 8; ++i) memo[i] = 0; ally = ally_t = tam = borrowed = fight_on = phase = gstep = 0; stage = ST_DESCEND;
	mv[0] = mv[1] = mv[2] = 0; run_depth = (seeded ? 0 : sv.depth) + (vows & V_WINTER ? 1 : 0);
	if (sv.runs < 9999) ++sv.runs; save();
	rnd_s += ((u16)v_clock << 5) + v_clock; if (!rnd_s) rnd_s = 1;
	if (seeded) { rnd_s = 0x1D2B; for (i = 0; i < 5; ++i) rnd_s = rnd_s * 31 + seed[i]; if (!rnd_s) rnd_s = 1; }
}
static const u8 zone_mus[4] = { MUS_CRYPT, MUS_CISTERN, MUS_FURNACE, MUS_UNDERWELL };
/* one step at a time, saving before each, so a run can be picked up anywhere.
 * returns 0 died, 1 lit the flame, 2 ended the winter */
static u8 run(u8 resume) {
	u8 r; u16 h;
	hud_on = 1; game_state = 3; run_on = 1;
	if (!resume) begin_run(); else { replay = 1; music(zone_mus[zone]); }
	if (resume && fight_on) {
		if (!rounds(1)) return 0;
		switch (fctx) {
		case FC_ROOM: after_fight(); stage = ST_NEXT; break;
		case FC_MIMIC: give_relic(); stage = ST_NEXT; break;
		case FC_ROBBED: after_fight(); stage = ST_DEBT; break;
		case FC_DEBT: stage = ST_ROOM; break;
		case FC_NOTHING: stage = ST_NEXT; break;
		default: stage = ST_AFTER;
		}
		resume = 0;
	}
	for (;;) {
		if (!resume) save_run();
		switch (stage) {
		case ST_DESCEND:
			if (!zone && !rush && sv.upg[4] && !seeded) give_relic();
			room_no = 0; BANKED(ROOMS_BANK, descend()) room_no = 1; stage = ST_DOORS;
			if (rush) { room_no = LAST_ROOM + 1; BANKED(ROOMS_BANK, boon(1)) learn(); give_relic(); stage = ST_BOSS; }
			break;
		case ST_DOORS:
			if (seeded) { h = 0x1D2B; for (r = 0; r < 5; ++r) h = h * 31 + seed[r]; rnd_s = h ^ ((u16)(zone * 8 + room_no) * 0x9E37u); if (!rnd_s) rnd_s = 1; }
			BANKED(ROOMS_BANK, make_doors()) stage = ST_PICK; break;
		case ST_PICK:
			BANKED(ROOMS_BANK, last_type = pick_door())
			game_state = 3; stage = ST_ROBBED;
			save_run(); BANKED(ROOMS_BANK, walk()) resume = 0; continue;
		case ST_ROBBED:
			BANKED(ROOMS_BANK, r = robbed_b()) if (!r) return 0; stage = ST_DEBT; break;
		case ST_DEBT:
			BANKED(ROOMS_BANK, r = debt_b()) if (!r) return 0; stage = ST_ROOM; break;
		case ST_ROOM:
			clear_rows(15, 9); hud();
			BANKED(ROOMS_BANK, r = enter_room()) if (!r) return 0; stage = ST_NEXT; break;
		case ST_NEXT:
			++room_no; stage = room_no > LAST_ROOM ? ST_BOSS : ST_DOORS; break;
		case ST_BOSS:
			if (!resume) { BANKED(ROOMS_BANK, walk()) }
			fctx = FC_BOSS; if (!fight(level_boss[zone], 0)) return 0; stage = ST_AFTER; break;
		case ST_AFTER:
			if (zone == 3) return 2;
			if (zone == 2 && !rush) { BANKED(META_BANK, r = below_choice()) if (!r) return 1; went_below = 1; }
			if (!rush) { BANKED(ROOMS_BANK, boon(1)) learn(); if (rnd(2)) give_relic(); }
			heal((u8)(maxhp >> 1)); ++zone; stage = ST_DESCEND; break;
		}
		resume = 0;
	}
}
static void tally(u8 won) {
	u8 i, p = vow_pct(); u16 s, c;
	c = zone * N_CINDERS_PER_LEVEL + room_no * N_CINDERS_PER_DOOR + kills * N_CINDERS_PER_KILL + (run_depth << 1); if (won) c = N_CINDERS_WIN + (run_depth << 3) + (won == 2 ? N_CINDERS_THAW : 0);
	if (rush) c = zone * N_CINDERS_PER_LEVEL + (won ? 40 : 0);
	c += (c * p) / 100; arg_n[0] = c; sv.cinders += c; if (sv.cinders > 9999) sv.cinders = 9999;
	for (i = 0, s = relics; s; s >>= 1) i += s & 1;
	s = (zone * 6 + room_no) * 50 + kills * 20 + i * 40 + gold + (won ? 1000 + hp * 5 : 0) + (won == 2 ? 1500 : 0);
	score = s / 20 * (20 + p / 5);
}
void abandon(void) {                     /* cut the rope: the well still pays out what you earned */
	tally(0); drop_run(); save();
}
u8 one_run(u8 resume) {
	u8 won = run(resume);
	run_on = replay = fight_on = 0;
	game_state = 5; clear_rows(15, 9); drop_run();
	tally(won);
	if (won && !seeded && !rush && sv.depth < 9) ++sv.depth;
	if (won && rush) { if (sv.rushes < 99) ++sv.rushes; if (score > sv.rush_best) sv.rush_best = score; } else if (won) ++sv.wins;
	BANKED(META_BANK, ending(won))
	return won;
}
#ifdef HOST
#include "meta.c"
#else
#ifdef GALLERY
u16 g_step; volatile u8 g_go;           /* plays every clip and every idle exit, pausing after each for a VRAM dump */
static void g_wait(void) { finish(); ++g_step; while (!g_go) frame(); g_go = 0; }
static void gallery(void) {
	u8 s, c, k, t;
	for (s = 0; s < NSETS; ++s) {
		u8 jun = s >= SET_JUN0 && s <= SET_JUN3;
		for (c = 0; c < 16; ++c) if (set_clip[s][c] != NONE) {
			scene(s, jun ? c - CL_LEFT : ((s <= SET_WINTER && c == CL_APPEAR) || ((s == SET_VICTORY || s == SET_DAWN) && c == CL_ACT)) ? 1 : 0);
			set_pal_level(3); v_start(set_clip[s][c], 0); g_wait();
		}
		if (set_exit[s] != NONE) for (c = 0; c < (jun ? 3 : 1); ++c) for (k = 0; k < (jun ? 4 : (s <= SET_WINTER || s == SET_BLADES || s == SET_RIM || s == SET_CAGE || s == SET_VAULT || (s >= SET_HERO0 && s <= SET_HERO2)) ? 8 : s == SET_CHEST ? 1 : 6); ++k) for (t = 0; t < (jun ? 3 : 1); ++t) {
			scene(s, c); set_pal_level(3); cur_idle = c; idle();
			{ u8 w = 0; while (k && !(v_shown > k) && ++w) frame(); }
			to_hub(t); g_wait();
		}
	}
	g_step = 0xFFFF; for (;;) frame();
}
#endif
void main(void) {
	SMS_displayOff();
	SMS_useFirstHalfTilesforSprites(1);
	SMS_mapROMBank(AUDIO_BANK); SMS_loadTiles((void *)0x8000, 0, 3072);   /* the UI font shares the effects bank */
	SMS_loadSpritePalette(ui_pal); SMS_zeroBGPalette(); SMS_setBackdropColor(0);
	SMS_VRAMmemsetW(0x3800, UI, 0x700); SMS_initSprites(); SMS_copySpritestoSAT();
	__asm__("di"); SMS_enableSRAM(); __builtin_memcpy(&sv, (void *)SMS_SRAM, sizeof(sv)); SMS_disableSRAM(); __asm__("ei");
	fix_save();
	sr_read(SR_SEEN, seen, sizeof(seen)); if (sv.runs == 0) { u8 i; for (i = 0; i < NSETS; ++i) seen[i] = 0; }
	v_mbank = AUDIO_BANK;
	SMS_setFrameInterruptHandler(v_isr);
	/* 50 or 60 Hz? time one frame: a PAL frame is 71136 cycles, an NTSC one 59736 */
	{ u8 c = v_clock; u16 t = 0; while (c == v_clock) ; c = v_clock; while (c == v_clock) ++t; v_ticks = t; v_pal50 = t > PAL_TICKS; }
	force_room = try_room[0]; if (force_room) sv.guided = 1;
	SMS_displayOn();
#ifdef GALLERY
	gallery();
#endif
	for (;;) {
		u8 won = 0;
		BANKED(META_BANK, won = title())
		if (won) won = one_run(1);
		while (!won) { BANKED(META_BANK, rim()) won = one_run(0); }
	}
}
SMS_EMBED_SEGA_ROM_HEADER(9999, 4);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(2, 2, "Claude", "Cinderwell", "Prerendered roguelite choose-your-own-adventure");
#endif
