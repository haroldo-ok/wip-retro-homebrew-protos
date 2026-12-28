#ifndef DATA_H
#define DATA_H
#include <genesis.h>
typedef struct{u32 tiles;u32 part;u16 words;u16 n;s16 bx,by;}Frame;
typedef struct{s16 dy;u16 size,tile;s16 dx,fx;}Part;
typedef struct{s8 k,g;u8 prof,pad;}NodeK;
typedef struct{const char*name;u16 M,n,fork,ntile;const u32*x,*y;const NodeK*k;const u16*seen;const u16*smap;const u8*gtiles;u16 trunk;u32 clip[3];}Stage;
extern const u16 pal_cars[];
extern const u16 traf_frames[];
extern const u16 hero_frames[];
extern const u16 show_frames[];
extern const u16 fx_frames[];
extern const u8 sprite_tiles[];
extern const Frame sprite_frames[];
extern const u8 sprite_parts_b[];
#define N_FRAMES 298
#define HERO_MAX 60
extern const u16 smap0[];
extern const u8 gtiles0[];
extern const u16 smap1[];
extern const u8 gtiles1[];
extern const u16 smap2[];
extern const u8 gtiles2[];
extern const u16 smap3[];
extern const u8 gtiles3[];
extern const u16 smap4[];
extern const u8 gtiles4[];
extern const u16 smap5[];
extern const u8 gtiles5[];
extern const u16 smap6[];
extern const u8 gtiles6[];
extern const u16 smap7[];
extern const u8 gtiles7[];
extern const u16 stage_pal[];
extern const u32 cx0[];
extern const u32 cy0[];
extern const NodeK cn0[];
extern const u16 seen0[];
extern const u32 cx1[];
extern const u32 cy1[];
extern const NodeK cn1[];
extern const u16 seen1[];
extern const u32 cx2[];
extern const u32 cy2[];
extern const NodeK cn2[];
extern const u16 seen2[];
extern const u32 cx3[];
extern const u32 cy3[];
extern const NodeK cn3[];
extern const u16 seen3[];
extern const u32 cx4[];
extern const u32 cy4[];
extern const NodeK cn4[];
extern const u16 seen4[];
extern const u32 cx5[];
extern const u32 cy5[];
extern const NodeK cn5[];
extern const u16 seen5[];
extern const u32 cx6[];
extern const u32 cy6[];
extern const NodeK cn6[];
extern const u16 seen6[];
extern const u32 cx7[];
extern const u32 cy7[];
extern const NodeK cn7[];
extern const u16 seen7[];
extern const s16 fork_sepx[];
extern const s16 fork_sep[];
extern const s8 fork_k[];
extern const u16 persp[];
extern const u16 persp_far[];
extern const u32 mask8[];
extern const u32 sets[];
extern const u8 kinds[];
extern const u8 huff[];
extern const u8 scale_of[];
extern const s16 sintab[];
extern const u8 font_small[];
extern const u8 font_tall[];
extern const u8 font_hud[];
#define N_CH 43
#define N_HUDT 83
extern const u8 char_ix[];
extern const u8 title_tiles[];
extern const u16 title_map[];
extern const u16 title_pal[];
#define N_TITLE 456
extern const u8 enda_tiles[];
extern const u16 enda_map[];
extern const u16 enda_pal[];
#define N_ENDA 752
extern const u8 endb_tiles[];
extern const u16 endb_map[];
extern const u16 endb_pal[];
#define N_ENDB 574
extern const u8 rmap_tiles[];
extern const u16 rmap_map[];
extern const u16 rmap_pal[];
#define N_RMAP 315
extern const u8 tcar_tiles[];
extern const u16 tcar_map[];
#define N_TCAR 161
extern const u8 tlogo_tiles[];
extern const u16 tlogo_map[];
#define N_TLOGO 171
extern const u8 map_xy[];
extern const s16 map_pos[];
extern const u8 pat1[];
extern const u8 stream[];
#define PBASE 512
#define TBASE 256
#ifdef STAGE_DEF
const Stage stages[8]={
{"BREAKWATER BAY",798,934,1,134,cx0,cy0,cn0,seen0,smap0,gtiles0,798,{283484,0,317478}},
{"CEDAR HOLLOW",750,886,1,250,cx1,cy1,cn1,seen1,smap1,gtiles1,750,{644518,352440,681266}},
{"MIRROR FLATS",768,904,1,182,cx2,cy2,cn2,seen2,smap2,gtiles2,768,{961316,718128,996828}},
{"WHITEWASH STEPS",696,832,1,187,cx3,cy3,cn3,seen3,smap3,gtiles3,696,{1308140,1033792,1343116}},
{"EMBER MESA",696,832,1,195,cx4,cy4,cn4,seen4,smap4,gtiles4,696,{1651032,1378618,1685884}},
{"AURORA PASS",870,1040,0,250,cx5,cy5,cn5,seen5,smap5,gtiles5,906,{2055968,1719464,2055968}},
{"LANTERN CAUSEWAY",888,1058,0,250,cx6,cy6,cn6,seen6,smap6,gtiles6,924,{2489062,2055968,2489062}},
{"COPPER ORCHARDS",498,668,0,229,cx7,cy7,cn7,seen7,smap7,gtiles7,534,{2703392,2489062,2703392}}};
#else
extern const Stage stages[8];
#endif
#endif
