#include "common.h"
const u16 COST[5]={60,120,220,360,0};         /* power level n -> n+1 */
const u16 PRICE[3][7]={{60,80,120,150,180,240,0},{0,60,90,120,130,150,0},{0,80,110,140,130,170,220}};   /* bow, stern, pod */
const char * const IDESC[3][7]={{"FOCUSED BOLT","WIDE SPREAD","PIERCING WAVE","FAST STREAM","HEAVY BURST","PIERCING FIRE",""},{"LEAVE EMPTY","FIRES BEHIND","FIRES SIDEWAYS","REAR DIAGONALS","SLOW, STRONG","FRONT CROSS",""},{"LEAVE EMPTY","RAPID, LIGHT","AIMS AT FOES","SLOW, HEAVY","BLOCKS SHOTS","DOUBLE BOLTS","HEAVY, AIMS"}};
const char * const DIFFN[3]={"EASY  ","NORMAL","HARD  "};
const char * const SEAN[NSTAGE]={"CORAL SHELF","EMBER TRENCH","GLASS FLOES","RUST FIELDS","GLOW GARDENS","DROWNED CLOCKWORKS","THE LAST FATHOM"};
u16 cost(u16 v){             /* prices follow the difficulty, rounded to whole pearls */
  if(diff==1) v+=v>>2; else if(diff==2) v+=v>>1; return v-v%5; }
const char * const BRIEF[NSTAGE][5]={
 {"SEA 1 - CORAL SHELF","THE REEF HAS GROWN AROUND THE","FIRST ENGINE LIKE ARMOUR.","CRACK IT OPEN.","TARGET: REEF WARDEN"},
 {"SEA 2 - EMBER TRENCH","BELOW THE SHELF THE CRUST IS","SPLIT AND BURNING. THE ENGINES","DRINK THEIR HEAT FROM HERE.","TARGET: CINDER MAW"},
 {"SEA 3 - GLASS FLOES","COLD ENOUGH TO STOP A HEART.","SOMETHING STILL BURNS A LIGHT","UNDER THE ICE.","TARGET: RIME LANTERN"},
 {"SEA 4 - RUST FIELDS","EVERY SHIP OSSA EVER LOST","CAME TO REST HERE. ONE OF THEM","IS STILL HUNTING.","TARGET: THE UNDERTOW"},
 {"SEA 5 - GLOW GARDENS","NOTHING HERE WAS PLANTED.","IT IS VERY BEAUTIFUL.","DO NOT TOUCH ANYTHING.","TARGET: MOTHER BLOOM"},
 {"SEA 6 - DROWNED CLOCKWORKS","THIS MACHINE COUNTS THE TIDES.","STOP THE COUNT AND THE WAY","DOWN WILL OPEN.","TARGET: THE ESCAPEMENT"},
 {"SEA 7 - THE LAST FATHOM","BENEATH THE CLOCK, IN DARKNESS","THE FIRST ENGINE IS BEATING.","THIS IS WHERE IT ENDS.","TARGET: THE STILLHEART"}};
/* ---- battery save + password: the whole run packed into 15 five-bit symbols ---- */
typedef struct { u8 *p; u8 bits,lo,hi; } Fld;
u8 pearl5;
const Fld FLD[20]={{&stage,3,0,6},{&visited,7,0,127},{&diff,2,0,2},{&loop,2,0,3},{&bow,3,0,5},{&bowlv,3,1,5},{&stern,3,0,5},{&sternlv,3,0,5},
 {podt,3,0,6},{podt+1,3,0,6},{&shieldmax,4,3,10},{&hull,4,1,12},{&hullmax,4,6,12},{&rec,2,0,3},{&fins,2,0,2},{&magnet,2,0,3},{&gen,3,1,5},{&pulses,3,0,5},{&secrets,2,0,3},{&pearl5,8,0,255}};
u8 sym[15];
const char ABC[33]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
void bitput(u8 *n,u8 v,u8 b){ while(b--){ if(v&1) sym[*n/5]|=1<<(*n%5); v>>=1; (*n)++; } }
u8 bitget(u8 *n,u8 b){ u8 v=0,i; for(i=0;i<b;i++){ if(sym[*n/5]&(1<<(*n%5))) v|=1<<i; (*n)++; } return v; }
u8 check(void){ u8 i,c=0x5B; for(i=0;i<13;i++) c=(u8)((c<<1)|(c>>7))^(u8)(sym[i]*11+i); return c^(u8)((sym[13]&3)*29); }
void mask(u8 c){ u8 i; for(i=0;i<13;i++) sym[i]^=(u8)(c+i*7)&31; }
void encode(void){ u8 i,n=0,c; u16 p=pearls/10; pearl5=(p>255)?255:p; for(i=0;i<15;i++)sym[i]=0;
  for(i=0;i<20;i++) bitput(&n,*FLD[i].p,FLD[i].bits); c=check(); n=67; bitput(&n,c,8); mask(c); }
u8 fv[20];
u8 decode(void){             /* 1 = good; nothing is changed unless every field is in range */
  u8 i,n=67,c,v; u8 *p; c=bitget(&n,8); mask(c); if(check()!=c) return 0;
  n=0; for(i=0;i<20;i++){ v=bitget(&n,FLD[i].bits); if(v<FLD[i].lo||v>FLD[i].hi) return 0; fv[i]=v; }
  for(i=0;i<20;i++){ p=FLD[i].p; v=fv[i]; *p=v; }
  if(hull>hullmax) hull=hullmax; pearls=(u16)pearl5*10; score=0; kills=0; return 1; }
#define SV ((volatile u8*)0x8000)      /* volatile: accesses must stay between SRAM enable and disable */
u8 hasrun;
u8 svsum(void){ u8 i,c=0x37; for(i=0;i<27;i++) c=(u8)((c<<1)|(c>>7))+SV[i]; return c; }
void save_write(u8 run){ u8 i;
  if(run) encode(); SMS_enableSRAM();
  SV[0]='B'; SV[1]='W'; SV[2]=unlocked; SV[3]=hiscore; SV[4]=hiscore>>8; SV[5]=diff;
  if(run){ hasrun=1; for(i=0;i<15;i++) SV[7+i]=sym[i]; SV[22]=score; SV[23]=score>>8; SV[24]=kills; SV[25]=kills>>8; }
  SV[6]=hasrun; SV[26]=0; SV[27]=svsum(); SMS_disableSRAM(); }
void save_run(void){ if(!rush) save_write(1); }
void save_load(void){        /* power-on: high score, unlocks, difficulty */
  hiscore=500; diff=1; unlocked=0; hasrun=0; SMS_enableSRAM();
  if(SV[0]=='B'&&SV[1]=='W'&&SV[27]==svsum()){ unlocked=SV[2]; hiscore=SV[3]|((u16)SV[4]<<8); diff=SV[5]; hasrun=SV[6]; if(diff>2)diff=1; }
  SMS_disableSRAM(); }
u8 resume(void){ u8 i; u16 a,b; SMS_enableSRAM(); for(i=0;i<15;i++) sym[i]=SV[7+i]; a=SV[22]|((u16)SV[23]<<8); b=SV[24]|((u16)SV[25]<<8); SMS_disableSRAM();
  if(!decode()) return 0; score=a; kills=b; return 1; }
void showpass(u8 y){ u8 i; encode(); text(2,y,"PASSWORD "); for(i=0;i<15;i++){ if(i==5||i==10) SMS_setTile(' '); SMS_setTile(ABC[sym[i]]); } }
void new_run(void){ stage=0; score=0; kills=0; loop=0; visited=0; secrets=0; pearls=(diff==0)?240:(diff==1)?180:160;
  hull=hullmax=6; shieldmax=3; pulses=2; rec=fins=magnet=0; gen=1; bow=0; bowlv=1; stern=0; sternlv=0; podt[0]=podt[1]=0; }
void line28(u8 y){ u8 i; at(2,y); for(i=0;i<28;i++) SMS_setTile(7); }
u8 password(void){           /* 8x4 letter grid; returns 1 when a run was loaded */
  u8 n=0,c=0,i,x,y; 
  off(); cls(0); common_load(); stage_pal(); state=ST_PASS;
  text(2,2,"PASSWORD"); text(16,2,"1 PUT   2 BACK"); line28(3);
  for(i=0;i<32;i++){ at(5+((i&7)<<1)+(i&7),10+((i>>3)<<1)); SMS_setTile(ABC[i]); }
  ns=0; sat(); on();
  for(;;){
    sync(); audio(); keys=SMS_getKeysStatus(); kp=SMS_getKeysPressed();
    x=4+((c&7)<<1)+(c&7); y=10+((c>>3)<<1);
    if(kp&0x0F){ SMS_setTileatXY(x,y,0); if(kp&PORT_A_KEY_LEFT) c=(c&0x18)|((c-1)&7); if(kp&PORT_A_KEY_RIGHT) c=(c&0x18)|((c+1)&7); if(kp&PORT_A_KEY_UP) c=(c-8)&31; if(kp&PORT_A_KEY_DOWN) c=(c+8)&31;
      x=4+((c&7)<<1)+(c&7); y=10+((c>>3)<<1); }
    SMS_setTileatXY(x,y,9);
    if(kp&PORT_A_KEY_2){ if(!n) return 0; n--; }
    if((kp&PORT_A_KEY_1)&&n<15) sym[n++]=c;
    at(7,6); for(i=0;i<15;i++){ if(i==5||i==10) SMS_setTile(' '); SMS_setTile(i<n?ABC[sym[i]]:'-'); }
    if(n==15){ if(decode()){ FX_BUY; for(i=0;i<20;i++){ sync(); audio(); } return 1; } FX_NO; text(7,20,"NOT A TRUE CHART"); n=0; } } }
const char * const MEN[6]={"","NEW GAME","CONTINUE","BOSS RUSH","DIFFICULTY","PASSWORD"};
u8 title_(void){
  u8 i,x,y,cur,ni,it[5]; const u8 *p; u16 c;
  off(); stage=0; bossmode=0; bl_row=255; common_load();
  SMS_mapROMBank(B_COMMON); SMS_loadTiles((void*)A_LOGO,96,LOGO_SZ);
  bossmode=1; phase(0); stage_pal();
  SMS_setNextTileatXY(0,0);
  for(y=0;y<28;y++) for(x=0;x<32;x++) SMS_setTile(16+((x&3)<<2)+(y&3));
  SMS_mapROMBank(B_COMMON); p=(const u8*)A_LOGOMAP;
  for(y=0;y<5;y++) for(x=0;x<32;x++){ i=*p++; if(i) SMS_setTileatXY(x,y+3,i); }
  SMS_VRAMmemsetW(XYtoADDR(0,12),0,1024);
  { u8 k=0; cur=0; if(hasrun) it[k++]=2; it[k++]=1; it[k++]=5; it[k++]=4; if(unlocked&1) it[k++]=3; ni=k; }
  for(i=0;i<ni;i++) text(9,13+(i<<1),MEN[it[i]]); text(21,13+((ni-1-((unlocked&1)?1:0))<<1),DIFFN[diff]); SMS_setTileatXY(7,13,9);
  text(8,1,"HI SCORE "); at(17,1); num(hiscore,1);
  text(0,23,"SOME ART: DANIEL COOK, CC-BY 3.0");
  ns=0; sat(); state=ST_TITLE; gscroll=0; music(MUS_TITLE_B,MUS_TITLE_A); on(); c=0;
  for(;;){
    keys=SMS_getKeysStatus(); kp=SMS_getKeysPressed(); rng2+=c+keys; c++;
    gscroll++; tick++; ns=0;
    x=116+(SIN64[(u8)(c>>2)&63]>>1); y=72+(SIN64[(u8)(c>>1)&63]>>4);
    PUT(x,y,SP_MANTA); PUT(x+8,y,SP_MANTA+2); PUT(x+16,y,SP_MANTA+4);
    put16(56+(SIN64[(u8)(c>>1)&63]>>3),66,espr[JELLY]+((c&8)?4:0)); put16(190+(SIN64[(u8)(c)&63]>>3),68,espr[LANT]+((c&8)?4:0));
    sync(); sat(); if(gscroll&1) phase((u8)((gscroll+1)>>1)&63);
    audio(); 
    if(kp&0x0F) c=11;
    if(kp&(PORT_A_KEY_UP|PORT_A_KEY_DOWN)){ SMS_setTileatXY(7,13+(cur<<1),0); if(kp&PORT_A_KEY_UP) cur=cur?cur-1:ni-1; else cur=(cur+1==ni)?0:cur+1; SMS_setTileatXY(7,13+(cur<<1),9); }
    if(it[cur]==4&&(kp&(PORT_A_KEY_LEFT|PORT_A_KEY_RIGHT|PORT_A_KEY_1))){ diff=(kp&PORT_A_KEY_LEFT)?(diff?diff-1:2):(diff==2?0:diff+1); text(21,13+(cur<<1),DIFFN[diff]); save_write(0); }
    else if((kp&PORT_A_KEY_1)&&c>10){ i=it[cur];
      if(i==2){ if(resume()) return 2; FX_NO; }
      else if(i==5) return password()?2:9;
      else return i; }
    if(c>1300) return 0; }   /* idle: play the intro */
}

u8 title(void){ u8 r; do r=title_(); while(r==9); return r; }
void brief(void){ u8 i;
  off(); cls(0); common_load(); stage_pal(); state=ST_BRIEF; save_run();
  text(2,4,BRIEF[stage][0]); at(2,5); for(i=0;i<28;i++) SMS_setTile(7);
  for(i=1;i<4;i++) text(1,6+(i<<1),BRIEF[stage][i]); text(2,16,BRIEF[stage][4]);
  text(2,19,"1 FIRE   2 PULSE"); showpass(22); ns=0; sat(); on(); waitkey(420); }
/* ---- the chart: which sea next? Seas 2/3 and 4/5 are pairs; one of each is enough ---- */
const u8 TIER[NSTAGE]={0,1,1,2,2,3,4};
void dig(u8 v){ v+='0'; SMS_setTile(v); }      /* kept out of line: SDCC emits a bad opcode for this inline */
void chart(void){
  u8 i,n=0,c=0,op[4],t=TIER[stage];
  for(i=0;i<NSTAGE;i++) if(!(visited&(1<<i))&&(TIER[i]==t||TIER[i]==t+1)) op[n++]=i;
  if(n==1){ stage=op[0]; return; }
  off(); cls(0); common_load(); stage_pal(); state=ST_CHART;
  text(2,2,"SEA CHART"); text(22,2,"1 SELECT"); line28(3);
  text(2,5,"THE WAY DOWN SPLITS HERE.");
  for(i=0;i<n;i++){ text(5,9+(i<<1),"SEA "); t=op[i]; dig(t+1); text(12,9+(i<<1),SEAN[t]); }
  t=TIER[stage];
  if(TIER[op[0]]==t){ text(2,17,"A SIDE TRIP MEANS MORE PEARLS."); text(2,19,"DIVING STRAIGHT ON: 5000 PTS."); }
  SMS_setTileatXY(3,9,9); ns=0; sat(); music(MUS_SHOP_B,MUS_SHOP_A); on();
  for(;;){ sync(); audio(); keys=SMS_getKeysStatus(); kp=SMS_getKeysPressed();
    if(kp&(PORT_A_KEY_UP|PORT_A_KEY_DOWN)){ SMS_setTileatXY(3,9+(c<<1),0); if(kp&PORT_A_KEY_UP) c=c?c-1:n-1; else c=(c+1==n)?0:c+1; SMS_setTileatXY(3,9+(c<<1),9); }
    if(kp&PORT_A_KEY_1) break; }
  if(TIER[op[0]]==t&&TIER[op[c]]>t){ score+=500; visited|=1<<op[0]; }
  stage=op[c]; }
/* ---- dock: pick a slot, then fit one item in it. The old item is traded in at full value. ---- */
u8 *const SLOTV[4]={&bow,&stern,podt,podt+1};
const char * const SLOTN[8]={"BOW GUN","STERN GUN","LEFT POD","RIGHT POD","SYSTEMS","REPAIR","PULSE","LAUNCH"};
#define SKIND(s) ((s)>2?2:(s))
u16 invested(u8 s,u8 lv){ u16 v=cost(PRICE[SKIND(s)][*SLOTV[s]]); while(lv>1){ lv--; v+=cost(COST[lv-1]); } return v; }
u8 slotlv(u8 s){ return (s==0)?bowlv:(s==1)?sternlv:0; }
void setlv(u8 s,u8 l){ if(s==0) bowlv=l; else if(s==1) sternlv=l; }
void dock_ship(void){        /* the ship as currently fitted */
  ns=0; PUT(204,164,SP_MANTA); PUT(212,164,SP_MANTA+2); PUT(220,164,SP_MANTA+4);
  if(podt[0]) PUT(195,168,PODSPR[podt[0]]); if(podt[1]) PUT(229,168,PODSPR[podt[1]]); }
void dock_foot(void){ text(2,23,"PEARLS"); num(pearls,0); }
u8 s_right;
void head(const char *t,const char *h){ u8 i; off(); cls(0); text(2,2,t); text(s_right,2,h); at(2,3); for(i=0;i<28;i++) SMS_setTile(7); }
void fit_line(u8 s){ u8 y=5+(s<<1),l=slotlv(s); text(14,y,INAME[SKIND(s)][*SLOTV[s]]);
  if(l){ text(22,y,"LV"); SMS_setTile('0'+l); } }
u16 price(u8 i){
  if(i==5) return hull>=hullmax?0:cost(40);
  return pulses>=5?0:cost(50); }
void dig2(u8 v){ u8 t=' '; if(v>9){ t='1'; v-=10; } SMS_setTile(t); SMS_setTile('0'+v); }
void supplies(void){ u8 i;
  text(14,13,"SHIP UPGRADES"); at(14,15); dig2(hull); text(16,15," OF "); dig2(hullmax); at(14,17); SMS_setTile('0'+pulses); text(15,17," OF 5");
  for(i=5;i<7;i++){ at(26,5+(i<<1)); if(price(i)) num(price(i),0); else text(26,5+(i<<1)," FULL"); } dock_foot(); }
/* what the guns ask for against what the generator gives */
void draw_line(void){ u8 d=DRAW[bowlv]+DRAWS[stern?sternlv:0]+DRAWP[podt[0]]+DRAWP[podt[1]];
  text(2,21,d>GENP[gen]?"DRAW!":"DRAW "); num(d,0); text(13,21,"GEN"); num(GENP[gen],0); }
void dock_main(void){ u8 i;
  s_right=22; head("TIDEHOLD DOCK","1 SELECT"); for(i=0;i<8;i++) text(3,5+(i<<1),SLOTN[i]);
  for(i=0;i<4;i++) fit_line(i); supplies(); draw_line(); dock_ship(); sat(); on(); }
/* systems: permanent single-track upgrades */
const char * const SYSN[6]={"GENERATOR","SHIELD CELLS","HULL PLATES","RECHARGE","FINS","PEARL MAGNET"};
const u8 SYSM[6]={4,7,3,3,2,3};
const u8 SYSB[6]={90,90,110,120,140,60}, SYSI[6]={60,20,50,60,80,40};       /* price = base + step * level */
u8 syslv(u8 i){ return i==0?gen-1:i==1?shieldmax-3:i==2?(hullmax-6)>>1:i==3?rec:i==4?fins:magnet; }
u16 sysprice(u8 i){ u8 l=syslv(i); u16 v=SYSB[i]; if(l>=SYSM[i]) return 0; while(l--) v+=SYSI[i]; return cost(v); }
void sys_draw(void){ u8 i,j,y,l;
  for(i=0;i<6;i++){ y=5+(i<<1); l=syslv(i); at(16,y); for(j=0;j<7;j++) SMS_setTile(j<l?1:j<SYSM[i]?2:0);
    at(26,y); if(sysprice(i)) num(sysprice(i),0); else text(26,y,"  MAX"); }
  dock_foot(); }
void sys_menu(void){ u8 cur=0,i; u16 c;
  s_right=16; head("SYSTEMS","1 BUY   2 BACK"); for(i=0;i<6;i++) text(3,5+(i<<1),SYSN[i]);
  text(2,18,"FITTED FOR GOOD, NO TRADE-IN"); sys_draw(); dock_ship(); sat(); SMS_setTileatXY(1,5,9); on(); dslot=9;
  for(;;){
    sync(); audio(); keys=SMS_getKeysStatus(); kp=SMS_getKeysPressed();
    if(kp&(PORT_A_KEY_UP|PORT_A_KEY_DOWN)){ SMS_setTileatXY(1,5+(cur<<1),0);
      if(kp&PORT_A_KEY_UP) cur=cur?cur-1:5; else cur=(cur==5)?0:cur+1; SMS_setTileatXY(1,5+(cur<<1),9); }
    if(kp&PORT_A_KEY_2) break;
    if(kp&PORT_A_KEY_1){ c=sysprice(cur);
      if(!c||c>pearls) FX_NO; else { pearls-=c; FX_BUY;
        switch(cur){ case 0: gen++; break; case 1: shieldmax++; break; case 2: hullmax+=2; hull+=2; break; case 3: rec++; break; case 4: fins++; break; default: magnet++; } }
      sync(); audio(); sys_draw(); } }
  dslot=0; }
u8 rows(u8 s){ return s==0?5+(secrets&1):s==1?6:6+(secrets>>1); }
void slot_draw(u8 s){ u8 i,k=SKIND(s),y,l=slotlv(s);
  for(i=0;i<rows(s);i++){ y=5+(i<<1); if(i==*SLOTV[s]) text(26,y,"  FIT"); else { at(26,y); if(PRICE[k][i]) num(cost(PRICE[k][i]),0); else text(26,y," SELL"); } }
  if(k<2){ y=5+(rows(s)<<1); if(l){ text(11,y,"LEVEL "); SMS_setTile('0'+l); at(26,y); if(l<5) num(cost(COST[l-1]),0); else text(26,y,"  MAX"); } else { text(11,y,"       "); text(26,y,"     "); } }
  text(2,19,"TRADE-IN VALUE"); num(invested(s,l),0); dock_foot(); }
void slot_menu(u8 s){
  u8 cur=*SLOTV[s],n=rows(s),k=SKIND(s),i,l; u16 c,t;
  s_right=16; head(SLOTN[s],"1 FIT   2 BACK");
  for(i=0;i<n;i++){ text(3,5+(i<<1),i||k==0?INAME[k][i]:"NONE"); text(11,5+(i<<1),IDESC[k][i]); }
  if(k<2){ text(3,5+(n<<1),"POWER"); n++; }
  slot_draw(s); dock_ship(); sat(); SMS_setTileatXY(1,5+(cur<<1),9); on(); dslot=s+1;
  for(;;){
    sync(); sat(); audio(); keys=SMS_getKeysStatus(); kp=SMS_getKeysPressed();
    if(kp&(PORT_A_KEY_UP|PORT_A_KEY_DOWN)){
      SMS_setTileatXY(1,5+(cur<<1),0);
      if(kp&PORT_A_KEY_UP) cur=cur?cur-1:n-1; else cur=(cur+1==n)?0:cur+1;
      SMS_setTileatXY(1,5+(cur<<1),9); }
    if(kp&PORT_A_KEY_2) break;
    if(kp&PORT_A_KEY_1){
      l=slotlv(s);
      if(cur==rows(s)){       /* power up the fitted gun */
        if(!l||l>4||cost(COST[l-1])>pearls) FX_NO; else { pearls-=cost(COST[l-1]); setlv(s,l+1); FX_BUY; } }
      else if(cur==*SLOTV[s]) FX_NO;
      else { c=cost(PRICE[k][cur]); t=pearls+invested(s,l);
        if(c>t) FX_NO; else { pearls=t-c; *SLOTV[s]=cur; setlv(s,(k==0||cur)?1:0); FX_BUY; } }
      sync(); audio(); dock_ship(); slot_draw(s); } }
  dslot=0; }
void dock(void){ u8 cur=0; u16 c;
  off(); common_load(); stage_pal(); state=ST_DOCK; dslot=0; save_run(); music(MUS_SHOP_B,MUS_SHOP_A);
  dock_main(); SMS_setTileatXY(1,5,9);
  for(;;){
    sync(); audio(); keys=SMS_getKeysStatus(); kp=SMS_getKeysPressed();
    if(kp&(PORT_A_KEY_UP|PORT_A_KEY_DOWN)){
      SMS_setTileatXY(1,5+(cur<<1),0);
      if(kp&PORT_A_KEY_UP) cur=(cur-1)&7; else cur=(cur+1)&7;
      SMS_setTileatXY(1,5+(cur<<1),9); }
    if(kp&PORT_A_KEY_1){
      if(cur==7) break;
      if(cur<5){ if(cur==4) sys_menu(); else slot_menu(cur); dock_main(); SMS_setTileatXY(1,5+(cur<<1),9); continue; }
      c=price(cur);
      if(!c||c>pearls) FX_NO;
      else { pearls-=c; FX_BUY; if(cur==5) hull++; else pulses++; }
      sync(); audio(); supplies(); } }
}
u8 scene(u8 n){              /* one picture + typed text; returns 1 when the player skips the rest */
  const u8 *d; u8 glow,dim,i,l=0,c=0,skip=0,done=0; u16 t=0; char ch;
  off(); common_load(); cls(0); state=ST_SCENE;
  SMS_mapROMBank(B_SCENE+n);
  SMS_loadTiles((void*)0x8000,96,5120); SMS_loadTiles((void*)(0x8000+5120),274,5440);
  d=(const u8*)(0x8000+11264); SMS_VRAMmemcpy(0x3800+64,d,896);
  SMS_loadBGPaletteHalfBrightness(d+896); glow=d[896+14]; dim=d[896+16];
  ns=0; sat(); on();
  for(i=0;i<14;i++){ sync(); audio(); }
  SMS_mapROMBank(B_SCENE+n); SMS_loadBGPalette(d+896);
  for(;;){
    keys=SMS_getKeysStatus(); kp=SMS_getKeysPressed(); t++; tick++; ns=0;
    if(n==0||n==6){ i=(u8)(t>>2); if(i<200){ PUT(240-i,(n?84:20)+(i>>3),SP_MANTAL); PUT(248-i,(n?84:20)+(i>>3),SP_MANTAL+2); } }
    sync(); sat();
    if((t&15)==0) SMS_setBGPaletteColor(14,(t&16)?dim:glow);
    if(!done&&(t&1)){
      SMS_mapROMBank(B_SCENE+n); ch=d[913+(u16)l*31+c];
      if(!ch){ c=0; if(++l==4) done=1; }
      else { SMS_setTileatXY(1+c,16+(l<<1),ch); c++; } }
    audio();
    if(kp&PORT_A_KEY_2){ skip=1; break; }
    if((kp&PORT_A_KEY_1)&&t>10){ if(done) break; 
      SMS_mapROMBank(B_SCENE+n); while(l<4){ SMS_waitForVBlank(); while((ch=d[913+(u16)l*31+c])){ SMS_setTileatXY(1+c,16+(l<<1),ch); c++; } c=0; l++; } done=1; }
    if(t>560) break; }
  SMS_mapROMBank(B_SCENE+n); SMS_loadBGPaletteHalfBrightness(d+896); for(i=0;i<8;i++){ sync(); audio(); }
  return skip; }
void intro(void){ u8 i; stage=0; bossmode=0; music(MUS_INTRO_B,MUS_INTRO_A); for(i=0;i<4;i++) if(scene(i)) break; }
const char * const CRED[]={"BRINEWING","","","THE PILOT","","ONE MANTA, SEVEN SEAS","","","THE ENGINES","","REEF WARDEN","","CINDER MAW","","RIME LANTERN","","THE UNDERTOW","","MOTHER BLOOM","","THE ESCAPEMENT","","THE STILLHEART","","",
 "DESIGN, CODE, ART AND MUSIC","","MADE FOR THIS CARTRIDGE","","BY CLAUDE","","","EXPLOSION AND PEARL ART","","ADAPTED FROM WORK BY","","DANIEL COOK, LOSTGARDEN.COM","","LICENSED CC-BY 3.0","","","TOOLS","","DEVKITSMS BY SVERX","","","FOR EVERYONE WHO STILL","","PLAYS THE OLD MACHINES"};
#define NCRED (sizeof(CRED)/sizeof(CRED[0]))
void credits(void){          /* text scrolls up over a drifting star field */
  u16 t=0; u8 row,i,y=0; const char *p; static u8 sx_[24],sy_[24];
  off(); common_load(); stage_pal(); cls(0); state=ST_CREDITS;
  SMS_setBGPaletteColor(1,0); for(i=0;i<24;i++){ sx_[i]=rnd(); sy_[i]=rnd()%188; }
  ns=0; sat(); on();
  while(t<(NCRED+25)*16){
    keys=SMS_getKeysStatus(); kp=SMS_getKeysPressed(); t++; ns=0;
    for(i=0;i<24;i++){ if((i&3)==0||((t&3)==0&&(i&1))||(t&7)==0){ if(sy_[i]) sy_[i]--; else sy_[i]=187; } PUT(sx_[i],sy_[i],SP_STAR); }
    sync(); sat();
    if((t&1)==0){ y++; if(y==224)y=0; SMS_setBGScrollY(y);
      if((y&7)==0){          /* fresh row just below the visible area */
        row=(y>>3)+24; if(row>=28)row-=28; SMS_VRAMmemsetW(XYtoADDR(0,row),0,64);
        i=(u8)((t>>4)-1); if(i<NCRED){ u8 n=0; p=CRED[i]; while(p[n])n++; text((32-n)>>1,row,p); } } }
    audio(); if((kp&PORT_A_KEY_2)&&t>60) break; } }
void ending(void){ u8 i;
  if(score>hiscore) hiscore=score; unlocked|=1; music(MUS_END_B,MUS_END_A);
  for(i=4;i<7;i++) if(scene(i)) break;
  credits();
  off(); cls(0); common_load(); stage_pal(); state=ST_END;
  if(loop<3) loop++; stage=0; visited=0; save_run();
  text(12,5,"THE END"); text(3,7,"THE SEA GOES STILL AT LAST");
  text(6,10,"SCORE"); at(20,10); num(score,1); text(6,12,"FOES SUNK"); at(20,12); num(kills,0); text(6,14,"PEARLS LEFT"); at(20,14); num(pearls,0);
  text(3,17,"BOSS RUSH IS NOW ON THE TITLE"); text(3,20,"1  DIVE AGAIN, HARDER"); text(3,22,"2  REST"); ns=0; PUT(116,20,SP_MANTA); PUT(124,20,SP_MANTA+2); PUT(132,20,SP_MANTA+4); sat(); on(); waitkey(0); }
void rush_end(void){ u8 m=0; u16 t=rushsec;
  off(); cls(0); common_load(); stage_pal(); state=ST_END; if(score>hiscore) hiscore=score; save_write(0);
  text(6,6,"ALL SEVEN ENGINES DOWN"); while(t>=60){ t-=60; m++; }
  text(8,11,"TIME"); at(17,11); SMS_setTile('0'+m/10); SMS_setTile('0'+m%10); SMS_setTile(':'); SMS_setTile('0'+(u8)t/10); SMS_setTile('0'+(u8)t%10);
  text(8,13,"SCORE"); at(16,13); num(score,1); text(8,20,"PRESS 1 OR 2"); ns=0; sat(); music(MUS_END_B,MUS_END_A); on(); waitkey(0); }
void over(void){
  off(); cls(0); common_load(); stage_pal(); state=ST_OVER;
  if(score>hiscore) hiscore=score; save_write(0);
  text(11,5,"LOST AT SEA"); if(rush) text(6,12,"THE RUSH ENDS HERE"); else { text(6,12,"1  TRY THIS SEA AGAIN"); text(6,14,"2  BACK TO TITLE"); { u8 h=hull; hull=hullmax; showpass(21); hull=h; }; }
  text(8,17,"SCORE"); at(15,17); num(score,1);
  ns=0; sat(); music(MUS_OVER_B,MUS_OVER_A); on(); waitkey(0); }
