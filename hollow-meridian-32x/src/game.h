/* HOLLOW MERIDIAN for 32X - game rules (from the Mega Drive version, extended). 60 updates a second.
   World: 128 m square that wraps round; 512 units = 1 m; full circle = 65536; bearing 0 = +y, clockwise. */
#pragma once
#ifndef NBOOM
#define NBOOM 12
#endif
#include "types.h"
#include "assets.h"
#include "maths.h"
#define MAXE 6
#define COURIER 6
#define BOSS 7
#define NUNIT 8
#define NOBST 14
#define NPS 9
#define NES 14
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
extern u8 state,mode,rank_;extern u16 wave;          /* mode 1 = last stand: endless waves */
extern u16 pj_b,pj_d;
#define divu(a,b) ((u16)((u32)(a)/(u16)(b)))
#define mulu(a,b) ((u32)(u16)(a)*(u16)(b))
void vec(s16 dx,s16 dy);
#define project(X,Y) vec((s16)((X)-px),(s16)((Y)-py))
u8 rnd(void);
void game_new(void);void level_new(void);void life_new(void);void boss_start(void);
void game_tick(u16 keys);u8 boss_sector(void);u16 sector_total(void);u16 pilot(void);
/* supplied by the shell */
void snd(u8 k);void snd_at(u8 k,u16 b,u16 d);     /* second one is placed in the stereo field */
void fx_burst(u16 b,u16 d,u8 n,u8 kind);void fx_kill(u8 unit);
