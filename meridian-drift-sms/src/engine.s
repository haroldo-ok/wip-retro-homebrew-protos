;; MERIDIAN DRIFT - filled polygon engine for the Master System
;; canvas: 12 pages at D000 (one page = one 8px column, L = y*2+plane)
	.module engine
	.globl _slope_tab,_lasttick
Q8=0x74
QLO=0x75
SLO=0x77
DLO=0x79
COLT=0x7B
LMT=0x7C
RMT=0x7D
STARW=0x7E00
KKT=0x7E80
CANV=0xD0
XLP=0xDC
XRP=0xDD
VXT=0xDC80
VYT=0xDD80
VIS=0xDCB0
OCC=0xCD00
	.area _DATA
_r_model:: .ds 2
_r_cx:: .ds 2
_r_cy:: .ds 2
_r_K:: .ds 1
_r_grp:: .ds 1
_r_S:: .ds 3
_r_U:: .ds 3
_r_N:: .ds 3
_g_list:: .ds 2		; write ptr into current cell list
_g_cnt:: .ds 1		; entries
_g_mark:: .ds 1
_g_tile:: .ds 2		; next dynamic tile
_g_left:: .ds 1		; dynamic tiles left
_g_max:: .ds 1		; rows visible in viewport
_dot_x:: .ds 1
_dot_y:: .ds 1
_dot_t:: .ds 1
_st_n:: .ds 1
_st_q:: .ds 4
_st_roll:: .ds 1
_st_pit:: .ds 2
_st_seed:: .ds 2
_stars:: .ds 128
_r2a:: .ds 2
_r2b:: .ds 2
_r2t:: .ds 1
_mbank:: .ds 1
_sat_y:: .ds 64
_sat_x:: .ds 128
_sat_n:: .ds 1
_sat_old:: .ds 1
kkv: .ds 1
sgx: .ds 6
bx: .ds 6
ax: .ds 6
lmv: .ds 3
bx0: .ds 1
bx1: .ds 1
by0: .ds 1
by1: .ds 1
vptr: .ds 2
vcnt: .ds 1
vxx: .ds 1
tx: .ds 1
fptr: .ds 2
fcnt: .ds 1
hul0: .ds 1
hul1: .ds 1
hfin: .ds 1
fptr2: .ds 2
fast: .ds 1
fidx: .ds 1
pmin: .ds 1
pmax: .ds 1
pv: .ds 1
pat: .ds 2
lx: .ds 1
ly: .ds 1
tcol: .ds 1
_trow:: .ds 1
rgrp: .ds 1
ptmp: .ds 2
cc: .ds 1
cr: .ds 1
or2: .ds 1
or3: .ds 1
savbank: .ds 1
st_p: .ds 2
st_qb: .ds 2
	.area _CODE

;; ---- DE = B*C*8 ; B,C signed |B|+|C|<128  (quarter squares)
	.macro QM
	ld a,b
	add a,c
	ld l,a
	ld h,#QLO+1
	ld d,(hl)
	dec h
	ld e,(hl)
	ld a,b
	sub a,c
	ld l,a
	ld a,e
	sub a,(hl)
	ld e,a
	inc h
	ld a,d
	sbc a,(hl)
	ld d,a
	.endm

;; ---- A = hi(A*C) A signed, C unsigned 0..127
pmul:	or a
	jp m,1$
	ld b,a
	add a,c
	ld l,a
	ld h,#SLO
	ld e,(hl)
	inc h
	ld d,(hl)
	ld a,b
	sub a,c
	ld l,a
	ld h,#DLO
	ld a,e
	sub a,(hl)
	inc h
	ld a,d
	sbc a,(hl)
	ret
1$:	neg
	ld b,a
	add a,c
	ld l,a
	ld h,#SLO
	ld e,(hl)
	inc h
	ld d,(hl)
	ld a,b
	sub a,c
	ld l,a
	ld h,#DLO
	ld a,e
	sub a,(hl)
	inc h
	ld a,d
	sbc a,(hl)
	neg
	ret

;; ---- HL = B*C signed, |B|,|C| <= 127
smul:	ld a,b
	xor c
	push af
	ld a,b
	or a
	jp p,1$
	neg
	ld b,a
1$:	ld a,c
	or a
	jp p,2$
	neg
	ld c,a
2$:	ld a,b
	add a,c
	ld l,a
	ld h,#SLO
	ld e,(hl)
	inc h
	ld d,(hl)
	ld a,b
	sub a,c
	ld l,a
	ld h,#DLO
	ld a,e
	sub a,(hl)
	ld e,a
	inc h
	ld a,d
	sbc a,(hl)
	ld d,a
	ld hl,#-128
	add hl,de
	pop af
	ret p
	xor a
	sub a,l
	ld l,a
	sbc a,a
	sub a,h
	ld h,a
	ret

;; int mul8(s8 a, s8 b)  a in A, b in L -> DE = a*b*8
_mul8::	ld b,a
	ld c,l
	QM
	ret

;; ---- HL = (DE * A)>>8 , DE signed16, A signed |A|<32
mulsh:	or a
	jp p,1$
	neg
	ld b,a
	xor a
	sub a,e
	ld e,a
	sbc a,a
	sub a,d
	ld d,a
	ld a,b
1$:	add a,a
	add a,a
	add a,a
	add a,a
	ld b,a
	ld a,d
	rlca
	sbc a,a
	ld c,a
	xor a
	ld h,a
	ld l,a
	.rept 4
	add hl,hl
	adc a,a
	sla b
	jr nc,.+4
	add hl,de
	adc a,c
	.endm
	ld l,h
	ld h,a
	ret

;; void rotvec(int*p): view rotation by _alpha,_beta
	.globl _alpha,_beta
	.macro RSTEP off
	push hl
	inc hl
	inc hl
	ld e,(hl)
	inc hl
	ld d,(hl)
	ld a,(off)
	call mulsh
	ex de,hl
	pop hl
	ld a,(hl)
	add a,e
	ld (hl),a
	ld e,a
	inc hl
	ld a,(hl)
	adc a,d
	ld (hl),a
	ld d,a
	inc hl
	push hl
	ld a,(off)
	call mulsh
	ex de,hl
	pop hl
	ld a,(hl)
	sub a,e
	ld (hl),a
	inc hl
	ld a,(hl)
	sbc a,d
	ld (hl),a
	dec hl
	.endm
_rotv::	ld a,(_alpha)
	or a
	jp z,1$
	push hl
	RSTEP _alpha
	pop hl
1$:	ld a,(_beta)
	or a
	ret z
	inc hl
	inc hl
	RSTEP _beta
	ret
;; void advance(int*p): p += n*_adv_s>>9 ; p.z -= _adv_f  (n follows p)
_advance::
	ld a,#3
1$:	ld (advc),a
	push hl
	ld de,#6
	add hl,de
	ld a,(hl)
	add a,#0x80
	inc hl
	ld a,(hl)
	adc a,#0
	ld b,a
	ld a,(_adv_s)
	ld c,a
	QM
	ld e,d
	ld a,d
	rla
	sbc a,a
	ld d,a
	sra e
	pop hl
	ld a,(hl)
	add a,e
	ld (hl),a
	inc hl
	ld a,(hl)
	adc a,d
	ld (hl),a
	inc hl
	ld a,(advc)
	dec a
	jr nz,1$
	dec hl
	dec hl
	ld a,(_adv_f)
	ld e,a
	ld a,(hl)
	sub a,e
	ld (hl),a
	ret nc
	inc hl
	dec (hl)
	ret
;; u16 vmag(int*p) = |x| or |y| or |z|
_vmag::	ld bc,#0
	ld a,#3
1$:	push af
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	bit 7,d
	jr z,2$
	xor a
	sub a,e
	ld e,a
	sbc a,a
	sub a,d
	ld d,a
2$:	ld a,c
	or e
	ld c,a
	ld a,b
	or d
	ld b,a
	pop af
	dec a
	jr nz,1$
	ld d,b
	ld e,c
	ret
;; int iabs(int)
_iabs::	bit 7,h
	jr z,1$
	xor a
	sub a,l
	ld e,a
	sbc a,a
	sub a,h
	ld d,a
	ret
1$:	ex de,hl
	ret

;; a += b*t>>8 ; b -= a*t>>8
_rot2::	ld hl,(_r2b)
	ld e,(hl)
	inc hl
	ld d,(hl)
	ld a,(_r2t)
	call mulsh
	ex de,hl
	ld hl,(_r2a)
	ld a,(hl)
	add a,e
	ld (hl),a
	ld e,a
	inc hl
	ld a,(hl)
	adc a,d
	ld (hl),a
	ld d,a
	ld a,(_r2t)
	call mulsh
	ex de,hl
	ld hl,(_r2b)
	ld a,(hl)
	sub a,e
	ld (hl),a
	inc hl
	ld a,(hl)
	sbc a,d
	ld (hl),a
	ret

;; int proj(int v, int z) : v*160/z clamped to +-400.  z>0
_proj::	ld a,h
	push af
	or a
	jp p,1$
	xor a
	sub a,l
	ld l,a
	sbc a,a
	sub a,h
	ld h,a
1$:	push hl
	srl h
	rr l
	or a
	sbc hl,de
	pop hl
	jp nc,8$
	ld b,#0
	or a
	sbc hl,de
	jr c,2$
	inc b
	jr 3$
2$:	add hl,de
3$:	xor a
	.rept 8
	add hl,hl
	or a
	sbc hl,de
	jr nc,.+3
	add hl,de
	ccf
	rla
	.endm
	ld c,a
	srl b
	rr c
	ld h,b
	ld l,c
	srl b
	rr c
	srl b
	rr c
	add hl,bc
	jr 9$
8$:	ld hl,#400
9$:	ex de,hl
	pop af
	or a
	ret p
	xor a
	sub a,e
	ld e,a
	sbc a,a
	sub a,d
	ld d,a
	ret

;; ================= RENDER =================
	.macro MATC off		; ax[off] = y*U + z*N  (B=y D=z H=Q8)
	ld a,(_r_U+off)
	ld c,a
	add a,b
	ld l,a
	ld a,b
	sub a,c
	ld e,(hl)
	ld l,a
	ld a,e
	sub a,(hl)
	ld e,a
	ld a,(_r_N+off)
	ld c,a
	add a,d
	ld l,a
	ld a,d
	sub a,c
	ld c,(hl)
	ld l,a
	ld a,c
	sub a,(hl)
	add a,e
	.endm
	.macro MATX off		; r0=ax+x*S r1=ax-x*S (B=x)
	ld a,(_r_S+off)
	ld c,a
	add a,b
	ld l,a
	ld a,b
	sub a,c
	ld e,(hl)
	ld l,a
	ld a,e
	sub a,(hl)
	ld e,a
	ld a,(ax+off)
	ld c,a
	add a,e
	ld (sgx+off),a
	ld a,c
	sub a,e
	ld (sgx+3+off),a
	.endm
	.macro ABSMUL ?n1,?n2	; A = hi(A*C)
	or a
	jp m,n1
	ld b,a
	add a,c
	ld l,a
	ld h,#SLO
	ld e,(hl)
	inc h
	ld d,(hl)
	ld a,b
	sub a,c
	ld l,a
	ld h,#DLO
	ld a,e
	sub a,(hl)
	inc h
	ld a,d
	sbc a,(hl)
	jp n2
n1:	neg
	ld b,a
	add a,c
	ld l,a
	ld h,#SLO
	ld e,(hl)
	inc h
	ld d,(hl)
	ld a,b
	sub a,c
	ld l,a
	ld h,#DLO
	ld a,e
	sub a,(hl)
	inc h
	ld a,d
	sbc a,(hl)
	neg
n2:
	.endm
	.macro PERSP src,?p1,?p2,?p3,?p4,?p5
	ld a,(_r_K)
	ld c,a
	cp #26
	jr c,p5
	ld a,(kkv)
	ld c,a
	ld a,(src+2)
	call pmul
	ld b,a
	ld a,(_r_K)
	sub a,b
	ld c,a
p5:	ld a,(src)
	ABSMUL
	ld hl,#lx
	add a,(hl)
	ld (tx),a
	ld a,(src+1)
	ABSMUL
	ld hl,#ly
	add a,(hl)
	ld c,a
	ld a,(tx)
	ld b,a
	ld hl,(vptr)
	ld (hl),b
	inc h
	ld (hl),c
	dec h
	inc l
	ld (vptr),hl
	ld hl,#bx0
	cp (hl)
	jr nc,p1
	ld (hl),a
p1:	inc hl
	cp (hl)
	jr c,p2
	ld (hl),a
p2:	inc hl
	ld a,c
	cp (hl)
	jr nc,p3
	ld (hl),a
p3:	inc hl
	cp (hl)
	jr c,p4
	ld (hl),a
p4:
	.endm

rtask:
	;; canvas placement
	ld hl,(_r_cx)
	ld a,l
	and #7
	add a,#48
	ld (lx),a
	sra h
	rr l
	sra h
	rr l
	sra h
	rr l
	ld a,l
	sub a,#6
	ld (tcol),a
	ld hl,(_r_cy)
	ld a,l
	and #7
	add a,#48
	ld (ly),a
	sra h
	rr l
	sra h
	rr l
	sra h
	rr l
	ld a,l
	sub a,#6
	ld (_trow),a
	ld a,(_r_grp)
	ld (rgrp),a
	ld hl,#0x00FF
	ld (bx0),hl
	ld (by0),hl
	ld a,(_r_K)
	ld l,a
	ld h,#KKT>>8
	ld a,l
	add a,#0x80
	ld l,a
	ld a,(hl)
	ld (kkv),a
	ld hl,#VXT
	ld (vptr),hl
	ld hl,(_r_model)
	call vblock
	ld a,(_r_K)
	cp #24
	jr c,skipv
	call vblock
	jp tdone
	;; skip the decal vertices
skipv:	ld a,(hl)
	inc hl
	ld c,a
	add a,a
	add a,c
	ld c,a
	ld b,#0
	add hl,bc
	ld a,(hl)
	inc hl
	add a,a
	ld c,a
	add hl,bc
	jp tdone
vblock:	ld a,(hl)
	inc hl
	or a
	jp z,tsing
tpair:	ld (vcnt),a
	call chk
	ld a,(hl)
	inc hl
	ld (vxx),a
	ld b,(hl)
	inc hl
	ld d,(hl)
	inc hl
	push hl
	ld h,#Q8
	MATC 0
	ld (ax),a
	MATC 1
	ld (ax+1),a
	MATC 2
	ld (ax+2),a
	ld a,(vxx)
	ld b,a
	MATX 0
	MATX 1
	MATX 2
	PERSP sgx
	PERSP sgx+3
	pop hl
	ld a,(vcnt)
	dec a
	jp nz,tpair
tsing:	ld a,(hl)
	inc hl
	or a
	ret z
tsl:	ld (vcnt),a
	ld b,(hl)
	inc hl
	ld d,(hl)
	inc hl
	push hl
	ld h,#Q8
	MATC 0
	ld (sgx),a
	MATC 1
	ld (sgx+1),a
	MATC 2
	ld (sgx+2),a
	PERSP sgx
	pop hl
	ld a,(vcnt)
	dec a
	jp nz,tsl
	ret

tdone:	;; model-space light vector = -(sum of components)*0.625
	push hl
	ld de,#lmv
	ld hl,#_r_S
	ld b,#3
1$:	ld a,(hl)
	inc hl
	add a,(hl)
	inc hl
	add a,(hl)
	inc hl
	neg
	sra a
	ld c,a
	sra a
	sra a
	add a,c
	ld (de),a
	inc de
	djnz 1$
	pop hl
	ld a,(_r_K)
	cp #24
	jr c,2$
	ld a,(hl)	; everything
	inc hl
	inc hl
	ld b,(hl)
	inc hl
	ld c,(hl)
	inc hl
	ld (hul0),bc	; c=end b=first  -> hul0=end, hul1=first
	ld (fcnt),a
	ld b,a
	xor a
	jr 3$
2$:	inc hl		; hull only
	ld e,(hl)
	ld d,#0
	inc hl
	ld b,(hl)
	inc hl
	ld a,(hl)
	inc hl
	ld (fcnt),a
	ld c,a
	ld (hul0),bc
	add hl,de
	sub a,b
	ld c,b
	ld b,a
	ld a,c
3$:	ld (fidx),a
	push hl
	;; pass 1 : visibility
	xor a
	ld (hfin),a
	ld a,(fidx)
	add a,#VIS&255
	ld e,a
	ld d,#VIS>>8
vloop:	push bc
	push de
	bit 0,b
	call z,chk
	inc hl
	ld a,(hl)
	inc hl
	or a
	jr z,vcalc
	ld c,a
	inc hl
	inc hl
	inc hl
	ld a,(hl)
	add a,#2
	add a,l
	ld l,a
	jr nc,7$
	inc h
7$:	ld a,c
	cp #7
	ld a,#1
	jr nz,vset2
	pop de		; back of the previous (two-sided fin)
	push de
	dec e
	ld a,(de)
	xor #1
	jr vset2
vcalc:
	inc hl
	inc hl
	inc hl
	ld b,(hl)	; n
	inc hl
	push hl		; -> verts
	ld a,b
	inc a
	add a,l
	ld l,a
	jr nc,1$
	inc h
1$:	ex (sp),hl	; next face on stack, hl=verts
	ld a,(hl)
	inc hl
	ld c,(hl)
	inc hl
	ld b,(hl)
	;; a,c,b = indices
	ld h,#VXT>>8
	add a,#0x80
	ld l,a
	ld d,(hl)	; ax
	inc h
	ld e,(hl)	; ay
	ld a,c
	add a,#0x80
	ld l,a
	ld a,(hl)
	sub a,e
	ld (ax),a	; by-ay
	dec h
	ld a,(hl)
	sub a,d
	ld (ax+1),a	; bx-ax
	ld a,b
	add a,#0x80
	ld l,a
	ld a,(hl)
	sub a,d
	ld (ax+2),a	; cx-ax
	inc h
	ld a,(hl)
	sub a,e
	ld c,a		; cy-ay
	ld a,(ax+1)
	ld b,a
	call smul
	push hl
	ld bc,(ax+1)	; c=[ax+1], b=[ax+2]
	ld a,(ax)
	ld c,a
	call smul
	ex de,hl
	pop hl
	or a
	sbc hl,de
	ld a,#0
	jr z,2$
	jp m,2$
	inc a
2$:	pop hl
vset2:	pop de
	ld (de),a
	inc e
	pop bc
	dec b
	jp nz,vloop
	pop hl
floop:	call chk
	push hl
	ld a,(fidx)
	add a,#VIS&255
	ld e,a
	ld d,#VIS>>8
	ld a,(de)
	or a
	jp z,fskip
	ld a,(hl)
	cp #0xFF
	jr z,fok
	ld c,a
	and #0x3F
	add a,#VIS&255
	ld e,a
	ld a,(de)
	bit 6,c
	jr z,1$
	xor #1
1$:	or a
	jp z,fskip
fok:	ld a,(fidx)
	ld bc,(hul0)
	cp c
	jr nc,2$	; decal / free fin
	cp b
	jr nc,3$
	ld (hfin),a	; fin behind the hull
	ld a,#1
	ld (hfin),a
	jr 2$
3$:	ld a,(hfin)
	xor #1
	jr 4$
2$:	xor a
4$:	ld (fast),a
	inc hl
	ld a,(hl)
	inc hl
	or a
	jr z,flit
	cp #7
	jr z,flit
	inc hl
	inc hl
	inc hl
	dec a
	jp fshade
flit:	;; shade = n . L
	ld b,(hl)
	inc hl
	ld (fptr),hl
	ld a,(lmv)
	ld c,a
	QM
	ld (ax),de
	ld hl,(fptr)
	ld b,(hl)
	inc hl
	ld (fptr),hl
	ld a,(lmv+1)
	ld c,a
	QM
	ld hl,(ax)
	add hl,de
	ld (ax),hl
	ld hl,(fptr)
	ld b,(hl)
	inc hl
	ld (fptr),hl
	ld a,(lmv+2)
	ld c,a
	QM
	ld hl,(ax)
	add hl,de
	ld a,h
	xor #0x80
	ld hl,(fptr)
	ld b,#0
	cp #98
	jr c,5$
	inc b
	cp #140
	jr c,5$
	inc b
	cp #178
	jr c,5$
	inc b
	cp #212
	jr c,5$
	inc b
5$:	ld a,b
fshade:	add a,a
	ld e,a
	ld d,#0
	push hl
	ld hl,#shtab
	add hl,de
	ld e,(hl)
	inc hl
	ld d,(hl)
	ld (pat),de
	pop hl
	call poly
fskip:	pop hl
	ld de,#5
	add hl,de
	ld a,(hl)
	add a,#2
	ld e,a
	add hl,de
	ld a,(fidx)
	inc a
	ld (fidx),a
	ld c,a
	ld a,(fcnt)
	cp c
	jp nz,floop
	jp upload
shtab:	.db 0xFF,0, 0xAA,0x55, 0,0xFF, 0xAA,0xFF, 0xFF,0xFF, 0,0

;; ---- convex polygon. HL -> n, verts.. (closed)
poly:	ld a,(hl)
	inc hl
	ld b,a
	ld de,#0x00FF
	ld (pmin),de
	ld a,(hl)
	inc hl
	ld (pv),a
eloop:	push bc
	ld a,(pv)
	add a,#0x80
	ld e,a		; index a
	ld a,(hl)
	ld (pv),a
	inc hl
	push hl
	add a,#0x80
	ld l,a
	ld h,#VYT>>8
	ld b,(hl)	; yb
	ld l,e
	ld c,(hl)	; ya
	ld d,a		; index b
	;; pmin/pmax on ya
	ld a,(pmin)
	cp c
	jr c,1$
	ld a,c
	ld (pmin),a
1$:	ld a,(pmax)
	cp c
	jr nc,2$
	ld a,c
	ld (pmax),a
2$:	ld a,b
	cp c
	jp z,enext
	jr c,eleft
	;; going down : right side, top = a
	sub a,c		; dy
	ld b,a
	dec h
	ld a,(hl)	; xa
	ld l,d
	ld d,a
	ld a,(hl)	; xb
	sub a,d		; dx
	ld e,d		; x0
	ld d,#XRP
	jr edge
eleft:	;; going up: left side, top = b
	ld a,c
	sub a,b
	ld c,b		; y0 = yb
	ld b,a		; dy
	dec h
	ld e,(hl)	; xa (bottom)
	ld l,d
	ld a,(hl)	; xb (top)
	ld l,a
	ld a,e
	sub a,l		; dx
	ld e,l
	ld d,#XLP
edge:	;; A=dx(signed) B=dy C=y0 E=x0 D=page
	push de
	ld l,b
	or a
	jp m,eneg
	bit 6,l
	jr z,3$
	srl l
	srl a
3$:	ld h,a
	ld a,l
	add a,#0x80
	ld l,h
	ld h,a		; page=80+dy
	sla l
	ld e,(hl)
	inc l
	ld d,(hl)
	jp edgo
eneg:	neg
	bit 6,l
	jr z,4$
	srl l
	srl a
4$:	ld h,a
	ld a,l
	add a,#0x80
	ld l,h
	ld h,a
	sla l
	xor a
	sub a,(hl)
	ld e,a
	inc l
	ld a,#0
	sbc a,(hl)
	ld d,a
edgo:	ld l,b
	ld h,#0
	add hl,hl
	add hl,hl
	ld a,#<eend
	sub a,l
	ld l,a
	ld a,#>eend
	sbc a,h
	ld h,a
	ex (sp),hl	; H=page L=x0, stack=entry
	ld b,h
	ld h,l
	ld l,#0x80
	ret
	.rept 100
	ld a,h
	ld (bc),a
	inc c
	add hl,de
	.endm
eend:
enext:	pop hl
	pop bc
	dec b
	jp nz,eloop
	;; ---- spans
	ld a,(pmin)
	ld c,a
	ld a,(pmax)
	sub a,c
	ret z
	ld b,a
	ld l,c
	ld h,#XLP
	push bc
	ld de,(pat)
	ld a,(fast)
	or a
	jp z,slowf
	ld a,e
	inc a
	jr nz,1$
	or d
	jr z,one0	; FF,00
	jp slowf
1$:	ld a,e
	or a
	jp nz,slowf
	ld a,d
	inc a
	jp nz,slowf
	exx		; 00,FF
	pop hl
	sla l
	inc l
	jr one
one0:	exx
	pop hl
	sla l
	;; single plane, solid, nothing underneath: OR it in
one:	ld e,#0xFF
	exx
oloop:	ld a,(hl)
	inc h
	ld c,(hl)
	dec h
	inc l
	cp c
	jr nc,oempty
	ld e,a
	ld d,#LMT
	ld a,(de)
	ex af,af'
	dec d
	ld a,(de)
	ld e,c
	ld c,a
	ld a,(de)
	ld d,#RMT
	sub a,c
	jr z,osing
	.db 0xDD
	ld l,a
	ld a,(de)
	.db 0xDD
	ld h,a
	ld a,c
	exx
	ld h,a
	ex af,af'
	or (hl)
	ld (hl),a
	inc h
	.db 0xDD
	ld b,l
	dec b
	jr z,2$
1$:	ld (hl),e
	inc h
	djnz 1$
2$:	.db 0xDD
	ld a,h
	or (hl)
	ld (hl),a
	inc l
	inc l
	exx
	djnz oloop
	ret
osing:	ld a,(de)
	.db 0xDD
	ld h,a
	ld a,c
	exx
	ld h,a
	ex af,af'
	.db 0xDD
	and h
	or (hl)
	ld (hl),a
	inc l
	inc l
	exx
	djnz oloop
	ret
oempty:	exx
	inc l
	inc l
	exx
	djnz oloop
	ret
slowf:	bit 0,c
	jr z,1$
	rrc e
	rrc d
1$:	push de
	exx
	pop de
	pop hl
	sla l
	exx
sloop:	ld a,(hl)
	inc h
	ld c,(hl)
	dec h
	inc l
	cp c
	jp nc,sempty
	ld e,a
	ld d,#RMT
	ld a,(de)
	ex af,af'	; bits to keep on the left
	ld d,#COLT
	ld a,(de)
	ld e,c
	ld c,a
	ld a,(de)
	inc d		; LMT = bits to keep on the right
	sub a,c
	jr z,ssing
	.db 0xDD
	ld l,a
	ld a,(de)
	.db 0xDD
	ld h,a
	ld a,c
	exx
	ld h,a
	ex af,af'
	ld c,a
	ld a,(hl)
	xor e
	and c
	xor e
	ld (hl),a
	inc l
	ld a,(hl)
	xor d
	and c
	xor d
	ld (hl),a
	dec l
	inc h
	.db 0xDD
	ld b,l
	dec b
	jr z,4$
3$:	ld (hl),e
	inc l
	ld (hl),d
	dec l
	inc h
	djnz 3$
4$:	.db 0xDD
	ld c,h
sright:	ld a,(hl)
	xor e
	and c
	xor e
	ld (hl),a
	inc l
	ld a,(hl)
	xor d
	and c
	xor d
	ld (hl),a
	inc l
	rrc e
	rrc d
	exx
	djnz sloop
	ret
ssing:	ld a,(de)
	.db 0xDD
	ld h,a
	ld a,c
	exx
	ld h,a
	ex af,af'
	.db 0xDD
	or h
	ld c,a
	jr sright
sempty:	exx
	inc l
	inc l
	rrc e
	rrc d
	exx
	djnz sloopj
	ret
sloopj:	jp sloop

;; ---- canvas -> VRAM + cell list
upload:	ld a,(_rt_hold)
	or a
	jr z,upl2
	call yield
	jr upload
upl2:	ld hl,#_b_buf
	ld (blist),hl
	xor a
	ld (_b_cnt),a
	ld a,(rgrp)
	rrca
	sbc a,a
	ld (or2),a
	ld a,(rgrp)
	rrca
	rrca
	sbc a,a
	ld (or3),a
	;; bbox to tiles
	ld a,(bx0)
	rrca
	rrca
	rrca
	and #15
	ld (bx0),a
	ld a,(bx1)
	rrca
	rrca
	rrca
	and #15
	ld (bx1),a
	ld a,(by0)
	rrca
	rrca
	rrca
	and #15
	ld (cr),a
	ld a,(by1)
	rrca
	rrca
	rrca
	and #15
	ld (by1),a
uprow:	call chk
	ld hl,(_g_tile)
	call vaddr
	ld a,(bx0)
	ld (cc),a
upcell:	ld a,(cc)
	add a,#CANV
	ld h,a
	ld a,(cr)
	add a,a
	add a,a
	add a,a
	add a,a
	ld l,a
	;; screen visibility
	ld a,(tcol)
	ld c,a
	ld a,(cc)
	add a,c
	cp #32
	jp nc,uclear
	or a
	jp z,uclear
	ld a,(_trow)
	ld c,a
	ld a,(cr)
	add a,c
	ld c,a
	ld a,(_g_max)
	dec a
	cp c
	jp c,uclear
	;; classify by first row
	ld a,(hl)
	inc l
	ld b,(hl)
	inc l
	ld c,a
	or b
	jr nz,unz
	.rept 14
	or (hl)
	inc l
	.endm
	jp z,unext	; empty tile
	ld a,l
	sub a,#16
	ld l,a
	jp umixed
unz:	;; candidate for solid?  c=p0 b=p1
	ld a,c
	rrca
	xor c
	jr z,1$		; FF or 00
	inc a
	jp nz,umix2
1$:	ld a,b
	rrca
	xor b
	jr z,2$
	inc a
	jp nz,umix2
2$:	rrc c
	rrc b
	.rept 7
	ld a,(hl)
	cp c
	jp nz,umix3
	inc l
	ld a,(hl)
	cp b
	jp nz,umix3
	inc l
	rrc c
	rrc b
	.endm
	;; solid : level from c,b (row0 pattern again)
	ld d,#0
	inc c
	jr nz,3$	; c != FF
	ld d,#4
	inc b
	jr z,5$
	ld d,#0
	jr 5$
3$:	dec c
	jr nz,4$	; AA
	ld d,#2
	jr 5$
4$:	ld d,#3
	inc b
	jr z,5$
	ld d,#1
5$:	ld a,(rgrp)
	ld e,a
	add a,a
	add a,a
	add a,e
	add a,d
	add a,#49
	ld e,a
	ld d,#0x10
	call uemit
	dec l
	ld a,l
	and #0xF0
	ld l,a
	jp uclear
umix3:	
umix2:	ld a,l
	and #0xF0
	ld l,a
	;; l may sit exactly at a row boundary only when fully matched
umixed:	ld a,(_g_left)
	or a
	jp z,uclear
	dec a
	ld (_g_left),a
	ld de,(_g_tile)
	ld a,d
	or #0x10
	ld d,a
	call uemit
	ld de,(_g_tile)
	inc de
	ld (_g_tile),de
	ld a,(or2)
	ld d,a
	ld a,(or3)
	ld e,a
	.rept 8
	ld a,(hl)
	ld (hl),#0
	out (0xBE),a
	inc l
	ld b,(hl)
	or b
	ld c,a
	ld a,b
	out (0xBE),a
	ld (hl),#0
	inc l
	ld a,c
	and d
	out (0xBE),a
	ld a,c
	and e
	nop
	nop
	out (0xBE),a
	.endm
	jr unext
uclear:	xor a
	.rept 15
	ld (hl),a
	inc l
	.endm
	ld (hl),a
unext:	ld a,(cc)
	ld c,a
	inc a
	ld (cc),a
	ld a,(bx1)
	cp c
	jp nz,upcell
	ld a,(cr)
	ld c,a
	inc a
	ld (cr),a
	ld a,(by1)
	cp c
	jp nz,uprow
	ld a,#1
	ld (_rt_done),a
	call yield
	jp rtask

;; yield when the beam gets near the deadline. preserves all registers
chk:	push af
	push hl
	ld a,(_tick)
	ld hl,#_lasttick
	sub a,(hl)
	jr z,chkok
	dec a
	jr nz,chky
	in a,(0x7E)
	sub a,#143
	jr nc,1$
	add a,#6	; -143+262 = +119 (mod 256: +6 -> v-143+262-256)
	jr c,chky
1$:	ld hl,#_rt_lim
	cp (hl)
	jr c,chkok
chky:	pop hl
	pop af
yield:	push af
	push bc
	push de
	push hl
	ld (rt_sp),sp
	ld sp,(rt_main)
	ld a,(savb2)
	ld (0xFFFF),a
	pop ix
	ret
chkok:	pop hl
	pop af
	ret
;; void rt_run(void): run the render task until it yields
_rt_run::
	push ix
	ld a,(0xFFFF)
	ld (savb2),a
	ld a,#2
	ld (0xFFFF),a
	ld (rt_main),sp
	ld sp,(rt_sp)
	pop hl
	pop de
	pop bc
	pop af
	ret
;; void rt_init(void): fresh task
_rt_init::
	ld hl,#rtask
	ld (rt_top-2),hl
	ld hl,#rt_top-10
	ld (rt_sp),hl
	xor a
	ld (_rt_done),a
	ld (_rt_hold),a
	ld hl,#0xD000
	ld de,#0xD001
	ld bc,#0x0BFF
	ld (hl),a
	ldir
	ret

;; emit cell for current cr/cc ; DE = tile word. preserves HL
uemit:	push hl
	push de
	ld a,(_trow)
	ld c,a
	ld a,(cr)
	add a,c
	rrca
	rrca
	rrca
	ld b,a
	and #0xE0
	ld c,a
	ld a,(tcol)
	ld l,a
	ld a,(cc)
	add a,l
	add a,c
	ld l,a
	ld a,b
	and #0x1F
	ld h,a
	add hl,hl
	ld a,h
	add a,#0x78
	ld b,a
	ld c,l
	pop de
	ld a,(_b_cnt)
	cp #88
	jr nc,1$
	inc a
	ld (_b_cnt),a
	ld hl,(blist)
	ld (hl),c
	inc hl
	ld (hl),b
	inc hl
	ld (hl),e
	inc hl
	ld (hl),d
	inc hl
	ld (blist),hl
1$:	pop hl
	ret

;; HL=occ ptr, DE=tile word -> append to list
addcell:	ld a,(_g_cnt)
	cp #149
	ret nc
	inc a
	ld (_g_cnt),a
	ld a,h
	sub a,#OCC>>8
	ld h,a
	add hl,hl
	ld a,h
	add a,#0x78
	ld b,a
	ld c,l
	ld hl,(_g_list)
	ld (hl),c
	inc hl
	ld (hl),b
	inc hl
	ld (hl),e
	inc hl
	ld (hl),d
	inc hl
	ld (_g_list),hl
	ret

vaddr:	add hl,hl
	add hl,hl
	add hl,hl
	add hl,hl
	add hl,hl
	set 6,h
_vset::	di
	ld a,l
	out (0xBF),a
	ld a,h
	out (0xBF),a
	ei
	ret

;; void vword(int addr|0x4000, int w)
_vword::	di
	ld a,l
	out (0xBF),a
	ld a,h
	out (0xBF),a
	ld a,e
	out (0xBE),a
	ld a,(hl)
	ld a,(hl)
	ld a,d
	out (0xBE),a
	ei
	ret
;; void vcopy(const u8*src HL, int tile DE) ; count tiles in _vc_n
_vcopy::	push hl
	ex de,hl
	call vaddr
	pop hl
	ld a,(_vc_n)
	or a
	ret z
	ld c,#0xBE
1$:	ld b,#32
2$:	outi
	jr nz,2$
	dec a
	jr nz,1$
	ret
;; void vfill(int addr HL, int words DE) zero words
_vfill::	call _vset
1$:	xor a
	out (0xBE),a
	ld a,(hl)
	nop
	dec de
	ld a,#0
	out (0xBE),a
	ld a,d
	or e
	jr nz,1$
	ret

;; void reemit(u8*src HL) count in _re_n : copy a cached image into the new list
_reemit::
	ld a,(_re_n)
	or a
	ret z
	ld b,a
1$:	push bc
	ld c,(hl)
	inc hl
	ld b,(hl)
	inc hl
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	push hl
	ld h,b
	ld l,c
	ld a,h
	sub a,#0x78
	ld h,a
	srl h
	rr l
	ld a,h
	add a,#OCC>>8
	ld h,a
	ld a,(_g_mark)
	cp (hl)
	jr z,2$
	ld (hl),a
	ld a,(_g_cnt)
	inc a
	cp #149
	jr nc,2$
	ld (_g_cnt),a
	ld hl,(_g_list)
	ld (hl),c
	inc hl
	ld (hl),b
	inc hl
	ld (hl),e
	inc hl
	ld (hl),d
	inc hl
	ld (_g_list),hl
2$:	pop hl
	pop bc
	djnz 1$
	ret

;; plot dot : _dot_x,_dot_y screen px, _dot_t = tile layer offset (0,16,32)
_dot::	ld a,(_dot_x)
	cp #8
	ret c
	ld d,a
	ld a,(_dot_y)
	ld e,a
	ld a,(_g_max)
	add a,a
	add a,a
	add a,a
	dec a
	cp e
	ret c
	ld a,(_dot_t)
	ld c,a
;; D=x E=y C=layer
dot1:	ld a,e
	rlca
	rlca
	ld b,a
	and #0xE0
	ld l,a
	ld a,d
	rrca
	rrca
	rrca
	and #0x1F
	or l
	ld l,a
	ld a,b
	and #3
	add a,#OCC>>8
	ld h,a
	bit 7,(hl)
	ret nz
	ld a,(_g_mark)
	cp (hl)
	ret z
	ld (hl),a
	push hl
	ld a,e
	and #7
	add a,a
	add a,a
	add a,a
	ld l,a
	ld a,d
	and #7
	or l
	add a,a
	ld l,a
	ld h,#STARW>>8
	ld a,(hl)
	add a,c
	ld e,a
	inc l
	ld d,(hl)
	pop hl
	jp addcell

;; put arbitrary cell: void cell(u8 col A, u8 row L) tile word in _cell_w
_cell::	ld b,a
	ld a,l
	rrca
	rrca
	rrca
	ld c,a
	and #0xE0
	or b
	ld l,a
	ld a,c
	and #3
	add a,#OCC>>8
	ld h,a
	bit 7,(hl)
	ret nz
	ld a,(_g_mark)
	cp (hl)
	ret z
	ld (hl),a
	ld de,(_cell_w)
	jp addcell

	.macro LOOK src, base
	ld hl,(base)
	ld a,src
	rrca
	and #0x7E
	or l
	ld l,a
	ld a,(hl)
	inc l
	ld h,(hl)
	ld l,a
	.endm
qbase:	;; A = q+16 -> HL base
	rrca
	ld h,a
	and #0x80
	ld l,a
	ld a,h
	and #0x1F
	or #0x80
	ld h,a
	ret
;; stars: update + emit
_stars_run::
	ld a,(0xFFFF)
	ld (savbank),a
	ld a,#4
	ld (0xFFFF),a
	ld hl,#_st_q
	ld de,#sqb
	ld b,#4
1$:	ld a,(hl)
	inc hl
	push hl
	call qbase
	ld a,l
	ld (de),a
	inc de
	ld a,h
	ld (de),a
	inc de
	pop hl
	djnz 1$
	ld a,(_st_roll)
	add a,#16
	call qbase
	ld (st_qb),hl
	ld hl,#_stars
	ld (st_p),hl
	ld hl,#sqb
	ld a,#4
slayer:	ld (st_l),a
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld (sq),de
	push hl
	add a,#<(slay-1)
	ld l,a
	ld a,#0
	adc a,#>(slay-1)
	ld h,a
	ld a,(hl)
	ld (st_t),a
	ld a,(_st_n)
	ld b,a
sl1:	push bc
	ld hl,(st_p)
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld c,(hl)
	inc hl
	ld b,(hl)
	LOOK d,sq
	or a
	adc hl,de
	jp pe,sresp
	ex de,hl
	LOOK b,sq
	or a
	adc hl,bc
	jp pe,sresp
	ld b,h
	ld c,l
	ld a,(_st_roll)
	or a
	jr z,2$
	LOOK b,st_qb
	or a
	adc hl,de
	jp pe,sresp
	ex de,hl
	LOOK d,st_qb
	ld a,c
	sub a,l
	ld c,a
	ld a,b
	sbc a,h
	ld b,a
2$:	ld hl,(_st_pit)
	add hl,bc
	ld b,h
	ld c,l
	ld a,(_st_cy)
	add a,b
	ld b,a		; screen y
	ld a,(_st_h)
	dec a
	cp b
	jr c,sresp
	ld a,h
	ld hl,(st_p)
	ld (hl),e
	inc hl
	ld (hl),d
	inc hl
	ld (hl),c
	inc hl
	ld (hl),a
	ld e,b
	ld a,d
	add a,#0x80
	cp #8
	jr c,snext
	ld d,a
	ld a,(st_t)
	ld c,a
	call dot1
snext:	ld hl,(st_p)
	inc hl
	inc hl
	inc hl
	inc hl
	ld (st_p),hl
	pop bc
	djnz sl1j
	pop hl
	ld a,(st_l)
	dec a
	jp nz,slayer
	ld a,(savbank)
	ld (0xFFFF),a
	ret
sl1j:	jp sl1
slay:	.db 32,16,0,0
sresp:	call _rnd
	ld hl,(st_p)
	ld (hl),e
	inc hl
	ld (hl),d
	inc hl
	ld (hl),d
	inc hl
	ld a,e
	sra a
	ld (hl),a
	jr snext
;; u16 rnd() -> DE
_rnd::	ld hl,(_st_seed)
	ld a,h
	rra
	ld a,l
	rra
	xor h
	ld h,a
	ld a,l
	rra
	ld a,h
	rra
	xor l
	ld l,a
	xor h
	ld h,a
	ld (_st_seed),hl
	ex de,hl
	ret

;; void flush(old list HL, new list DE) : _g_ocnt old count, _g_cnt new count
_flush::	di
	push de
	ld a,(_g_mark)
	ld c,a
	ld a,(_g_ocnt)
	or a
	jr z,2$
	ld b,a
1$:	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	inc hl
	inc hl
	push hl
	ld a,d
	sub a,#0x78
	ld h,a
	ld l,e
	srl h
	rr l
	ld a,h
	add a,#OCC>>8
	ld h,a
	ld a,(hl)
	cp c
	jr z,3$
	ld (hl),#0
	ld a,e
	out (0xBF),a
	ld a,d
	out (0xBF),a
	xor a
	out (0xBE),a
	ld a,(hl)
	ld a,(hl)
	xor a
	out (0xBE),a
3$:	pop hl
	djnz 1$
2$:	pop hl
	ld a,(_g_cnt)
	or a
	jr z,5$
	ld b,a
	ld c,#0xBF
	;; outi decrements b: compensate
4$:	ld a,b
	outi
	outi
	dec c
	outi
	ld b,#0
	nop
	outi
	inc c
	ld b,a
	djnz 4$
5$:	;; sprite table
	ld a,(_sat_n)
	or a
	jr z,6$
	ld b,a
	ld hl,#0x7F00
	call vs2
	ld hl,#_sat_y
	ld c,#0xBE
7$:	outi
	jr nz,7$
	ld a,(_sat_n)
	cp #64
	jr nc,8$
	ld a,#0xD0
	out (0xBE),a
8$:	ld a,(_sat_n)
	add a,a
	ld b,a
	ld hl,#0x7F80
	call vs2
	ld hl,#_sat_x
	ld c,#0xBE
9$:	outi
	jr nz,9$
	ei
	ret
6$:	ld hl,#0x7F00
	call vs2
	ld a,#0xD0
	out (0xBE),a
	ei
	ret
vs2:	ld a,l
	out (0xBF),a
	ld a,h
	out (0xBF),a
	ret

;; planet sprites: _pl_x,_pl_y (int top-left) _pl_w cols _pl_h rows(16px) _pl_t first tile
_planet::	;; appends columns directly to the sprite arrays
	ld a,(_sat_n)
	ld c,a
	ld b,#0
	ld hl,#_sat_y
	add hl,bc
	push hl
	ld hl,#_sat_x
	add hl,bc
	add hl,bc
	ex de,hl	; DE -> x,tile
	pop hl		; HL -> y
	ld a,(_pl_t)
	ld c,a
	ld a,(_pl_w)
	ld b,a
1$:	push bc
	ld a,(_pl_x+1)
	or a
	jr nz,5$
	push hl
	ld hl,(_pl_y)
	ld (ptmp),hl
	pop hl
	ld a,(_pl_h)
	ld b,a
2$:	ld a,(ptmp+1)
	or a
	ld a,(ptmp)
	jr z,3$
	cp #0xF1
	jr c,4$
	jr 6$
3$:	push hl
	ld hl,#_pl_max
	cp (hl)
	pop hl
	jr nc,4$
6$:	dec a
	ld (hl),a
	inc hl
	ld a,(_pl_x)
	ld (de),a
	inc de
	ld a,c
	ld (de),a
	inc de
	push hl
	ld hl,#_sat_n
	inc (hl)
	pop hl
4$:	inc c
	inc c
	push hl
	ld hl,(ptmp)
	ld a,l
	add a,#16
	ld l,a
	jr nc,7$
	inc h
7$:	ld (ptmp),hl
	pop hl
	djnz 2$
5$:	push hl
	ld hl,(_pl_x)
	ld bc,#8
	add hl,bc
	ld (_pl_x),hl
	pop hl
	pop bc
	ld a,(_pl_h)
	add a,a
	add a,c
	ld c,a
	djnz 1$
	ret
;; add sprite A=y-1 E=x C=tile
spr1:	ld d,a
	ld a,(_sat_n)
	cp #64
	ret nc
	ld l,a
	inc a
	ld (_sat_n),a
	ld h,#0
	push hl
	push de
	ld de,#_sat_y
	add hl,de
	pop de
	ld (hl),d
	pop hl
	add hl,hl
	push de
	ld de,#_sat_x
	add hl,de
	pop de
	ld (hl),e
	inc hl
	ld (hl),c
	ret
;; void spr(u8 x A, u8 y L) tile in _spr_t
_spr::	ld e,a
	ld a,(_spr_t)
	ld c,a
	ld a,l
	dec a
	jr spr1

;; music from line interrupt (saves the mapper)
	.globl _PSGFrame,_PSGSFXFrame
_line_isr::
	in a,(0xDC)
	cpl
	ld hl,#_padacc
	or (hl)
	ld (hl),a
	ld hl,#_tick
	inc (hl)
	ld a,(0xFFFF)
	push af
	ld a,#5
	ld (0xFFFF),a
	call _PSGFrame
	call _PSGSFXFrame
	pop af
	ld (0xFFFF),a
	ret
	.area _DATA
_tick:: .ds 1
_padacc:: .ds 1
_re_n:: .ds 1
advc: .ds 1
blist: .ds 2
_b_cnt:: .ds 1
_b_buf:: .ds 352
_rt_done:: .ds 1
_rt_hold:: .ds 1
_rt_lim:: .ds 1
rt_sp: .ds 2
rt_main: .ds 2
savb2: .ds 1
	.ds 110
rt_top:
_adv_s:: .ds 1
_adv_f:: .ds 1
_vc_n:: .ds 1
_cell_w:: .ds 2
_st_cy:: .ds 1
_st_h:: .ds 1
_g_ocnt:: .ds 1
_pl_x:: .ds 2
_pl_y:: .ds 2
_pl_w:: .ds 1
_pl_h:: .ds 1
_pl_t:: .ds 1
_pl_max:: .ds 1
_spr_t:: .ds 1
sqb: .ds 8
sq: .ds 2
st_l: .ds 1
st_t: .ds 1
