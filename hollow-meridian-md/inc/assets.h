#pragma once
#include "types_md.h"
extern const u16 pal_veh[16];
extern const u16 pal_obs[96];
extern const u16 m_base[10];
typedef struct{u32 off;u8 n,np;u16 part;} Frame;
extern const Frame frames_[2656];
#define NSIZE 16
#define BSIZE0 5
#define NBOOM 12
extern const u8 fparts[28684];
extern const u16 pal_pano[96];
extern const u16 pal_gnd[96];
extern const char* const lv_name[6];
extern const u32 title_ref[5];
extern const u16 title_pal[32];
extern const u32 logo_ref[6];
extern const u16 logo_pal[16];
extern const u32 ending_ref[5];
extern const u16 ending_pal[32];
extern const u16 cock_map[1120];
#define CK_OFF 51824
#define CK_N 150
#define FONT_OFF 56624
#define NCH 44
#define BIG_OFF 59440
#define GAUGE_OFF 65072
#define GAUGE_N 26
#define FX_OFF 65904
#define FX_N 174
#define FX_GUNS 78
#define FX_SHOTP0 0
#define FX_SHOTP1 4
#define FX_SHOTP2 8
#define FX_SHOTP3 9
#define FX_SHOTE0 10
#define FX_SHOTE1 14
#define FX_SHOTE2 18
#define FX_SHOTE3 19
#define FX_CROSS 20
#define FX_CROSSL 36
#define FX_BLIPE 52
#define FX_BLIPC 53
#define FX_BLIPB 54
#define FX_BLIPS 55
#define FX_SPARK0 56
#define FX_SPARK1 57
#define FX_SPARK2 58
#define FX_SPARK3 59
#define FX_SMOKE0 60
#define FX_SMOKE1 64
#define FX_SMOKE2 68
#define FX_MOTE0 72
#define FX_MOTE1 73
#define FX_ARROW 74
#define FX_GUN0 78
#define FX_GUN1 110
#define FX_GUN2 142
extern const s16 sintab[1280];
extern const u16 atantab[2049];
extern const u16 sectab[2049];
extern const u8 d_base[1450];
extern const u8 d_size[1450];
extern const u8 d_px[1450];
extern const u8 d_radar[1450];
