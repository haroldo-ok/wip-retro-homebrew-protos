/* HOLLOW MERIDIAN for Mega Drive - game rules. 60 updates a second.
   World: 128 m square that wraps round; 512 units = 1 m; full circle = 65536; bearing 0 = +y, clockwise. */
#pragma once
#include "types_md.h"
#include "assets.h"
#define MAXE 4
#define COURIER 4
#define BOSS 5
#define NUNIT 6
#define NOBST 10
#define NPS 6
#define NES 9
#define NSHOT (NPS+NES)
#define NMIS 2
#define SHIELD_MAX 8
#define THRUST_MAX 1024
#define K_UP 1
#define K_DOWN 2
#define K_LEFT 4
#define K_RIGHT 8
#define K_FIRE 16
#define K_BOOST 32
#define K_MISSILE 64
#define K_SL 128
#define K_SR 256
enum{S_FIRE,S_FIRE2,S_EFIRE,S_BOOM,S_BIGBOOM,S_HIT,S_PING,S_PICKUP,S_RICO,S_MISSILE,S_LOCK,S_ALARM,S_SELECT,S_LAUNCH,S_ROAR,V_READY,V_CLEAR,V_WARNING,V_SHIELD,V_OVER,V_WIN,V_MISSILE,NSND};
/* unit.on: 0 none, 1 alive, 2 exploding */
typedef struct{u16 x,y,h;u8 on,type,hp,hpmax,cool,mode,mt,flash,burst,pad_;s16 off;u16 b,d,shown;u16 pad2_[4];}Unit;      /* 32 bytes: indexes become shifts */
typedef struct{u16 x,y;s16 vx,vy;u8 life,boss;u16 b,d,pad_;}Shot;
typedef struct{u16 x,y,h,v;u8 life,tgt;u16 b,d,shown;}Missile;
typedef struct{u16 x,y;u16 kind;u16 b,d,shown,pad_[2];}Obst;
extern Unit un[NUNIT];extern Shot sh[NSHOT];extern Missile ms[NMIS];extern Obst ob[NOBST];
extern u16 px,py,hd,rng,tick,thrust;extern s16 turnv,vf,vs;extern u16 travel;extern s16 slide;
extern u8 level,lives,shield,left_,spawned,flash,shake,dirty,recoil,missiles,weapon,chain,diff,lock_u,lock_t,bossphase,demo,muzzle;
extern u16 chain_t,shots_fired,shots_hit,kills,hurt_from;extern u32 score,hiscore;
extern u8 state;
extern u16 pj_b,pj_d;
/* fixed point: (a*b)>>15 with one muls, one add and one swap */
static inline s16 mulq(s16 a,s16 b){s32 r=a;__asm__("muls.w %1,%0\n\tadd.l %0,%0\n\tswap %0":"+d"(r):"dmi"(b):"cc");return (s16)r;}
void vec(s16 dx,s16 dy);
#define project(X,Y) vec((s16)((X)-px),(s16)((Y)-py))
s16 isin(u16 a);
#define icos(a) isin((u16)((a)+16384))
u8 rnd(void);
void game_new(void);void level_new(void);void life_new(void);void boss_start(void);
void game_tick(u16 keys);u16 pilot(void);
/* supplied by the shell */
void snd(u8 k);
void fx_burst(u16 b,u16 d,u8 n,u8 kind);
