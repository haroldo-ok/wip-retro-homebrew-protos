/* docked and pause screens: lives in ROM bank 12 */
#define EXT extern
#include "drift.h"
extern u16 gs;
void market(void){ u8 i,y=0,rep=0; mkmarket(); SMS_displayOff(); nosprites(); frame_box("MARKET"); prt(11,1,sname,0); prt(2,3,"GOODS",0); prt(15,3,"PRICE STOCK HOLD",0);
  clr(4,21); for(i=0;i<10;i++){ prt(3,4+i+(i>>1),goods[i],0); } prt(2,22,"RIGHT BUY   LEFT SELL",0); prt(2,24-1,"2 BACK",0); SMS_displayOn();
  for(;;){ u8 yy; for(i=0;i<10;i++){ yy=4+i+(i>>1); prn(16,yy,mkp[i],3,i==y); prn(23,yy,mkq[i],2,i==y); prn(28,yy,C.cargo[i],2,C.cargo[i]!=0); vword(0x7800+(((u16)yy<<5)+1)*2,i==y?(cmap['>']|0x800):0);} money(); prt(2,20,"HOLD",0); prn(7,20,cargo_n(),2,1); prt(9,20,"/",0); prn(10,20,C.hold,2,0);
    do{ wait_vb(); if(keys&(PORT_A_KEY_LEFT|PORT_A_KEY_RIGHT)) rep++; else rep=0; if(rep>18){ rep=14; okeys&=~(PORT_A_KEY_LEFT|PORT_A_KEY_RIGHT);} }while(!(keys&~okeys));
    if(HIT(PORT_A_KEY_2)) return; if(HIT(PORT_A_KEY_UP)) y=y?y-1:9; if(HIT(PORT_A_KEY_DOWN)) y=y==9?0:y+1;
    if(HIT(PORT_A_KEY_RIGHT|PORT_A_KEY_1)){ if(mkq[y]&&C.cr>=mkp[y]&&cargo_n()<C.hold){ mkq[y]--; C.cargo[y]++; C.cr-=mkp[y]; SFX(sfx_beep);} else SFX(sfx_nope); }
    if(HIT(PORT_A_KEY_LEFT)){ if(C.cargo[y]){ mkq[y]++; C.cargo[y]--; if(C.cr<65000u) C.cr+=mkp[y]; SFX(sfx_beep);} else SFX(sfx_nope); } } }

const char*const eqn[7]={"FUEL (FULL TANK)","MISSILE","CARGO BAY +15T","TWIN LASERS","SHIELD BOOSTER","AUTOPILOT","SALVAGE SCOOP"};
const u16 eqp[7]={0,40,400,900,1200,1500,500};
const u8 eqb[7]={0,0,0,E_TWIN,E_SHLD,E_AUTO,E_SCOOP};
u16 eqcost(u8 i){ return i?eqp[i]:(u16)(70-C.fuel)/2; }
u8 owned(u8 i){ if(i==0)return C.fuel==70; if(i==1)return C.mis>=4; if(i==2)return C.hold>=50; return C.eq&eqb[i]; }
void yard(void){ u8 i,y=0; SMS_displayOff(); nosprites(); frame_box("SHIPYARD"); for(i=0;i<7;i++) prt(3,5+i*2,eqn[i],0); prt(2,22,"1 BUY   2 BACK",0); SMS_displayOn();
  for(;;){ for(i=0;i<7;i++){ if(owned(i)) prt(22,5+i*2," FITTED",1); else { prt(22,5+i*2,"  ",0); prn(24,5+i*2,eqcost(i),5,0);} } curs(1,5,y,7,2); money();
    do wait_vb(); while(!(keys&~okeys));
    if(HIT(PORT_A_KEY_2)) return; if(HIT(PORT_A_KEY_UP)) y=y?y-1:6; if(HIT(PORT_A_KEY_DOWN)) y=y==6?0:y+1;
    if(HIT(PORT_A_KEY_1)){ if(owned(y)||C.cr<eqcost(y)) SFX(sfx_nope); else { C.cr-=eqcost(y); if(y==0)C.fuel=70; else if(y==1)C.mis++; else if(y==2)C.hold+=15; else C.eq|=eqb[y]; SFX(sfx_chime);} } } }

void chart(void){ u8 i,c=target,cx,cy,hx,hy,d,r,best; int dx,dy,bd,q; SMS_displayOff(); nosprites(); frame_box("STAR CHART"); g_max=20; 
  sysgen(C.sys); hx=sysx; hy=sysy; g_mark=1; g_cnt=0; g_list=lists[0]; sat_n=0;
  for(i=0;i<64;i++){ d=dist(C.sys,i); sysgen(i); dot_x=sysx; dot_y=sysy; dot_t=d<=C.fuel?32:0; dot(); if(d<=C.fuel){ dot_y++; dot(); } if(i==C.sys){ dot_x++; dot(); dot_y--; dot(); } }
  /* jump range ring */
  { static const s8 cs[17]={64,63,59,53,45,36,24,12,0,-12,-24,-36,-45,-53,-59,-63,-64}; r=C.fuel; for(i=0;i<16;i++){ u8 k; for(k=0;k<2;k++){ dx=(cs[i]*(int)r)>>6; dy=(cs[i<8?8-i:i-8]*(int)r)>>6; if(i>8)dy=-dy; if(dy<0)dy=-dy; if(k){dy=-dy;dx=-dx;} dx+=hx; dy+=hy; if(dx>8&&dx<250&&dy>20&&dy<156){ dot_x=dx; dot_y=dy; dot_t=0; dot(); } } } }
  g_ocnt=0; flush(lists[0],lists[0]); g_cnt=0; prt(2,23,"1 SET COURSE   2 BACK",0); SMS_displayOn();
  for(;;){ sysgen(c); cx=sysx; cy=sysy; d=dist(C.sys,c); sysgen(c); vfill(0x7800+(20<<6),32*3); prt(2,20,sname,1); prt(12,20,eco[syseco],0); prt(22,20,dng[sysdng],0);
    prt(2,22,"RANGE",0); prn(8,22,d,3,d>C.fuel); prt(12,22,d>C.fuel?"TOO FAR":"IN RANGE",d>C.fuel); if(c==target) prt(22,22,"COURSE",1);
    sat_n=0; spr_t=MISC; spr(cx-4,cy-9); wait_vb(); flush(lists[0],lists[0]);
    do wait_vb(); while(!(keys&~okeys));
    if(HIT(PORT_A_KEY_2)) break; if(HIT(PORT_A_KEY_1)){ if(c!=C.sys){ target=c; SFX(sfx_beep);} else SFX(sfx_nope); continue; }
    best=c; bd=30000; for(i=0;i<64;i++) if(i!=c){ sysgen(i); dx=(int)sysx-cx; dy=(int)sysy-cy; if(HIT(PORT_A_KEY_LEFT)) q=-dx; else if(HIT(PORT_A_KEY_RIGHT)) q=dx; else if(HIT(PORT_A_KEY_UP)){ q=-dy; dy=dx; } else { q=dy; dy=dx; }
      if(q>0){ dy=iabs(dy); if(dy<=q+q){ q=q+dy+dy; if(q<bd){bd=q;best=i;} } } } c=best; }
  nosprites(); }

void logs(void){ u8 r=rank(); SMS_displayOff(); nosprites(); frame_box("PILOT LOG"); sysgen(C.sys);
  prt(3,5,"STATION",0); prt(16,5,sname,1); sysgen(target); prt(3,7,"COURSE",0); prt(16,7,target==C.sys?"NOT SET":sname,1);
  prt(3,9,"RATING",0); prt(16,9,ranks[r],1); prt(3,11,"VICTORIES",0); prn(16,11,C.kills,5,1);
  prt(3,13,"RECORD",0); prt(16,13,C.legal>40?"OUTLAW":C.legal?"WATCHED":"CLEAN",1);
  prt(3,15,"FUEL",0); prn(16,15,C.fuel,2,1); prt(3,17,"MISSILES",0); prn(16,17,C.mis,2,1); prt(3,22,"2 BACK",0); money();
  if(r==7) prt(3,20,"YOU ARE A LEGEND OF THE LINE",1); SMS_displayOn(); do wait_vb(); while(!HIT(PORT_A_KEY_2|PORT_A_KEY_1)); }

u8 pausemenu(void){ u8 y=0; const char*const it[4]={"RESUME","JUMP TO COURSE","STAR CHART","ABANDON SHIP"}; u8 i; SMS_displayOff(); nosprites(); frame_box("FLIGHT PAUSED"); for(i=0;i<4;i++) prt(4,5+i*2,it[i],0); sysgen(target); prt(4,14,"COURSE",0); prt(12,14,target==C.sys?"NOT SET":sname,1);
  prt(2,17,"HOLD 2 AND PRESS",0); prt(2,19,"UP/DOWN  THROTTLE, CRUISE",0); prt(2,20,"LEFT     MISSILE",0); prt(2,21,"RIGHT    JUMP DRIVE",0); prt(2,22,"1        AUTOPILOT",0); sysgen(C.sys); SMS_displayOn();
  for(;;){ curs(2,5,y,4,2); do wait_vb(); while(!(keys&~okeys)); if(HIT(PORT_A_KEY_UP)) y=y?y-1:3; if(HIT(PORT_A_KEY_DOWN)) y=(y+1)&3; if(HIT(PORT_A_KEY_1)) break; if(HIT(PORT_A_KEY_2)){y=0;break;} }
  return y; }
