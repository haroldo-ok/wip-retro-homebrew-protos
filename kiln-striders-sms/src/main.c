/* KILNSTRIDERS - an original arena duel for the Sega Master System.
   Floor, arenas and machines are all prerendered from polygon models. */
#include "common.h"
SMS_EMBED_SEGA_ROM_HEADER(9999,0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(3,0,"Kilnworks","KILNSTRIDERS","Original arena machine duel with prerendered 3D graphics");

Mech pl,en; Shot sh[NS]; Haz hz[NH];
u8 sth[4]; u8 itk,itt; int itx,itz; u8 shake,stop,msgt,cmbn,cmbt,mode,level,wins,agt,agx,quit; u16 score,best; Spr sp,se;
u8 stage,round_no,pwins,ewins,sel,arena,diff,secs,tick,over,ptype,etype,unlocked,bossp,tell,wind,palreq,tuts,gmode; int brg,wx,wz; u16 gap; volatile u8 vbl; u16 frames30,seed;
u8 aic,ait; int boomx,boomz,boomy; u8 boomt;
int psx,psy; u8 psc,pzc;    /* projection results */
u8 last_c,last_ph,panredraw; u8 slow;
__at(0xD800) u8 brv[256];
int stx[4],stz[4]; /* cover positions: Night Dock moves them */

const char * const skn[5]={"SLAG TRAIL","BUNKER PLATE","SLIPSTREAM","REEL IN","SLAG TRAIL"};
const char * const spn[5]={"ANVIL QUAKE","MORTAR RAIN","GLASS STORM","MILLRACE","MELTDOWN"};
const char * const names[5]={"EMBERJACK","COBBLE","HERON","QUERN","FURNACE LORD"};
const char * const anames[4]={"GLAZEWORKS","SALT TERRACE","NIGHT DOCK","THE CRUCIBLE"};
const u8 ramps[7][4]={{RGB(2,0,0),RGB(3,1,0),RGB(3,2,1),RGB(3,2,0)},{RGB(0,1,0),RGB(1,2,0),RGB(2,3,1),RGB(3,1,0)},{RGB(0,1,2),RGB(0,2,3),RGB(1,3,3),RGB(3,3,0)},{RGB(1,0,1),RGB(2,1,2),RGB(3,2,3),RGB(3,2,0)},{RGB(1,0,0),RGB(2,1,0),RGB(3,2,1),RGB(3,2,0)},{RGB(3,1,0),RGB(3,3,0),RGB(3,3,3),RGB(3,0,0)},{RGB(0,0,1),RGB(1,1,2),RGB(2,2,3),RGB(3,0,0)}};
const u8 atn[33]={0,5,10,15,20,25,30,35,40,45,49,54,58,63,67,71,76,80,84,87,91,95,98,102,105,108,111,114,117,120,123,125,128};

u8 defer; /* while VRAM work is pending the tune ticks after it, not before */
/* ---- music engine: plays the score in tools/songs.py. Lead + bass + third voice (arpeggio, harmony or echo) + drums */
__sfr __at 0x7F PSG;
u8 mu_on; static u8 mu_first,mu_n,mu_loop,mu_stp,mu_cnt,mu_pos,mu_bar,mu_sc,mu_c0,mu_c2,mu_da,mu_age[3],mu_vib;
static u16 mu_p[3]; static const u8 *mu_e[3],*mu_l,*mu_t,*mu_dp; static const MSec *mu_s;
const s8 vibt[18]={0,0,0,1,1,1,1,1,1,0,0,0,-1,-1,-1,-1,-1,-1};
static u16 mu_out; static u8 busy;
/* write tone + envelope for the three voices (the third only when no effect is using it) */
void mu_wr(void) __naked { __asm
	ld	hl,(_mu_out)
	ld	de,(_mu_e)
	ld	bc,#_mu_age
	ld	a,#0x80
	call	3$
	ld	hl,(_mu_p+2)
	ld	de,(_mu_e+2)
	ld	bc,#_mu_age+1
	ld	a,#0xa0
	call	3$
	ld	a,(_busy)
	or	a
	jr	nz,2$
	ld	hl,(_mu_p+4)
	ld	de,(_mu_e+4)
	ld	bc,#_mu_age+2
	ld	a,#0xc0
	call	3$
2$:	ret
3$:	push	af
	push	hl
	ld	h,a
	ld	a,l
	and	a,#15
	or	a,h
	out	(0x7f),a
	pop	hl
	ld	a,l
	srl	h
	rra
	srl	h
	rra
	rrca
	rrca
	and	a,#63
	out	(0x7f),a
	ld	a,(bc)
	ld	l,a
	ld	h,#0
	add	hl,de
	cp	a,#23
	jr	nc,5$
	inc	a
	ld	(bc),a
5$:	pop	af
	or	a,#0x10
	or	a,(hl)
	out	(0x7f),a
	ret
	__endasm; }
void mu_note(u8 c,u8 n,const u8 *e){ if(n)mu_p[c]=mu_per[n-45]; else e=env_rest; mu_e[c]=e; mu_age[c]=0; if(!c)mu_vib=0; }
void mu_section(void){ mu_s=mu_sec+mu_first+mu_sc; mu_l=mu_s->lead; mu_t=mu_s->third; mu_c0=1; mu_c2=mu_s->dly+1; mu_bar=mu_pos=0; mu_note(0,0,0); mu_note(2,0,0); }
void quiet(void){ mu_on=0; PSG=0x9F; PSG=0xBF; PSG=0xDF; PSG=0xFF; }
void play(u8 k){ const u8 *q=mu_song+(k<<2); quiet(); mu_stp=q[0]; mu_first=q[1]; mu_n=q[2]; mu_loop=q[3]; mu_sc=0; mu_cnt=1; mu_da=7; mu_dp=mu_dv; mu_note(1,0,0); mu_section(); mu_on=1; }
void mu_step(void){
	static u8 x,n,ch;
	if(mu_pos==16){ mu_pos=0; if(++mu_bar==mu_s->n){ if(++mu_sc==mu_n){ if(!mu_loop){quiet();return;} mu_sc=0; } mu_section(); } }
	ch=mu_s->ch[mu_bar]; n=ch&127;
	if(mu_l&&!--mu_c0){ x=*mu_l++; mu_c0=*mu_l++; mu_note(0,x,env_lead); }
	x=mu_b[(mu_s->b<<4)+mu_pos]; if(x==254)mu_note(1,0,0); else if(x!=255)mu_note(1,n+x,env_bass);
	if(mu_t){ if(!--mu_c2){ x=*mu_t++; mu_c2=*mu_t++; mu_note(2,x,mu_s->dly?env_echo:env_harm); } }
	else { x=mu_a[(mu_s->a<<4)+mu_pos]; if(x!=255){ n+=12; if(x>2){x-=3;n+=12;} if(x==1)n+=(ch&128)?3:4; else if(x)n+=7; mu_note(2,n,env_arp); } }
	x=mu_d[(mu_s->d<<4)+mu_pos]; if(x){ mu_dp=mu_dv+(x<<3); mu_da=0; if(!PSGSFXGetStatus())PSG=0xE0|mu_dn[x]; }
	mu_pos++;
}
void music(void){
	static u16 t;
	PSGSFXFrame(); if(!mu_on)return;
	if(!--mu_cnt){ mu_cnt=mu_stp; mu_step(); if(!mu_on)return; }
	busy=PSGSFXGetStatus();
	t=mu_p[0]; if(mu_vib<14)mu_vib++; else { if(++mu_vib==32)mu_vib=14; t+=vibt[mu_vib-14]; } mu_out=t;
	mu_wr();
	if(!busy){ PSG=0xF0|mu_dp[mu_da]; } if(mu_da<7)mu_da++;
}
void isr(void){ vbl++; if(defer==2)return; music(); }
u8 rnd(void){ seed^=seed<<7; seed^=seed>>9; seed^=seed<<8; return (u8)seed; }

/* ---- fast maths / VRAM kernels ---- */
int mulu(u8 a,int b) __naked { (void)a;(void)b; __asm
	ld	hl,#0
	add	a,a
	jr	nc,1$
	ld	l,e
	ld	h,d
1$:
	.rept 7
	add	hl,hl
	add	a,a
	jr	nc,.+3
	add	hl,de
	.endm
	ex	de,hl
	ret
	__endasm; }
int muls(s8 a,int b) __naked { (void)a;(void)b; __asm
	or	a
	jp	p,_mulu
	neg
	ld	c,a
	xor	a
	sub	e
	ld	e,a
	sbc	a,a
	sub	d
	ld	d,a
	ld	a,c
	jp	_mulu
	__endasm; }
u16 k_src; u8 k_hi,k_n;
int sr6(int v) __naked { (void)v; __asm
	ld	a,h
	rlca
	sbc	a,a
	add	hl,hl
	adc	a,a
	add	hl,hl
	adc	a,a
	ld	e,h
	ld	d,a
	ret
	__endasm; }
int sr5(int v) __naked { (void)v; __asm
	ld	a,h
	rlca
	sbc	a,a
	add	hl,hl
	adc	a,a
	add	hl,hl
	adc	a,a
	add	hl,hl
	adc	a,a
	ld	e,h
	ld	d,a
	ret
	__endasm; }
/* append a whole on-screen metasprite straight to SMSlib's sprite buffers */
extern u8 SpriteNextFree; u8 d_x,d_y,d_n,d_t; u16 d_p;
void sprfast(void) __naked { __asm
	push	ix
	ld	a,(_SpriteNextFree)
	ld	e,a
	ld	d,#0
	ld	iy,#_SpriteTableXN
	add	iy,de
	add	iy,de
	ld	hl,#_SpriteTableY
	add	hl,de
	ld	a,(_d_n)
	ld	b,a
	add	a,e
	ld	(_SpriteNextFree),a
	ld	a,(_d_t)
	ld	c,a
	ld	a,(_d_x)
	ld	d,a
	ld	a,(_d_y)
	dec	a
	ld	e,a
	push	de
	pop	ix
	ld	de,(_d_p)
1$:	ld	a,(de)
	.db	0xdd,0x84
	ld	0 (iy),a
	ld	1 (iy),c
	inc	de
	ld	a,(de)
	.db	0xdd,0x85
	ld	(hl),a
	inc	hl
	inc	de
	inc	c
	inc	c
	inc	iy
	inc	iy
	djnz	1$
	pop	ix
	ret
	__endasm; }
/* 4 floor rows, one byte per cell, ~28 cycles between bytes of a pair */
void floor4(void) __naked { __asm
	ld	hl,(_k_src)
	ld	a,(_k_hi)
	ld	d,a
	ld	c,#0xbe
	ld	e,#4
1$:
	.rept 32
	outi
	out	(c),d
	.endm
	dec	e
	jp	nz,1$
	ret
	__endasm; }
void floor4m(void) __naked { __asm
	ld	hl,(_k_src)
	ld	bc,#31
	add	hl,bc
	ld	a,(_k_hi)
	ld	d,a
	ld	c,#0xbe
	ld	e,#4
1$:
	.rept 32
	outd
	out	(c),d
	.endm
	ld	a,l
	add	a,#64
	ld	l,a
	jr	nc,2$
	inc	h
2$:	dec	e
	jp	nz,1$
	ret
	__endasm; }
/* 8 panorama rows of 64 bytes, source stride 320; paced for active display */
void pan8(void) __naked { __asm
	ld	hl,(_k_src)
	ld	c,#0xbe
	ld	e,#8
1$:	ld	b,#64
2$:	outi
	nop
	jp	nz,2$
	ld	a,e
	ld	de,#256
	add	hl,de
	ld	e,a
	dec	e
	jp	nz,1$
	ret
	__endasm; }
/* k_n 8x16 cells (64 bytes each) -> VRAM, normal and mirrored */
void cellup(void) __naked { __asm
	ld	hl,(_k_src)
	ld	a,(_k_n)
	ld	e,a
	ld	c,#0xbe
1$:	ld	b,#64
2$:	outi
	nop
	jp	nz,2$
	dec	e
	jr	nz,1$
	ret
	__endasm; }
void cellupm(void) __naked { __asm
	ld	hl,(_k_src)
	ld	a,(_k_n)
	ld	c,a
	ld	d,#0xd8
1$:	ld	b,#64
2$:	ld	e,(hl)
	inc	hl
	ld	a,(de)
	out	(0xbe),a
	djnz	2$
	dec	c
	jr	nz,1$
	ret
	__endasm; }

/* ---- text ---- */
void put(u8 x,u8 y,const char *s){ u8 c; SMS_setNextTileatXY(x,y); while((c=*s++)){ if(c>='A')c-='A'-11; else if(c>='0')c-='0'-1; else if(c=='-')c=39; else c=0; SMS_setTile(T_FONT+c);} }
void num(u8 x,u8 y,u8 v,u8 d){ SMS_setNextTileatXY(x,y); if(d>2){SMS_setTile(v>99?T_FONT+1+v/100:T_FONT);} v%=100; SMS_setTile(T_FONT+1+v/10); SMS_setTile(T_FONT+1+v%10); }
u8 slen(const char*s){u8 n=0;while(*s++)n++;return n;}
void center(u8 y,const char*s){ put(16-(slen(s)>>1),y,s); }
void fillrow(u8 y,u16 t){ u8 i; SMS_setNextTileatXY(0,y); for(i=0;i<32;i++)SMS_setTile(t); }
void cls(void){ u8 y; for(y=0;y<28;y++)fillrow(y,T_FONT); }
void waitn(u8 n){ while(n--)SMS_waitForVBlank(); }
void nosprites(void){ SMS_initSprites(); SMS_waitForVBlank(); SMS_copySpritestoSAT(); }
void keysup(void){ do{SMS_waitForVBlank();}while(SMS_getKeysStatus()&(PORT_A_KEY_1|PORT_A_KEY_2)); }

/* ---- metasprites ---- */
u8 part,pw,pwm; u16 pwf; volatile u16 ft; volatile u8 fb; /* volatile: these reads must finish before the bank switch */
void load_spr(Spr *s,u8 base,u8 cap,u16 fr,u8 mir){
	const u8 *p; u8 i,n; u16 t; s8 *q=s->d; SMS_saveROMBank();
	SMS_mapROMBank(com_bank[3]); p=(const u8*)com_ptr[3]+fr+(fr<<1); ft=*(const u16*)(p+1); fb=*p; SMS_mapROMBank(fb); p=(const u8*)ft;
	n=*p++; t=base; if(!s->cur)t+=cap; i=n>>1;
	k_src=(u16)p+(n<<1); k_n=n; /* part 1: first half to the hidden buffer; part 2: the rest, then flip */
	if(part==1)k_n=i; else { if(part==2){k_src+=(u16)i<<6;k_n=n-i;t+=i<<1;}
		s->cur^=1; s->n=n; s->fr=fr; s->mir=mir;
		for(i=0;i<n;i++){ s8 dx=*p++; *q++=mir?(s8)(-8-dx):dx; *q++=*p++; } }
	SMS_setAddr(0x4000|(t<<5)); if(mir)cellupm(); else cellup();
	SMS_restoreROMBank();
}
void draw_spr(Spr *s,u8 base,u8 cap,int x,int y,u8 rev){ /* rev: start half way, so overflow flickers */
	u8 i,t=base,h; int q,r; s8 *d=s->d; if(!s->n)return; if(s->cur)t+=cap;
	if(x>36&&x<215&&y>74&&y<181){
		d_x=(u8)x;d_y=(u8)y; h=rev?s->n>>1:0;
		d_n=s->n-h;d_t=t+(h<<1);d_p=(u16)(d+(h<<1));sprfast();
		if(h){d_n=h;d_t=t;d_p=(u16)d;sprfast();} return; }
	for(i=s->n;i;i--,t+=2){ q=x+*d++; r=y+*d++; if(q<1||q>248||r<1||r>190)continue; SMS_addSprite((u8)q,(u8)r,t); }
}
void fx1(int x,int y,u8 t){ if(x<8||x>247||y<8||y>190)return; SMS_addSprite((u8)x,(u8)y,(u8)(T_FX+t)); }

/* ---- geometry ---- */
int bearing(int dx,int dz){ /* 0..1023, 0=+z, 256=+x */
	int a; u16 ax=dx<0?-dx:dx, az=dz<0?-dz:dz;
	if(!(ax|az))return 0;
	while((ax|az)>255){ax>>=1;az>>=1;}
	if(ax<az)a=atn[(ax<<5)/az]; else a=256-atn[(az<<5)/ax];
	if(dz<0)a=512-a; if(dx<0)a=-a; return a&1023; }
u16 dist(int dx,int dz){ u16 a=dx<0?-dx:dx,b=dz<0?-dz:dz; if(a<b){u16 t=a;a=b;b=t;} return a+(b>>2)+(b>>3); }
s8 cam_s,cam_c; int camx,camz; /* the camera stands two units to the player's right, so the rival stays in view */
int p_x,p_z,p_xr,p_zr;
#define PX 86
void aim_cam(void){ cam_s=sin64[pl.h>>2]; cam_c=sin64[(pl.h>>2)+64]; camx=pl.x+cam_c*8; camz=pl.z-cam_s*8; }
/* rotate (p_x,p_z) into camera space with the sine-product table (bank BK_MUL must be mapped) */
void rot(void) __naked { __asm
	ld	a,(_cam_s)
	ld	de,(_p_x)
	call	9$
	push	hl
	ld	a,(_cam_c)
	ld	de,(_p_z)
	call	9$
	pop	de
	add	hl,de
	ld	(_p_zr),hl
	ld	a,(_cam_s)
	ld	de,(_p_z)
	call	9$
	push	hl
	ld	a,(_cam_c)
	ld	de,(_p_x)
	call	9$
	pop	de
	or	a,a
	sbc	hl,de
	ld	(_p_xr),hl
	ret
9$:	ld	b,#0
	or	a,a
	jp	p,1$
	neg
	inc	b
1$:	bit	7,d
	jr	z,2$
	ld	c,a
	xor	a,a
	sub	a,e
	ld	e,a
	sbc	a,a
	sub	a,d
	ld	d,a
	ld	a,c
	inc	b
2$:	inc	d
	dec	d
	jr	z,3$
	ld	e,#255
3$:	ld	l,e
	cp	a,#64
	jr	z,4$
	or	a,#0x80
	ld	h,a
	ld	l,(hl)
4$:	ld	h,#0
	bit	0,b
	ret	z
	xor	a,a
	sub	a,l
	ld	l,a
	sbc	a,a
	ld	h,a
	ret
	__endasm; }
u8 project(int x,int z,int y){ /* world -> screen through player's lock-on camera */
	static int xr,zr,lim; p_x=sr5(x-camx); p_z=sr5(z-camz); rot();
	zr=(p_zr>>1)+30; if(zr<20||zr>250)return 0;
	xr=p_xr; lim=zr+(zr>>1); if(xr>lim||xr<-lim)return 0;
	pzc=(u8)zr; psc=sc16[pzc]; psx=128+((mulu(psc,xr)<<2)>>8); psy=footy[pzc]; if(y)psy-=(u16)(mulu(psc,y>>4)<<1)>>8; return 1; }
u8 w_c,w_ph,w_m,w_f,w_fine,w_floor,w_pan; u16 w_src; /* prepared before VBlank */
void prep_world(void){
	u8 q,f,m=0; int x=(camx+64)>>7, z=(camz+64)>>7, t;
	w_c=((pl.h+7)>>3)&127; q=w_c>>5; f=w_c&31;
	switch(q){case 1:t=x;x=-z;z=t;break;case 2:x=-x;z=-z;break;case 3:t=x;x=z;z=-t;break;}
	if(f>16){t=x;x=z;z=t;f=32-f;m=1;}
	x&=15;z&=15; if(x>7){x-=8;z=(z+8)&15;} w_ph=((u8)x<<4)|(u8)z;
	w_fine=(u8)((w_c<<3)-pl.h)&7; w_m=m; w_f=4+f*3;
	w_pan=(w_c!=last_c)||panredraw; w_floor=w_pan||w_ph!=last_ph;
	w_src=pan_mp[arena]+((u16)((w_c-16)&127)<<1); last_c=w_c;last_ph=w_ph;panredraw=0;
}
void draw_world(void){ /* called right after VBlank */
	u16 o;
	SMS_setBGScrollX(w_fine);
	if(w_floor){
		o=0x8000+((u16)w_ph<<7); k_hi=w_m?3:1; k_src=o;
		SMS_setAddr(0x4000|(NT+12*64));
		SMS_mapROMBank(w_f); if(w_m)floor4m(); else floor4();
		SMS_mapROMBank(w_f+1); if(w_m)floor4m(); else floor4();
		SMS_mapROMBank(w_f+2); if(w_m)floor4m(); else floor4();
	}
	if(w_pan){ SMS_mapROMBank(pan_mb[arena]); k_src=w_src; SMS_setAddr(0x4000|(NT+4*64)); pan8(); }
}
/* ---- presentation ---- */
u8 ph_o,eh_o,pt_o,tm_o,pf_o,cb_o;
void bar(u8 x,u8 y,u8 v,u8 n,u8 rev){ u8 i,on; SMS_setNextTileatXY(x,y); for(i=0;i<n;i++){on=rev?(n-1-i)<v:i<v; SMS_setTile(on?T_FONT+37:T_FONT+38);} }
const u8 fw[4]={16,31,28,35}; /* FURY */
void hud(u8 all){ u8 r; /* at most one item per tick */
	if(all||ph_o!=pl.hp){ph_o=pl.hp;num(11,0,ph_o,3);bar(1,1,(ph_o+9)/10,10,0); if(!all)return;}
	if(all||eh_o!=en.hp){eh_o=en.hp;num(18,0,eh_o,3);bar(22,1,(eh_o+9)/10,10,1); if(!all)return;}
	if(all||tm_o!=secs){tm_o=secs;num(15,0,secs,2); if(!all)return;}
	if(all||pt_o!=pl.heat/25){pt_o=pl.heat/25;bar(12,1,pt_o,4,0); if(!all)return;}
	if(all||pf_o!=pl.fury/25){pf_o=pl.fury/25;bar(17,1,pf_o,4,0); SMS_setNextTileatXY(2,3); for(r=0;r<4;r++)SMS_setTile(pf_o==4?T_FONT+fw[r]:T_SKY); if(!all)return;}
	r=cmbt?cmbn:0; if(all||cb_o!=r){cb_o=r; if(r>1){num(23,3,r,2);put(26,3,"HITS");} else {SMS_setNextTileatXY(23,3);for(r=0;r<7;r++)SMS_setTile(T_SKY);} }
}
void sprite_pal(u8 a,u8 b){ static u8 p[16]; const u8*r;
	p[0]=p[1]=0;p[2]=RGB(1,1,1);p[3]=RGB(2,2,2);p[4]=RGB(3,3,3);p[5]=RGB(2,2,3); r=ramps[a];p[6]=r[0];p[7]=r[1];p[8]=r[2];p[12]=r[3]; r=ramps[b];p[9]=r[0];p[10]=r[1];p[11]=r[2];p[13]=r[3]; p[14]=RGB(3,3,1);p[15]=RGB(3,1,0);
	SMS_loadSpritePalette(p); }
void frames_of_player(void){ /* choose + upload pose; one upload per tick overall */
	u8 p,m=0,a,r,s,k; u16 f; static u8 turnp;
	switch(pl.st){
	case ST_WALK: a=(pl.anim>>2)&3; p=(pl.old&15)?(a==0?P_WA:a==2?P_WB:P_IDLE):P_IDLE; break;
	case ST_DASH: if(pl.dir>4){p=P_LEAN;m=1;} else if(pl.dir>0&&pl.dir<4){p=P_LEAN;} else p=P_DASH; break;
	case ST_JUMP: p=P_JUMP;break; case ST_FIRE:p=P_FIRE;break; case ST_MELEE:p=P_MELEE;m=pl.cmb&1;if(pl.t>6)p=P_IDLE;break; case ST_GUARD:p=P_GUARD;break; case ST_SUPER:p=P_SUPER;break; case ST_SLAM:case ST_LUNGE:p=P_MELEE;break; default:p=P_HIT; }
	f=pl.kind*11+p;
	r=(u8)(((pl.h-en.h+64)>>7)&7); a=r; k=0; if(a>4){a=8-a;k=1;}
	s=psc>99?0:psc>62?1:2;
	switch(en.st){case ST_WALK:p=((en.old&15)&&(en.anim&4))?1:0;break;case ST_DASH:case ST_JUMP:p=2;break;case ST_FIRE:case ST_SUPER:p=3;break;case ST_MELEE:p=en.t>7?0:5;break;case ST_LUNGE:case ST_SLAM:p=5;break;case ST_GUARD:p=6;break;default:p=4;}
	{ u16 g=F_ENEMY+(u16)en.kind*105+p*15+s*5+a; u8 np=(f!=sp.fr||m!=sp.mir), ne=(g!=se.fr||k!=se.mir);
	  if(pw)part=2; else { turnp^=1; if(np&&(turnp||!ne)){pw=1;pwf=f;pwm=m;} else if(ne){pw=2;pwf=g;pwm=k;} else return; part=1; }
	  if(pw==1)load_spr(&sp,T_P,MAXP*2,pwf,pwm); else load_spr(&se,T_E,MAXE*2,pwf,pwm);
	  if(part==2)pw=0; part=0; }
}
const s8 pd2[12]={-8,-47,0,-47,-8,-31,0,-31,-8,-15,0,-15}, pd1[8]={-8,-31,0,-31,-8,-15,0,-15};
const u8 orx[8]={0,12,18,12,0,244,238,244}, ory[8]={236,240,250,4,10,4,250,240};
void orbit(int x,int y,u8 t){ static u8 a; u8 i; a++; for(i=0;i<3;i++){ u8 j=(a+i*3)&7; fx1(x-4+(s8)orx[j],y+(s8)ory[j],t); } }
void draw_sprites(void){
	u8 h,i,ev; int ex=0,ey=0; Shot*s; Haz*q=hz; static u8 fl;
	fl++; SMS_initSprites(); aim_cam(); SMS_mapROMBank(BK_MUL);
	ev=project(en.x,en.z,en.y); if(ev){ex=psx;ey=psy;} else psc=30;
	frames_of_player(); SMS_mapROMBank(BK_MUL);
	if(tell&&ev&&(fl&2)==0)fx1(ex-4,ey-(psc>99?74:psc>62?54:40),FX_WARN);
	if(!ev){ int d=((brg-pl.h+512)&1023)-512; if(fl&4){ if(d>0)fx1(238,72,FX_ARR); else fx1(12,72,FX_ARL);} }
	for(i=0,s=sh;i<NS;i++,s++)if(s->life&&project(s->x,s->z,s->y)) fx1(psx-4,psy-8,s->own?((s->big&&s->big!=3||psc>85)?FX_EHB:FX_EHS):((s->big&&s->big!=3||psc>85)?FX_SHB:FX_SHS));
	if(boomt){boomt--; if(project(boomx,boomz,boomy)){fx1(psx-8,psy-8,FX_BOOM);fx1(psx,psy-8,FX_BOOM+2);} }
	if(pl.st==ST_GUARD||pl.ward)orbit(PX,148-(pl.y>>4),FX_SHB); else if(pl.buff&2)fx1(PX-16+(fl&31),150,FX_EHS);
	if(ev&&(en.st==ST_GUARD||en.ward))orbit(ex,ey-24,FX_EHB);
	if(!(pl.inv&2)) draw_spr(&sp,T_P,MAXP*2,PX,177-(pl.y>>4),0);
	if(pl.st==ST_DASH){ fx1(PX-10+(fl&7),168,FX_PUFF); fx1(PX+4-(fl&7),172,FX_PUFF); }
	if(ev&&!(en.inv&2)) draw_spr(&se,T_E,MAXE*2,ex,ey,fl&1);
	if(itt&&(itt>50||(itt&2))&&project(itx,itz,0))fx1(psx-4,psy-17+((fl>>2)&1),itk==0?FX_ITR:itk==1?FX_ITF:FX_ITO);
	for(i=0;i<NH;i++,q++)if(q->life&&project(q->x,q->z,0)){ if(q->kind==HZ_SHELL){ if(q->life<8)fx1(psx-4,psy-10-(q->life<<3),FX_EHB); fx1(psx-8,psy-8,FX_SHD);fx1(psx,psy-8,FX_SHD); } else if(q->kind==HZ_VENT){ if(q->life>50){ if(fl&2)fx1(psx-4,psy-10-((fl&12)),FX_PUFF); } else { fx1(psx-8,psy-15,FX_FIRE);fx1(psx,psy-15,FX_FIRE);fx1(psx-4,psy-27-(fl&3),FX_FIRE); } } else if(q->kind==HZ_MINE)fx1(psx-4,psy-12,(fl&4)?FX_EHB:FX_PUFF); else fx1(psx-4,psy-15-((fl+i)&1),FX_FIRE); }
	if(wind){ int w=(muls(cam_c,wx)-muls(cam_s,wz))>0?1:-1; for(i=0;i<4;i++)fx1((int)(u8)(w*(fl*9)+i*70),98+i*21,FX_EHS); }
	for(h=0;h<4;h++){ i=h^(fl&3); if(sth[i]&&project(stx[i],stz[i],0)){
		if(psc>45&&psx>9&&psx<247&&SpriteNextFree<58){ d_x=(u8)psx; d_y=(u8)psy; if(d_y>174)d_y=174;
			if(psc>75){d_n=6;d_t=T_FX+FX_ST2;d_p=(u16)pd2;} else {d_n=4;d_t=T_FX+FX_ST1;d_p=(u16)pd1;} sprfast(); }
		else if(psc>45); 
		else fx1(psx-4,psy-15,FX_ST0); } }
	if(pl.y>0){fx1(PX-12,169,FX_SHD);fx1(PX-4,169,FX_SHD);fx1(PX+4,169,FX_SHD);}
	if(ev&&en.y>0&&project(en.x,en.z,0)){fx1(psx-8,psy-8,FX_SHD);fx1(psx,psy-8,FX_SHD);}
}
void present(void){
	prep_world(); while(vbl<1); if(vbl>1)slow++;
	defer=2; SMS_waitForVBlank(); vbl=0;
	UNSAFE_SMS_copySpritestoSAT(); SMS_setBGScrollY(shake?(shake--&1)<<1:0); draw_world(); defer=0; music(); if(palreq){palreq=0;sprite_pal(ptype,5);}
	hud(0);
}
void msg(const char*s){ u8 i; SMS_setNextTileatXY(0,2); for(i=0;i<32;i++)SMS_setTile(T_SKY); if(s)center(2,s); }
void clear_buf(void){ pw=part=0; sp.fr=se.fr=0xffff; sp.cur=se.cur=0; sp.n=se.n=0; }
void load_common(void){ SMS_saveROMBank(); SMS_mapROMBank(com_bank[1]); SMS_loadTiles((const void*)com_ptr[1],T_FONT,40*32); SMS_mapROMBank(com_bank[0]); SMS_loadTiles((const void*)com_ptr[0],T_FX+22,NFX*32); SMS_mapROMBank(com_bank[4+arena]); SMS_loadTiles((const void*)com_ptr[4+arena],T_FX,22*32); SMS_restoreROMBank(); }
void setup_arena(void){
	u8 i; SMS_displayOff(); nosprites();
	arena=stage&3; wind=0; SMS_mapROMBank(pan_tb[arena]); SMS_loadTiles((const void*)pan_tp[arena],T_PAN,NPAN*32);
	SMS_mapROMBank(com_bank[2]); SMS_loadTiles((const void*)com_ptr[2],T_FLOOR,104*32); load_common(); SMS_loadBGPalette(pan_pal+((u16)arena<<4)); sprite_pal(ptype,etype==ptype?6:etype);
	for(i=0;i<2;i++)fillrow(i,T_FONT); for(i=2;i<4;i++)fillrow(i,T_SKY); for(i=24;i<28;i++)fillrow(i,T_FONT);
	SMS_VDPturnOnFeature(VDPFEATURE_HIDEFIRSTCOL|VDPFEATURE_LOCKHSCROLL); clear_buf();
}
void pausechk(void){ u8 t; if(SMS_queryPauseRequested()){ SMS_resetPauseRequest(); if(mode>=MO_TRAIN){quit=1;return;} t=mu_on; quiet(); PSGSFXStop(); msg("PAUSE"); while(!SMS_queryPauseRequested())SMS_waitForVBlank(); SMS_resetPauseRequest(); msg(0); mu_on=t; vbl=0; } }
/* returns 1 if player wins */
u8 fight(void){
	u8 k,c,t; char b[8]={'R','O','U','N','D',' ','1',0}; if(mode==MO_SURVIVAL)round_no=1+wins%9; b[6]='0'+round_no;
	SMS_mapROMBank(BK_COMBAT); play(etype==K_BOSS?M_BOSS:arena); begin_fight(); panredraw=1; put(1,0,names[ptype]); if(etype==K_BOSS)put(27,0,"LORD"); else put(31-slen(names[etype]),0,names[etype]); aim_cam(); hud(1); for(t=0;t<5;t++)draw_sprites(); vbl=1; present(); SMS_displayOn(); 
	for(t=0;t<56;t++){ if(t==0)msg(etype==K_BOSS?"FURNACE LORD":b); if(t==36)msg("IGNITE"); draw_sprites(); present(); }
	msg(0); SMS_resetPauseRequest();
	for(;;){
		pausechk(); frames30++;
		k=SMS_getKeysStatus(); c=(u8)(k&63); 
		if(over)c=0;
		if(quit)return 0;
		SMS_mapROMBank(BK_COMBAT); combat(c);
		if(mode==MO_TUTOR){ if(msgt>1)msgt--; SMS_mapROMBank(BK_MENU); tutor(); } else if(msgt&&!--msgt&&!over)msg(0);
		if(mode>=MO_TRAIN){ secs=99; tick=0; if(en.hp<25)en.hp=100; if(pl.fury<100)pl.fury++; }
		draw_sprites(); present();
		if(!over){ if(++tick>=(etype==K_BOSS?45:30)){tick=0;if(secs)secs--;}
			if(!pl.hp||!en.hp||!secs){ over=1; quiet(); if(secs)PSGSFXPlay(sfx_boom,SFX_CHANNELS2AND3); if(!secs&&etype==K_BOSS&&!bossp)pl.hp=0; if(pl.hp>=en.hp)score+=pl.hp+secs; msg(!secs?"TIME UP":"BURNT OUT"); } }
		else { over++; if(over<50){Mech*l=pl.hp>=en.hp?&en:&pl; if(!(over&7)&&!l->hp){boomt=6;boomx=l->x+(((int)rnd()-128)<<1);boomz=l->z;boomy=(int)rnd()<<2;}}
			if(over==56){ if(pl.hp>=en.hp){msg("ROUND WON");play(M_WIN);}else{msg("ROUND LOST");play(M_LOSE);} }
			if(over>130)break; }
	}
	return pl.hp>=en.hp;
}
void plain(void){ SMS_displayOff(); nosprites(); SMS_VDPturnOffFeature(VDPFEATURE_HIDEFIRSTCOL|VDPFEATURE_LOCKHSCROLL); SMS_setBGScrollX(0); load_common(); cls(); SMS_setBGPaletteColor(0,0); SMS_setBGPaletteColor(1,RGB(3,3,3)); SMS_setBGPaletteColor(14,RGB(3,2,0)); SMS_setBGPaletteColor(15,RGB(3,0,0)); }
void num5(u8 x,u8 y,u16 v){ u8 i; for(i=5;i;i--){ SMS_setTileatXY(x+i-1,y,T_FONT+1+v%10); v/=10; } }
/* battery save: best score and the fourth machine */
void save_game(void){ SMS_saveROMBank(); SMS_enableSRAM(); SMS_SRAM[0]='K';SMS_SRAM[1]='S';SMS_SRAM[2]=(u8)best;SMS_SRAM[3]=best>>8;SMS_SRAM[4]=unlocked;SMS_SRAM[5]=(u8)best^(u8)(best>>8)^unlocked^0x5A; SMS_disableSRAM(); SMS_restoreROMBank(); }
void load_game(void){ SMS_enableSRAM(); best=0;unlocked=0; if(SMS_SRAM[0]=='K'&&SMS_SRAM[1]=='S'&&(SMS_SRAM[2]^SMS_SRAM[3]^SMS_SRAM[4]^0x5A)==SMS_SRAM[5]){best=SMS_SRAM[2]|((u16)SMS_SRAM[3]<<8);unlocked=SMS_SRAM[4]&1;} SMS_disableSRAM(); }
void title(void){
	u8 t=0; gmode=0; SMS_displayOff(); nosprites(); SMS_VDPturnOffFeature(VDPFEATURE_HIDEFIRSTCOL|VDPFEATURE_LOCKHSCROLL); SMS_setBGScrollX(0);
	SMS_mapROMBank(title_tb); SMS_loadTiles((const void*)title_tp,0,T_FONT*32); SMS_loadTiles((const void*)(title_tp+T_FONT*32),T_FONT+40,(400-T_FONT)*32);
	SMS_mapROMBank(com_bank[1]); SMS_loadTiles((const void*)com_ptr[1],T_FONT,40*32); SMS_mapROMBank(title_mb); SMS_loadTileMap(0,0,(const void*)title_mp,1536);
	SMS_loadBGPalette(title_pal); SMS_displayOn(); play(M_TITLE); keysup();
	for(;;){ SMS_waitForVBlank(); seed+=257; t++; if(!(t&31)){ if(t&32)center(22,"PRESS BUTTON 1"); else center(22,"              "); } if(SMS_getKeysStatus()&PORT_A_KEY_1)break; }
	PSGSFXPlay(sfx_sel,SFX_CHANNEL2);
}
void main(void){
	u16 i; u8 k; level=1; mode=0; load_game(); for(i=0;i<256;i++){u8 a=i,b=0,j;for(j=0;j<8;j++){b=(b<<1)|(a&1);a>>=1;}brv[i]=b;}
	SMS_useFirstHalfTilesforSprites(1); SMS_setSpriteMode(SPRITEMODE_TALL); SMS_setBackdropColor(0); seed=0x1D2B; sel=0;
	SMS_setFrameInterruptHandler(isr); SMS_VDPturnOnFeature(VDPFEATURE_FRAMEIRQ);
	for(;;){
		title();
		for(;;){ SMS_mapROMBank(BK_MENU); menu(); if(mode==MO_TUTOR)ptype=0; else select(); stage=0; score=0; wins=0; quit=0; pl.fury=en.fury=0;
		if(mode==MO_ARCADE){
			while(stage<4){
				diff=stage+(level==2); etype=stage==3?K_BOSS:(ptype+1+stage)&3;
				quiet(); SMS_mapROMBank(BK_MENU); intro(); pwins=ewins=0; round_no=1; gmode=3; en.fury=0; setup_arena();
				while(pwins<2&&ewins<2){ if(fight())pwins+=etype==K_BOSS?2:1; else ewins+=etype==K_BOSS?2:1; round_no++; SMS_displayOff(); SMS_setBGScrollY(0); }
				quiet(); SMS_mapROMBank(BK_MENU); if(pwins>=2)stage++; else {score>>=1;if(!cont())break;}
			}
			if(stage==4)ending();
		} else if(mode==MO_SURVIVAL){
			for(;;){ diff=wins>>1; if(level==2)diff++; if(diff>4)diff=4; etype=(wins&3)==3?K_BOSS:(ptype+1+wins)&3; quiet(); SMS_mapROMBank(BK_MENU); intro(); gmode=3; en.fury=0; setup_arena();
				k=fight(); SMS_displayOff(); SMS_setBGScrollY(0); quiet(); if(!k)break; wins++; stage=wins; }
			SMS_mapROMBank(BK_MENU); result();
		} else { diff=1; etype=(ptype+1)&3; gmode=3; round_no=1; setup_arena(); fight(); SMS_displayOff(); SMS_setBGScrollY(0); quiet(); }
		if(score>best){best=score;save_game();}
		play(M_TITLE); }
	}
}
