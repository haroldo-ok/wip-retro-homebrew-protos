#include "common.h"
/* what makes each boss different: how it moves, what it swings, how its eye behaves */
enum { M_SIDE=1, M_BOB=2, M_LUNGE=4, A_ORBIT=8, A_ARMS=16, A_HAND=32, E_CYCLE=64, E_FIRST=128 };
const u8 TRAIT[NSTAGE]={
  M_SIDE,                   /* Reef Warden scuttles from side to side */
  M_LUNGE|E_CYCLE,          /* Cinder Maw lunges down the screen; its eye keeps shutting */
  M_BOB|A_ORBIT|E_FIRST,    /* Rime Lantern: eye open from the start, but four ice moons take the shots */
  M_SIDE|A_ARMS,            /* The Undertow swings two wrecking chains */
  M_BOB,                    /* Mother Bloom regrows a bulb unless both are cut */
  M_BOB|A_HAND,             /* The Escapement sweeps a clock hand */
  M_SIDE|A_ARMS };          /* The Stillheart: chains first, then lunges and moons */
const u16 CORE[NSTAGE]={110,190,230,300,350,400,400};
const u8 PODH[NSTAGE]={45,60,70,90,85,110,130};
const u8 CALL[NSTAGE]={JELLY,DART,SHARD,MINE,GLIM,GEAR,EEL};
u16 mt, regrow; u8 lt, ecl, mdir, sidet;
#define OX ((u8)(bx*8))
void redraw(void){ bl_row=0; bl_ready=0; }
void stamp(u8 k){            /* change part of the boss map: eye open/shut, turret wrecked/regrown */
  const u8 *p; SMS_mapROMBank(B_EXT); p=(const u8*)STO[stage*6+k];
  while(p[0]!=255){ bmap[p[0]]=((u16)p[2]<<8)|p[1]; p+=3; } redraw(); }
void build(void){            /* one row of the redraw per frame, so moving never costs a frame */
  u8 y,x,c; u16 v; const u16 *m; u16 *q;
  if(bl_row>7) return;
  if(!bl_row) bl_col=3+bxn;
  { y=bl_row++; m=bmap+((u16)y<<4); q=blit+(y<<4)+(y<<1); c=bl_col&3; y=((y+1)&3)+16;
    *q++=y+(c<<2); c=(c+1)&3;
    for(x=16;x;x--){ v=*m++; *q++=v?v:y+(c<<2); c=(c+1)&3; }
    *q=y+(c<<2); }
  if(bl_row==8){ bl_row=255; bl_ready=1; } }
void boss_start_(void){
  u8 x,y,t; const u8 *p; u16 *q=bmap; u16 h;
  SMS_mapROMBank(6+stage*6);
  for(y=0;y<8;y++){ p=(const u8*)(0x8000+4+(u16)(BOSS_STOP/8+22-y)*24); for(x=0;x<16;x++){ t=*p++; *q++=(t<32)?0:(x>7)?0x200|t:t; } }
  h=scaled(PODH[stage]); podhp[0]=podhp[1]=(h>250)?250:h; corehp=coremax=scaled(CORE[stage]);
  traits=TRAIT[stage]; mt=0; lt=0; ecl=0; regrow=0; mdir=1; sidet=30; bx=bxn=0; by=0; }
void boss_dead(void){
  u8 r; for(r=0;r<NEB;r++)eb[r].on=0; for(r=0;r<NOB;r++)ob[r].on=0; FX_BIG; btime=0; flash=12;
  if(stage==NSTAGE-1&&!rage){ rage=1; corehp=coremax=scaled(450); traits=M_BOB|M_LUNGE|A_ORBIT; lt=0; }      /* the heart beats once more */
  else { corehp=0; bossmode=3; jingle(MUS_CLEAR_B,MUS_CLEAR_A); FX_BIG; } }
void core_hit(u8 d){ if(corehp>d) corehp-=d; else boss_dead(); hudd|=D_PROG; eyefl=3; FX_CORE; }
void pod_hit(u8 r,u8 d){
  u8 x=(r?192-PODX[stage]-32:PODX[stage]+32)+OX,y=PODY[stage]+by;
  if(podhp[r]>d){ podhp[r]-=d; eyefl=3; FX_CLANK; return; }
  podhp[r]=0; regrow=0; score+=100; hudd|=D_SCORE; FX_BIG; bigboom(x-16,y-12); drop(x-6,y,1); drop(x+4,y,r?2:3); stamp(1+r); }
void boss_pulse_(void){
  if(mon){ if(mhp>20) mhp-=20; else mhp=1; }
  if(bossmode!=2) return;
  if(boss_open==1){ if(corehp>15)corehp-=15; else corehp=1; hudd|=D_PROG; }
  if(podhp[0]>10)podhp[0]-=10; if(podhp[1]>10)podhp[1]-=10; }
void mid_die(void){
  u8 i; mon=0; bigtiles=1; score+=200; hudd|=D_SCORE; FX_BIG; flash=6; bigboom(mx,my);
  for(i=0;i<5;i++) drop(mx-8+(i<<3),my+(i&1?12:0),1); drop(mx+12,my+20,2); }
/* player shots against the mid-boss or boss. Limits are worked out once per frame; most shots fail the first byte test */
u8 L_y,L_eye,L_clank,L_px,L_pt,L_pb,L_ox;
void boss_shots_(void){
  static u8 j,x,y,m,d; Sh *s; const u8 *q=ly;
  if(mon){ m=my+26; for(j=0;j<sc_n;j++) if((u8)(m-*q++)<28){ s=sh+li[j]; if(s->on&&s->vy<0&&(u8)(s->x-mx+4)<32){ s->on=0; d=DMG[s->k]; mfl=3; FX_CLANK; if(mhp>d) mhp-=d; else { mid_die(); return; } } } }
  if(bossmode!=2) return;
  L_eye=EYEY[stage]+8+by; L_y=L_eye+17; L_clank=L_eye-6; L_px=PODX[stage]+20; L_pt=PODY[stage]+by; L_pb=L_pt+6; L_pt=(L_pt>16)?L_pt-16:0; L_ox=OX;
  /* every other shot each frame: none is fast enough to cross the 22-pixel hit area between tests */
  for(j=gscroll&1,q=ly+j;j<sc_n;j+=2,q+=2){
    y=*q; if(y>=L_y) continue;
    s=sh+li[j]; if(!s->on||s->vy>=0) continue;
    x=s->x+4-L_ox; m=(x>=96)?(u8)(192-x):x;
    if((u8)(m-L_px)<24&&y<L_pb&&y>L_pt){ d=(x>=96)?1:0; if(podhp[d]){ s->on=0; pod_hit(d,DMG[s->k]); continue; } }
    if((u8)(x-80)<32&&y<L_eye){
      if(boss_open==1){ s->on=0; core_hit(DMG[s->k]); if(bossmode!=2) return; continue; }
      if(y<L_clank){ s->on=0; FX_CLANK; continue; } }
    if(y<30+by&&(u8)(x-40)<112) s->on=0; } }
/* ---- swinging parts: chains of iron balls ---- */
#define SI(a) SIN64[(a)&63]
Pk *obp;
void orb(u8 x,u8 y){ Pk *b=obp; b->spr=SP_ORB; b->x=x; b->y=y; b->on=(x<184&&(u8)(y-180)>62)?1:0; obp=b+1; }
void chain(u8 i,u8 n,u8 x,u8 y,u8 a){  /* n balls in a line; steps are added up, never multiplied */
  static s16 c,v,p,q; static u8 k; c=SI(a+16); v=SI(a); c+=c>>2; v+=v>>2; p=((s16)x<<3)+c; q=((s16)y<<3)+v; obp=ob+i;
  for(k=n;k;k--){ orb((u8)(p>>3),(u8)(q>>3)); p+=c; q+=v; } }
void moon(u8 i){ static s8 v; u8 a=(u8)(mt>>1)+(i<<4),x; v=SI(a+16); x=92+OX+(v>>1)+(v>>3); v=SI(a); obp=ob+i; orb(x,EYEY[stage]+by+10+(v>>2)+(v>>3)); }
void parts(void){            /* half of the swinging parts move on each frame, then the other half */
  static u8 i,a,x,y,k; Pk *b; Sh *s; u8 odd=(u8)gscroll&1;
  if(!(traits&(A_ORBIT|A_ARMS|A_HAND))) return;
  if(traits&A_ORBIT){
    moon(odd); moon(odd+2);
    i=(u8)(gscroll&3); b=ob+i;                          /* moons soak up shots: one moon is tested per frame */
    if(b->on&&sc_n){ x=b->x; y=b->y-10; for(k=scan(0,y);k!=255;k=scan(k+1,y)){ s=sh+li[k]; if(s->on&&(u8)(s->x-x+7)<15){ s->on=0; FX_CLANK; } } } }
  else if(traits&A_ARMS){
    y=PODY[stage]+by; x=PODX[stage]+28+OX;
    if(odd){ a=(u8)(16+(SI((u8)(mt>>1))>>4)); if(podhp[0]) chain(0,4,x,y,a+3); else ob[0].on=ob[1].on=ob[2].on=ob[3].on=0; }
    else { a=(u8)(16+(SI((u8)(mt>>1)+20)>>4)); if(podhp[1]) chain(4,4,184-PODX[stage]-28+OX,y,a-3); else ob[4].on=ob[5].on=ob[6].on=ob[7].on=0; } }
  else if(odd){ a=(u8)(16+(SI((u8)(mt>>2))>>3)); chain(0,5,92+OX,EYEY[stage]+by+4,a); }
  a=px-2; x=py-6; k=gscroll&1; for(i=4,b=ob+(k<<2);i;i--,b++) if(b->on&&(u8)(b->x-a)<20&&(u8)(b->y-x)<16){ hurt(); break; } }
void move(void){
  mt++;
  if(sidet) sidet--;
  if((traits&M_SIDE)&&!sidet&&bl_row>7&&!bl_ready){
    sidet=(stage==3)?20:14;
    if(mdir){ if(++bxn>=3) mdir=0; } else if(--bxn<=-3) mdir=1; redraw(); }
  if((traits&M_LUNGE)&&(lt||(mt&255)==200||(rage&&(mt&127)==100))){
    lt++;
    if(lt<30){ if((lt&7)==1){ eyefl=3; FX_CLANK; } }              /* it shudders first */
    else if(lt<56){ if(by<78) by+=3; }
    else if(lt>74){ if(by) by--; else lt=0; }
    return; }
  if((traits&M_BOB)&&(mt&3)==0){ u8 y=8+(SI((u8)(mt>>2))>>4); if(by<y) by++; else if(by>y) by--; } }
void boss_core(void){        /* eye open: one signature pattern per boss */
  u8 a,i,t=(u8)btime,y=EYEY[stage]+8+by,cx=92+OX;
  switch(stage){
    case 0: if((t&63)==0) for(a=4;a<=28;a+=6) dirshot(cx,y,a,1); if((t&63)==32) dirshot(cx,y,aim(cx+4,y),0); break;
    case 1: if((t&31)==0){ a=aim(cx+4,y); dirshot(cx,y+6,a,0); dirshot(cx,y+6,a-6,1); dirshot(cx,y+6,a+6,1); } if(t==100) spawn(CRAB,8); if(t==228) spawn(CRAB,168); break;
    case 2: if((t&15)==0) dirshot(8+(rnd()&127)+(rnd()&31),66+by,16,1); if((t&63)==40){ a=aim(cx+4,y); dirshot(cx,y,a-3,0); dirshot(cx,y,a+3,0); } if(t==10) spawn(SHARD,(rnd()&127)+16); break;
    case 3: if((t&127)==0){ i=20+(rnd()&63)+(rnd()&31); for(a=6;a<180;a+=18) if((u8)(a-i+4)>36) dirshot(a,68+by,16,0); } if((t&63)==40) dirshot(cx,y,aim(cx+4,y),1); if(t==90) spawn(MINE,(rnd()&127)+16); break;
    case 4: if((t&7)==0){ a=((u8)(btime>>1))&31; dirshot(cx,y,a,1); dirshot(cx,y,32-a,1); } if(t==10||t==138) spawn(GLIM,(rnd()&63)+40); break;
    case 5: if((t&7)==0){ a=(u8)(btime>>1); a=(a&32)?32-(a&31):(a&31); dirshot(cx,y,a,(t>>3)&1); } if((t&127)==64) dirshot(cx,y+6,aim(cx+4,y),0); if(t==10) spawn(GEAR,(rnd()&127)+16); break;
    default:
      if(!rage){ if((t&63)==0) for(a=2;a<=30;a+=4) dirshot(cx,y,a,1); if((t&63)==36){ a=aim(cx+4,y); dirshot(cx,y,a-3,0); dirshot(cx,y,a+3,0); } if(t==200) spawn(EEL,8); }
      else { if((t&7)==0){ a=(u8)btime; dirshot(cx,y,(a+(a>>1))&31,1); } if((t&31)==16) dirshot(cx,y,aim(cx+4,y),0); if((t&127)==100) spawn(rnd()&1?EEL:GEAR,(rnd()&127)+16); }
  } }
void boss_ai_(void){
  u8 a,t=(u8)btime,l,q,y=PODY[stage]+by;
  btime++;
  if(bossmode==1){ if(btime>50){ bossmode=2; btime=0; if(traits&E_FIRST){ boss_open=1; stamp(0); } } return; }
  build();
  if(bossmode==3){           /* chain of fireballs, then the hull itself goes */
    if((t&15)==0&&btime<150){ bigboom(36+OX+(rnd()&63)+(rnd()&15),by+(rnd()&31)); if((t&31)==0)FX_BIG; drop(60+(rnd()&63),50+by,1); }
    if(btime==150){ u8 i; flash=20; FX_BIG; for(i=0;i<128;i++) bmap[i]=0; redraw(); bigboom(56+OX,by+10); bigboom(100+OX,by+10); for(i=0;i<5;i++) boom(40+OX+(i<<4)+(i<<2),by+30); }
    if(btime>250) bossmode=4;
    return; }
  move(); parts();
  if(!boss_open&&!podhp[0]&&!podhp[1]){ boss_open=1; btime=0; stamp(0); hudd|=D_PROG; return; }
  if(boss_open&&(traits&E_CYCLE)&&++ecl){
    if(boss_open==1&&ecl>210){ boss_open=2; ecl=1; stamp(3); } else if(boss_open==2&&ecl>80){ boss_open=1; ecl=1; stamp(0); } }
  if(stage==4&&!boss_open&&(podhp[0]==0||podhp[1]==0)&&++regrow>420){ regrow=0; a=podhp[0]?1:0; podhp[a]=40; stamp(4+a); FX_BUY; }
  l=PODX[stage]+32+OX; q=192-PODX[stage]-32+OX;
  if(podhp[0]&&(t&63)==20){ a=aim(l,y); dirshot(l-4,y,a,0); if(stage) dirshot(l-4,y,a+5,0); if(stage>3) dirshot(l-4,y,a-5,1); }
  if(podhp[1]&&(t&63)==52){ a=aim(q,y); dirshot(q-4,y,a,0); if(stage) dirshot(q-4,y,a-5,0); if(stage>3) dirshot(q-4,y,a+5,1); }
  if(!boss_open){ if(t==150) spawn(CALL[stage],(rnd()&127)+16); }
  else if(btime>40&&boss_open==1&&!((traits&E_FIRST)&&podhp[0]&&(t&64))) boss_core();
  if(py<56+by&&(u8)(px+8-36-OX)<120) hurt();                      /* touching the hull hurts */
}
/* ---- mid-bosses: seven bodies, three ways to fight ---- */
void mid_start_(void){ mon=1; mhp=scaled(90+(stage<<5)); mx=80; my=226; mc=0; mfl=0; FX_ALARM; }
void mid_ai_(void){
  u8 a,cx,cy; mc++; cx=mx+12; cy=my+14;
  if(mon==1){ if((mc&1)&&++my==26){ mon=2; mc=0; } return; }
  if(mon>=5){ if(--my==220){ mon=0; bigtiles=1; } return; }        /* out of patience: it leaves */
  if(!mc) mon++;
  { s8 v=SI(mc>>1); v/=2; mx=80+v; if(stage%3==1){ v=SI(mc); v/=8; my=34+v; } }   /* signed variables: SDCC shifts the inline form as unsigned */
  switch(stage%3){
    case 0: if((mc&31)==0){ a=aim(cx+4,cy); dirshot(cx,cy,a,0); dirshot(cx,cy,a-4,0); dirshot(cx,cy,a+4,0); } break;
    case 1: if((mc&63)==0) for(a=0;a<64;a+=8) dirshot(cx,cy,a+(mc>>5),1); if((mc&63)==32) dirshot(cx,cy,aim(cx+4,cy),0); break;
    default: if((mc&7)==0){ a=(mc>>2)&31; dirshot(cx,cy,(mc&128)?32-a:a,(mc>>3)&1); } }
  if((u8)(px+16-mx)<44&&(u8)(py+10-my)<36) hurt(); }
