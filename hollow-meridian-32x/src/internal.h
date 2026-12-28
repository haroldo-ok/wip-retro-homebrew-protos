#pragma once
#define NROW 150
typedef struct{s32 z;s32 lat;s16 band;s16 k;const u8*tex;}RowS;
typedef struct{s16 n,off;s32 x;}FSeg;extern FSeg fsegs[2][48];void floorrow(u8*d,const Row*r,const FSeg*s,int n);void floorrowh(u8*d,const Row*r,const FSeg*s,int n);
extern u16 dl[DLWORDS+80],*dlp;extern s16 colx[320];extern Seg segs[48];extern Row rows[NROW];extern const u8 circ[65],ink[5][16];extern u16 claim_[8];extern u8 fxlut[1024];
void bg_slave(void);void bg_master(void);void fg_pass(int par);
void geom_jobs(void);void geom_slave(void);void geom_master(void);u16 geom_slave_polys(void);
void geom_open(void);
