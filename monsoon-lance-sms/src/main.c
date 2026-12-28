/* MONSOON LANCE - an original rotorcraft shooter for the Sega Master System */
#include "SMSlib.h"
#include "PSGlib.h"
#include "../gen/data.h"
typedef unsigned char u8; typedef signed char s8; typedef unsigned int u16;
__sfr __at 0x7E VCNT;
__sfr __at 0xBF VCTL;

/* own sprite table: faster than SMSlib's, and avoids an SDCC register bug around it */
u8 satn; u8 saty[65]; u8 satx[130];
static void adds(u8 x,u8 y,u8 t){
	u8 n=satn;u8*p;
	if(n>=64)return;
	saty[n]=y-1;p=satx+(u8)(n<<1);*p++=x;*p=t;satn=n+1;
}
static void sat_up(void) __naked {      /* vblank only */
__asm
	ld hl,#_saty
	ld bc,#0x40BE
	xor a,a
	di
	out (#0xBF),a
	ld a,#0x7F
	out (#0xBF),a
	ei
	.rept 64
	outi
	.endm
	ld hl,#_satx
	ld a,#0x80
	di
	out (#0xBF),a
	ld a,#0x7F
	out (#0xBF),a
	ei
	.rept 128
	outi
	.endm
	ret
__endasm;
}
u8 bk_x,bk_y,bk_t,bk_w,bk_h;
static void blk(void) __naked {         /* bk_w x bk_h block of 8x16 sprites, fully on screen */
__asm
	ld a,(_bk_h)
	ld b,a
	ld a,(_bk_w)
	ld c,a
	xor a,a
00001$:
	add a,c
	djnz 00001$
	ld c,a
	ld a,(_satn)
	ld e,a
	add a,c
	cp a,#65
	ret nc
	ld (_satn),a
	ld d,#0
	ld hl,#_saty
	add hl,de
	push hl
	sla e
	ld hl,#_satx
	add hl,de
	ex de,hl
	pop hl
	ld a,(_bk_h)
	ld c,a
	ld a,(_bk_y)
	dec a
	push af
00002$:
	ld a,(_bk_w)
	ld b,a
	pop af
	push bc
	push af
00003$:
	ld (hl),a
	inc hl
	djnz 00003$
	pop af
	add a,#16
	pop bc
	push af
	push hl
	ld hl,(_bk_x)
	ld a,(_bk_w)
	ld b,a
	ld a,(_bk_t)
	ld h,a
00004$:
	ld a,l
	ld (de),a
	inc de
	add a,#8
	ld l,a
	ld a,h
	ld (de),a
	inc de
	add a,#2
	ld h,a
	djnz 00004$
	ld a,h
	ld (_bk_t),a
	pop hl
	dec c
	jr nz,00002$
	pop af
	ret
__endasm;
}
/* (v * s) >> 7, v signed 8 bit, s unsigned 8 bit: a=v, l=s -> de */
static int proj(s8 v,u8 s) __naked __sdcccall(1) {
	v;s;
__asm
	ld c,a
	or a,a
	jp p,00001$
	neg
00001$:
	ld h,a
	ld e,l
	ld d,#0
	ld l,d
	.rept 8
	add hl,hl
	jr nc,.+3
	add hl,de
	.endm
	add hl,hl
	ld a,#0
	adc a,a
	ld e,h
	ld d,a
	bit 7,c
	ret z
	xor a,a
	sub a,e
	ld e,a
	sbc a,a
	sub a,d
	ld d,a
	ret
__endasm;
}
/* sprite tiles */
#define T_DIG 0
#define T_LIFE 20
#define T_PIP 22
#define T_SHOT 24
#define T_EBIG 26
#define T_ESML 28
#define T_MISL 30
#define T_BOOM 32
#define T_PLAY 48
#define T_BOMB 64
#define T_EB2 66
#define T_WARN 68
#define T_ARROW 70
#define T_SET 72
#define S_DRONE (T_SET)
#define S_DART (T_SET+8)
#define S_SKIFF (T_SET+12)
#define S_TUR (T_SET+20)
#define S_WRECK (T_SET+28)
#define S_CORE (T_SET+32)
#define S_POD (T_SET+44)
#define S_SHAD (T_SET+48)
#define S_POW (T_SET+52)
#define S_BOMBER (T_SET+56)
#define S_BIG (T_SET+72)
#define S_DEB (T_SET+88)
#define S_GUNPIP (T_SET+90)
#define C_BIG (T_SET+68)
#define C_TANK (T_SET+84)
#define C_GUN (T_SET+90)
#define PF_TOP 0
#define PF_TR 12
#define PF_CH 36

enum{PH_TOP1,PH_T1,PH_CHASE,PH_T2,PH_TOP2,PH_BOSS,PH_CLEAR,PH_OVER};
enum{E_NONE,E_DRONE,E_DART,E_SKIFF,E_TURRET,E_CORE,E_POD,E_BOMBER,E_TANK,E_GUN,E_ENG,E_ECORE};
#define NE 12
#define NE3 8       /* entities used in the chase view */
#define NS 5
#define NST 8
#define NB 8
#define NBT 12
#define NX 6
#define ND 4
#define NLV 4
typedef struct{u8 t,hp,tm,k,fl;int x,y,z;u8 bx,by,bz,id;}Ent;
typedef struct{u8 on;int x,y,z,vx,vy,vz;}Bul;
typedef struct{u16 y,x;int vy,vx;}Ebt;           /* overhead enemy shots, 8.8 fixed point; y<256 = free */
typedef struct{u8 y,x;s8 v;u8 pad;}Shp;          /* overhead player shots; y=0 = free */
typedef struct{u8 x,w,y,h,i;}Tgt;
Ent en[NE]; Bul eb[NB]; Bul sh[NS]; Ebt ebt[NBT]; Shp shp[NST]; Tgt tg[NE]; u8 tn,hn,hitq[8];
u8 ebtile,pbx,pby,phit;
u8 xt[NX]; int xx[NX],xy[NX]; u8 xb[NX];
u8 dl[ND],ddx[ND],ddy[ND]; s8 dvx[ND],dvy[ND];
int px,py; u8 lives,shield,inv,fire_cd,mis_cd,dead_t,gun,gear,h2,gear_cd; s8 lean;
u8 mis_on; int mx,my,mz; u8 mis_tg;
u8 bom_t,bom_x,bom_y;
u16 score; u8 dig[5]; u8 phase,level,frm,god,rnd,cont,dif,pal,palc;
u16 ptimer,kills,nhit; u8 warn,flash;
u8 bossn; u16 bt; int box,boy; u8 boss_go;
u8 ak[64]; u16 sh_last;
/* ---- stream decoder ---- */
volatile u8 vs,flipreq;u8 sbank,up_n; const u8*sptr; u8 ubuf[450]; const u8*up_ptr;
const u8*nt_ptr; u16 nt_addr; u8 nt_left; u8 vflip,table; u16 steps; volatile u16 shown; u16 slowmax,fcount;
u8 pf_want,pf_cur; const u8*sl_src; u8 sl_dst,sl_n;
u8 scrx,scry; const u8*sp; u8 spb;

u8 up_k;
static void up1(void) __naked {       /* uploads up_k tiles */
__asm
00003$:
	ld hl,(_up_ptr)
	ld a,(hl)
	inc hl
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld (_up_ptr),hl
	ld l,a
	ld h,#0
	ld bc,#168
	add hl,bc
	add hl,hl
	add hl,hl
	add hl,hl
	add hl,hl
	add hl,hl
	set 6,h
	ld a,l
	di
	out (#0xBF),a
	ld a,h
	out (#0xBF),a
	ei
	ld a,d
	srl a
	add a,#BK_DICT
	ld (#0xFFFF),a
	ld a,d
	and a,#1
	ld h,a
	ld l,e
	add hl,hl
	add hl,hl
	add hl,hl
	add hl,hl
	add hl,hl
	set 7,h
	ld bc,#0x20BE
	in a,(#0x7E)
	cp a,#0xC0
	jr c,00001$
	cp a,#0xFA
	jr nc,00001$
	.rept 32
	outi
	.endm
	ld hl,#_up_k
	dec (hl)
	jp nz,00003$
	ret
00001$:
	outi
	nop
	jp nz,00001$
	ld hl,#_up_k
	dec (hl)
	jp nz,00003$
	ret
__endasm;
}
static u8 nt_run(void) __naked {
__asm
	ld hl,(_nt_ptr)
	ld de,(_nt_addr)
00010$:
	ld a,(hl)
	inc hl
	or a,a
	jr z,00090$
	cp a,#64
	jr nc,00020$
	add a,a
	add a,e
	ld e,a
	jr nc,00010$
	inc d
	jr 00010$
00020$:
	ld c,a
	and a,#63
	ld b,a
	ld a,e
	di
	out (#0xBF),a
	ld a,d
	out (#0xBF),a
	ei
	ld a,b
	add a,a
	add a,e
	ld e,a
	jr nc,00021$
	inc d
00021$:
	ld a,(_nt_left)
	sub a,b
	jr nc,00022$
	xor a,a
00022$:
	ld (_nt_left),a
	bit 7,c
	jr nz,00040$
	push de
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld a,e
00030$:
	out (#0xBE),a
	nop
	nop
	nop
	ld a,d
	out (#0xBE),a
	ld a,e
	nop
	djnz 00030$
	pop de
	jr 00050$
00040$:
	ld a,(hl)
	inc hl
	ld c,#0xBE
00041$:
	outi
	nop
	nop
	nop
	nop
	out (#0xBE),a
	nop
	jp nz,00041$
00050$:
	ld a,(_nt_left)
	or a,a
	jr nz,00010$
	ld (_nt_ptr),hl
	ld (_nt_addr),de
	xor a,a
	ret
00090$:
	ld (_nt_ptr),hl
	ld a,#1
	ret
__endasm;
}
static void step_begin(u8 flip){
	u8 n;
	SMS_mapROMBank(sbank);
	if(*sptr==255){sbank++;SMS_mapROMBank(sbank);sptr=(const u8*)0x8000;}
	n=*sptr++; up_n=n; up_ptr=ubuf; vflip=flip;
	if(n){__builtin_memcpy(ubuf,sptr,(u16)n*3);sptr+=(u16)n*3;}
	nt_ptr=sptr; nt_addr=(table^flip)?0x7000:0x7800;
	vs=n?1:2;
}
static void step_end(void){sptr=nt_ptr;vs=3;if(vflip)flipreq=1;}
volatile u8 tick;u8 t0,lim,minf=5,tflip,vid,over;u16 vleft,shlim;volatile u16 scr,nexts;u16 total;
/* mode 0: until the end of vblank. mode 1: all spare time before the frame this loop ends on.
   lim = 1 in the chase view: logic at 30 Hz, everything left over goes to the scenery stream */
static void vwork(u8 mode){
	u8 v,d,must=0;
	if(mode&&vid&&!over&&(u8)(tick-tflip)>minf+3)must=8;
	if(mode&&over&&scr>=nexts+3)must=4;
	for(;;){
		v=VCNT;
		if(mode){
			d=tick-t0;
			if(d>lim||(d==lim&&v<0xC0&&v>=((vs==1)?180:158))){if(!must)return;must--;}
		}else if(v<0xC0)return;
		switch(vs){
		case 0:if(!vid||!vleft)return;vleft--;step_begin(1);break;
		case 1:
			/* a paced tile is about 4.5 lines: batch while there is room */
			d=(v>=0xC0||(mode&&(u8)(tick-t0)<lim))?3:v<154?5:v<166?3:1;
			if(d>up_n)d=up_n;up_k=d;up_n-=d;up1();if(!up_n)vs=2;break;
		case 2:SMS_mapROMBank(sbank);nt_left=mode&&v<130?56:28;if(nt_run())step_end();break;
		default:if(!mode||!vflip||must)return;       /* finished early: wait for the flip */
		}
	}
}
static void step_now(void){          /* display off: decode straight into the visible table */
	step_begin(0);
	if(vs==1){up_k=up_n;up1();vs=2;}
	SMS_mapROMBank(sbank);
	do nt_left=200; while(!nt_run());
	sptr=nt_ptr;vs=0;
}
static void set_table(void){__asm__("di");VCTL=table?0xFD:0xFF;VCTL=0x82;__asm__("ei");}


#define CH3D (phase==PH_CHASE)
#define PROJ(v,s) proj((s8)(v),s)
/* ---- overhead shots: tight Z80 loops ---- */
static void emit(void) __naked {   /* e=x c=y d=tile, centred 8x8 */
__asm
	ld a,(_satn)
	cp a,#64
	ret nc
	ld l,a
	inc a
	ld (_satn),a
	ld h,#0
	push de
	ld e,l
	ld d,h
	ld hl,#_saty
	add hl,de
	ld a,c
	sub a,#5
	ld (hl),a
	ld hl,#_satx
	add hl,de
	add hl,de
	pop de
	ld a,e
	sub a,#4
	ld (hl),a
	inc hl
	ld (hl),d
	ret
__endasm;
}
static void shots_top(void) __naked {
__asm
	ld hl,#_shp
	ld b,#NST
00001$:
	ld a,(hl)
	or a,a
	jp z,00009$
	sub a,#8
	jr c,00008$
	cp a,#12
	jr c,00008$
	ld (hl),a
	ld c,a
	inc hl
	ld a,(hl)
	inc hl
	add a,(hl)
	dec hl
	ld (hl),a
	ld e,a
	dec hl
	cp a,#6
	jr c,00008$
	cp a,#250
	jr nc,00008$
	push hl
	push bc
	ld d,#T_SHOT
	call _emit
	ld a,(_tn)
	or a,a
	jr z,00007$
	ld b,a
	ld hl,#_tg
00002$:
	ld a,(hl)
	inc hl
	sub a,e
	cp a,(hl)
	inc hl
	jr nc,00003$
	ld a,(hl)
	sub a,c
	inc hl
	cp a,(hl)
	inc hl
	jr c,00005$
	inc hl
	djnz 00002$
	jr 00007$
00003$:
	inc hl
	inc hl
	inc hl
	djnz 00002$
	jr 00007$
00005$:
	ld e,(hl)
	ld hl,#_hn
	ld a,(hl)
	inc (hl)
	ld c,a
	ld b,#0
	ld hl,#_hitq
	add hl,bc
	ld (hl),e
	pop bc
	pop hl
00008$:
	ld (hl),#0
	jr 00009$
00007$:
	pop bc
	pop hl
00009$:
	inc hl
	inc hl
	inc hl
	inc hl
	dec b
	jp nz,00001$
	ret
__endasm;
}
static void eshots_top(void) __naked {
__asm
	ld hl,#_ebt
	ld b,#NBT
00001$:
	push bc
	push hl
	inc hl
	ld a,(hl)
	or a,a
	jr z,00009$
	dec hl
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld c,(hl)
	inc hl
	ld b,(hl)
	inc hl
	ld a,(hl)
	add a,e
	ld e,a
	inc hl
	ld a,(hl)
	adc a,d
	ld d,a
	inc hl
	ld a,(hl)
	add a,c
	ld c,a
	inc hl
	ld a,(hl)
	adc a,b
	ld b,a
	pop hl
	push hl
	ld a,d
	cp a,#5
	jr c,00008$
	cp a,#188
	jr nc,00008$
	ld a,b
	cp a,#6
	jr c,00008$
	cp a,#250
	jr nc,00008$
	ld (hl),e
	inc hl
	ld (hl),d
	inc hl
	ld (hl),c
	inc hl
	ld (hl),b
	ld c,d
	ld e,b
	ld a,(_ebtile)
	ld d,a
	call _emit
	ld a,(_pbx)
	sub a,e
	cp a,#12
	jr nc,00009$
	ld a,(_pby)
	sub a,c
	cp a,#12
	jr nc,00009$
	ld a,#1
	ld (_phit),a
00008$:
	pop hl
	push hl
	inc hl
	ld (hl),#0
00009$:
	pop hl
	ld de,#8
	add hl,de
	pop bc
	dec b
	jp nz,00001$
	ret
__endasm;
}
/* ---- sound ---- */
u8 mus_on,musb;
static void isr(void){
	u8 b=SMS_getROMBank();tick++;
	/* page flip: the decoder is idle whenever flipreq is set, so touching the VDP here is safe */
	if(flipreq&&(over?scr>=nexts:((u8)(tick-tflip)>=minf&&shown<shlim))){
		if(nexts==total)nexts++;else{nexts+=TOPSTEP;if(nexts>total)nexts=total;}
		table^=1;VCTL=table?0xFD:0xFF;VCTL=0x82;
		flipreq=0;shown++;steps++;if(!over&&(u8)(tick-tflip)>slowmax)slowmax=(u8)(tick-tflip);tflip=tick;vs=0;}
	if(mus_on){
		static u8 mp;
		SMS_mapROMBank(musb);PSGFrame();
		if(pal&&++mp==5){mp=0;PSGFrame();}      /* keep tempo on 50 Hz consoles */
		SMS_mapROMBank(BK_SFX);PSGSFXFrame();SMS_mapROMBank(b);}
}
enum{M_TITLE,M_LV1,M_CHASE=5,M_CHASE2,M_BOSS,M_END,M_INTRO};
static void music(u8 n){mus_on=0;SMS_mapROMBank(BK_SFX);PSGSFXStop();musb=musbk[n];SMS_mapROMBank(musb);PSGPlay((void*)mus[n]);mus_on=1;}
u8 sfx_p;
enum{X_GUN,X_BOOM,X_MISL,X_HIT,X_POD,X_BIG,X_WARN,X_GEAR};
static void sfx(u8 n){
	static const u8 pr[]={0,2,2,3,3,4,1,2};
	u8 b;
	if(PSGSFXGetStatus()&&pr[n]<sfx_p)return;
	sfx_p=pr[n];b=SMS_getROMBank();mus_on=0;SMS_mapROMBank(BK_SFX);
	PSGSFXPlay((void*)sfxs[n],n<2?SFX_CHANNEL3:(n==X_POD||n>=X_WARN)?SFX_CHANNEL2:SFX_CHANNELS2AND3);SMS_mapROMBank(b);mus_on=1;
}
static u8 rn(void){rnd=rnd*5+(frm|1)+17;return rnd;}

/* ---- sprites ---- */
static void sprw(int x,int y,u8 t,u8 w,u8 h){
	u8 i;int cx;
	if(x>=0&&x<=256-32&&y>0&&y<160){bk_x=(u8)x;bk_y=(u8)y;bk_t=t;bk_w=w;bk_h=h;blk();return;}
	do{ if(y>-16&&y<192)for(i=0,cx=x;i<w;i++,cx+=8)if(cx>=0&&cx<=248)adds((u8)cx,(u8)y,t+(i<<1));
		t+=w<<1;y+=16;}while(--h);
}
static void two(void) __naked {   /* e=x c=y d=tile: two 8x16 halves */
__asm
	ld a,(_satn)
	cp a,#63
	ret nc
	ld l,a
	add a,#2
	ld (_satn),a
	ld h,#0
	push de
	ld e,l
	ld d,h
	ld hl,#_saty
	add hl,de
	dec c
	ld (hl),c
	inc hl
	ld (hl),c
	ld hl,#_satx
	add hl,de
	add hl,de
	pop de
	ld (hl),e
	inc hl
	ld (hl),d
	inc hl
	ld a,e
	add a,#8
	ld (hl),a
	inc hl
	inc d
	inc d
	ld (hl),d
	ret
__endasm;
}
static void two_c(u8 x,u8 y) __naked __sdcccall(1) {x;y;
__asm
	ld e,a
	ld c,l
	ld a,(_bk_t)
	ld d,a
	jp _two
__endasm;
}
static void spr16(int x,int y,u8 t){
	if(!((x|y)&0xFF00)&&(u8)x<=240&&(u8)y<184&&(u8)y){bk_t=t;two_c((u8)x,(u8)y);return;}
	sprw(x,y,t,2,1);
}
static void spr8(int x,int y,u8 t){
	if((x|y)&0xFF00)return;
	if((u8)x<=248&&(u8)y<=184)adds((u8)x,(u8)y,t);
}
u8 lost,skipped;u16 pics;const u8*npal;
static void frame_end(void){
	if(SMS_queryPauseRequested()){
		SMS_resetPauseRequest();mus_on=0;PSGSilenceChannels();
		while(!SMS_queryPauseRequested())SMS_waitForVBlank();
		SMS_resetPauseRequest();PSGRestoreVolumes();mus_on=1;
	}
	frm++;fcount+=lim+1;
	if(pal&&++palc>=6){palc=0;return;}           /* 50 Hz: six logic ticks per five pictures */
	/* a crowded screen missed its deadline: run one tick without a picture so speed never sags */
	if(lost>1&&!lim&&!skipped){lost=0;skipped=1;return;}   /* every second miss, so one never causes the next */
	skipped=0;
	saty[satn]=0xD0;
	vwork(1);
	do SMS_waitForVBlank();while((u8)(tick-t0)<=lim);
	{u8 n=tick-t0-1-lim;if(!lim){lost+=n;if(lost>2)lost=2;pics++;}else lost=0;}
	t0=tick;
	sat_up();
	SMS_setBGScrollX(scrx);SMS_setBGScrollY(scry);
	if(npal){SMS_loadBGPalette(npal);npal=0;}
	else if(flash){flash--;SMS_loadBGPalette((flash?palf:pals)+(level<<4));}
	if(pf_cur!=pf_want){
		const u8*p;u8 k,t=T_PLAY,v;
		pf_cur=pf_want;p=(const u8*)(0x8000+((u16)(pf_cur&31)<<9));
		SMS_mapROMBank(BK_PL+(pf_cur>>5));
		for(k=4;k;k--,t+=4,p+=128){
			v=VCNT;
			if(v>=0xC0&&v<0xF1)UNSAFE_SMS_load4Tiles(p,t);else SMS_loadTiles(p,t,128);}
	}else if(sl_n&&VCNT<0xF0){SMS_mapROMBank(BK_SP);UNSAFE_SMS_load4Tiles(sl_src,sl_dst);sl_src+=128;sl_dst+=4;sl_n--;}
	vwork(0);
}
u8 hudn,hl,hs;u16 hsc;
static void hud(void){
	u8 i,x=8;
	if(hudn&&hsc==score&&hl==lives&&hs==shield)satn=hudn;
	else{
		hsc=score;hl=lives;hs=shield;
		for(i=0;i<5;i++,x+=8)adds(x,3,T_DIG+dig[i]);
		adds(x,3,T_DIG);
		adds(232,3,T_LIFE);adds(242,3,T_DIG+(lives<<1));
		for(i=0,x=8;i<shield;i++,x+=9)adds(x,182,T_PIP);
		hudn=satn;
	}
	if(CH3D){for(i=0,x=240;i<=gear;i++,x-=9)adds(x,181,T_ARROW);}
	else if(!vid||over)for(i=0,x=240;i<=gun;i++,x-=9)adds(x,182,S_GUNPIP);
}
static void addscore(u8 n){
	u8 i=4;score+=n;
	while(n>=10){u8 j=3;n-=10;for(;;){dig[j]+=2;if(dig[j]<20)break;dig[j]=0;if(!j)break;j--;}}
	dig[4]+=n<<1;
	while(dig[i]>=20){dig[i]-=20;if(!i)break;i--;dig[i]+=2;}
}
extern u8 xn;
static void boom(int x,int y,u8 big){
	static u8 n;xt[n]=1;xn=24;xx[n]=x;xy[n]=y;xb[n]=big;if(++n==NX)n=0;
}
static void debris(int x,int y){
	static u8 n;u8 i;
	if(x<8||x>248||y<8||y>170)return;
	for(i=0;i<2;i++){dl[n]=26;ddx[n]=(u8)x;ddy[n]=(u8)y;dvx[n]=(rn()&3)-(i?0:3);dvy[n]=-2-(rnd&1);n=(n+1)&(ND-1);}
}
static void hurt(void){
	static const u8 iv[]={110,80,60};
	if(inv||dead_t||god)return;
	nhit++;flash=3;
	if(shield){shield--;inv=iv[dif];sfx(X_HIT);}
	if(!shield){dead_t=1;boom(px,py,1);boom(px-9,py+6,0);boom(px+9,py-5,0);debris(px,py);sfx(X_BIG);if(gun)gun--;}
}
static void clear_ents(void){
	u8 i;for(i=0;i<NE;i++)en[i].t=0;for(i=0;i<NB;i++)eb[i].on=0;for(i=0;i<NBT;i++)ebt[i].y=0;for(i=0;i<NS;i++)sh[i].on=0;
	for(i=0;i<NST;i++)shp[i].y=0;for(i=0;i<NX;i++)xt[i]=0;for(i=0;i<ND;i++)dl[i]=0;mis_on=0;bom_t=0;tn=0;warn=0;
}
static u8 iabs8(int v){if(v<0)v=-v;return v>255?255:(u8)v;}

/* ---- enemy fire ---- */
static void efire(int x,int y,int vx,int vy){
	u8 i;Ebt*b=ebt;
	if(x<8||x>246||y<8||y>180)return;
	for(i=0;i<NBT;i++,b++)if(!(b->y>>8)){b->x=(u16)x<<8;b->y=(u16)y<<8;b->vx=vx;b->vy=vy;return;}
}
static int avx,avy;
static void aim(int x,int y){
	static const u8 spd[]={11,14,17};
	int dx=px-x,dy=py-y;u8 a=iabs8(dx),c=iabs8(dy);if(c>a)a=c;
	while(a>=28){dx>>=1;dy>>=1;a>>=1;}
	while(a&&a<14){dx<<=1;dy<<=1;a<<=1;}
	avx=dx*(spd[dif]+(level>1));avy=dy*(spd[dif]+(level>1));
}
static void shoot(int x,int y,int z){
	u8 i;Bul*b=eb;
	if(dif==0&&(rn()&1))return;
	if(level==0&&dif<2&&!(rn()&2))return;          /* gentle first mission */
	if(!CH3D){aim(x,y);efire(x,y,avx,avy);return;}
	for(i=0;i<NB;i++,b++)if(!b->on){
		int dx=px-128,dy=py-84;b->on=1;
		b->x=x<<4;b->y=y<<4;b->z=z;
		b->vx=(dx-x)>>1;b->vy=(dy-y)>>1;b->vz=(z-190)>>5;if(b->vz<8)b->vz=8;
		return;
	}
}
static void fan(int x,int y){
	int a,b;aim(x,y);a=avy>>2;b=avx>>2;
	efire(x,y,avx,avy);efire(x,y,avx+a,avy-b);efire(x,y,avx-a,avy+b);
}
static void ring(int x,int y,u8 n,u8 ofs){     /* n shots spread over a full turn */
	u8 st=64/n;
	while(n--){int a=sn64[ofs&63],b=sn64[(ofs+16)&63];a+=a;a+=a;b+=b;b+=b;if(dif&&level){a+=sn64[ofs&63];b+=sn64[(ofs+16)&63];}efire(x,y,a,b);ofs+=st;}
}
static Ent*spawn(u8 t,int x,int y,int z,u8 hp,u8 k){
	u8 i,n=CH3D?NE3:NE;Ent*e=en;
	for(i=0;i<n;i++,e++)if(!e->t){e->t=t;e->x=x;e->y=y;e->z=z;e->hp=hp;e->k=k;e->tm=0;e->fl=0;e->bz=255;e->by=240;e->id=0;return e;}
	return 0;
}
static void kill(Ent*e,int sx,int sy){
	static const u8 pts[]={0,10,15,25,50,250,0,60,30,30,100,200};
	u8 n=pts[e->t],t=e->t;
	addscore(n);if(CH3D){if(gear)addscore(n>>1);if(gear==2)addscore(n>>1);}
	boom(sx,sy,CH3D?e->z<330:t>=E_TURRET);sfx(t>=E_TURRET?X_BIG:X_BOOM);kills++;
	if(!CH3D)debris(sx,sy);
	if(t>=E_TANK){ak[e->id&63]=1;e->t=0;if(t>=E_ENG)flash=3;return;}
	if(t==E_TURRET){bossn--;e->hp=0;e->fl=0;flash=3;if(!bossn){sfx(X_POD);bt=0;}return;}
	if(t==E_CORE){e->hp=0;ptimer=0;phase=PH_CLEAR;flash=4;return;}
	if(t==E_BOMBER){flash=2;e->t=E_POD;e->k=gun<2;return;}
	if(t==E_SKIFF&&!CH3D&&(kills&1)){e->t=E_POD;e->k=0;return;}
	e->t=0;
}
static void hit(Ent*e,u8 d,int sx,int sy){
	if(e->hp<=d)kill(e,sx,sy);else{e->hp-=d;e->fl=3;}
}
static void triggers(u8 pos){
	SMS_mapROMBank(spb);
	while(sp[0]!=255&&sp[0]<=pos){
		u8 t=sp[1],x=sp[2],y=sp[3];int a=(int)x-128,b=(int)y-84;sp+=4;
		if(CH3D){
			if(t==0)spawn(E_DRONE,a,b,880,2,0);
			else if(t==1)spawn(E_DART,a,b,900,2,0);
			else spawn(E_DRONE,a,b,172,2,3);           /* overtakes from behind */
		}
		else if(t==0)spawn(E_DRONE,x,-12,0,2+(level>>1),y);
		else if(t==1)spawn(E_DART,x,-12,0,2,0);
		else if(t==2)spawn(E_SKIFF,x,-20,0,4+level,0);
		else spawn(E_BOMBER,x,-20,0,14+(dif<<2),0);
	}
}
u8 btx[5],bty[5];
static const s8 sway[16]={0,1,2,2,2,2,1,0,0,-1,-2,-2,-2,-2,-1,0};
u8 e_w,e_h,e_i,e_n,e_dscr;int e_stp;Tgt*tgp;
static void et_fire(Ent*e){shoot(e->x,e->y,0);}
static void et_ram(Ent*e){if(!inv&&!dead_t){hurt();hit(e,9,e->x,e->y);}}
/* the rarer kinds, in C */
static void et_other(Ent*e){
	u8 i=e_i;
	e_w=e_h=10;
	switch(e->t){
	case E_BOMBER:
		e_w=e_h=15;e->z++;
		if(e->z<72||e->z>330)e->y++;else if(frm&1)e->x+=sway[(e->z>>4)&15];
		if(e->z>60&&e->z<330&&!(e->tm&(dif==2?63:127)))fan(e->x,e->y+10);
		if(!(e->fl&1))sprw(e->x-16,e->y-16,S_BOMBER,4,2);break;
	case E_POD:
		if(frm&1)e->y++;spr16(e->x-8,e->y-8,e->k?S_POW:S_POD);
		if(iabs8(e->x-px)<16&&iabs8(e->y-py)<16){
			if(e->k){if(gun<2)gun++;}else if(shield<4)shield++;
			e->t=0;addscore(20);sfx(X_POD);}
		break;
	case E_TURRET:
		e->x=(int)btx[i]+box;e->y=(int)bty[i]+boy;
		if(e->hp){
			static const u8 per[]={170,125,95};
			if((u8)(e->tm+(i<<4))>=(u8)(per[dif]-(level<<3))){e->tm=(u8)(0-(i<<4));shoot(e->x,e->y+4,0);e->z=10;}
			if(e->z)e->z--;
			if(!(e->fl&1))spr16(e->x-8,e->y-8,e->z?S_TUR+4:S_TUR);
		}else{spr16(e->x-8,e->y-8,S_WRECK);if(!(e->tm&63))boom(e->x,e->y-4,0);}
		break;
	case E_CORE:
		e->x=(int)btx[4]+box;e->y=(int)bty[4]+boy;
		if(!e->hp)break;
		if(!bossn){if(!(e->fl&1))spr16(e->x-8,e->y-8,(frm&8)?S_CORE+4:S_CORE+8);}
		else spr16(e->x-8,e->y-8,S_CORE);
		break;
	}
}
/* Ent layout: 0 t, 1 hp, 2 tm, 3 k, 4 fl, 5 x, 7 y, 9 z, 11 bx, 12 by, 13 bz, 14 id */
static void enemies_loop(void) __naked {
__asm
	push ix
	ld hl,#_tg
	ld (_tgp),hl
	xor a,a
	ld (_tn),a
	ld a,(_frm)
	and a,#1
	jr nz,00001$
	ld ix,#_en+165
	ld de,#-15
	ld a,#11
	jr 00002$
00001$:
	ld ix,#_en
	ld de,#15
	xor a,a
00002$:
	ld (_e_stp),de
	ld (_e_i),a
	ld b,#12
00003$:
	push bc
	ld a,0 (ix)
	or a,a
	jp z,00090$
	inc 2 (ix)
	ld a,4 (ix)
	or a,a
	jr z,00004$
	dec 4 (ix)
00004$:
	ld a,0 (ix)
	cp a,#4
	jp nc,00040$
	ld hl,#0x0A0A
	ld (_e_w),hl
	dec a
	jr z,00010$
	dec a
	jr z,00020$
	jp 00030$
; ---- drone
00010$:
	ld a,#1
	call 00070$
	ld a,(_frm)
	rrca
	jr nc,00012$
	ld a,2 (ix)
	rrca
	rrca
	rrca
	and a,#15
	ld e,a
	ld d,#0
	ld hl,#_sway
	add hl,de
	ld a,3 (ix)
	or a,a
	ld a,(hl)
	jr nz,00011$
	neg
00011$:
	call 00072$
00012$:
	ld a,2 (ix)
	cp a,#50
	jr z,00013$
	cp a,#110
	jr nz,00014$
	ld a,(_level)
	ld hl,#_dif
	add a,(hl)
	cp a,#2
	jr c,00014$
00013$:
	push ix
	pop hl
	call _et_fire
00014$:
	ld a,(_frm)
	and a,#4
	add a,#S_DRONE
	ld d,a
	ld a,#8
	call 00074$
	jp 00050$
; ---- dart
00020$:
	ld a,2 (ix)
	cp a,#30
	ld a,#1
	jr c,00021$
	ld a,#3
00021$:
	call 00070$
	ld a,2 (ix)
	cp a,#60
	jr nc,00023$
	ld a,(_frm)
	rrca
	jr c,00023$
	ld l,5 (ix)
	ld h,6 (ix)
	ld de,(_px)
	or a,a
	sbc hl,de
	jr z,00023$
	ld a,#1
	bit 7,h
	jr nz,00022$
	ld a,#-1
00022$:
	call 00072$
00023$:
	ld a,2 (ix)
	cp a,#30
	jr nz,00024$
	push ix
	pop hl
	call _et_fire
00024$:
	ld d,#S_DART
	ld a,#8
	call 00074$
	jr 00050$
; ---- skiff
00030$:
	ld a,#16
	ld (_e_h),a
	ld a,2 (ix)
	and a,#3
	ld a,(_e_dscr)
	jr nz,00031$
	inc a
00031$:
	call 00070$
	ld a,2 (ix)
	and a,#63
	cp a,#40
	jr nz,00032$
	push ix
	pop hl
	call _et_fire
00032$:
	ld d,#S_SKIFF
	ld a,#16
	call 00074$
	ld d,#S_SKIFF+4
	xor a,a
	call 00074$
	jr 00050$
; ---- everything else
00040$:
	push ix
	pop hl
	call _et_other
	ld a,0 (ix)
	or a,a
	jp z,00090$
; ---- bounds, target list, ramming
00050$:
	ld a,8 (ix)
	or a,a
	jr z,00051$
	ld c,#240
	jr 00053$
00051$:
	ld c,7 (ix)
	ld a,c
	cp a,#209
	jr c,00053$
	ld 0 (ix),#0
	jp 00090$
00053$:
	ld 12 (ix),c
	ld b,5 (ix)
	ld 11 (ix),b
	ld a,1 (ix)
	or a,a
	jr z,00060$
	ld a,0 (ix)
	cp a,#6      ; E_POD
	jr z,00090$
	ld hl,(_tgp)
	ld a,(_e_w)
	ld e,a
	add a,b
	ld (hl),a
	inc hl
	ld a,e
	add a,a
	inc a
	ld (hl),a
	inc hl
	ld a,(_e_h)
	ld d,a
	add a,c
	ld (hl),a
	inc hl
	ld a,d
	add a,a
	inc a
	ld (hl),a
	inc hl
	ld a,(_e_i)
	ld (hl),a
	inc hl
	ld (_tgp),hl
	ld hl,#_tn
	inc (hl)
	ld a,0 (ix)
	cp a,#3
	jr c,00061$
	cp a,#7      ; E_BOMBER
	jr nz,00090$
00061$:
	ld a,(_px)
	ld l,a
	ld a,b
	sub a,l
	add a,e
	add a,#2
	ld l,a
	ld a,e
	add a,a
	add a,#5
	cp a,l
	jr c,00090$
	jr z,00090$
	ld a,(_py)
	ld l,a
	ld a,c
	sub a,l
	add a,d
	add a,#2
	ld l,a
	ld a,d
	add a,a
	add a,#5
	cp a,l
	jr c,00090$
	jr z,00090$
	push ix
	pop hl
	call _et_ram
00060$:
00090$:
	pop bc
	ld de,(_e_stp)
	add ix,de
	ld a,(_e_i)
	inc a
	bit 7,d
	jr z,00091$
	sub a,#2
00091$:
	ld (_e_i),a
	dec b
	jp nz,00003$
	pop ix
	ret
; y += a (unsigned)
00070$:
	add a,7 (ix)
	ld 7 (ix),a
	ret nc
	inc 8 (ix)
	ret
; x += a (signed)
00072$:
	ld e,a
	rla
	sbc a,a
	ld d,a
	ld l,5 (ix)
	ld h,6 (ix)
	add hl,de
	ld 5 (ix),l
	ld 6 (ix),h
	ret
; 16x16 sprite d, top edge a pixels above y
00074$:
	ld c,a
	bit 0,4 (ix)
	ret nz
	ld a,6 (ix)
	or a,a
	ret nz
	ld a,7 (ix)
	sub a,c
	ld c,a
	cp a,#209
	ret z
	ld a,5 (ix)
	sub a,#8
	ret c
	cp a,#241
	ret nc
	ld e,a
	jp _two
__endasm;
}
/* gun positions rendered into the scenery follow the pre-rendered frames exactly */
static void anchors(void){
	const u8*r;u8 k,i;Ent*e;u8 seen=0;
	if(sh_last==shown||!shown)return;
	sh_last=shown;SMS_mapROMBank(spb);
	r=(const u8*)(0x9000+(shown-1)*12);
	for(k=0;k<3;k++,r+=4){
		u8 id=r[0];
		if(id==255||ak[id&63])continue;
		for(i=0,e=en;i<NE3;i++,e++)if(e->t>=E_TANK&&e->id==id)break;
		if(i==NE3){
			static const u8 hp[]={3,3,16,24};
			e=spawn(E_TANK+(id>>6),0,0,0,hp[id>>6]+(id>>7?dif<<3:0),0);if(!e)continue;
			e->id=id;e->tm=id<<3;}
		e->x=(s8)r[1];e->y=(s8)r[2];e->z=(int)r[3]<<3;e->k=4;
		seen|=1<<(u8)(e-en);
	}
	for(i=0,k=1,e=en;i<NE3;i++,e++,k<<=1)if(e->t>=E_TANK&&!(seen&k))e->t=0;
}
static void enemies_3d(void){
	static const u8 adv[]={6,10,14};
	u8 i,ix,s;Ent*e;int sx,sy;
	for(ix=0;ix<NE3;ix++){
		i=(frm&1)?ix:NE3-1-ix;e=en+i;
		if(!e->t)continue;
		e->tm+=2;if(e->fl)e->fl--;
		switch(e->t){
		case E_DRONE:
			if(e->k==0){e->z-=adv[gear];if(e->z<360){e->k=1;e->tm=0;}}
			else if(e->k==1){
				if(!(frm&1)){e->x+=sway[(e->tm>>4)&15];if(e->y>py-84)e->y--;else e->y++;}
				if(e->tm==20||e->tm==90)shoot(e->x,e->y,e->z);
				if(e->tm>150)e->k=2;
			}else if(e->k==3){e->z+=6;if(e->y>0)e->y--;if(e->z>400){e->k=1;e->tm=0;}}
			else{e->z-=6;e->y--;}
			break;
		case E_DART:
			e->z-=adv[gear]+4;if(e->z<560&&!e->k){e->k=1;shoot(e->x,e->y,e->z);}
			if(!(frm&1)){int tx=px-128;if(e->x<tx)e->x++;else e->x--;tx=py-84;if(e->y<tx)e->y++;else e->y--;}
			break;
		case E_ECORE:if((e->tm&63)==32)shoot(e->x,e->y,e->z);/* fall through */
		case E_ENG:if(!(e->tm&127)&&e->z<600)shoot(e->x,e->y,e->z);break;
		default:if((e->tm&127)==64&&e->z>260&&e->z<700)shoot(e->x,e->y,e->z);
		}
		if(e->z<165||e->z>1010){e->t=0;continue;}
		e->bx=(u8)e->x;e->by=(u8)e->y;e->bz=(u8)(e->z>>3);
		s=scl[e->bz];sx=128+PROJ(e->bx,s);sy=84+PROJ(e->by,s);
		if(e->z<215&&e->z>185&&e->t<E_TANK&&e->k!=3&&iabs8(sx-px)<16&&iabs8(sy-py)<11&&!inv&&!dead_t){hurt();hit(e,9,sx,sy);if(!e->t)continue;}
		if(!(e->fl&1)){
			u8 t;
			if(e->t>=E_TANK){
				t=e->t==E_TANK?C_TANK:C_GUN;
				if(e->z<400||e->t>=E_ENG)spr16(sx-8,sy-8,t);else spr8(sx-4,sy-8,t+4);
				continue;}
			t=e->t==E_DRONE?T_SET:T_SET+34;
			if(e->z<270)sprw(sx-16,sy-16,t,4,2);
			else if(e->z<400)sprw(sx-12,sy-16,t+16,3,2);
			else if(e->z<650)spr16(sx-8,sy-8,t+28);
			else spr8(sx-4,sy-8,t+32);
		}
	}
}
static void bullets_3d(void){
	u8 i,j,s;Bul*b;Ent*e;int sx,sy;
	for(i=0,b=sh;i<NS;i++,b++)if(b->on){
		u8 bx=(u8)b->x,by=(u8)b->y,bz;
		b->z+=44;if(b->z>860){b->on=0;continue;}
		bz=(u8)(b->z>>3);s=scl[bz];sx=128+PROJ(bx,s);sy=84+PROJ(by,s);
		spr8(sx-4,sy-4,bz<52?T_SHOT:T_ESML);
		for(j=0,e=en;j<NE3;j++,e++)if(e->t&&(u8)(e->bz-bz+4)<10&&(u8)(e->bx-bx+18)<37&&(u8)(e->by-by+16)<33){b->on=0;hit(e,1+gun,sx,sy);break;}
	}
}
static void eshots_3d(void){
	u8 i,s;Bul*b;int sx,sy;
	for(i=0,b=eb;i<NB;i++,b++)if(b->on){
		b->x+=b->vx;b->y+=b->vy;
		b->z-=b->vz;if(b->z<172){b->on=0;continue;}
		s=scl[(u8)(b->z>>3)];sx=128+PROJ(b->x>>4,s);sy=84+PROJ(b->y>>4,s);
		spr8(sx-4,sy-4,b->z<460?((frm&2)?T_EBIG:T_EB2):T_ESML);
		if(b->z>206)continue;
		if(iabs8(sx-px)<8&&iabs8(sy-py)<8&&!inv&&!dead_t){b->on=0;hurt();}
	}
}
u8 xn;
static void effects(void){
	u8 i,f,big=CH3D?C_BIG:S_BIG;
	if(xn){xn-=1+lim;if(xn>200)xn=0;
	for(i=0;i<NX;i++){
		f=xt[i];if(!f)continue;xt[i]=f+1+lim;
		if(f>=20){xt[i]=0;continue;}
		if(xb[i]&&f>3&&f<13)sprw(xx[i]-16,xy[i]-16,big,4,2);
		else{f=f<5?0:f<10?4:f<15?8:12;spr16(xx[i]-8,xy[i]-8,(u8)(T_BOOM+f));}
	}}
	if(!CH3D&&(!vid||over))for(i=0;i<ND;i++)if(dl[i]){
		dl[i]--;ddx[i]+=dvx[i];ddy[i]+=dvy[i];if(!(dl[i]&3))dvy[i]++;
		if(ddy[i]>184||ddx[i]>246||ddx[i]<2)dl[i]=0;else if(frm&1)adds(ddx[i],ddy[i],S_DEB);
	}
}
static void ordnance(void){
	Ent*e;int sx,sy;u8 s,i;
	if(mis_on){
		e=en+mis_tg;
		if(e->t&&e->hp&&e->t!=E_POD&&(CH3D||e->t<=E_DART||e->t==E_BOMBER)){
			if(mx<e->x-4)mx+=5;else if(mx>e->x+4)mx-=5;
			if(CH3D||my<e->y){if(my<e->y-3)my+=4;else if(my>e->y+3)my-=4;}
		}else e=0;
		if(CH3D){mz+=24;if(mz>860)mis_on=0;s=scl[(u8)(mz>>3)];sx=128+PROJ(mx,s);sy=84+PROJ(my,s);}
		else{if(!e||my>e->y+3)my-=4;if(my<-8)mis_on=0;sx=mx;sy=my;}
		spr8(sx-4,sy-6,T_MISL);
		if(e&&iabs8(e->x-mx)<12&&iabs8(e->y-my)<12&&(!CH3D||iabs8(e->z-mz)<30)){mis_on=0;boom(sx,sy,0);hit(e,6,sx,sy);}
	}
	if(bom_t){
		bom_y-=2;
		if(!--bom_t){
			boom(bom_x,bom_y,1);sfx(X_BOOM);
			for(i=0,e=en;i<NE;i++,e++)if(e->hp&&(e->t==E_SKIFF||e->t==E_TURRET||(e->t==E_CORE&&!bossn))
				&&iabs8(e->x-bom_x)<24&&iabs8(e->y-bom_y)<26)hit(e,8,e->x,e->y);
		}else adds(bom_x-4,bom_y-4,T_BOMB);
	}
}
static void fight_top(u8 dscr){
	u8 i;Ent*e;
	ebtile=(frm&4)?T_EBIG:T_EB2;pbx=(u8)px+6;pby=(u8)py+6;phit=0;eshots_top();
	if(phit&&!inv&&!dead_t)hurt();
	e_dscr=dscr;enemies_loop();
	hn=0;shots_top();
	for(i=0;i<hn;i++){e=en+hitq[i];if(!e->t||!e->hp||e->t==E_POD||(e->t==E_CORE&&bossn))continue;hit(e,1,e->x,e->y);}
	ordnance();effects();
}
/* ---- scenery hazards: one bit per 16x16 cell, taken from the renderer's depth buffer ---- */
static u8 solid(u16 idx,u8 x,u8 y){
	const u8*m;
	if(phase==PH_TOP2){SMS_mapROMBank(spb);}
	else{SMS_mapROMBank(spb-1);if(phase==PH_CHASE)idx+=TOP1N-1;}
	m=(const u8*)(0x8000+(idx<<4)+(idx<<3)+((y>>4)<<1));
	if(x&128)m++;
	return (*m>>((x>>4)&7))&1;
}
static void scenery(void){
	u16 n=shown;u8 x=(u8)px,y=(u8)py;
	warn=0;
	if(dead_t||(CH3D&&!n))return;
	if(solid(n,x,y)){
		if(inv)return;
		hurt();if(!dead_t)boom(px,py,0);
		if(x<128)n=(x>50&&solid(n,x-32,y))?1:(x<128&&!solid(n,x+32,y));else n=!solid(n,x-32,y)?0:1;
		px+=n?26:-26;
		if(CH3D){if(py>120)py-=20;else if(py<70)py+=20;}
		return;
	}
	n+=9;
	if(n<(phase==PH_TOP1?TOP1N:phase==PH_TOP2?TOP2N:lv_n2[level]))warn=solid(n,x,y);
	if(warn&&!(frm&(CH3D?7:15)))sfx(X_WARN);
}
#ifdef BOT
/* plays the game for balance testing: dodge first, line up second */
static u8 bdir;
static u16 bot(void){
	static const s8 cx[5]={0,-1,1,0,0},cy[5]={0,0,0,-1,1};
	static const u16 ck[5]={0,PORT_A_KEY_LEFT,PORT_A_KEY_RIGHT,PORT_A_KEY_UP,PORT_A_KEY_DOWN};
	u8 c,i,j;int best=32000,v;u8 tx=128,ty=CH3D?112:150;
	if(!(frm&3)){
		for(i=0;i<NE;i++)if(en[i].t&&(en[i].hp||en[i].t==E_POD)&&!(en[i].t==E_CORE&&bossn)){
			if(CH3D){tx=(u8)(en[i].x+128);ty=(u8)(en[i].y+84);}else tx=(u8)en[i].x;
			if(en[i].t==E_POD)ty=(u8)en[i].y;break;}
		for(c=0;c<5;c++){
			int x=px+cx[c]*20,y=py+cy[c]*20;
			v=iabs8(x-tx)+(iabs8(y-ty)>>(CH3D?0:1));
			if(x<30||x>226||y<44||y>160)v+=150;
			if(vid||over){
				u16 lm=phase==PH_TOP1?TOP1N:phase==PH_TOP2?TOP2N:lv_n2[level];
				if(phase!=PH_BOSS&&phase!=PH_CLEAR)for(j=2;j<14;j+=3)if(shown+j<lm){
					if(solid(shown+j,(u8)x,(u8)y))v+=260;
					if(solid(shown+j,(u8)x-12,(u8)y)||solid(shown+j,(u8)x+12,(u8)y))v+=130;}
			}
			if(CH3D){for(j=0;j<NB;j++)if(eb[j].on&&eb[j].z<420){int a=128+(eb[j].x>>4),b=84+(eb[j].y>>4);
				if(iabs8(a-x)<22&&iabs8(b-y)<22)v+=200;}}
			else for(j=0;j<NBT;j++)if(ebt[j].y>>8){
				int a=(ebt[j].x>>8),b=(ebt[j].y>>8);
				a+=ebt[j].vx>>4;b+=ebt[j].vy>>4;
				if(iabs8(a-x)<17&&iabs8(b-y)<17)v+=220;a+=ebt[j].vx>>4;b+=ebt[j].vy>>4;if(iabs8(a-x)<15&&iabs8(b-y)<15)v+=120;}
			if(v<best){best=v;bdir=c;}
		}
	}
	return ck[bdir]|PORT_A_KEY_1|(frm&64?PORT_A_KEY_2:0);
}
#define KEYS() bot()
#else
#define KEYS() SMS_getKeysStatus()
#endif
static void pshot(int x,s8 v){
	u8 i;Shp*b=shp;for(i=0;i<NST;i++,b++)if(!b->y){b->y=(u8)py-12;b->x=(u8)x;b->v=v;return;}
}
static void player(u8 ctl){
	u16 k=ctl?KEYS():0;u8 i,mv=lim?4:2;s8 l=0;
	if(inv)inv--;
	if(lim&&inv)inv--;
	if(dead_t){
		dead_t+=1+lim;if(dead_t>80){
			dead_t=0;
			if(lives){lives--;shield=4;inv=150;px=128;py=CH3D?112:150;}
			else phase=PH_OVER;
		}
		return;
	}
	if(k&PORT_A_KEY_LEFT){px-=mv;l=-2;}
	if(k&PORT_A_KEY_RIGHT){px+=mv;l=2;}
	if(gear_cd)gear_cd--;
	/* two quick taps up or down work the throttle; the first tap still steers */
	{
		static u8 last;u8 now=0;
		if(k&PORT_A_KEY_UP){now=1;py-=mv;}
		if(k&PORT_A_KEY_DOWN){now=2;py+=mv;}
		if(CH3D&&now&&now!=last){
			if(gear_cd&&h2==now){
				gear_cd=0;h2=0;
				if(now==1&&gear<2){gear++;sfx(X_GEAR);}
				if(now==2&&gear){gear--;sfx(X_GEAR);}
			}else{h2=now;gear_cd=9;}
		}
		last=now;
	}
	if(px<18)px=18;if(px>238)px=238;
	if(CH3D){if(py<42)py=42;if(py>160)py=160;}else{if(py<34)py=34;if(py>174)py=174;}
	if(lim||!(frm&3)){if(lean<l)lean++;else if(lean>l)lean--;}
	if(fire_cd)fire_cd--;if(mis_cd)mis_cd--;if(lim){if(fire_cd)fire_cd--;if(mis_cd)mis_cd--;}
	if((k&PORT_A_KEY_1)&&!fire_cd){
		fire_cd=8;
		if(CH3D){Bul*b=sh;for(i=0;i<NS;i++,b++)if(!b->on){b->on=1;b->x=px-128;b->y=py-84;b->z=200;sfx(X_GUN);break;}}
		else{sfx(X_GUN);if(gun!=1)pshot(px,0);if(gun==1){pshot(px-7,0);pshot(px+7,0);}if(gun==2){pshot(px-8,-1);pshot(px+8,1);}}
	}
	if((k&PORT_A_KEY_2)&&!mis_cd){
		u8 bd=255,d;Ent*e=en;mis_cd=45;sfx(X_MISL);
		if(!CH3D&&!bom_t){bom_t=28;bom_x=(u8)px;bom_y=(u8)py;}
		if(!mis_on){
			if(CH3D){mx=px-128;my=py-84;mz=200;}else{mx=px;my=py;}
			for(i=0;i<NE;i++,e++)if(e->t&&e->hp&&e->t!=E_POD){
				if(!CH3D&&(e->y>py||(e->t>E_DART&&e->t!=E_BOMBER)))continue;
				d=iabs8(e->x-mx);d>>=1;d+=iabs8(e->y-my)>>1;if(d<bd){bd=d;mis_tg=i;}}
			if(CH3D||bd<255)mis_on=1;
		}
	}
	if(!(inv&2))sprw(px-16,py-16,T_PLAY,4,2);
	if(warn&&(frm&2))spr8(px-4,py-30,T_WARN);
	if((frm&1)&&(phase==PH_TOP1||phase>=PH_TOP2))spr16(px+10,py+16,S_SHAD);
	{static u8 rp,rt;if(++rt>=(lim?1:3)){rt=0;rp=(rp+1)&3;}i=rp;}   /* rotor phase */
	if(phase==PH_TOP1||phase>=PH_TOP2)pf_want=PF_TOP+i+(lean<0?0:lean>0?8:4);
	else if(CH3D)pf_want=PF_CH+i+((u8)(lean+2)<<2);
}
static void ease(int tx,int ty){if(px<tx)px++;else if(px>tx)px--;if(px<tx)px++;else if(px>tx)px--;if(py<ty)py++;else if(py>ty)py--;}
static void loadset(u16 src,u8 n){sl_src=(const u8*)src;sl_dst=T_SET;sl_n=n;}

/* ---- bosses: the scenery layer itself slides over featureless ground ---- */
#define SN(a) sn64[(u8)(a)&63]
static void boss_move(void){
	static s8 wx,wy;int tx=box,ty=boy;u8 t=(u8)bt;Ent*c=en+4;u8 open=!bossn,half=open&&c->hp<14;
	bt++;
	switch(level){
	case 0:                                   /* tide engine: broad swings, then surges forward */
		tx=(int)SN(bt>>2)*3>>3;ty=open?18+(SN(bt>>1)>>2):(SN(bt>>3)>>3)+6;
		if(open){if((t&127)==40)ring(c->x,c->y,dif?16:8,0);else if((t&31)==0)shoot(c->x,c->y,0);}
		break;
	case 1:                                   /* walking refinery: step, stomp, volley */
		if(!(t&63)){static const s8 dx[]={1,1,-1,-1,-1,-1,1,1},dy[]={0,1,0,1,0,-1,0,-1};wx=dx[(bt>>6)&7];wy=dy[(bt>>6)&7];}
		if((t&63)<22&&(t&1)){tx+=wx;ty+=wy;}
		if((t&63)==22){sfx(X_BOOM);if(open)ring(c->x,c->y,8,(u8)(bt>>4));else if(bt&64)fan(c->x,c->y+16);}
		if((t&63)>21&&(t&63)<30)ty+=(t&2)?1:-1;
		if(open&&(t&31)==8)fan(c->x,c->y);
		break;
	case 2:                                   /* storm crown: circles and spins out spirals */
		tx=(int)SN(bt>>2)*5>>4;ty=14+((int)SN((bt>>2)+16)*3>>4);
		if(open&&!(t&(half?7:11)))ring(c->x,c->y,2,(u8)(bt>>2));
		if(open&&(t&63)==0)shoot(c->x,c->y,0);
		break;
	default:                                  /* storm carrier: sweeps, dives, launches drones */
		tx=(int)SN(bt>>2)*5>>5;ty=16+(SN(bt>>(open?1:2))>>(open?1:3));if(ty<0)ty=0;
		if(open){if((t&(half?63:127))==20)ring(c->x,c->y,dif?16:8,t>>5);if((t&15)==3)ring(c->x,c->y,1,(u8)(48+(SN(bt>>1)>>3)));}
		else if((t&127)==60){spawn(E_DART,box+60,boy+70,0,2,0);spawn(E_DART,box+196,boy+70,0,2,0);}
	}
	box=tx;boy=ty;
	scrx=(u8)box;scry=boy>0?(u8)(224-boy):(u8)(-boy);
}
/* ---- screens ---- */
static void text(u8 x,u8 y,const char*s){
	u8 c,t;SMS_setNextTileatXY(x,y);
	while((c=*s++)){
		if(c>='A'&&c<='Z')t=c-'A'+1;else if(c>='0'&&c<='9')t=c-'0'+27;else if(c=='-')t=37;else if(c=='.')t=38;else if(c=='!')t=39;else if(c==':')t=40;else t=0;
		SMS_setTile(168+t);}
}
static void num(u8 x,u8 y,u16 v){u8 d[5],i;for(i=5;i;){i--;d[i]=v%10;v/=10;}SMS_setNextTileatXY(x,y);for(i=0;i<5;i++)SMS_setTile(195+d[i]);SMS_setTile(195);}
static void blank(void){
	u16 i;SMS_displayOff();vs=0;flipreq=0;vid=0;sl_n=0;table=0;set_table();scrx=scry=0;SMS_setBGScrollX(0);SMS_setBGScrollY(0);
	SMS_VDPturnOffFeature(VDPFEATURE_HIDEFIRSTCOL);
	hudn=0;satn=0;saty[0]=0xD0;sat_up();
	SMS_load1bppTiles(font,168,41*8,0,9);
	SMS_setNextTileatXY(0,0);for(i=0;i<896;i++)SMS_setTile(168);
	SMS_loadBGPalette(pals);SMS_setBGPaletteColor(9,0x3F);SMS_setBGPaletteColor(0,0);SMS_loadSpritePalette(spal);SMS_setBackdropColor(0);
}
static u16 pressed(void){return SMS_getKeysPressed();}
#ifdef BOT
#define PRESS() 1
#else
#define PRESS() (pressed()&(PORT_A_KEY_1|PORT_A_KEY_2))
#endif
static u8 waitkey(u16 n){while(n--){SMS_waitForVBlank();rnd++;if(PRESS())return 1;}return 0;}
/* ---- high scores in battery RAM ---- */
typedef struct{char n[3];u16 s;}Hs;
Hs hi[5];
static void hs_io(u8 save){
	/* cartridge RAM covers the paged slot: keep the music interrupt out while it is mapped */
	u8 i,c=0x5A;u8*p=(u8*)hi;
	__critical{
		SMS_enableSRAM();
		if(save){
			for(i=0;i<sizeof(hi);i++){SMS_SRAM[4+i]=p[i];c+=p[i];}
			SMS_SRAM[0]='M';SMS_SRAM[1]='L';SMS_SRAM[2]='2';SMS_SRAM[3]=c;
		}else{
			for(i=0;i<sizeof(hi);i++)c+=SMS_SRAM[4+i];
			if(SMS_SRAM[0]=='M'&&SMS_SRAM[1]=='L'&&SMS_SRAM[2]=='2'&&SMS_SRAM[3]==c){for(i=0;i<sizeof(hi);i++)p[i]=SMS_SRAM[4+i];c=0;}
			else c=1;
		}
		SMS_disableSRAM();
	}
	if(!save&&c){static const char dn[]="KESRAIGALFOGICE";for(i=0;i<5;i++){hi[i].n[0]=dn[i*3];hi[i].n[1]=dn[i*3+1];hi[i].n[2]=dn[i*3+2];hi[i].s=2500-i*450;}}
}
static void hs_table(u8 y){
	u8 i;char m[4];m[3]=0;text(11,y,"BEST PILOTS");
	for(i=0;i<5;i++){m[0]=hi[i].n[0];m[1]=hi[i].n[1];m[2]=hi[i].n[2];text(10,y+2+i,m);num(16,y+2+i,hi[i].s);}
}
static void hs_enter(void){
	u8 i,j,c=0,t=0;u16 k;
	for(i=0;i<5&&score<=hi[i].s;i++);
	if(i==5)return;
	for(j=4;j>i;j--)hi[j]=hi[j-1];
	hi[i].s=score;hi[i].n[0]=hi[i].n[1]=hi[i].n[2]='A';
	blank();text(8,4,"NEW HIGH SCORE!");text(4,6,"UP-DOWN: LETTER   1: NEXT");hs_table(9);SMS_displayOn();phase=96;
	while(c<3){
		char m[4];
		SMS_waitForVBlank();t++;m[0]=hi[i].n[0];m[1]=hi[i].n[1];m[2]=hi[i].n[2];m[3]=0;if(t&8)m[c]=' ';text(10,11+i,m);
#ifdef BOT
		k=PORT_A_KEY_1;
#else
		k=pressed();
#endif
		if(k&PORT_A_KEY_UP){hi[i].n[c]=hi[i].n[c]=='Z'?'A':hi[i].n[c]+1;}
		if(k&PORT_A_KEY_DOWN){hi[i].n[c]=hi[i].n[c]=='A'?'Z':hi[i].n[c]-1;}
		if(k&(PORT_A_KEY_1|PORT_A_KEY_2)){c++;sfx(X_POD);}
	}
	hs_io(1);waitkey(120);
}
static u8 title(void){
	SMS_displayOff();vs=0;vid=0;table=0;set_table();scrx=scry=0;SMS_setBGScrollX(0);SMS_setBGScrollY(0);
	SMS_VDPturnOffFeature(VDPFEATURE_HIDEFIRSTCOL);
	satn=0;saty[0]=0xD0;sat_up();
	SMS_mapROMBank(BK_TITLE);SMS_loadTiles((void*)0x8000,0,440*32);SMS_loadTileMap(0,0,(void*)TITLE_MAP,1536);
	SMS_loadBGPalette(pals);SMS_loadSpritePalette(spal);SMS_setBackdropColor(0);
	mus_on=0;music(M_TITLE);SMS_displayOn();phase=99;
	waitkey(15);return waitkey(pal?2000:2400);       /* left alone: show the opening again */
}
static const u8 black[16]={0};
/* opening film: the same tile streams as the missions, with rain and lightning on top */
static void intro(void){
	static u8 rx[14],ry[14];
	u8 i,k=0,st=0,rain,bolt=90;
	SMS_displayOff();mus_on=0;blank();
	SMS_mapROMBank(BK_SP);SMS_loadTiles((void*)SP_RAI,T_SET,64);
	SMS_loadBGPalette(black);
	sbank=IN_BK;sptr=(const u8*)IN_PTR;steps=0;table=0;set_table();shown=0;scrx=scry=0;flipreq=0;
	phase=94;level=0;lim=0;lost=0;flash=0;npal=0;pf_want=pf_cur;
	step_now();
	vleft=IN_N-1;shlim=IN_N;minf=pal?5:6;over=0;tflip=tick;vid=1;
	for(i=0;i<14;i++){rx[i]=rn();ry[i]=rn()%130;}
	music(M_INTRO);SMS_displayOn();
	while(shown<IN_N-1){
		satn=0;
		/* cuts: dim, go black, let the next shot build up unseen, then light it */
		if(st==0&&shown>=(u16)in_s[k]+2){level=in_pal[k];npal=palh+(level<<4);st=1;}
		else if(st==1&&shown>=(u16)in_s[k]+3){npal=pals+(level<<4);st=2;}
		else if(st==2&&shown+3>=in_s[k+1]){npal=palh+(level<<4);st=3;}
		else if(st==3&&shown+2>=in_s[k+1]){npal=black;st=4;}
		else if(st==4&&shown>=in_s[k+1]){k++;st=0;if(k==4)break;}
		rain=in_rain[k]&&st>0&&st<4;
		if(rain){
			for(i=0;i<14;i++){
				ry[i]+=9;rx[i]-=3;if(ry[i]>=122){ry[i]=0;rx[i]=rn();}
				if(rx[i]<249)adds(rx[i],ry[i]+24,T_SET);}
			if(st==2&&!--bolt){flash=(rn()&3)+3;bolt=70+(rnd&63);sfx(X_BIG);}
		}
		frame_end();
		if(frm>20&&PRESS())break;
	}
	vid=0;level=0;mus_on=0;SMS_waitForVBlank();SMS_loadBGPalette(black);
}
static void menu(void){
	u16 k;u8 i;
	blank();text(12,5,"EASY");text(12,7,"NORMAL");text(12,9,"HARD");hs_table(13);
	text(9,3,"  DIFFICULTY  ");
	SMS_displayOn();phase=95;waitkey(8);
	for(;;){
		SMS_waitForVBlank();rnd++;
		for(i=0;i<3;i++)text(10,5+(i<<1),i==dif?":":" ");
#ifdef BOT
		dif=BOT;return;
#endif
		k=pressed();
		if((k&PORT_A_KEY_UP)&&dif){dif--;sfx(X_GEAR);}
		if((k&PORT_A_KEY_DOWN)&&dif<2){dif++;sfx(X_GEAR);}
		if(k&(PORT_A_KEY_1|PORT_A_KEY_2))return;
	}
}
static void briefing(void){
	static const char*const nm[]={"DROWNED HARBOR","FURNACE CANYON","THE STORM CROWN","WHITE DELUGE"};
	static const char*const ob[]={"SINK THE TIDE ENGINE","BREAK THE WALKING REFINERY","SHATTER THE CITADEL CORE","DOWN THE STORM CARRIER"};
	static const u8 nx[]={9,9,8,10},ox[]={6,3,4,5};
	char m[10]="MISSION 1";
	blank();m[8]='1'+level;text(11,3,m);text(nx[level],5,nm[level]);text(ox[level],8,ob[level]);
	text(3,12,"1        GUNS");text(3,13,"2        MISSILE AND BOMB");text(3,14,"TAP UP TWICE    FASTER");
	text(3,15,"TAP DOWN TWICE  SLOWER");text(3,18,"MARKED ROOFS REACH YOUR");text(3,19,"HEIGHT. FLY AROUND THEM.");
	SMS_displayOn();phase=97;waitkey(20);waitkey(400);
}
static void ending(void){
	blank();text(8,4,"THE STORM BREAKS");text(2,8,"THE WEATHER ENGINES ARE DEAD");text(3,10,"AND THE RAIN IS JUST RAIN.");text(5,13,"WELL FLOWN. KESTREL-9");text(9,17,"SCORE");num(16,17,score);
	music(M_END);SMS_displayOn();phase=98;waitkey(180);waitkey(3600);
}
static void set_phase(u8 p){phase=p;ptimer=0;}
static void run_level(void){
	u8 i,d;
	briefing();
	SMS_displayOff();mus_on=0;
	SMS_mapROMBank(BK_SP);SMS_loadTiles((void*)SP_COM,0,N_COM*32);SMS_loadTiles((void*)SP_EXT,T_BOMB,N_EXT*32);SMS_loadTiles((void*)SP_TOP,T_SET,N_TOP*32);
	SMS_mapROMBank(BK_PL);SMS_loadTiles((void*)(0x8000+4*512),T_PLAY,512);pf_cur=pf_want=4;
	sbank=lv_bank[level];sptr=(const u8*)lv_ptr[level];steps=0;table=0;set_table();shown=0;scr=0;scrx=scry=0;
	flipreq=0;vleft=lv_n3[level];total=1120;nexts=TOPSTEP;over=1;shlim=lv_n2[level];step_now();
	SMS_loadBGPalette(pals+(level<<4));SMS_loadSpritePalette(spal);
	clear_ents();for(i=0;i<64;i++)ak[i]=0;px=128;py=150;shield=4;inv=60;dead_t=0;lean=0;fire_cd=mis_cd=0;slowmax=0;bossn=0;gear=1;minf=5;h2=0;flash=0;box=boy=0;
	spb=BK_LV+(level<<1)+1;sp=(const u8*)0xA000;
	set_phase(PH_TOP1);music(M_LV1+level);SMS_displayOn();
	for(;;){
		satn=0;ptimer++;d=0;lim=CH3D;vid=1;
		hud();
		switch(phase){
		case PH_TOP1:case PH_TOP2:
			/* ground scrolls in hardware; perspective frames flip in every TOPSTEP pixels */
			if(scr<total&&scr<nexts+4){__critical{scr++;}d=1;scry=scry?scry-1:223;}
			if(!(frm&7))triggers((u8)(scr>>3));
			scenery();player(1);fight_top(d);
			if(phase==PH_OVER)break;
			if(scr>=total&&nexts>total){
				if(phase==PH_TOP1){
					for(i=0;i<NE;i++)if(en[i].t)break;
					if((i==NE||ptimer>1600)&&!dead_t){clear_ents();set_phase(PH_T1);__critical{shown=0;tflip=tick;over=0;minf=5;}
						SMS_mapROMBank(spb);while(sp[0]!=255)sp+=4;sp+=4;loadset(SP_CHS,(N_CHS+3)>>2);music(level&1?M_CHASE2:M_CHASE);}
				}else{
					clear_ents();set_phase(PH_BOSS);bossn=4;bt=0;box=boy=0;boss_go=0;music(M_BOSS);SMS_VDPturnOnFeature(VDPFEATURE_HIDEFIRSTCOL);
					for(i=0;i<5;i++){u8 q=level*5+i;btx[i]=lv_tx[q];bty[i]=lv_ty[q];{
						Ent*e=spawn(i==4?E_CORE:E_TURRET,lv_tx[q],lv_ty[q],0,i==4?22+level*4+(dif<<3):8+level+(dif<<1),0);
						/* damage done to the carrier in the chase carries over */
						if(level==3){if(i<2&&ak[60+i]){e->hp=0;bossn--;}if(i==4&&ak[62])e->hp>>=1;}}}
				}
			}
			break;
		case PH_T1:
			ease(128,112);i=(u8)(shown/3);if(i>5)i=5;player(0);pf_want=PF_TR+(i<<2)+((frm>>1)&3);
			if(!dead_t&&!(inv&2))sprw(px-16,py-16,T_PLAY,4,2);
			if(shown>=18&&!sl_n){set_phase(PH_CHASE);sh_last=0;}
			break;
		case PH_CHASE:{
			static const u8 mf[]={12,7,5},mfp[]={10,6,4};
			minf=pal?mfp[gear]:mf[gear];
			if(!(frm&3))triggers((u8)(shown>>1));
			anchors();scenery();player(1);eshots_3d();enemies_3d();bullets_3d();ordnance();effects();
			if(phase!=PH_OVER&&shown>=lv_n2[level]-19&&!dead_t){clear_ents();set_phase(PH_T2);minf=5;loadset(SP_TOP,(N_TOP+3)>>2);}
			break;}
		case PH_T2:
			ease(128,150);i=(u8)((lv_n2[level]-shown)/3);if(i>5)i=5;player(0);pf_want=PF_TR+(i<<2)+((frm>>1)&3);
			if(shown>=lv_n2[level]&&!sl_n){
				__critical{scr=0;total=448;nexts=TOPSTEP;over=1;shown=0;}
				set_phase(PH_TOP2);SMS_mapROMBank(spb);while(sp[0]!=255)sp+=4;sp+=4;music(M_LV1+level);
			}
			break;
		case PH_BOSS:
			boss_move();player(1);
			if(!(ptimer&(level|dif?255:511)))spawn(rn()&1?E_DRONE:E_DART,60+(rn()&127),-12,0,2,rn()&1);
			if((ptimer&1023)==600)spawn(E_POD,80+(rn()&95),-10,0,1,gun<1);
			fight_top(0);
			break;
		case PH_CLEAR:
			for(i=0;i<NBT;i++)ebt[i].y=0;
			player(1);inv=2;fight_top(0);
			if(ptimer<170){
				if(!(ptimer&7)){int ex=60+box+(rn()&127),ey=24+boy+(rn()&63);boom(ex,ey,1);debris(ex,ey);if(!(ptimer&31)){flash=2;sfx(ptimer&32?X_BIG:X_BOOM);}}
				scrx=(u8)(box+((ptimer&2)?2:-2));}
			if(ptimer>150&&!(ptimer&3)){SMS_waitForVBlank();SMS_loadBGPaletteHalfBrightness(pals+(level<<4));flash=0;}
			if(ptimer>240){for(i=0;i<5;i++)addscore(100);return;}
			break;
		case PH_OVER:return;
		}
		frame_end();
	}
}
static void zero(void){u8 i;score=0;for(i=0;i<5;i++)dig[i]=0;}
void main(void){
	static const u8 lv0[]={4,3,2};
	SMS_displayOff();SMS_setSpriteMode(SPRITEMODE_TALL);SMS_useFirstHalfTilesforSprites(1);
	SMS_setFrameInterruptHandler(isr);god=0;dif=1;
	/* the line counter jumps back to 0xBA on 50 Hz machines, to 0xD5 on 60 Hz ones */
	{u16 n;u8 v,p=0;pal=0;for(n=0;n<9000;n++){v=VCNT;if(v<p&&v>=0xB8&&v<0xC8)pal=1;p=v;}}
	hs_io(0);
	intro();
	for(;;){
		while(!title())intro();
		menu();
		zero();lives=lv0[dif];level=0;cont=2;kills=0;gun=0;nhit=0;
		for(;;){
			run_level();
			if(phase==PH_OVER){
				mus_on=0;PSGStop();PSGSFXStop();blank();text(11,8,"GAME OVER");text(9,11,"SCORE");num(16,11,score);
				if(cont){text(6,15,"PRESS 1 TO CONTINUE");}
				SMS_displayOn();waitkey(40);
				if(waitkey(600)&&cont){cont--;lives=lv0[dif];zero();gun=0;continue;}
				hs_enter();
				break;
			}
			if(++level==NLV){ending();hs_enter();break;}
		}
	}
}
SMS_EMBED_SEGA_ROM_HEADER(9999,0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(2,0,"Claude","Monsoon Lance","Original rotorcraft shooter with pre-rendered 3D worlds");
