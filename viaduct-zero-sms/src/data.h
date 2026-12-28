#ifndef DATA_H
#define DATA_H
extern const unsigned char pal_bg[64];
extern const unsigned char pal_spr[16];
extern const unsigned char far_gfx[2048];
extern const unsigned char mid_gfx[1024];
#define FAR_T 16
#define MID_T 32
#define DECK_T 40
extern const unsigned char deck_gfx[736];
#define FONT_T 64
extern const unsigned char font_gfx[1888];
#define T_EDGE 123
#define T_RULE 124
#define T_LIFT 125
#define T_CORE 134
#define T_SH1 143
#define T_SH0 144
#define T_RIG 145
#define T_BOMB 146
#define T_GUN 147
#define T_NIL 148
#define T_SPD 149
extern const unsigned char panel_gfx[1120];
#define H_OIL 158
#define H_BAR 162
#define H_RAMP 165
#define H_CRU 167
#define HAZ_END 169
#define H_WALL 169
#define HAZ_T 158
extern const unsigned char haz_gfx[416];
#define S_RIG0 0
#define S_RIG1 8
#define S_RIGL 16
#define S_RIGR 24
#define S_DRONE 32
#define S_DRONE1 36
#define S_TRIKE 40
#define S_HAUL 44
#define S_TUR 52
#define S_SWOOP 56
#define S_SWOOP1 60
#define S_EXPL 64
#define S_X0 64
#define S_X1 68
#define S_X2 72
#define S_X3 76
#define S_ITEM 80
#define S_I0 80
#define S_I1 84
#define S_I2 88
#define S_I3 92
#define S_I4 96
#define S_I5 100
#define S_I6 104
#define S_CRATE 108
#define S_SHOT 112
#define S_SPREAD 114
#define S_EB0 116
#define S_EB1 118
#define S_FALL0 120
#define S_FALL1 124
#define S_SEEK 128
#define S_LANCE 130
#define S_REAR 132
#define S_WARN 134
#define S_SHAD 136
#define S_SPA 140
#define S_SPB 148
#define S_OVER 156
#define S_POD 164
#define ZSPR_N 28
extern const unsigned char zspr_gfx[3584];
extern const unsigned char chase_gfx[512];
#define S_BOSS 168
#define SPR_N 168
extern const unsigned char spr_gfx[5376];
extern const unsigned char boss_gfx[2048];
#define LOGO_T 304
#define LOGO_W 24
#define LOGO_H 11
extern const unsigned char logo_gfx[4608];
extern const unsigned int logo_map[264];
extern const unsigned char near_gfx[512];
extern const unsigned char rows0[7608];
extern const unsigned int ids0[896];
extern const unsigned char line0[880];
extern const unsigned char rows1[7896];
extern const unsigned int ids1[936];
extern const unsigned char line1[920];
extern const unsigned char rows2[8880];
extern const unsigned int ids2[992];
extern const unsigned char line2[976];
extern const unsigned char rows3[8040];
extern const unsigned int ids3[1088];
extern const unsigned char line3[1072];
extern const unsigned int stage_len[4];
extern const unsigned char wave_data[1494];
extern const unsigned int wave_off[4];
extern const unsigned char pal_tun[64];
extern const int sin_w[64];
extern const signed char sin_v[64];
extern const signed char dir_x[16];
extern const signed char dir_y[16];
extern const unsigned char mus_intro[3761];
#define B_mus_intro 12
extern const unsigned char mus_end[3841];
#define B_mus_end 12
extern const unsigned char mus_title[4285];
#define B_mus_title 5
extern const unsigned char mus_z1[8028];
#define B_mus_z1 6
extern const unsigned char mus_z2[6554];
#define B_mus_z2 6
extern const unsigned char mus_z3[5392];
#define B_mus_z3 7
extern const unsigned char mus_z4[6500];
#define B_mus_z4 7
extern const unsigned char mus_boss[3579];
#define B_mus_boss 5
extern const unsigned char mus_win[1299];
#define B_mus_win 5
extern const unsigned char mus_over[1189];
#define B_mus_over 5
extern const unsigned char sfx_shot[15];
extern const unsigned char sfx_pick[39];
extern const unsigned char sfx_expl[28];
extern const unsigned char sfx_hit[8];
extern const unsigned char sfx_hurt[52];
extern const unsigned char sfx_fall[155];
extern const unsigned char sfx_jump[67];
extern const unsigned char sfx_skid[76];
extern const unsigned char sfx_warn[35];
extern const unsigned char sfx_blip[11];
extern const unsigned char sfx_crack[15];
extern const unsigned char sfx_bomb[220];
extern const unsigned char sfx_alert[147];
#define PIC_T 128
extern const unsigned char pic_sky[4640];
extern const unsigned int map_sky[448];
extern const unsigned char pic_core[2368];
extern const unsigned int map_core[448];
extern const unsigned char pic_cab[5024];
extern const unsigned int map_cab[448];
extern const unsigned char pic_dawn[3392];
extern const unsigned int map_dawn[448];
extern const unsigned char pal_night[16];
extern const unsigned char pal_dead[16];
extern const unsigned char pal_morn[16];
extern const unsigned char pal_core[16];
extern const unsigned char pal_cab[16];
extern const unsigned char pal_dawn[16];
#endif
