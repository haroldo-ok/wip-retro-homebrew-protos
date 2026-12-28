/* BOUNDWELL - an original bounce-exploration game for the Sega Master System */
#include "SMSlib.h"
#include "logic.h"
#include "sprpal.h"
#include "outline.h"
#define BANK slot2
__sfr __at 0xBF VDPC; __sfr __at 0xBE VDPD; __sfr __at 0x7F PSG;
__at 0xFFFF volatile u8 slot2;
#define SPRBANK 3
#define TABBANK 2
#define NT_A 0x7800   /* 0x3800|0x4000 */
#define NT_B 0x7000
#define VT(t) (0x4000|((t)*32))
#define BASE_A 16
#define BASE_B 164
#define T_CRAFT 352
#define T_RING 364
#define T_COIL 368
#define SPRD ((const u8*)0x8000)
#define COILOFS 11520
#define RINGOFS 14080
#define FONTOFS 14208
#define NFONT 45

extern unsigned char SpriteTableY[64]; extern unsigned char SpriteTableXN[128];
static s8 clampb(s16 v){ return v>127?127:v<-127?-127:(s8)v; }
/* ---------- view decoder (Z80) ---------- */
const u8 *d_src; u16 d_map,d_tile,d_addr; u8 d_mir,d_fl,d_col;
u8 rc1[33],rc2[55];
static const u8 ri1[33]={0x5E,0x2C,0x7B,0xE6,0,0xEE,0,0xD3,0xBE,0x7B,0xE6,0,0xEE,0,0xD3,0xBE,0x7B,0xE6,0,0xEE,0,0xD3,0xBE,0x7B,0xE6,0,0xEE,0,0xD3,0xBE,0x10,0xE0,0xC9};
#define R2 0x7B,0xE6,0,0x4F,0x7A,0xE6,0,0xA9,0xEE,0,0xD3,0xBE
static const u8 ri2[55]={0x5E,0x23,0x56,0x23,R2,R2,R2,R2,0x10,0xCA,0xC9};
void dec_view(void) __naked {
__asm
	push	ix
	ld	hl,(_d_src)
	ld	ix,(_d_map)
dloop:
	ld	a,(hl)
	inc	hl
	or	a
	jp	m,dtile
	ld	c,a
	and	#7
	jr	nz,1$
	ld	a,(hl)
	inc	hl
1$:	ld	b,a
	ld	a,c
	rrca
	rrca
	rrca
	and	#15
	ld	c,a
	push	hl
	push	ix
	pop	hl
	ld	a,(_d_mir)
	or	a
	jr	z,2$
	ld	e,b
	dec	e
	sla	e
	ld	a,l
	sub	e
	ld	l,a
	push	hl
	dec	hl
	dec	hl
	call	dwrap
	ex	(sp),hl
	pop	ix
	jr	3$
2$:	ld	e,b
	ld	d,#0
	add	ix,de
	add	ix,de
3$:	di
	ld	a,l
	out	(#0xBF),a
	ld	a,h
	out	(#0xBF),a
4$:	ld	a,c
	out	(#0xBE),a
	nop
	nop
	nop
	ld	a,#0
	out	(#0xBE),a
	djnz	4$
	ei
	pop	hl
	jp	dloop
dwrap:	ld	a,l
	and	#63
	cp	#62
	ret	nz
	ld	de,#128
	add	hl,de
	ret
dtile:	cp	#0xFF
	jp	nz,5$
	pop	ix
	ret
5$:	cp	#0xE0
	jr	c,6$
	and	#3
	ld	(_d_fl),a
	ld	e,(hl)
	inc	hl
	ld	d,#0
	push	hl
	ld	hl,(_d_base)
	add	hl,de
	ex	de,hl
	jp	putcell
6$:	cp	#0xC0
	jp	nc,d3col
	ld	d,a
	and	#7
	ld	b,a
	ld	c,(hl)
	inc	hl
	bit	3,d
	jr	nz,keepcol
	ld	e,(hl)
	inc	hl
	jr	gotcol
keepcol:
	ld	a,(_d_col)
	ld	e,a
gotcol:
	push	hl
	ld	a,d
	rrca
	rrca
	rrca
	rrca
	and	#3
	ld	(_d_fl),a
	ld	l,c
	ld	h,b
	add	hl,hl
	add	hl,hl
	add	hl,hl
	set	6,h
	push	hl
	ld	hl,#_d_col
	ld	a,(hl)
	cp	e
	jr	z,samecol
	ld	(hl),e
	ld	a,e
	and	#15
	add	a,a
	add	a,a
	add	a,#0x80
	ld	l,a
	ld	h,#0x7F
	ld	a,(hl)
	ld	(_rc1+6),a
	inc	l
	ld	a,(hl)
	ld	(_rc1+13),a
	inc	l
	ld	a,(hl)
	ld	(_rc1+20),a
	inc	l
	ld	a,(hl)
	ld	(_rc1+27),a
	ld	a,e
	rrca
	rrca
	rrca
	rrca
	xor	e
	and	#15
	add	a,a
	add	a,a
	add	a,#0x80
	ld	l,a
	ld	a,(hl)
	ld	(_rc1+4),a
	inc	l
	ld	a,(hl)
	ld	(_rc1+11),a
	inc	l
	ld	a,(hl)
	ld	(_rc1+18),a
	inc	l
	ld	a,(hl)
	ld	(_rc1+25),a
samecol:
	pop	hl
	ld	de,(_d_addr)
	di
	ld	a,e
	out	(#0xBF),a
	ld	a,d
	out	(#0xBF),a
	ld	b,#8
	call	_rc1
	ei
newtile:
	ld	hl,(_d_addr)
	ld	de,#32
	add	hl,de
	ld	(_d_addr),hl
	ld	de,(_d_tile)
	inc	de
	ld	(_d_tile),de
	dec	de
putcell:
	ld	a,(_d_mir)
	ld	b,a
	ld	a,(_d_fl)
	xor	b
	add	a,a
	or	d
	ld	d,a
	push	ix
	pop	hl
	di
	ld	a,l
	out	(#0xBF),a
	ld	a,h
	out	(#0xBF),a
	ld	a,e
	out	(#0xBE),a
	ld	a,b
	or	a
	nop
	ld	a,d
	nop
	nop
	out	(#0xBE),a
	ei
	jr	z,7$
	dec	hl
	dec	hl
	call	dwrap
	push	hl
	pop	ix
	pop	hl
	jp	dloop
7$:	inc	ix
	inc	ix
	pop	hl
	jp	dloop
d3col:
	xor	a
	ld	(_d_fl),a
	ld	b,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	push	hl
	ld	h,#0x7F
	ld	a,b
	rrca
	rrca
	and	#0x3C
	add	a,#0x80
	ld	l,a
	ld	a,(hl)
	ld	(_rc2+13),a
	inc	l
	ld	a,(hl)
	ld	(_rc2+25),a
	inc	l
	ld	a,(hl)
	ld	(_rc2+37),a
	inc	l
	ld	a,(hl)
	ld	(_rc2+49),a
	ld	a,b
	and	#15
	add	a,a
	add	a,a
	add	a,#0x80
	ld	l,a
	ld	a,(hl)
	ld	(_rc2+6),a
	inc	l
	ld	a,(hl)
	ld	(_rc2+18),a
	inc	l
	ld	a,(hl)
	ld	(_rc2+30),a
	inc	l
	ld	a,(hl)
	ld	(_rc2+42),a
	ld	a,c
	add	a,a
	add	a,a
	add	a,#0x80
	ld	l,a
	ld	a,(hl)
	ld	(_rc2+10),a
	inc	l
	ld	a,(hl)
	ld	(_rc2+22),a
	inc	l
	ld	a,(hl)
	ld	(_rc2+34),a
	inc	l
	ld	a,(hl)
	ld	(_rc2+46),a
	pop	hl
	ld	de,(_d_addr)
	di
	ld	a,e
	out	(#0xBF),a
	ld	a,d
	out	(#0xBF),a
	ld	b,#8
	call	_rc2
	ei
	push	hl
	jp	newtile
__endasm;
}
u16 d_base;

/* ---------- state ---------- */
enum {M_IDLE,M_PLAY};
volatile u8 mode,frames; volatile u8 ready,flipping,fliphold,vbusy; u8 pend,newf,c_sx,c_sy,c_ry; u8 front;
typedef struct {u8 lvl,h,gx,gz;} Cam;
Cam cur,nxt,want; u8 geomv;
u8 nan_,nan2; u8 anA[2][48]; u8 ancur,ann[2];          /* sx,sy,size,id  (max 12) */
u8 palbuf[16],palnew,flash,r2new;
u8 relaxed,timer,tfrac; u16 score; u8 cleared,dead,paused;
u8 hud[64],hudpos,compass;
u8 craftf,craftup,coilf,viewq;
u16 views_shown; u8 isr_late;

/* ---------- occlusion: platforms can cover the craft, which then shows as a see-through ghost ----------
   Every view lists the platforms that may stand in front of the craft, each with its silhouette. */
#define MAXOCC 5
#define CROWS 18            /* craft pixels live in sprite rows 14..31 */
typedef struct { const u8*plat; u8*span; u8 under,fl,y0,y1; } Occ;
u8 onum[2]; Occ occs[2][MAXOCC];
u8 ospan[2][MAXOCC][352];   /* left edge per screen row, then right edge */
u8 cmask[3*CROWS],cbuf[384],m_any,ghost,ringdim;
const u8 *e_src; u8 *e_dst; u8 e_rows,e_xor;
const u8 *m_l; u8 *m_m; u8 m_n,m_sx;
const u8 *b_src,*b_out; u8 b_cols;
__at(0xDC00) u8 mtab[208];  /* page aligned: 'right of' masks at 0, 'left of' masks at 128 */
/* expand one edge chain {rows,x,slope} into a byte per row */
void expand(void) __naked {
__asm
	push	ix
	ld	ix,(_e_dst)
	ld	hl,(_e_src)
exseg:	ld	b,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	e,(hl)
	inc	hl
	ld	a,(hl)
	inc	hl
	push	hl
	ld	h,d
	ld	l,#0x80
	ld	d,a
	ld	a,(_e_xor)
	ld	c,a
	ld	a,(_e_rows)
	sub	b
	ld	(_e_rows),a
exrow:	ld	a,h
	xor	c
	ld	0 (ix),a
	inc	ix
	add	hl,de
	djnz	exrow
	pop	hl
	ld	a,(_e_rows)
	or	a
	jr	nz,exseg
	ld	(_e_src),hl
	pop	ix
	ret
__endasm; }
/* add one silhouette (m_n rows) to the craft-sized coverage mask */
void addmask(void) __naked {
__asm
	push	ix
	ld	ix,(_m_m)
	ld	hl,(_m_l)
	ld	a,(_m_n)
	ld	b,a
	ld	a,(_m_sx)
	ld	c,a
amrow:	ld	a,(hl)
	sub	c
	jr	nc,1$
	xor	a
1$:	cp	#24
	jr	nc,amskip
	ld	e,a
	push	hl
	push	bc
	ld	bc,#176
	add	hl,bc
	pop	bc
	ld	a,(hl)
	pop	hl
	sub	c
	jr	c,amskip
	cp	#24
	jr	c,2$
	ld	a,#23
2$:	ld	d,a
	push	hl
	ld	a,e
	add	a,a
	add	a,e
	ld	l,a
	ld	h,#0xDC
	ld	a,d
	add	a,a
	add	a,d
	add	a,#128
	ld	e,a
	ld	d,h
	ld	a,(de)
	and	(hl)
	or	0 (ix)
	ld	0 (ix),a
	inc	l
	inc	e
	ld	a,(de)
	and	(hl)
	or	18 (ix)
	ld	18 (ix),a
	inc	l
	inc	e
	ld	a,(de)
	and	(hl)
	or	36 (ix)
	ld	36 (ix),a
	pop	hl
	ld	a,#1
	ld	(_m_any),a
amskip:	inc	hl
	inc	ix
	djnz	amrow
	pop	ix
	ret
__endasm; }
/* craft picture -> cbuf; covered pixels become a white outline with a checkered see-through body */
void blend(void) __naked {
__asm
	push	ix
	push	iy
	ld	hl,(_b_src)
	ld	de,#_cbuf+56
	ld	ix,#_cmask
	ld	iy,(_b_out)
	ld	a,#3
	ld	(_b_cols),a
blcol:	ld	a,#9
	ex	af,af'
blrow:
	ld	a,0 (ix)
	or	a
	jr	z,bcp1
	ld	b,a
	and	0 (iy)
	ld	c,a
	ld	a,0 (iy)
	cpl
	and	#0xAA
	cpl
	and	b
	cpl
	ld	b,a
	ld	a,(hl)
	and	b
	or	c
	ld	(de),a
	inc	hl
	inc	de
	ld	a,(hl)
	and	b
	ld	(de),a
	inc	hl
	inc	de
	ld	a,(hl)
	and	b
	ld	(de),a
	inc	hl
	inc	de
	ld	a,(hl)
	and	b
	ld	(de),a
	inc	hl
	inc	de
	jr	bnx1
bcp1:	ldi
	ldi
	ldi
	ldi
bnx1:	inc	ix
	inc	iy
	ld	a,0 (ix)
	or	a
	jr	z,bcp2
	ld	b,a
	and	0 (iy)
	ld	c,a
	ld	a,0 (iy)
	cpl
	and	#0x55
	cpl
	and	b
	cpl
	ld	b,a
	ld	a,(hl)
	and	b
	or	c
	ld	(de),a
	inc	hl
	inc	de
	ld	a,(hl)
	and	b
	ld	(de),a
	inc	hl
	inc	de
	ld	a,(hl)
	and	b
	ld	(de),a
	inc	hl
	inc	de
	ld	a,(hl)
	and	b
	ld	(de),a
	inc	hl
	inc	de
	jr	bnx2
bcp2:	ldi
	ldi
	ldi
	ldi
bnx2:	inc	ix
	inc	iy
	ex	af,af'
	dec	a
	jp	z,blend1
	ex	af,af'
	jp	blrow
blend1:	ld	bc,#56
	add	hl,bc
	ex	de,hl
	add	hl,bc
	ex	de,hl
	ld	a,(_b_cols)
	dec	a
	ld	(_b_cols),a
	jp	nz,blcol
	pop	iy
	pop	ix
	ret
__endasm; }
/* q: quarter turns of the shown view; sx,sy: sprite corner; sc: depth scale; ry: ring row */
void clrmask(void) __naked {
__asm
	ld	hl,#_cmask
	ld	de,#_cmask+1
	ld	bc,#53
	ld	(hl),#0
	ldir
	ret
__endasm; }
void occlude(u8 q,u8 sx,u8 sy,u8 sc,u8 ry){
 u8 x=px>>8,z=pz>>8,y=py>>8,o,f,top,t,r0,r1; const u8*p; const Occ*oc; const u8*sp;
 m_any=0; ringdim=0; o=onum[ancur]; if(!o)return;
 for(;q;q--){t=x;x=255-z;z=t;}
 clrmask(); m_sx=sx;
 for(oc=occs[ancur];o;o--,oc++){
  p=oc->plat; f=oc->fl;
  /* outside a face the camera can see = in front of the platform */
  if(f&3){ if(f&1){if(x<p[0])continue;} else if(x>p[1])continue; }
  if(f&12){ if(f&4){if(z<p[2])continue;} else if(z>p[3])continue; }
  top=p[4]; r0=oc->y0; r1=oc->y1;
  if(oc->under){ if(y<235&&(u8)(y+21)<top)continue; }
  else {
   if(shadow_y<top&&ry>=r0&&ry<=r1){ sp=oc->span+ry; t=sx+12; if(t>=sp[0]&&t<=sp[176])ringdim=1; }
   if(y>=top)continue;
   t=48+(u8)(umul8((cur.lvl?170:98)-top,sc)>>6); if(t>r0)r0=t;    /* parts above its top stay clear */
  }
  t=sy+14; if(t>r0)r0=t; t+=CROWS-1; if(t<r1)r1=t;
  if(r0>r1)continue;
  m_l=oc->span+r0; m_m=cmask+(u8)(r0-sy-14); m_n=r1-r0+1; addmask();
 }
}
/* themes: void, 4 walls, 4 tops, side light, side dark, floor */
#define K(r,g,b) ((r)|((g)<<2)|((b)<<4))
static const u8 theme[8][12]={
 {K(0,0,1),K(2,0,1),K(0,1,2),K(1,0,2),K(0,1,1), K(3,1,0),K(0,3,1),K(1,2,3),K(3,1,3),K(2,2,2),K(1,1,1),K(0,0,2)},
 {K(0,1,0),K(0,2,1),K(1,1,0),K(0,1,2),K(1,2,0), K(3,3,1),K(3,1,1),K(2,1,3),K(1,3,3),K(2,2,2),K(1,1,1),K(0,1,1)},
 {K(1,0,0),K(3,1,0),K(2,0,0),K(2,1,0),K(2,0,1), K(1,3,3),K(3,3,1),K(1,3,1),K(3,2,3),K(2,2,2),K(1,1,1),K(1,0,1)},
 {K(0,0,1),K(0,2,3),K(0,1,3),K(1,1,3),K(0,1,2), K(3,2,1),K(3,3,0),K(3,1,1),K(1,3,1),K(3,3,3),K(1,1,1),K(0,0,2)},
 {K(1,0,1),K(2,1,3),K(2,0,2),K(1,0,2),K(3,0,2), K(3,3,1),K(1,3,2),K(1,2,3),K(3,2,1),K(2,2,2),K(1,1,1),K(1,0,2)},
 {K(0,0,0),K(1,1,1),K(0,1,2),K(1,1,2),K(0,1,1), K(3,0,0),K(3,3,0),K(0,3,0),K(0,3,3),K(2,2,2),K(0,0,1),K(0,0,1)},
 {K(1,0,0),K(1,2,1),K(2,2,0),K(2,1,0),K(1,1,0), K(3,1,2),K(1,3,3),K(3,3,1),K(1,2,3),K(2,2,2),K(1,1,1),K(2,1,0)},
 {K(0,0,1),K(2,2,3),K(1,2,3),K(2,1,2),K(1,1,2), K(3,1,1),K(1,3,1),K(3,3,1),K(3,2,0),K(3,3,3),K(1,1,1),K(1,1,2)},
};
void build_pal(u8 q){
 const u8*t=theme[L.pal]; u8 i,w;
 palbuf[0]=t[0];
 for(i=0;i!=4;i++){ w=(i+q)&3; palbuf[1+i]=t[1+w]; palbuf[9+i]=t[5+w];
  palbuf[5+i]=(door_open&&w==L.door)?(flash?K(3,3,3):K(3,3,0)):t[10]; }
 if(q&1){palbuf[13]=t[10];palbuf[14]=t[9];}else{palbuf[13]=t[9];palbuf[14]=t[10];}
 palbuf[15]=t[11]; palnew=1;
}
/* ---------- sound: original tune + effects ---------- */
static const u16 note[36]={855,807,761,719,678,640,604,570,538,508,480,453,428,404,381,360,339,320,302,285,269,254,240,226,214,202,190,180,170,160,151,143,135,127,120,113};
/* index 0 = C3 */
static const u8 bass[16]={9,9,5,5,0,0,7,7,2,2,9,9,5,7,4,4};
static const u8 chord[16][4]={{21,24,28,31},{21,28,24,31},{17,21,24,28},{17,24,21,28},{16,19,24,31},{16,24,19,28},{19,23,26,31},{19,26,23,29},
 {14,21,24,29},{14,24,21,29},{21,24,28,33},{21,28,24,33},{17,21,24,29},{19,23,26,31},{16,20,23,28},{16,23,20,26}};
static const u8 lead[64]={0,0,0,0,33,0,31,0,29,0,0,28,0,0,0,0,0,0,31,0,28,0,26,0,24,0,0,26,0,0,0,0,
 0,0,29,0,28,0,26,0,28,0,0,24,0,0,21,0,0,0,24,0,26,0,28,0,29,28,0,26,28,0,0,0};
u8 mu_t,mu_s,mu_b,v0,v1,v2,sfx,sfxt; 
static void tone(u8 ch,u16 n){ PSG=0x80|(ch<<5)|((u8)n&15); PSG=(u8)(n>>4)&63; }
static void vol(u8 ch,u8 v){ PSG=0x90|(ch<<5)|v; }
void sound(void){
 if(!mu_t){ mu_t=9; 
  if(!(mu_s&7)){tone(0,note[bass[mu_b]]);v0=5;}
  tone(1,note[chord[mu_b][mu_s&3]]); v1=8;
  if(!sfx){u8 n=lead[((mu_b&7)<<3)|(mu_s>>0&7)]; if(n&&(mu_b&8||mode==M_IDLE)){tone(2,note[n]);v2=6;}}
  if(++mu_s==8){mu_s=0;mu_b=(mu_b+1)&15;}
 }
 mu_t--;
 if(!(frames&3)){ if(v1<15)v1++; if(!(frames&7)){if(v2<15)v2++; if(v0<11)v0++;} }
 vol(0,v0);vol(1,v1);
 if(sfx){
  switch(sfx){
   case 1: tone(2,500-(power<<5)-((u16)sfxt<<4)); vol(2,3+(sfxt>>1)); break;          /* bounce: rising boing */
   case 2: tone(2,(sfxt&4)?113:151); vol(2,2+(sfxt>>2)); break;                        /* coil */
   case 3: tone(2,note[24+((sfxt>>2)&3)*3]); vol(2,2+(sfxt>>3)); break;               /* door opens */
   case 4: tone(2,300-((u16)sfxt<<2)); vol(2,2+(sfxt>>3)); break;                      /* exit */
   case 5: tone(2,300+((u16)sfxt<<4)); vol(2,2+(sfxt>>2)); break;                      /* time out */
  }
  if(++sfxt>=((sfx<=1)?14:(sfx==2)?22:40)){sfx=0;v2=15;}
 } else vol(2,v2);
}
static void play(u8 n){ if(n>=sfx){sfx=n;sfxt=0;} }

/* ---------- text ---------- */
static u8 glyph(u8 c){
 if(c==' ')return 0; if(c>='0'&&c<='9')return c-47; if(c>='A'&&c<='Z')return c-54;
 switch(c){case '/':return 37;case '!':return 38;case ':':return 39;case '-':return 40;case '.':return 41;} return c&63; }
static void put(u8 pos,const char*s){ while(*s)hud[pos++]=glyph(*s++); }
static void num(u8 pos,u16 v,u8 n){ while(n--){hud[pos+n]=1+v%10;v/=10;} }
static u8 g2t(u8 g){ return g<40?(u8)(312-256+g):(u8)(432-256+g-40); }
void hudcell(u8 i){
 u16 a=0x7800+22*64+((u16)i<<1); u8 g=hud[i],t,f=9; 
 if(g>=64){ f|=(g&0x30)>>3; g=42+(g&3); }   /* arrows: 64|flips(16=h,32=v)|n */
 t=g2t(g);
 VDPC=(u8)a;VDPC=a>>8;VDPD=t;__asm__("nop\nnop\nnop\nnop\nnop");VDPD=f;
 a-=0x800; __asm__("nop\nnop"); VDPC=(u8)a;VDPC=a>>8;VDPD=t;__asm__("nop\nnop\nnop\nnop\nnop");VDPD=f;
}
static void hudall(void){u8 i;for(i=0;i!=64;i++)hudcell(i);}
static void hudclr(void){u8 i;for(i=0;i!=64;i++)hud[i]=0;}

/* ---------- frame interrupt ---------- */
void compute_compass(void){
 s16 tx,tz,f,r; u8 i,q,b; const u8*p; static u8 best;
 if(door_open){ s8 u=door_u[L.geom]; switch(L.door){case 0:tx=u;tz=127;break;case 1:tx=127;tz=-u;break;case 2:tx=-u;tz=-127;break;default:tx=-127;tz=u;} }
 else { /* lowest-numbered nearest coil: cheap Manhattan search */
  u8 bd=255,x=px>>8,z=pz>>8,cx,cz,dd; u16 m=1; b=0; p=gp;
  for(i=0;i!=16;i++,p+=5,m<<=1) if(coils_left&m){ cx=(p[0]>>1)+(p[1]>>1); cz=(p[2]>>1)+(p[3]>>1);
    dd=((x>cx?x-cx:cx-x)>>1)+((z>cz?z-cz:cz-z)>>1)+(p[4]>>2); if(dd<bd){bd=dd;b=i;tx=cx;tz=cz;} }
  best=b; tx-=128;tz-=128; }
 tx-=(s16)(px>>8)-128; tz-=(s16)(pz>>8)-128; tx>>=1;tz>>=1;
 i=hd>>2; f=(tx*sn[i]+tz*sn[i+16])>>4; r=(tx*sn[i+16]-tz*sn[i])>>4; 
 q=64; if(L.mirror)r=-r; if(r<0){q|=16;r=-r;} if(f<0){q|=32;f=-f;}
 if(f>r*2)q&=0xEF; else if(r>f*2)q=(q&0xDF)|2; else q|=1;
 compass=q;
}

static u8 satn; static u8*satp;
#define SPR(X,Y,T) { SpriteTableY[satn++]=(u8)((Y)-1); *satp++=(X); *satp++=(T); }
void frame(void){
 u8 save=slot2,i,n,a; const u8*p; s16 dx,dz,dep,lat; u8 sx,sy; s8 rel; u8 sc;
 frames++;
 slot2=SPRBANK;
 if(mode==M_PLAY){
  if(flipping){ VDPC=r2new;VDPC=0x82; flipping=0; vbusy=0; views_shown++; }
  UNSAFE_SMS_VRAMmemcpy32(0x3F00,SpriteTableY); UNSAFE_SMS_VRAMmemcpy64(0x3F80,SpriteTableXN);
  if(palnew){ VDPC=0;VDPC=0xC0; for(i=0;i!=16;i++)VDPD=palbuf[i]; palnew=0; }
  if(craftup){ UNSAFE_SMS_VRAMmemcpy(T_CRAFT*32,ghost?cbuf:SPRD+((u16)craftf<<7)*3,384); craftup=0; }
  /* coils: one size per frame */
  a=frames&3; if(a){ const u8*c=SPRD+COILOFS+(u16)coilf*320; if(a==1)UNSAFE_SMS_VRAMmemcpy(T_COIL*32,c,128); else if(a==2)UNSAFE_SMS_VRAMmemcpy(T_COIL*32+128,c+128,128); else UNSAFE_SMS_VRAMmemcpy(T_COIL*32+256,c+256,64); }
  __asm__("di");   /* the library's VRAM copies re-enable interrupts: this handler must never nest */
  hudcell(hudpos); hudpos=(hudpos+1)&63; hudcell(hudpos); hudpos=(hudpos+1)&63;
  /* pause */
  if(SMS_queryPauseRequested()){SMS_resetPauseRequest();paused^=1;vol(0,15);vol(1,15);vol(2,15);put(44,paused?"PAUSED":"      ");}
  if(paused){slot2=save;return;}
  /* logic */
  if(!cleared&&!dead){
   u16 k=SMS_getKeysStatus();
   tick((u8)k&63);
   if(ev_bounce){ev_bounce=0;play(1);}
   if(ev_coil){ev_coil=0;score+=10;play(2); a=hud[17]; hud[17]=a-1;}
   if(ev_open){ev_open=0;play(3);put(40,"DOOR IS OPEN!");}
   if(door_open&&!(frames&7)){flash^=1;if(!pend&&!fliphold)build_pal(viewq);}
   if(ev_exit){cleared=1;play(4);}
   if(!relaxed&&++tfrac==60){tfrac=0;if(timer)timer--;num(26,timer,2);if(!timer){dead=1;play(5);}}
   a=frames&31; if(a==5)compute_compass(); else if(a==6)hud[31]=compass; else if(a==7)num(33,score,5);
  }
  want.lvl=camlvl; a=hd+8; if(turn==1)a-=9; else if(turn==2)a+=9; want.h=a>>4;
  /* aim the picture where the craft will be when it appears */
  { u8 x=px>>8,z=pz>>8; if(spd>200){ a=hd>>2; x+=sn[a]>>3; z+=sn[a+16]>>3; } want.gx=cellof[x]; want.gz=cellof[z]; }
  /* While the craft is covered its picture takes two frames: masks first, compositing second. */
  sx=c_sx; sy=c_sy; dz=c_ry;
  if(pend){ pend=0; b_src=SPRD+((u16)craftf<<7)*3+56; b_out=outline+(u16)craftf*54; blend(); ghost=1; craftup=1; goto build; }
  /* choose camera for the picture that the next blank will show */
  if(ready){ cur=nxt; ancur^=1; viewq=cur.h>>2; ready=0; fliphold=1; }
  a=cur.h<<2;
  dx=(s16)(u8)(px>>8)-cellc[cur.gx]; dz=(s16)(u8)(pz>>8)-cellc[cur.gz];
  { s8 ax=clampb(dx),az=clampb(dz); dep=120+((ssmul(ax,sn[a])+ssmul(az,sn[a+16]))>>6); lat=(ssmul(ax,sn[a+16])-ssmul(az,sn[a]))>>6; }
  if(dep<60)dep=60; else if(dep>255)dep=255;
  sc=recip[(u8)dep]; dx=128+(smul8(clampb(lat),sc)>>6); if(L.mirror)dx=255-dx;
  if(dx<14)dx=14; else if(dx>242)dx=242; sx=dx;
  i=cur.lvl?170:98;

  a=(u8)(py>>8); dz=(a>i)?48-(s16)(umul8(a-i,sc)>>6):48+(s16)(umul8(i-a,sc)>>6);
  if(dz<30)dz=30; else if(dz>175)dz=175; sy=dz;
  rel=(s8)(hd-(cur.h<<4)); if(L.mirror)rel=-rel;
  n=2; if(rel<-10)n=0; else if(rel<-3)n=1; else if(rel>10)n=4; else if(rel>3)n=3;
  if(sy>118)a=0; else if(sy>76)a=5; else a=10;
  n+=a; if(squash)n+=15;
  if(n!=craftf){craftf=n;newf=1;}
  sx-=12; sy-=30;
  dz=48+(s16)(umul8(i-shadow_y,sc)>>6);
  if(dz>255)dz=255; c_sx=sx; c_sy=sy; c_ry=dz;
  occlude(viewq,sx,sy,sc,(u8)dz);
  if(m_any){ pend=1; goto done; }
  if(ghost||newf){ ghost=0; newf=0; craftup=1; }
build:
  if(fliphold){ fliphold=0; build_pal(viewq); flipping=1; }
  satn=0; satp=SpriteTableXN;
  SPR(sx,sy+16,98);SPR(sx+8,sy+16,102);SPR(sx+16,sy+16,106);
  SPR(sx,sy,96);SPR(sx+8,sy,100);SPR(sx+16,sy,104);
  if(dz<176){ sy=dz-8; a=ringdim?122:108; SPR(sx+4,sy,a);SPR(sx+12,sy,a+2); }
  if((frames&3)==3)coilf=(coilf+1)&7;
  p=anA[ancur];
  for(i=ann[ancur];i;i--,p+=4){ if(!(coils_left&(1u<<p[3])))continue;
   sx=p[0];sy=p[1]-8;
   if(p[2]==2){SPR(sx-4,sy,120);}
   else {a=p[2]?116:112;SPR(sx-8,sy,a);SPR(sx,sy,a+2);} }
  SpriteTableY[satn]=0xD0;
 done: ;
 }
 sound();
 slot2=save;
}
/* ---------- view loading (main thread) ---------- */
volatile u8 vb,vl,vh;
static void setbank(u8 n) __naked { n; __asm__("ld (0xFFFF),a\nret"); }
static void load_view(u16 idx,u8 q){
 volatile const u8*t; u8 i,id,n; u16 m; u8*o; volatile const u8*s;
 slot2=TABBANK; t=(volatile const u8*)0x8000+idx*3; vb=t[0]; vl=t[1]; vh=t[2]; setbank(vb); s=(volatile const u8*)(vl|((u16)vh<<8));
 m=s[0]|((u16)s[1]<<8); s+=2; o=anA[ancur^1]; n=0;
 for(i=0;i!=16;i++){ if(m&1){ id=(i+(q<<2))&15; if((L.coils&(1u<<id))&&n<12){ o[0]=L.mirror?255-s[0]:s[0]; o[1]=s[1];o[2]=s[2];o[3]=id;o+=4;n++; } s+=3; } m>>=1; }
 ann[ancur^1]=n; d_mir=L.mirror;
 i=ancur^1; n=*s++; onum[i]=n; e_src=(const u8*)s; e_xor=d_mir?0xFF:0;
 for(id=0;id!=n;id++){ u8 y0,rows; Occ*c=&occs[i][id]; s=(volatile const u8*)e_src; y0=s[0]; c->plat=gp+(u8)((y0&31)*5); c->under=y0&128; c->fl=s[1]; c->y0=y0=s[2]; rows=s[3]; c->y1=y0+rows-1; c->span=ospan[i][id]; e_src+=4;
  o=ospan[i][id]+y0; e_rows=rows; e_dst=d_mir?o+176:o; expand(); e_rows=rows; e_dst=d_mir?o:o+176; expand(); }
 d_src=e_src;
 if(front){d_map=NT_A;d_tile=BASE_A;r2new=0xFF;}else{d_map=NT_B;d_tile=BASE_B;r2new=0xFD;}
 if(d_mir)d_map+=62;
 d_base=d_tile; d_addr=VT(d_tile);
 d_col=0; dec_view();
 front^=1;
}
static void camera_view(void){
 u8 q=nxt.h>>2,x=nxt.gx,z=nxt.gz,k=q,t;
 while(k--){t=x;x=GN-1-z;z=t;}
 load_view((u16)L.geom*1152+((u16)((nxt.lvl<<2)|(nxt.h&3))*144)+(u16)z*12+x,q);
}
static void waitf(u8 n){while(n--)SMS_waitForVBlank();}
static void blank(void){ SMS_displayOff(); mode=M_IDLE; sfx=0;v2=15; SMS_initSprites();SMS_copySpritestoSAT(); }
static void idle_view(u8 pal){ /* title picture */
 blank(); start_level(0); L.pal=pal; front=1; load_view(TITLE_VIEW,0); VDPC=r2new;VDPC=0x82; build_pal(0); SMS_loadBGPalette(palbuf); }
u8 state;
static void play_level(void){
 blank(); start_level(lv); front=0; ready=flipping=0; ghost=0; fliphold=pend=0; vbusy=0; newf=1; cleared=dead=paused=0; craftf=255; flash=0; ancur=0;
 want.lvl=0;want.h=0;want.gx=want.gz=6; nxt=want; geomv=L.geom;
 camera_view(); cur=nxt; ancur^=1; viewq=0; build_pal(0); VDPC=r2new;VDPC=0x82; SMS_loadBGPalette(palbuf); 
 hudclr(); put(0,"ROOM"); num(5,lv+1,2); put(9,"COILS"); { u16 m=L.coils; u8 n=0; while(m){n+=m&1;m>>=1;} hud[17]=1+n; }
 if(!relaxed){put(21,"TIME");num(26,timer,2);}else put(21,"RELAX");
 num(33,score,5); compass=0; hudpos=0; tfrac=0; hudall();
 slot2=SPRBANK; 
 SMS_waitForVBlank(); mode=M_PLAY; waitf(2); SMS_displayOn();
 while(!cleared&&!dead){
  if(!vbusy){   /* single flag: set when a picture is finished, cleared once it is on screen */
   __asm__("di"); nxt=want; __asm__("ei");
   if(nxt.lvl!=cur.lvl||nxt.h!=cur.h||nxt.gx!=cur.gx||nxt.gz!=cur.gz){ camera_view(); vbusy=1; ready=1; }
  }
 }
 if(cleared){ put(40,"ROOM CLEARED! ");  if(!relaxed){score+=timer;} score+=25; num(33,score,5);} else put(40,"  TIME OUT!   ");
 waitf(110);
}
static void keywait(u16 k){ do SMS_waitForVBlank(); while(SMS_getKeysStatus()&k); }
static void title(void){
 u16 k; state=0;
 idle_view(0); hudclr(); put(2,"1 TIMED RUN"); put(17,"2 RELAXED"); put(32+3,"A GAME OF BOUNCING UPWARD"); hudall(); SMS_displayOn();
 keywait(PORT_A_KEY_1|PORT_A_KEY_2);
 for(;;){ SMS_waitForVBlank(); k=SMS_getKeysStatus(); if(k&PORT_A_KEY_1){relaxed=0;break;} if(k&PORT_A_KEY_2){relaxed=1;break;} }
}
static void ending(u8 won){
 idle_view(won?4:2); hudclr(); put(won?2:10,won?"YOU BOUNCED OUT OF THE WELL!":"GAME OVER"); put(42,"SCORE"); num(48,score,5); hudall(); SMS_displayOn();
 state=won?3:2; waitf(60); do SMS_waitForVBlank(); while(!(SMS_getKeysStatus()&(PORT_A_KEY_1|PORT_A_KEY_2)));
}
void main(void){
 u8 i,j; volatile const u8*f; u16 t;
 SMS_displayOff();
 SMS_VRAMmemset(0,0,0x4000);
 for(i=0;i!=33;i++)rc1[i]=ri1[i]; for(i=0;i!=55;i++)rc2[i]=ri2[i];
 for(i=0;i!=16;i++){ SMS_setAddr(VT(i)); for(j=0;j!=32;j++)VDPD=(i>>(j&3))&1?0xFF:0; }
 slot2=SPRBANK; f=SPRD+FONTOFS;
 for(i=0;i!=NFONT;i++){ t=i<40?312+i:392+i; SMS_setAddr(VT(t)); for(j=0;j!=8;j++,f++){ VDPD=*f;VDPD=0;VDPD=0;VDPD=0; } }
 SMS_VRAMmemcpy(T_RING*32,SPRD+RINGOFS,128); SMS_VRAMmemcpy(T_COIL*32,SPRD+COILOFS,320);
 { u8 k=0,l=128; for(i=0;i!=24;i++) for(j=0;j!=3;j++){ u8 w=i>>3; mtab[k++]=(j>w)?255:(j<w)?0:(u8)(255>>(i&7)); mtab[l++]=(j<w)?255:(j>w)?0:(u8)(0xFF00>>((i&7)+1)); } }
 /* faint ring for when the landing spot is hidden */
 SMS_setAddr(VT(378)); f=SPRD+RINGOFS; for(i=0;i!=128;i++){ VDPD=f[i]&((i&4)?0x55:0xAA); }
 SMS_loadSpritePalette(spr_pal); SMS_setSpritePaletteColor(1,0x3F);
 SMS_setSpriteMode(SPRITEMODE_TALL); SMS_setBackdropColor(0);
 PSG=0x9F;PSG=0xBF;PSG=0xDF;PSG=0xFF; v0=v1=v2=15;
 mode=M_IDLE; SMS_setFrameInterruptHandler(frame);
 for(;;){
  title(); score=0; timer=90; lv=0;
  for(;;){ state=1; play_level(); if(dead){ending(0);break;} if(++lv==NLEV){ending(1);break;} i=timer+60; timer=i>99?99:i; }
 }
}
SMS_EMBED_SEGA_ROM_HEADER_16KB(9999,0);
