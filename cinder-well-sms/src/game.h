/* shared by the fixed code (main.c) and the two switchable code banks (rooms.c, meta.c).
 * Rule: everything in the fixed area that touches slot 2 puts the caller's bank back before returning.
 * T("...") strings go to the text banks (tools/text.py). -DHOST builds the same logic for the PC bot. */
#ifndef GAME_H
#define GAME_H
#ifdef HOST
#include "host.h"
#define BANKED(b, call) { call; }
#define SHARED static
#else
#include "SMSlib.h"
#include "PSGlib.h"
#include "video.h"
#define BANKED(b, call) { u8 _bk = SMS_getROMBank(); SMS_mapROMBank(b); call; SMS_mapROMBank(_bk); }
#define SHARED
#endif
#include "video_data.h"
#include "audio_data.h"
#include "content.h"      /* made from game/ */
#define ROOMS_BANK 2
#define META_BANK 3
#define KEY_A PORT_A_KEY_1
#define KEY_B PORT_A_KEY_2

#ifdef HOST
#pragma pack(push, 1)
#endif
typedef struct { char s[5]; u16 score; } best_t;
typedef struct {
	u8 magic[3], upg[5]; u16 cinders; u8 depth, wins; u16 runs; u8 unlocks, endings, hero;
	u8 opt, vows, story, pages; u8 beat[11]; best_t best[3];
	u8 guided, rushes; u16 rush_best; u8 met, zones, more[8]; u8 sum;
} save_t;
#ifdef HOST
#pragma pack(pop)
#endif
#define OPT_SLOW 1
#define OPT_INSTANT 2
#define OPT_MUTE 4
#define OPT_CALM 8
enum { V_DRY = 1, V_HALF = 2, V_GLASS = 4, V_BLIND = 8, V_WINTER = 16, V_EMPTY = 32 };

enum { R_BELL = 1, R_WING = 2, R_HEART = 4, R_RIB = 8, R_LEECH = 16, R_TOOTH = 32, R_GLASS = 64, R_THORN = 128,
       R_WICK = 256, R_VEIL = 512, R_FANG = 1024, R_FIST = 2048, R_COIN = 4096, R_BOTTLE = 8192, R_LENS = 16384 };
#define R_KNOT 0x8000u
#define HAS(r) (relics & (r))
#define DUO(a, b) ((relics & ((a) | (b))) == ((a) | (b)))
enum { I_ATT, I_CHARGE, I_HEAVY, I_REST, I_REEL, I_SPEC };
enum { FC_ROOM, FC_BOSS, FC_MIMIC, FC_ROBBED, FC_DEBT, FC_NOTHING };           /* what a fight was about: decides what follows it */
enum { ST_DOORS, ST_PICK, ST_ROBBED, ST_DEBT, ST_ROOM, ST_NEXT, ST_BOSS, ST_AFTER, ST_DESCEND };
enum { ALLY_NONE, ALLY_WISP, ALLY_TAM };
enum { TR_NONE, TR_FROZEN, TR_ROTTEN, TR_BURNING, TR_GILDED, TR_HOLLOW };
typedef struct { const char *name; u8 set; u16 hp; u8 atk, gold, flare, armour, trick, tint, restless; const char *intro, *t_att, *t_charge, *t_rest, *t_spec; } enemy_t;
typedef struct { u8 hp, might, wit, oil, tonics, heal, sparks; } hero_t;
extern const u8 num_tab[], level_doors[], level_boss[]; extern const hero_t heroes[];
extern u8 memo[8];                      /* whatever the rooms in game/rooms want to remember during a run */
#define BEAT(e) (*((e) < 11 ? &sv.beat[e] : &sv.more[(e) - 11]))
#define LAST_ROOM level_doors[zone]
#define BOSS_FIGHT (fctx == FC_BOSS)

extern save_t sv;
extern s16 hp, maxhp; extern s8 might, wit; extern u8 oil, maxoil, tonics, luck, hero;
extern u16 relics, gold; extern u8 zone, room_no, last_type, kills;
extern u8 robbed, crown, debt, wisp, pedlar, bought, mouth, journal, stiffed, paid, returned, respect, been;
extern u8 mv[3], vows, seeded, run_depth, next_trait, trait, went_below;
extern const char *const gone[]; extern const u8 try_room[];
extern u8 look, ally, ally_t, tam, borrowed, guide, rush, fctx, stage, phase, run_on, replay, fight_on, gstep; extern s16 emax;
extern char seed[5];
extern u8 door[3], hintv[3], crack, force_room;
extern u8 game_state, in_menu, menu_sel, m_id, held;
extern u16 rnd_s, arg_n[3], score; extern const char *arg_s;
extern const char *mitem[10]; extern const u8 *menu_data;
extern u8 imp_who; extern s16 imp_val; extern s16 ehp;
extern const enemy_t enemies[]; extern const char *const relic_name[], *const relic_text[], *const duo_text[], *const trait_name[6]; extern const u16 duo_mask[4];

#ifdef HOST
u8 pct(u8 p); u8 skill(u8 base, u8 per); void heal(u8 n); void harm(u8 n); void add_oil(u8 n); u16 add_gold(u8 n); void lose_max(u8 n); void tell(const char *s); u8 alive(void); void add_tonic(void);
u8 give_relic(void); void take_relic(u8 r); u8 kindness(void); void learn(void); u8 fight(u8 e, u8 elite); void find_page(u8 p); u8 vow_pct(void); u8 rnd(u8 n); u8 pick_n(u8 n); void join(u8 who); void after_fight(void); void abandon(void); u8 rp_menu(u8 *out); void rp_log(u8 v);
static void join_b(u8 w); static void guide_b(u8 i); static void after_b(void); static u8 robbed_b(void); static u8 debt_b(void);
static void page_b(u8 p); static void learn_b(void); static u8 below_choice(void); static void ending(u8 won);
#endif
#ifndef HOST
extern u8 cur_set, cur_idle, looping, in_pause; extern u16 pressed; extern u8 hud_dirty, hud_on;
u8 rnd(u8 n);
void sfx(u8 n); void music(u8 m); void jingle(u8 m); void apply_mute(void);
u8 fetch(char *d, const char *s, u8 max); char *num(char *d, u16 v);
void put_at(u8 x, u8 y, const char *s, u8 n); void put(u8 x, u8 y, const char *s); void put_t(u8 x, u8 y, const char *s);
void clear_rows(u8 y, u8 n); void redraw_rows(void); void para(u8 y, const char *s, u8 rows);
void hud(void); void frame(void); void frame_lite(void); void wait(u8 n);
void set_pal_level(u8 l); void fade_in(void);
void idle(void); void scene(u8 set, u8 snap); void act(u8 clip); void show(u8 set); void to_hub(u8 t); void one_shot(u8 set, u8 snap); void loop_scene(u8 set);
void say(const char *s); void ok(void); void ok_still(void); u8 menu(u8 n);
void save(void); void save_run(void); void drop_run(void); u8 load_run(void); void reboot(void);
u8 pct(u8 p); u8 skill(u8 base, u8 per); void heal(u8 n); void harm(u8 n); void add_oil(u8 n); u16 add_gold(u8 n); void lose_max(u8 n); void tell(const char *s); u8 alive(void); void add_tonic(void);
u8 give_relic(void); void take_relic(u8 r); u8 kindness(void); void learn(void); u8 fight(u8 e, u8 elite); void find_page(u8 p); u8 vow_pct(void); u8 pick_n(u8 n); void join(u8 who); void after_fight(void); void abandon(void); u8 rp_menu(u8 *out); void rp_log(u8 v);
u8 rp_skip(void);
#endif
#endif
