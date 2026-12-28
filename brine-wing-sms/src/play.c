#include "common.h"
#define LIST_MOVE mover(en,((u16)sizeof(En)<<8)|NEN)
const u8 EVAL[NTYPE]={5,8,20,15,10,25,6,15,10,12,10,25,15,40,10,50};
const u8 PEARLF[8]={SP_PEARL0,SP_PEARL1,SP_PEARL2,SP_PEARL3,SP_PEARL3,SP_PEARL2,SP_PEARL1,SP_PEARL0};
const u8 MUSB[NSTAGE]={MUS_S1_B,MUS_S2_B,MUS_S3_B,MUS_S4_B,MUS_S5_B,MUS_S6_B,MUS_S7_B};
const u16 MUSA[NSTAGE]={MUS_S1_A,MUS_S2_A,MUS_S3_A,MUS_S4_A,MUS_S5_A,MUS_S6_A,MUS_S7_A};
const s8 PACE[NSTAGE]={8,9,10,10,11,12,13};    /* enemy shot speed by sea, in quarters */
const u8 SHSPR[12]={SP_NEEDLE,SP_NEEDLE2,SP_FAN,SP_TIDE,SP_NEEDLE,SP_WAKE,SP_GILL,SP_SPINE,SP_LAMP,SP_LANCE,SP_DMINE,SP_SUN};
#define shot(x,y,k,v) do{ svx=(v); shot_((x),(y),(k)); }while(0)
void mover(void *p,u16 ns_) __naked __sdcccall(1) { (void)p;(void)ns_;
__asm
    push ix
    push hl
    pop ix
    ld b,e
    ld c,d
1$: ld a,0(ix)
    or a
    jr z,2$
    ld l,2(ix)
    ld h,3(ix)
    ld e,6(ix)
    ld d,7(ix)
    add hl,de
    ld 2(ix),l
    ld 3(ix),h
    ld l,4(ix)
    ld h,5(ix)
    ld e,8(ix)
    ld d,9(ix)
    add hl,de
    ld 4(ix),l
    ld 5(ix),h
2$: ld e,c
    ld d,#0
    add ix,de
    djnz 1$
    pop ix
    ret
__endasm; }
void bullets(void) __naked {
__asm
    push ix
    ld ix,#_eb
    ld b,#14
1$: ld a,0(ix)
    or a
    jr z,2$
    ld l,2(ix)
    ld h,3(ix)
    ld e,6(ix)
    ld d,7(ix)
    add hl,de
    ld a,h
    cp #184
    jr nc,5$
    ld 2(ix),l
    ld 3(ix),h
    ld c,h
    ld l,4(ix)
    ld h,5(ix)
    ld e,8(ix)
    ld d,9(ix)
    add hl,de
    ld a,h
    cp #188
    jr nc,5$
    ld 4(ix),l
    ld 5(ix),h
    ld hl,#_py
    sub (hl)
    add a,#2
    cp #10
    jr nc,2$
    ld a,c
    ld hl,#_px
    sub (hl)
    sub #5
    cp #8
    jr nc,2$
    ld a,#1
    ld (_ebhit),a
5$: ld 0(ix),#0
2$: ld de,#10
    add ix,de
    djnz 1$
    pop ix
    ret
__endasm; }
void kill(En *e){
  u8 x=e->x,y=e->y,t=e->t-1; e->t=0; e->on=0; boom(x,y); FX_BOOM;
  score+=EVAL[t]; hudd|=D_SCORE;
  if(t==CACHE){ drop(x-12,y,1); drop(x+12,y,1); drop(x,y-10,1); drop(x,y+8,1); FX_PEARL; return; }
  if(t==RELIC){ drop(x+4,y,4); return; }
  kills++;
  if((u8)(kills&31)==0) drop(x+4,y,2); else if((u8)(kills&63)==33) drop(x+4,y,3);
  else if(t>=URCHIN||(kills&1)) drop(x,y,1);
  if(t==URCHIN){ u8 a; for(a=stage?0:4;a<64;a+=(stage?8:16)) dirshot(x+4,y+4,a,1); }
  else if(t==SHARD){ dirshot(x+4,y+6,10,1); dirshot(x+4,y+6,22,1); } }
void shot_(u8 x,u8 y,u8 k){ static Sh *s=sh; u8 i;
  if(x>=184||shfull) return; for(i=NSH;i;i--){ if(++s==sh+NSH) s=sh; if(!s->on){ s->on=(k==3)?2:1;s->spr=SHSPR[k];s->x=x;s->y=y;s->k=k;s->vx=svx;s->vy=svy;return; } }
  shfull=1; }
void fire_bow(void){
  u8 l=bowlv, x=px+8, y=(py<15)?7:py-8;
  FX_SHOT; svy=-6;
  if(bow==0){
    if(l==1){ shot(x,y,0,0); cool=7; }
    else if(l==2){ shot(x-4,y,0,0); shot(x+4,y,0,0); cool=8; }
    else if(l==3){ shot(x-5,y,1,0); shot(x+5,y,1,0); cool=8; }
    else { shot(x-5,y,8,0); shot(x+5,y,8,0); if(l>4) shot(x,y,1,0); cool=7; }   /* fewer, heavier bolts: cheaper than a hail of weak ones */
  } else if(bow==1){
    shot(x-2,y,2,-1); shot(x+2,y,2,1); if(l>1) shot(x,y,2,0); if(l>2){ shot(x-4,y+2,2,-2); shot(x+4,y+2,2,2); }
    cool=(l>4)?5:(l>3)?7:10;
  } else if(bow==2){ shot(x-4,y,3,0); if(l>2) shot(x-4,y+10,3,0); cool=(l==1)?16:(l==2)?12:(l==3)?14:(l==4)?10:7; }
  else if(bow==3){ svy=-10; if(l<3) shot(x,y,9,0); else { shot(x-3,y,9,0); shot(x+3,y,9,0); if(l>4) shot(x,y,9,0); } cool=(l==1)?4:(l==2)?3:(l==3)?4:3; }
  else if(bow==5){ if(l<3) shot(x,y,11,0); else { shot(x-4,y,11,0); shot(x+4,y,11,0); } cool=(l==1)?12:(l==2)?9:(l==3)?13:(l==4)?10:7; }
  else { shot(x-6,y+4,7,-2); shot(x+6,y+4,7,2); shot(x,y,l>2?8:7,0); if(l>1){ shot(x-3,y+2,7,-1); shot(x+3,y+2,7,1); } cool=(l<3)?22:(l==3)?20:(l==4)?16:12; } }
void fire_stern(void){
  u8 l=sternlv, x=px+8, y=py+12;
  if(stern==1){ svy=5; if(l!=2) shot(x,y,5,0); if(l>1){ shot(x-7,y-4,5,0); shot(x+7,y-4,5,0); } cools=(l>4)?8:(l>3)?11:(l>2)?14:18; }
  else if(stern==2){ svy=0; shot(px,py+2,6,-5); shot(px+16,py+2,6,5); if(l>2){ svy=-2; shot(px,py,6,-5); shot(px+16,py,6,5); } cools=(l==1)?20:(l==5)?9:(l==4)?12:15; }
  else if(stern==4){ svy=-1; if(l<3) shot(x,py,10,0); else { shot(px-2,py,10,0); shot(px+18,py,10,0); } cools=(l==1)?48:(l==2)?34:(l==3)?44:(l==4)?32:22; }
  else if(stern==5){ svy=-5; shot(px+1,py,7,-2); shot(px+15,py,7,2); if(l>2){ shot(px+1,py+4,7,-4); shot(px+15,py+4,7,4); } cools=(l==1)?20:(l==2)?14:(l==3)?17:(l==4)?12:9; }
  else { svy=4; shot(px+2,y-2,7,-3); shot(px+14,y-2,7,3); if(l>2){ svy=-4; shot(px+2,py,7,-3); shot(px+14,py,7,3); } cools=(l==1)?20:(l==5)?9:(l==4)?12:15; } }
void fire_pod(u8 r){
  u8 t=podt[r], x, k=4; s8 v=0; En *e; u8 i,d;
  if(r) x=px+25; else { if(px<10) return; x=px-9; }
  if(t==4){ coolp[r]=60; return; }      /* warden: see guard() */
  if(t==3){ k=8; svy=-4; coolp[r]=26; }
  else if(t==5){ svy=-6; coolp[r]=9; shot(x-2,(py<11)?7:py-2,4,-1); v=1; }
  else { svy=-6; coolp[r]=(t==1)?8:(t==6)?16:11; if(t==6) k=8;
    if(t!=1) for(e=en,i=NEN;i;i--,e++) if(e->t&&e->y<py&&(u8)(py-e->y)>24){   /* lead the shot toward the first foe ahead */
      if(e->x+4>x){ d=e->x+4-x; v=(d>70)?4:(d>45)?3:(d>25)?2:(d>9)?1:0; }
      else { d=x-e->x-4; v=(d>70)?-4:(d>45)?-3:(d>25)?-2:(d>9)?-1:0; }
      break; } }
  shot(x,(py<11)?7:py-2,k,v); }
void guard(void){            /* warden pods swallow enemy fire near them */
  Eb *b; u8 i,x,r;
  for(r=0;r<2;r++) if(podt[r]==4){
    x=r?px+25:px-9; if(!r&&px<10) continue;
    b=eb; for(i=NEB;i;i--,b++) if(b->on&&(u8)(b->y-py+6)<22&&(u8)(b->x-x+9)<18) b->on=0; } }
void pulse(void){
  En *e=en; u8 i; if(!pulses||flash) return;
  pulses--; hudd|=D_PULSE; flash=10; pinv=60; FX_PULSE;
  for(i=0;i<NEB;i++) eb[i].on=0;
  for(i=NEN;i;i--,e++) if(e->t&&e->t<=CACHE&&e->y<192){ if(e->hp<=10) kill(e); else e->hp-=10; }
  boss_pulse(); }
void bar(u8 y,u8 v,u8 m,u8 t){ u8 i; at(25,y); for(i=0;i<7;i++) SMS_setTile(i<v?t:i<m?2:0); }
void bar2(u8 y,u8 v,u8 m,u8 t){ bar(y,v,m,t); bar(y+1,v>7?v-7:0,m>7?m-7:0,t); }
void hud(void){
  if(hudd&D_SCORE){ hudd&=~D_SCORE; at(25,2); num(score,1); }
  else if(hudd&D_PEARL){ hudd&=~D_PEARL; at(25,5); num(pearls,0); }
  else if(hudd&D_SHIELD){ hudd&=~D_SHIELD; bar2(8,shield,shieldmax,1); }
  else if(hudd&D_HULL){ hudd&=~D_HULL; bar2(11,hull,hullmax,3); }
  else if(hudd&D_PULSE){ hudd&=~D_PULSE; bar(14,pulses,5,4); }
  else if(hudd&D_WEAP){ hudd&=~D_WEAP; text(25,18,INAME[0][bow]); SMS_setTile('0'+bowlv); }
  else if(hudd&D_STERN){ hudd&=~D_STERN; if(stern){ text(25,19,INAME[1][stern]); SMS_setTile('0'+sternlv); } }
  else if(hudd&D_PROG){ u8 i,v; u16 m; hudd&=~D_PROG;
    if(bossmode){ m=0; v=0; if(!boss_open){ v=7; } else while(m<corehp&&v<7){ m+=coremax>>3; v++; if(v==7&&corehp<=m) break; }   /* boss strength */
      text(25,21,"TARGET"); at(25,22); for(i=0;i<7;i++) SMS_setTile(i<v?3:2); }
    else { v=(u8)(fscroll>>9); at(25,22); for(i=0;i<7;i++) SMS_setTile(i<v?6:7); } }
  else if((tick&6)==0){      /* energy: 7 cells of 4 steps */
    u8 i,v=(u8)(energy>>5); v=(v>>2)+(v>>5); if(v!=enbar){ enbar=v; at(25,16); for(i=0;i<7;i++){ if(v>=4){ SMS_setTile(13); v-=4; } else { SMS_setTile(v?9+v:7); v=0; } } } }
  else if((tick&62)==32&&hull<3&&hull){ text(25,10,(tick&64)?"HULL":"LOW!"); }
}
void hudinit(void){ u8 y;
  for(y=0;y<28;y++){ at(24,y); SMS_setTile(5); SMS_VRAMmemsetW(XYtoADDR(25,y),0,14); }
  text(25,1,"SCORE");text(25,4,"PEARLS");text(25,7,"SHIELD");text(25,10,"HULL");text(25,13,"PULSE");text(25,15,"POWER");
  text(25,21,"SEA"); SMS_setTile(' '); SMS_setTile('1'+stage);
  enbar=255; tick=1; hudd=255; while(hudd) hud(); tick=0; hud(); }
void prep_row(u16 n){        /* level row n -> rowbuf */
  const u8 *p; u8 *q=rowbuf; u8 c,t; u16 m;
  SMS_mapROMBank(6+stage*6); p=(const u8*)(0x8000+(n<<4)+(n<<3));
  if(n>=486){ for(c=0;c<24;c++){ t=*p++; *q++=t; *q++=(t>=176&&c>=12)?2:0; } }
  else for(c=0;c<24;c++){ *q=*p++; q+=2; }
  m=n; while(m>=280)m-=280; while(m>=28)m-=28;
  c=(m<=23)?23-(u8)m:51-(u8)m;
  rowaddr=0x3800+((u16)c<<6); rowpend=1; }
void ground(void){ u8 i; En *e=en; for(i=NEN;i;i--,e++) if(e->t==BARN+1||e->t==MINE+1) e->vy=(u16)speed<<8; }
void events(void){           /* 30: current speed, 31: mid-boss, 32: pearl on the racing line, else a wave */
  u16 row=fscroll>>3; u8 i,t; Sp *s;
  SMS_mapROMBank(6+stage*6);
  while((((u16)evp[1]<<8)|evp[0])<=row){
    t=evp[2];
    if(t==30){ speed=evp[3]; ground(); if(speed==2) FX_ALARM; }
    else if(t==31){ mid_start(); SMS_mapROMBank(6+stage*6); }
    else if(t==32) drop(evp[3],240,1);
    else { s=sp; for(i=NSP;i;i--,s++) if(!s->n){ s->ty=t;s->x=evp[3];s->dx=evp[4];s->n=evp[5];s->dl=evp[6];s->c=1;break; } }
    evp+=7; } }
void spawners(void){ Sp *s=sp; u8 i;
  for(i=NSP;i;i--,s++) if(s->n&&--s->c==0){ spawn(s->ty,s->x); s->x+=s->dx; if(s->x>200)s->x=8; else if(s->x>176)s->x=160; s->c=s->dl; s->n--; } }
void spend(u16 e){ if(energy>e) energy-=e; else energy=0; }
u8 on_wall(void){            /* spiked blocks are map tiles 96..99; test the middle of the ship */
  const u8 *p; u16 n=(fscroll+191-(py+8))>>3;
  SMS_mapROMBank(6+stage*6); p=(const u8*)(0x8000+(n<<4)+(n<<3)+(u8)((px+12)>>3)); return (u8)(*p-96)<4; }
void up_player(void){
  if(!hull) return;
  { u8 v=(fins==2||(fins==1&&(tick&1)))?3:2;
  if(keys&PORT_A_KEY_LEFT){ px=(px>v)?px-v:0; } else if(keys&PORT_A_KEY_RIGHT){ px+=v; if(px>168)px=168; }
  if(keys&PORT_A_KEY_UP){ py-=v; if(py<8)py=8; } else if(keys&PORT_A_KEY_DOWN){ py+=v; if(py>174)py=174; } }
  if(cool)cool--; if(cools)cools--; if(coolp[0])coolp[0]--; if(coolp[1])coolp[1]--;
  energy+=GENP[gen]; if(energy>EMAX) energy=EMAX;
  if(keys&PORT_A_KEY_1){     /* bow gun first; the other slots only fire from what is left over */
    if(!cool&&energy>240){ fire_bow(); spend(DRAW[bowlv]*cool); }
    if(energy>700){
      if(stern&&!cools){ fire_stern(); spend(DRAWS[sternlv]*cools); }
      if(podt[0]&&!coolp[0]){ fire_pod(0); spend(DRAWP[podt[0]]*coolp[0]); }
      if(podt[1]&&!coolp[1]){ fire_pod(1); spend(DRAWP[podt[1]]*coolp[1]); } } }
  if(kp&PORT_A_KEY_2) pulse();
  if(pinv)pinv--;
  if(shield<shieldmax&&energy>800){ energy-=2; shregen+=1+rec; if(shregen<=rec){ shregen=0; shield++; hudd|=D_SHIELD; } }
  if(hull<3&&!(tick&127)) FX_ALARM;
  if(gscroll&1) guard(); else if((speed==2||bossmode==0)&&on_wall()) hurt(); }
/* move every shot, drop those off the playfield, list the live ones' y (ly) and index (li) for scan() */
void move_shots(void) __naked {
__asm
    exx
    ld hl,#0xC840
    exx
    ld hl,#_sh
    ld b,#18
    ld de,#7
1$: ld a,(hl)
    or a
    jr nz,5$
2$: add hl,de
    djnz 1$
9$: exx
    ld a,l
    exx
    sub #0x40
    ld (_sc_n),a
    ret
5$: inc hl
    inc hl
    ld a,(hl)
    inc hl
    add a,(hl)
    cp #184
    jr nc,7$
    ld (hl),a
    inc hl
    ld a,(hl)
    inc hl
    add a,(hl)
    ld (hl),a
    ld c,a
    sub #2
    cp #186
    jr nc,6$
    ld a,c
    exx
    ld (hl),a
    set 5,l
    exx
    ld a,#18
    sub b
    exx
    ld (hl),a
    res 5,l
    inc l
    exx
    inc hl
    inc hl
    djnz 1$
    jr 9$
6$: dec hl
    dec hl
7$: dec hl
    dec hl
    dec hl
    ld (hl),d
    jr 2$
__endasm; }
void up_shots(void){
  move_shots(); shfull=(sc_n==NSH);
  if(bossmode==2||mon) boss_shots(); }
u8 X,Y,C,T;                  /* current enemy, unpacked to fixed addresses */
void ai(En *e){              /* every other frame; C is always even */
  static u8 j;
  switch(T){
    case JELLY: e->vx=(s16)SIN64[(u8)(C+e->ph+16)&63]*3; if(C==70&&stage) dirshot(X+4,Y+8,16,1); break;
    case DART: if(C<40){ if(X<px+4) e->vx+=0x18; else e->vx-=0x18; } else if(C==40) e->vy=0x2C0; break;
    case BARN: if((C&63)==40) dirshot(X+4,Y+4,aim(X+8,Y+8),0); break;
    case CRAB: if(X<4||X>240){ e->x=4; e->vx=0x180; } else if(X>172) e->vx=-0x180;
      if((C&31)==24) dirshot(X+4,Y+10,16,1); if((C&63)==0) e->vy=(e->vy==0xC0)?0x40:0xC0; break;
    case NAUT: if(C==44) e->vy=0; else if(C==60||C==110||C==160){ j=aim(X+8,Y+8); dirshot(X+4,Y+6,j,0); dirshot(X+4,Y+6,j+5,0); dirshot(X+4,Y+6,j-5,0);} else if(C==190) e->vy=-0x180; break;
    case LANT: { s16 v=SIN64[(u8)(C+16)&63]; e->vx=(v<<3)+v; } break;
    case EEL: if(X<4||X>240){ e->x=4; e->vx=0x240; } else if(X>172) e->vx=-0x240; break;
    case MINE: if((u8)(px+8-X+28)<72&&(u8)(py-Y+28)<64&&hull){ for(j=0;j<64;j+=8) dirshot(X+4,Y+4,j,1); boom(X,Y); FX_BOOM; e->t=0; e->on=0; } break;
    case PUFF: if(C==60) e->vy=0; else if(C==80||C==130){ for(j=(C==80)?0:4;j<64;j+=8) dirshot(X+4,Y+4,j,0); } else if(C==150) e->vy=0x180; break;
    case GLIM: e->vx=(s16)SIN64[(u8)(C+16)&63]*3; e->vy=0x90+((s16)SIN64[C&63]<<1); if((C&63)==32) dirshot(X+4,Y+8,aim(X+8,Y+8),1); break;
    case VALV: if(C==50) { e->vy=0; e->vx=(X<92)?0x60:-0x60; } if(C>50&&C<200){ if(X<8) e->vx=0x60; else if(X>168) e->vx=-0x60; if((C&31)==0){ j=aim(X+8,Y+8); dirshot(X+4,Y+8,j-3,0); dirshot(X+4,Y+8,j+3,0); } } else if(C==200) e->vy=-0x180; break;
    case CACHE: case RELIC: e->y+=speed<<1; break;
    case GEAR: if(X<4||X>240){ e->x=4; e->vx=0x130; } else if(X>172) e->vx=-0x130; if((C&63)==50) dirshot(X+4,Y+4,aim(X+8,Y+8),1); break; } }
void hits(En *e){
  static u8 k,c,d; Sh *s;
  c=Y-12;
  if(sc_n) for(k=scan(0,c);k!=255;k=scan(k+1,c)){
    s=sh+li[k]; if(!s->on) continue;
    d=s->x-X;   /* bytes only: this is the hottest C loop */
    if(s->k==3){ if((u8)(d+14)>=28) continue; } else { if((u8)(d+7)>=21) continue; if(s->k!=11) s->on=0; }
    d=DMG[s->k];
    if(e->hp>d){ e->hp-=d; e->fl=1; FX_TICK; } else { kill(e); return; } }
  if(T<CACHE&&(u8)(py-Y+12)<22&&(u8)(px+16-X)<24&&hull){ hurt(); if(e->hp>4)e->hp-=4; else kill(e); } }
const u8 HEAVY[NEN]={1,0,1,1,0,1,1,0,1,1};
/* Each foe thinks + collides every 2nd frame but moves on all of them. The 512-byte parallax upload follows
 * odd passes and eats into the even pass after it, so only 3 of the 10 slots think on even ones.
 * Literals: 3 = BARN, 14 = CACHE, 22 = SP_BOOM1 (impact puff as hit flash), 15 = sizeof(En). */
typedef char chk1[(SP_BOOM1==22&&BARN==3&&CACHE==14&&sizeof(En)==15&&NEN==10&&NSH==18&&sizeof(Sh)==7)?1:-1];
void up_enemies(void) __naked {
__asm
    push ix
    ld ix,#_en
    ld hl,#_HEAVY
    ld b,#10
1$: ld a,(_gscroll)
    and #1
    cp (hl)
    jr nz,8$
    ld a,10(ix)
    or a
    jr nz,2$
8$: ld de,#15
    add ix,de
    inc hl
    djnz 1$
    pop ix
    ret
2$: push bc
    push hl
    dec a
    ld (_T),a
    ld a,12(ix)
    add a,#2
    ld 12(ix),a
    ld (_C),a
    ld a,5(ix)
    ld (_Y),a
    cp #192
    jr c,3$
    cp #238
    jr nc,3$
    xor a
    ld 10(ix),a
    ld 0(ix),a
    jr 7$
3$: ld a,3(ix)
    cp #177
    jr c,4$
    cp #217
    ld a,#176
    jr c,5$
    xor a
5$: ld 3(ix),a
4$: ld (_X),a
    push ix
    pop hl
    call _ai
    ld a,10(ix)
    or a
    jr z,7$
    ld a,(_T)
    cp #14
    jr nc,12$
    ld hl,#_espr
    ld e,a
    ld d,#0
    add hl,de
    ld c,(hl)
    cp #3
    ld a,(_C)
    jr nz,9$
    and #63
    cp #32
    jr c,11$
    cp #46
    jr nc,11$
    jr 10$
9$: and #8
    jr z,11$
10$: ld a,c
    add a,#4
    ld c,a
11$: ld a,14(ix)
    or a
    jr z,6$
    dec 14(ix)
    ld c,#22
6$: ld 1(ix),c
    ld a,(_Y)
    cp #192
    jr nc,7$
    jr 13$
12$: ld a,(_Y)
    cp #184
    jr nc,7$
13$: push ix
    pop hl
    call _hits
7$: pop hl
    pop bc
    jp 8$
__endasm; }
void up_ebs(void){ ebhit=ebfull=0; bullets(); if(ebhit&&hull) hurt(); }
void up_items(void){          /* pickups and explosions take turns, one group per frame */
  Pk *b; static u8 i,x,y; u8 mr=36+(magnet<<4)+(magnet<<3);
  if(gscroll&1){
    b=pk; for(i=NPK;i;i--,b++) if(b->on){
      y=b->y+2; b->y=y; x=b->x; if((u8)(y-192)<48){ b->on=0; continue; }
      if((u8)(y-py+mr)<(u8)(mr<<1)){ if((u8)(px+16)>(u8)(x+12)) x+=2; else x-=2; b->x=x; }   /* gentle magnet */
      if((u8)(x-px+12)<34&&(u8)(y-py+14)<28){
        if(b->k==1){ pearls+=5; score+=1; hudd|=D_PEARL|D_SCORE; FX_PEARL; }
        else if(b->k==2){ shield=shieldmax; hudd|=D_SHIELD; FX_BUY; }
        else if(b->k==4){ u8 r=(stage==2)?1:2; if(!(secrets&r)) secrets|=r; else pearls+=100; hudd|=D_PEARL; FX_BUY; flash=6; }
        else { if(pulses<5)pulses++; hudd|=D_PULSE; FX_BUY; }
        b->on=0; }
      else if(b->k==1){ b->c++; b->spr=PEARLF[(u8)(b->c>>1)&7]; } }
  } else {
    Xb *q=xb; for(i=2;i;i--,q++) if(q->on&&++q->c>=16) { q->on=0; for(x=0;x<3;x++) boom(q->x+(rnd()&15),q->y+(rnd()&15)); }
    b=bm; for(i=NBM;i;i--,b++) if(b->on){ y=++b->c; if(y>=10||(u8)(b->y-190)<50) b->on=0; else b->spr=BOOMF[y]; } } }
void d_player(void){ u8 t;
  if(hull&&!(pinv&2)){
    t=(keys&PORT_A_KEY_LEFT)?SP_MANTAL:(keys&PORT_A_KEY_RIGHT)?SP_MANTAR:SP_MANTA;
    PUT(px,py,t); PUT(px+8,py,t+2); PUT(px+16,py,t+4);
    if(podt[0]&&px>9) PUT(px-9,py+4,PODSPR[podt[0]]); if(podt[1]&&px<159) PUT(px+25,py+4,PODSPR[podt[1]]); } }
void d_en(void){ if(tick&2){ LIST(en,5); LIST(en+5,5); } else { LIST(en+5,5); LIST(en,5); } }
void quad(u8 x,u8 y){ put16(x,y,SP_MID); put16(x+16,y,SP_MID+4); if(y<176||y>230){ y+=16; put16(x,y,SP_MID+8); put16(x+16,y,SP_MID+12); } }
void d_big(void){ Xb *q=xb; u8 i;
  for(i=2;i;i--,q++) if(q->on&&(u8)(q->y-190)>50){
    if(bigtiles==2&&(q->c<4||(tick&1))) quad(q->x,q->y); else { put16(q->x+(q->c&7),q->y+8,SP_BOOM1); put16(q->x+16,q->y+(q->c&7),SP_BOOM2); } }
  if(mon&&bigtiles==0&&(u8)(my-190)>40){ if(mfl){ mfl--; if(mfl&1) return; } quad(mx,my); } }
void draw(void){             /* order alternates so the 8-per-line limit flickers instead of hiding */
  ns=0; d_player();
  if(tick&1){ LIST(eb,NEB); d_big(); d_en(); LIST(ob,NOB); LIST(sh,NSH); LIST(pk,NPK); LIST(bm,NBM); }
  else { LIST(ob,NOB); d_en(); LIST(pk,NPK); LIST(bm,NBM); d_big(); LIST(eb,NEB); LIST(sh,NSH); } }
/* returns 1 = stage cleared, 0 = lost */
u8 play(void){
  u8 i,dead=0,r; u16 n,k0=rush?(BOSS_STOP-128)>>3:0;
  off(); common_load(); cls(0);
  SMS_mapROMBank(7+stage*6); SMS_loadTiles((void*)0x8000,96,5120);
  SMS_mapROMBank(B_EXT); SMS_loadTiles((void*)(A_MID+((u16)stage<<9)),256+SP_MID,512); bigtiles=0;
  { s8 m=PACE[stage]; s16 v; if(!diff)m-=2; else if(diff==2)m+=2; m+=loop; if(m>14)m=14;
    for(i=0;i<80;i++){ v=SIN64[i&63]; SPD[i]=(v*m)>>2; } }
  bossmode=0; boss_open=0; rage=0; btime=0; eyefl=0; flash=0; bl_row=255; bl_ready=0; bx=bxn=0; by=0; mon=0; speed=1; xb[0].on=xb[1].on=0;
  podhp[0]=podhp[1]=0; corehp=coremax=0;
  phase(0); stage_pal();
  for(i=0;i<48;i++) rowbuf[i]=0;
  for(n=k0;n<k0+25;n++){ prep_row(n); SMS_VRAMmemcpy(rowaddr,rowbuf,48); } rowpend=0;
  for(i=0;i<NEN;i++){en[i].t=0;en[i].on=0;} for(i=0;i<NSH;i++)sh[i].on=0; for(i=0;i<NEB;i++)eb[i].on=0;
  for(i=0;i<NPK;i++)pk[i].on=0; for(i=0;i<NBM;i++)bm[i].on=0; for(i=0;i<NSP;i++)sp[i].n=0; for(i=0;i<NOB;i++)ob[i].on=0;
  px=84; py=150; pinv=60; cool=cools=coolp[0]=coolp[1]=0; shield=shieldmax; shregen=0; energy=EMAX; fscroll=k0<<3; gscroll=0; evp=(const u8*)(0x8000+12576);
  i=(u8)(fscroll%224); scry=i?224-i:0;
  SMS_mapROMBank(6+stage*6); while(k0&&(((u16)evp[1]<<8)|evp[0])<k0) evp+=7;
  hudinit(); SMS_VDPturnOnFeature(VDPFEATURE_LOCKVSCROLL); SMS_setBGScrollY(scry); ns=0; sat();
  if(rush) { if(!stage) music(MUS_BOSS_B,MUS_BOSS_A); else if(stage==NSTAGE-1) music(MUS_FINAL_B,MUS_FINAL_A); else music(MUS_BOSS_B,MUS_BOSS_A); } else music(MUSB[stage],MUSA[stage]);
  SMS_resetPauseRequest(); state=ST_PLAY; on();
  for(;;){
    keys=SMS_getKeysStatus(); kp=SMS_getKeysPressed(); tick++; gscroll++;
    if(SMS_queryPauseRequested()){
      SMS_resetPauseRequest(); PSGSilenceChannels();
      while(!SMS_queryPauseRequested()) SMS_waitForVBlank();
      SMS_resetPauseRequest(); PSGRestoreVolumes(); mustick=vbl; }
    if(rush&&++rushfr==60){ rushfr=0; rushsec++; }
    if(!bossmode){
      fscroll+=speed; scry=(scry>=speed)?scry-speed:scry+224-speed;
      if(((u8)fscroll&7)==0){ prep_row((fscroll>>3)+24); events(); if(((u8)fscroll)==0) hudd|=D_PROG; }
      if(fscroll==BOSS_STOP-400){ if(stage==NSTAGE-1) music(MUS_FINAL_B,MUS_FINAL_A); else music(MUS_BOSS_B,MUS_BOSS_A); }
      if(fscroll==BOSS_STOP){ bossmode=1; btime=0; gscroll=0; hudd|=D_PROG; speed=0; ground(); speed=1; mon=0; if(!bigtiles)bigtiles=1; boss_start(); }
    } else { boss_ai(); if(bossmode==4) return 1; }
    if(mon) mid_ai();
    spawners(); up_player(); up_shots(); LIST_MOVE; up_enemies(); up_ebs(); up_items();
    draw();
    if(!hull&&++dead>100) return 0;
    sync();
    sat(); if(!bossmode) SMS_setBGScrollY(scry); else SMS_setBGScrollY((by>64)?288-by:64-by);
    if(gscroll&1) phase((u8)(((bossmode?gscroll:fscroll)+1)>>1)&63);
    else if(rowpend){ UNSAFE_SMS_VRAMmemcpy(rowaddr,rowbuf,48); rowpend=0; }
    else if(bl_ready){ n=0x3800+576+((u16)bl_col<<1); for(i=0;i<8;i++){ r=i*18; UNSAFE_SMS_VRAMmemcpy(n,blit+r,36); n+=64; } bl_ready=0; bx=bxn; }
    else if(bigtiles==1&&!mon){ const u8 *q=(const u8*)A_FIRE; SMS_mapROMBank(B_EXT); n=0x2000+((u16)SP_MID<<5);
      UNSAFE_SMS_VRAMmemcpy128(n,q); UNSAFE_SMS_VRAMmemcpy128(n+128,q+128); UNSAFE_SMS_VRAMmemcpy128(n+256,q+256); UNSAFE_SMS_VRAMmemcpy128(n+384,q+384); bigtiles=2; }
    else hud();
    if(flash){ flash--; SMS_setBGPaletteColor(1,(flash&2)?0x3F:0x3A); if(!flash) stage_pal(); }
    else if(eyefl){ eyefl--; if(eyefl==2){ SMS_setBGPaletteColor(boss_open==1?14:13,0x3F); } else if(!eyefl) stage_pal(); }
    audio();
  } }
