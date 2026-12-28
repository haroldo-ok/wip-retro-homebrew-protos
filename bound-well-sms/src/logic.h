/* BOUNDWELL game rules. Portable: compiled by SDCC for the console and by g++ for the test bot. */
#include "geom.h"
typedef unsigned char u8; typedef signed char s8;
#ifdef __SDCC
typedef unsigned int u16; typedef int s16;
#else
typedef unsigned short u16; typedef short s16;
#endif
#define I_UP 1
#define I_DOWN 2
#define I_LEFT 4
#define I_RIGHT 8
#define I_B1 16
#define I_B2 32
typedef struct { u8 geom,mirror,pal; u16 coils; u8 door; } Level;
/* coil bit = wall/arm*4 + platform ; higher platforms have higher k */
#define C(a,k) (1u<<((a)*4+(k)))
#define NLEV 16
static const Level levels[NLEV]={
 {0,0,0,C(0,0)|C(0,1)|C(0,2),0},
 {1,0,1,C(0,0)|C(1,0)|C(2,0)|C(3,0),1},
 {2,0,2,C(0,0)|C(1,1)|C(2,0)|C(3,1),2},
 {3,0,3,C(0,0)|C(0,1)|C(2,1)|C(2,2),3},
 {0,1,4,C(0,2)|C(1,1)|C(2,2)|C(3,1),2},
 {1,1,5,C(0,1)|C(1,1)|C(2,1)|C(3,1)|C(0,2),0},
 {2,1,6,C(0,2)|C(1,2)|C(2,2)|C(3,2),1},
 {3,1,7,C(0,2)|C(1,1)|C(2,2)|C(3,1)|C(1,0),0},
 {0,0,5,C(0,3)|C(1,2)|C(2,3)|C(3,2),1},
 {1,0,6,C(0,2)|C(1,2)|C(2,2)|C(3,2)|C(1,3),3},
 {2,0,7,C(0,3)|C(1,1)|C(2,3)|C(3,1)|C(1,2),0},
 {3,0,1,C(0,3)|C(1,0)|C(2,3)|C(3,0)|C(1,2),2},
 {0,1,2,C(0,3)|C(1,3)|C(2,3)|C(3,3)|C(0,0),3},
 {1,1,3,C(0,3)|C(1,3)|C(2,3)|C(3,3)|C(2,0),2},
 {2,1,0,C(0,3)|C(1,3)|C(2,3)|C(3,3)|C(0,1)|C(2,1),3},
 {3,1,4,C(0,3)|C(1,3)|C(2,3)|C(3,3)|C(0,1)|C(2,1),1},
};
/* bounce speeds for powers 0..3, floor, soft */
static const s16 bv[6]={576,652,722,786,560,340};
volatile u8 p_x_pad;
u16 px,pz,py; s16 vy,spd; u8 hd; u8 power,squash,camlvl,shadow_y,on_plat;
u16 coils_left; u8 door_open; u8 lv; Level L; u8 turn,tc,door_lo;
u8 ev_bounce,ev_coil,ev_open,ev_exit;
const u8 *gp;

u8 sc_x,sc_z,sc_y,sc_top,sc_t;
#ifdef __SDCC
/* 8x8 -> 16 unsigned multiply */
static u16 umul8(u8 a,u8 b) __naked __sdcccall(1) { a;b;
__asm
	ld	h,a
	ld	e,l
	ld	d,#0
	ld	l,d
	add	hl,hl
	jr	nc,1$
	add	hl,de
1$:	add	hl,hl
	jr	nc,2$
	add	hl,de
2$:	add	hl,hl
	jr	nc,3$
	add	hl,de
3$:	add	hl,hl
	jr	nc,4$
	add	hl,de
4$:	add	hl,hl
	jr	nc,5$
	add	hl,de
5$:	add	hl,hl
	jr	nc,6$
	add	hl,de
6$:	add	hl,hl
	jr	nc,7$
	add	hl,de
7$:	add	hl,hl
	jr	nc,8$
	add	hl,de
8$:	ex	de,hl
	ret
__endasm; }
/* highest platform at or below sc_y under (sc_x,sc_z) */
static void scan(void) __naked {
__asm
	xor	a
	ld	(_sc_top),a
	dec	a
	ld	(_sc_t),a
	ld	a,(_sc_x)
	ld	d,a
	ld	a,(_sc_z)
	ld	e,a
	ld	a,(_sc_y)
	ld	c,a
	ld	hl,(_gp)
	ld	b,#17
scl:	ld	a,d
	cp	(hl)
	inc	hl
	jr	c,sn4
	ld	a,(hl)
	inc	hl
	cp	d
	jr	c,sn3
	ld	a,e
	cp	(hl)
	inc	hl
	jr	c,sn2
	ld	a,(hl)
	inc	hl
	cp	e
	jr	c,sn1
	ld	a,c
	cp	(hl)
	jr	c,sn1
	ld	a,(_sc_top)
	cp	(hl)
	jr	z,scu
	jr	nc,sn1
scu:	ld	a,(hl)
	ld	(_sc_top),a
	ld	a,#17
	sub	b
	ld	(_sc_t),a
	jr	sn1
sn4:	inc	hl
sn3:	inc	hl
sn2:	inc	hl
sn1:	inc	hl
	djnz	scl
	ret
__endasm; }
#else
static u16 umul8(u8 a,u8 b){return (u16)a*b;}
static void scan(void){const u8*p=gp;sc_top=0;sc_t=255;for(u8 i=0;i!=17;i++,p+=5){if(sc_x<p[0]||sc_x>p[1]||sc_z<p[2]||sc_z>p[3])continue;if(p[4]<=sc_y&&p[4]>=sc_top){sc_top=p[4];sc_t=i;}}}
#endif
static s16 smul8(s8 a,u8 b){ return a<0?-(s16)umul8((u8)-a,b):(s16)umul8((u8)a,b); }
static s16 ssmul(s8 a,s8 b){ return b<0?-smul8(a,(u8)-b):smul8(a,(u8)b); }
static void start_level(u8 n){
 L=levels[n]; px=0x8000;pz=0x8000;py=60*256;vy=0;spd=0;hd=0;power=0;squash=0;camlvl=0;shadow_y=0;on_plat=255;turn=tc=0;door_lo=door_y[levels[n].geom]-6;
 coils_left=L.coils;door_open=0;ev_bounce=ev_coil=ev_open=ev_exit=0;gp=&plats[L.geom][0][0];
}
void tick(u8 in){
 u8 x,z,top,t,oldy,a; s16 u; u8 w; u16 ny;
 if(L.mirror){a=in&(I_LEFT|I_RIGHT); if(a==I_LEFT||a==I_RIGHT) in^=(I_LEFT|I_RIGHT);}
 /* turning: 1.5 units a frame; on release the craft carries on to the next 22.5-degree step */
 a=in&(I_LEFT|I_RIGHT);
 if(a==I_LEFT)turn=1; else if(a==I_RIGHT)turn=2; else if(!(hd&15))turn=0;
 if(turn){ tc^=1; w=(tc&&(hd&15)!=((turn==1)?1:15))?2:1; if(turn==1)hd-=w; else hd+=w; }
 if(in&I_UP){ if(spd<340)spd+=12; }
 else if(in&I_DOWN){ if(spd>-220)spd-=16; }
 else { if(spd>8)spd-=6; else if(spd<-8)spd+=8; else spd=0; }
 a=hd>>2;
 if(spd){ px+=ssmul(sn[a],(s8)(spd>>2))>>4; pz+=ssmul(sn[a+16],(s8)(spd>>2))>>4; }
 x=px>>8; z=pz>>8; w=255;
 if(x>=246){ if(x<251)w=1; else w=3; } else if(x<10) w=3;
 if(w!=255){ px=(px&0x8000)?((u16)245<<8):((u16)10<<8); x=px>>8; w=(x>128)?1:3; }
 if(door_open&&w==L.door){ u=(w==1)?128-(s16)z:(s16)z-128; u-=door_u[L.geom]; if(u>-23&&u<23&&(u8)((u8)(py>>8)-door_lo)<52)ev_exit=1; }
 w=255;
 if(z>=246||z<10){ pz=(pz&0x8000)?((u16)245<<8):((u16)10<<8); z=pz>>8; w=(z>128)?0:2; }
 if(door_open&&w==L.door){ u=(w==0)?(s16)x-128:128-(s16)x; u-=door_u[L.geom]; if(u>-23&&u<23&&(u8)((u8)(py>>8)-door_lo)<52)ev_exit=1; }
 /* vertical */
 oldy=(u8)(py>>8);
 vy-=18; 
 sc_x=x;sc_z=z;sc_y=oldy;scan();top=sc_top;t=sc_t;
 shadow_y=top;
 if(squash)squash--;
 ny=py+vy; if(vy<0&&(u16)(-vy)>py) ny=0;      /* never below the floor */
 if(vy<0&&ny<=((u16)top<<8)){
  ny=(u16)top<<8; squash=9; ev_bounce=1; on_plat=t;
  if(t==255){power=0;vy=bv[4];}
  else {
   if(in&I_B2){power=0;vy=bv[5];}
   else { if(in&I_B1){if(power<3)power++;} else power=0; vy=bv[power]; }
   if(t<16){u16 m=1u<<t; if(coils_left&m){coils_left&=~m;ev_coil=1; if(!coils_left){door_open=1;ev_open=1;}}}
  }
  if(top>=62)camlvl=1; else if(top<=50)camlvl=0;
 }
 if(ny<(40*256))camlvl=0;
 py=ny;
}
