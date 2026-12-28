/* Menus, tutorial and story screens. Runs from ROM bank 3: only call fixed-bank helpers that restore the bank. */
#include "common.h"
void stat(u8 y,const char*s,u8 v){ put(3,y,s); bar(11,y,v,6,0); }
const u8 stt[4][3]={{4,5,4},{2,5,6},{6,3,4},{5,4,3}};
void showsel(void){ u8 i; for(i=0;i<4;i++){put(20,6+i*3,i==sel?"-":" ");put(22,6+i*3,i<3||unlocked?names[i]:"LOCKED");} stat(16,"SPEED",stt[sel][0]);stat(18,"POWER",stt[sel][1]);stat(20,"ARMOR",stt[sel][2]); sprite_pal(sel,sel); }
const char * const mn[6]={"ARCADE","SURVIVAL","TRAINING","TUTORIAL","MOVE LIST","LEVEL"};
const char * const lv[3]={"EASY  ","NORMAL","HARD  "};
const char * const mv[17]={"1","SHOOT OR MELEE","1 1 1","THREE HIT COMBO","2 AND PAD","DASH","2","JUMP - TWICE",
"DASH THEN 1","","  FORWARD","RAM","  SIDE","HEAVY SHOT","  BACK","DROP A MINE",0};
const char * const mw[17]={"IN THE AIR","","  1","HEAVY SHOT","  DOWN AND 1","SLAM","  2 AND PAD","AIR DASH","HOLD 1 AND 2","GUARD",
"  EARLY","REFLECT SHOTS","  THEN SIDE","SKILL","  THEN UP","SUPER - FULL FURY",0};
void page(const char*t,const char*const*p){ u8 y=5; plain(); center(2,t); while(*p){ put(1,y,p[0]);put(14,y,p[1]); p+=2;y+=2; } center(23,"BUTTON 1"); SMS_displayOn(); keysup(); while(!(SMS_getKeysStatus()&PORT_A_KEY_1))SMS_waitForVBlank(); PSGSFXPlay(sfx_sel,SFX_CHANNEL2); }
void menu(void){
	u8 i,k,o; static u8 cur=0;
again:
	gmode=6; keysup(); plain(); center(3,"KILNSTRIDERS"); put(8,19,"BEST"); num5(14,19,best); center(22,"PRESS 1"); SMS_displayOn(); o=0xff;
	for(;;){
		for(i=0;i<6;i++){ put(8,6+i*2,i==cur?"-":" "); put(10,6+i*2,mn[i]); } put(17,16,lv[level]);
		do{ SMS_waitForVBlank(); seed+=37; k=SMS_getKeysStatus(); i=k&~o; o=k; }while(!i);
		PSGSFXPlay(sfx_sel,SFX_CHANNEL2);
		if(i&PORT_A_KEY_UP)cur=cur?cur-1:5; if(i&PORT_A_KEY_DOWN)cur=cur<5?cur+1:0;
		if(i&(PORT_A_KEY_1|PORT_A_KEY_LEFT|PORT_A_KEY_RIGHT)){
			if(cur==5){level=level<2?level+1:0;continue;}
			if(!(i&PORT_A_KEY_1))continue;
			if(cur==4){page("ON THE GROUND",mv);page("AIR AND GUARD",mw);goto again;}
			mode=cur;return; } }
}
void select(void){
	u8 a=0,t=0,k,o=0xff,m,r; gmode=1; keysup(); plain(); clear_buf(); center(2,"CHOOSE YOUR MACHINE"); center(23,"UP DOWN AND BUTTON 1"); showsel(); SMS_displayOn();
	for(;;){
		if(!(t&7)){ r=a&7;m=0;if(r>4){r=8-r;m=1;} load_spr(&se,T_E,MAXE*2,F_ENEMY+sel*105+r,m); a++; }
		t++; SMS_initSprites(); draw_spr(&se,T_E,MAXE*2,84,116,0); SMS_waitForVBlank(); UNSAFE_SMS_copySpritestoSAT(); seed+=91;
		k=SMS_getKeysStatus(); 
		if(k&~o&PORT_A_KEY_UP){sel=sel?sel-1:2+unlocked;showsel();t=0;PSGSFXPlay(sfx_sel,SFX_CHANNEL2);}
		if(k&~o&PORT_A_KEY_DOWN){sel=sel<2+unlocked?sel+1:0;showsel();t=0;PSGSFXPlay(sfx_sel,SFX_CHANNEL2);}
		if(k&~o&PORT_A_KEY_1)break; o=k; }
	ptype=sel; PSGSFXPlay(sfx_big,SFX_CHANNELS2AND3); waitn(20);
}
const char * const atip[4]={"KILNS EXPLODE","MIND THE WIND","CARGO ON THE MOVE","VENTS ERUPT"};
void intro(void){ char b[8]={'S','T','A','G','E',' ','1',0}; b[6]='1'+(stage&7); gmode=2; plain(); center(6,b); center(8,anames[stage&3]); center(10,atip[stage&3]); center(13,names[ptype]); center(15,"VS"); center(17,names[etype]); put(2,21,"SKILL"); put(9,21,skn[ptype]); put(2,23,"SUPER"); put(9,23,spn[ptype]); SMS_displayOn(); waitn(130); }
u8 cont(void){ u8 n; gmode=4; plain(); center(8,"YOUR FIRE WENT OUT"); center(11,"BUTTON 1 TO RELIGHT"); SMS_displayOn(); keysup(); for(n=9;;n--){ u8 i; num(15,14,n,2); for(i=0;i<60;i++){SMS_waitForVBlank(); if(SMS_getKeysStatus()&PORT_A_KEY_1)return 1;} if(!n)return 0; } }
void result(void){ gmode=7; plain(); center(8,"THE FIRE IS SPENT"); put(9,12,"RIVALS"); num(17,12,wins,2); put(9,14,"SCORE"); num5(16,14,score); if(score>best)center(17,"NEW BEST"); SMS_displayOn(); keysup(); waitn(60); while(!(SMS_getKeysStatus()&PORT_A_KEY_1))SMS_waitForVBlank(); }
void ending(void){ gmode=5; plain(); play(M_ENDING); center(5,"THE CRUCIBLE IS QUIET"); center(9,names[ptype]); center(11,"IS THE LAST KILN BURNING"); if(!unlocked){unlocked=1;center(14,"QUERN JOINS YOU");center(16,"A FOURTH MACHINE");} else center(15,"THANK YOU FOR PLAYING"); if(score>best)best=score; save_game(); put(9,19,"SCORE");num5(16,19,score); SMS_displayOn(); keysup(); waitn(120); while(!(SMS_getKeysStatus()&PORT_A_KEY_1))SMS_waitForVBlank(); }
/* playable tutorial: each step waits until the move is actually done */
const char * const tt[13]={"WALK WITH THE PAD","TAP 1 TO SHOOT","PAD AND 2 TO DASH","DASH SIDEWAYS THEN TAP 1","DASH AT THE RIVAL THEN 1","GET CLOSE AND TAP 1 1 1","TAP 2 TO JUMP",
"JUMP THEN DOWN AND 1","HOLD 1 AND 2 TO GUARD","GUARD THEN PRESS A SIDE","GUARD THEN PRESS UP","YOU ARE READY",0};
void tutor(void){
	static u8 n,done; u8 ok=0;
	if(!tuts){tuts=1;n=0;done=0;msg(tt[0]);msgt=0;}
	if(done){ if(!--done){ if(!tt[tuts]){quit=1;return;} tuts++; n=0; msg(tt[tuts-1]); if(tuts==12)done=70; } return; }
	switch(tuts){
	case 1: if((pl.old&15)&&++n>25)ok=1; break;
	case 2: ok=pl.st==ST_FIRE; break;
	case 3: ok=pl.st==ST_DASH; break;
	case 4: ok=pl.st==ST_DASH&&pl.did&&pl.dir&&(pl.dir<3||pl.dir>5); break;
	case 5: ok=pl.st==ST_LUNGE; break;
	case 6: ok=pl.st==ST_MELEE&&pl.cmb==2; break;
	case 7: ok=pl.st==ST_JUMP; break;
	case 8: ok=pl.st==ST_SLAM; break;
	case 9: ok=pl.st==ST_GUARD&&pl.t>12; break;
	case 10: ok=pl.skcd>70; break;
	case 11: ok=pl.st==ST_SUPER; break;
	}
	if(ok){ done=34; msg("GOOD"); msgt=0; PSGSFXPlay(sfx_item,SFX_CHANNEL2); }
	else if(msgt==1){ msgt=0; msg(tt[tuts-1]); }
}
