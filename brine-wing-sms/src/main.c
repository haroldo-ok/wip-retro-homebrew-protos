#define MAIN
#include "common.h"
#include "data_c.h"
const u8 EHP[NTYPE]={2,2,8,6,3,7,2,4,4,5,3,9,5,16,6,6};
const u8 BOOMF[10]={SP_BOOM0,SP_BOOM1,SP_BOOM1,SP_BOOM2,SP_BOOM2,SP_BOOM3,SP_BOOM3,SP_BOOM4,SP_BOOM4,SP_BOOM4};
const u8 DMG[12]={2,3,1,1,1,2,2,2,4,1,8,2};
/* energy per frame: what each generator makes, what each slot draws at each power level */
const u8 GENP[6]={0,24,32,42,54,68};
const u8 DRAW[6]={0,8,12,17,23,30}, DRAWS[6]={0,7,9,12,16,20}, DRAWP[7]={0,5,6,7,4,8,9};
const u8 PODSPR[7]={0,SP_POD,SP_POD2,SP_POD3,SP_POD4,SP_POD5,SP_POD6};
const char * const INAME[3][7]={{"NEEDLE","FAN   ","TIDE  ","LANCE ","CORAL ","SUNRAY",""},{"EMPTY ","WAKE  ","GILLS ","SPINES","MINES ","CREST ",""},{"EMPTY ","REMORA","PILOT ","LAMPRY","WARDEN","TWIN  ","COMET "}};
u16 scaled(u16 v){          /* boss strength by difficulty and dive number */
  if(!diff) v-=v>>2; else if(diff==2) v+=(v>>2)+(v>>3);
  if(loop) v+=v>>1; if(loop>1) v+=v>>2; return v; }
u8 ehp(u8 ty){ u8 h=EHP[ty]; if(ty>=CACHE) return h; if(h>6) h+=stage<<1; else h+=(stage+1)>>1;
  if(!diff) h-=h>>2; else if(diff==2) h+=h>>1; if(loop) h+=h>>1; return h; }
void on_vblank(void) { vbl++; }
u8 rnd(void) { rng2=rng2*5+0x3619; return (u8)(rng2>>8); }
void music(u8 b,u16 a){ SMS_mapROMBank(b); musicbank=b; PSGPlay((void*)a); }
void jingle(u8 b,u16 a){ SMS_mapROMBank(b); musicbank=b; PSGPlayNoRepeat((void*)a); }
void sfx(const u8 *p,u8 ch,u8 pri,u8 len){ if(sfxt&&pri<sfxpri)return; sfxpri=pri; sfxt=len; PSGSFXPlay((void*)p,ch); }
void audio(void){            /* runs in the main loop but catches up on missed frames */
  u8 n=(u8)(vbl-mustick); mustick=vbl; if(n>4)n=4;
  SMS_mapROMBank(musicbank);
  while(n--){ PSGFrame(); PSGSFXFrame(); if(sfxt)sfxt--; }
}
void sync(void){ u8 v=vbl; if((u8)(v-mustick)>0) { if(state==ST_PLAY) slowframes++; } SMS_waitForVBlank(); frames++; }
void at(u8 x,u8 y){ SMS_setNextTileatXY(x,y); }
void text(u8 x,u8 y,const char *s){ at(x,y); while(*s) SMS_setTile(*s++); }
void num(u16 v,u8 trail){    /* 5 digits, leading blanks */
  static const u16 P[5]={10000,1000,100,10,1}; u8 i,c,s=0;
  for(i=0;i<5;i++){ c='0'; while(v>=P[i]){v-=P[i];c++;} if(c!='0'||(i==4&&!trail))s=1; SMS_setTile(s?c:' '); }
  if(trail) SMS_setTile('0');
}
void cls(u8 t){ SMS_VRAMmemsetW(0x7800,t,1792); }
void off(void){ SMS_displayOff(); SMS_VDPturnOffFeature(VDPFEATURE_LOCKVSCROLL); SMS_setBGScrollY(0); SMS_VRAMmemset(VRAM_SAT,0xD0,64); }
void on(void){ mustick=vbl; SMS_displayOn(); }
void put8(u8 x,u16 yt) __naked __sdcccall(1) { (void)x;(void)yt;   /* yt = y<<8 | tile */
__asm
    ld c,a
_put8c::
    ld hl,#_ns
    ld a,(hl)
    cp #64
    ret nc
    inc (hl)
    ld l,a
    ld h,#0xC8
    dec d
    ld (hl),d
    add a,a
    or #0x80
    ld l,a
    ld (hl),c
    inc l
    ld (hl),e
    ret
__endasm; }
void put16_(u8 x,u16 yt) __naked __sdcccall(1) { (void)x;(void)yt;
__asm
    ld c,a
_put16c::
    ld hl,#_ns
    ld a,(hl)
    cp #63
    ret nc
    inc (hl)
    inc (hl)
    ld l,a
    ld h,#0xC8
    dec d
    ld (hl),d
    inc l
    ld (hl),d
    add a,a
    or #0x80
    ld l,a
    ld (hl),c
    inc l
    ld (hl),e
    inc l
    ld a,c
    add a,#8
    ld (hl),a
    inc l
    inc e
    inc e
    ld (hl),e
    ret
__endasm; }
void list(void *p,u16 ns_) __naked __sdcccall(1) { (void)p;(void)ns_;   /* ns_ = stride<<8 | count; de' = next Y, hl' = next tile */
__asm
    ld b,e
    ld a,d
    sub #5
    ld c,a
    ld e,d
    ld d,#0
    exx
    ld a,(_ns)
    ld d,#0xC8
    ld h,d
    ld e,a
    add a,a
    or #0x80
    inc a
    ld l,a
    exx
1$: ld a,(hl)
    or a
    jr nz,5$
2$: add hl,de
    djnz 1$
9$: exx
    ld a,e
    ld (_ns),a
    exx
    ret
5$: dec a
    jr nz,6$
    exx
    bit 6,e
    exx
    jr nz,2$
    inc hl
    ld a,(hl)
    exx
    ld (hl),a
    dec l
    exx
    inc hl
    inc hl
    ld a,(hl)
    exx
    ld (hl),a
    inc l
    inc l
    inc l
    exx
    inc hl
    inc hl
    ld a,(hl)
    dec a
    exx
    ld (de),a
    inc e
    exx
3$: ld a,l
    add a,c
    ld l,a
    jr nc,4$
    inc h
4$: djnz 1$
    jr 9$
6$: exx
    ld a,e
    cp #63
    exx
    jr nc,2$
    inc hl
    ld a,(hl)
    exx
    ld (hl),a
    add a,#2
    inc l
    inc l
    ld (hl),a
    dec l
    dec l
    dec l
    exx
    inc hl
    inc hl
    ld a,(hl)
    exx
    ld (hl),a
    add a,#8
    inc l
    inc l
    ld (hl),a
    inc l
    inc l
    inc l
    exx
    inc hl
    inc hl
    ld a,(hl)
    dec a
    exx
    ld (de),a
    inc e
    ld (de),a
    inc e
    exx
    jr 3$
__endasm; }
void sat(void){
  if(ns<64) sy[ns]=0xD0;
  if(ns<32){ UNSAFE_SMS_VRAMmemcpy32(VRAM_SAT,sy); UNSAFE_SMS_VRAMmemcpy64(VRAM_SAT+0x80,sx); }
  else { UNSAFE_SMS_VRAMmemcpy64(VRAM_SAT,sy); UNSAFE_SMS_VRAMmemcpy128(VRAM_SAT+0x80,sx); } }
void phase(u8 k){            /* upload one 512-byte parallax phase (16 tiles) */
  const u8 *p=(const u8*)(0x8000+((u16)(k&31)<<9));
  SMS_mapROMBank(2+stage*6+(bossmode?2:0)+((k&32)?1:0));
  UNSAFE_SMS_VRAMmemcpy128(512,p); UNSAFE_SMS_VRAMmemcpy128(640,p+128);
  UNSAFE_SMS_VRAMmemcpy128(768,p+256); UNSAFE_SMS_VRAMmemcpy128(896,p+384); }
void boom(u8 x,u8 y){ Pk *b=bm; u8 i; for(i=NBM;i;i--,b++) if(!b->on){ b->on=2;b->spr=BOOMF[0];b->x=x;b->y=y;b->c=0;return; } }
void drop(u8 x,u8 y,u8 k){ Pk *b=pk; u8 i; if(x>176)x=176; for(i=NPK;i;i--,b++) if(!b->on){ b->on=(k==1)?2:1;b->k=k;b->spr=(k==2)?SP_CELL:(k==3)?SP_PULSE:(k==4)?SP_RELIC:SP_PEARL0;b->x=x;b->y=y;b->c=0;return; } }
void bigboom(u8 x,u8 y){ u8 i=xb[0].on?1:0; if(x>160)x=(x>208)?0:160; if(y>200)y=0; xb[i].on=1; xb[i].x=x; xb[i].y=y; xb[i].c=0; }
void hurt(void){
  if(pinv||godmode) return;
  u8 d=(stage+diff+(loop<<1)>=6)?2:1;      /* the deep seas hit twice as hard; sooner on Hard and on later dives */
  shregen=0;
  if(shield){ FX_HIT; shield=(shield>d)?shield-d:0; pinv=24; hudd|=D_SHIELD; }
  else { FX_CRUNCH; hull=(hull>d)?hull-d:0; pinv=50; hudd|=D_HULL; if(!hull){ boom(px+4,py); bigboom(px-4,py-8); FX_BIG; } } }
void ebullet(u8 x,u8 y,s16 vx,s16 vy,u8 k){
  static Eb *b=eb; u8 i; if(y>=176||ebfull) return;      /* resume after the last slot handed out */
  for(i=NEB;i;i--){ if(++b==eb+NEB) b=eb; if(!b->on){ b->on=1;b->spr=k?SP_EB2:SP_EB1;b->xl=0;b->x=x;b->yl=0;b->y=y;b->vx=vx;b->vy=vy;return; } }
  ebfull=1; }
void dirshot(u8 x,u8 y,u8 a,u8 k){   /* a: 0..63, 0 = right, 16 = down */
  a&=63; ebullet(x,y,SPD[a+16],SPD[a],k); }
u8 aim(u8 x,u8 y){           /* direction to the player, 64ths of a turn */
  u8 tx=px+8, ty=py+4, dx,dy,a; u8 l=tx<x,u=ty<y;
  dx=l?x-tx:tx-x; dy=u?y-ty:ty-y;
  if(dy<(dx>>2))a=0; else if(dy<(dx>>1))a=3; else if(dy<dx-(dx>>2))a=6; else if(dx>=dy-(dy>>2))a=8;
  else if(dx>=(dy>>1))a=10; else if(dx>=(dy>>2))a=13; else a=16;
  if(l)a=32-a; if(u)a=64-a; return a&63; }
void spawn(u8 ty,u8 x){
  En *e=en; u8 i; for(i=NEN;i;i--,e++) if(!e->t){
    e->t=ty+1; e->on=2; e->spr=espr[ty]; e->hp=ehp(ty); e->c=0; e->ph=rnd()&31; e->fl=0;
    e->xl=0; e->x=x; e->yl=0; e->y=240; e->vx=0; e->vy=0x100;
    switch(ty){
      case JELLY: e->vy=0xD0; break;
      case DART: e->vy=0x1C0; break;
      case URCHIN: e->vy=0x90; break;
      case CRAB: e->vy=0xC0; e->vx=(x<96)?0x180:-0x180; break;
      case NAUT: e->vy=0x140; break;
      case LANT: e->ph=0; if(x<48)e->x=48; else if(x>128)e->x=128; e->vy=0x120; break;
      case SHARD: e->vy=0x150; e->vx=(x<96)?0x50:-0x50; break;
      case EEL: e->vy=0xA0; e->vx=(x<96)?0x240:-0x240; break;
      case PUFF: e->vy=0xE0; break;
      case GLIM: e->vy=0x90; break;
      case VALV: e->vy=0x120; break;
      case BARN: case MINE: e->vy=(u16)speed<<8; break;
      case CACHE: case RELIC: e->on=0; break;
      case GEAR: e->vy=0x130; e->vx=(x&8)?0x130:-0x130; break; }
    return; } }
u8 scan(u8 from,u8 c) __naked __sdcccall(1) { (void)from;(void)c;
__asm
    ld c,l          ; c = window top
    ld e,a
    ld d,#0
    ld hl,#_ly
    add hl,de
    ld a,(_sc_n)
    sub e
    jr z,2$
    jr c,2$
    ld b,a
1$: ld a,(hl)
    inc hl
    sub c
    cp #28
    jr c,3$
    djnz 1$
2$: ld a,#255
    ret
3$: ld a,(_sc_n)
    sub b
    ret
__endasm; }
void common_load(void){      /* sprites, font, HUD tiles; display must be off */
  SMS_mapROMBank(B_COMMON);
  SMS_loadTiles((void*)A_SPR,256,FIX_SZ); SMS_loadTiles((void*)A_FONT,32,2048); SMS_loadTiles((void*)A_HUD,0,512);
  { u8 i,t; const u8 *q=ESET+(stage<<3)+stage;       /* only the foes this sea uses go to VRAM */
    for(i=0;i<9;i++){ t=q[i]; if(t<NTYPE){ espr[t]=SP_FOE+(i<<3); SMS_loadTiles((void*)(A_FOE+((u16)t<<8)),256+SP_FOE+((u16)i<<3),256); } } }
  SMS_loadSpritePalette((void*)A_SPAL); }
void stage_pal(void){ SMS_mapROMBank(7+stage*6); SMS_loadBGPalette((void*)(0x8000+5120)); }
void waitkey(u16 lim){ u16 n=0;
  do{ sync(); audio(); keys=SMS_getKeysStatus(); kp=SMS_getKeysPressed(); n++; } while((n<12||!(kp&(PORT_A_KEY_1|PORT_A_KEY_2)))&&(!lim||n<lim)); }
/* boss.c lives in its own bank: map it in, call, map play.c back */
#define TRAMP(f) void f(void){ MAP1(B_BOSS); f##_(); MAP1(1); }
TRAMP(boss_ai) TRAMP(boss_start) TRAMP(boss_shots) TRAMP(mid_ai) TRAMP(mid_start) TRAMP(boss_pulse)
#define MENU(call) do{ MAP1(B_MENU); call; }while(0)
u8 run_stage(void){ u8 r; MAP1(1); r=play(); MAP1(B_MENU); return r; }

void main(void){
  u8 r;
  SMS_setSpriteMode(SPRITEMODE_TALL); SMS_setFrameInterruptHandler(on_vblank);
  rng2=0x1234; godmode=0; frames=slowframes=0; MAP1(B_MENU); save_load();
  for(;;){
    rush=0; r=title();               /* 0 idle, 1 new game, 2 resume, 3 boss rush */
    if(!r){ intro(); continue; }
    if(r==1){ intro(); new_run(); }
    if(r==3){
      new_run(); rush=1; pearls=1600; loop=0; rushsec=0; rushfr=0; dock();
      for(;;){ stage_pal(); if(!run_stage()){ over(); break; } if(stage==NSTAGE-1){ rush_end(); break; } stage++; if(hull<hullmax)hull++; if(pulses<3)pulses++; }
      continue; }
    dock();
    for(;;){
      brief();
      r=run_stage();
      if(!r){ over(); if(kp&PORT_A_KEY_2) break; hull=hullmax; score=0; if(pulses<2)pulses=2; dock(); continue; }
      visited|=1<<stage; if(hull<hullmax)hull++; if(hull<hullmax)hull++;
      if(stage==NSTAGE-1){ ending(); if(kp&PORT_A_KEY_2) break; }      /* button 1: dive again, harder */
      else chart();
      dock(); } }
}
SMS_EMBED_SEGA_ROM_HEADER(9999,0);
SMS_EMBED_SDSC_HEADER(3,0,2026,12,27,"Brinewing project","Brinewing","Vertical shooter with animated-tile parallax");
