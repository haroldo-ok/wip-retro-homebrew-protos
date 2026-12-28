/* Ball movement. Positions are in 1/128 pixel, speeds in 1/128 pixel per frame.
 * The ROM holds, for every possible ball centre, which part it touches, how deep,
 * and the direction of the surface, so a collision is just a lookup. */
/* (a*b)>>7 for signed 16 x signed 8 (|b|<=127), rounded toward zero */
static int mulq7(int a, int b) __naked __sdcccall(1) {
  (void)a;(void)b;
__asm
    ld a,h
    xor a,d
    push af
    bit 7,h
    jr z,1$
    xor a,a
    sub a,l
    ld l,a
    sbc a,a
    sub a,h
    ld h,a
1$: ld a,e
    bit 7,d
    jr z,2$
    neg
2$: ex de,hl                 ; seven shift-and-add steps, unrolled for speed
    or a,a
    ld hl,#0
    rra
    jr nc,10$
    add hl,de
10$: srl h
    rr l
    rra
    jr nc,11$
    add hl,de
11$: srl h
    rr l
    rra
    jr nc,12$
    add hl,de
12$: srl h
    rr l
    rra
    jr nc,13$
    add hl,de
13$: srl h
    rr l
    rra
    jr nc,14$
    add hl,de
14$: srl h
    rr l
    rra
    jr nc,15$
    add hl,de
15$: srl h
    rr l
    rra
    jr nc,16$
    add hl,de
16$: srl h
    rr l
    ex de,hl
    pop af
    rla
    ret nc
    xor a,a
    sub a,e
    ld e,a
    sbc a,a
    sub a,d
    ld d,a
    ret
__endasm;
}
static u8 rnd(void){ u8 b=rng&1; rng>>=1; if(b) rng^=0xB400; return (u8)rng; }
static void kickv(u8 a,int f){ vx+=mulq7(f,cosq[a]); vy+=mulq7(f,sinq[a]); }
static void hit_obj(u8 id,u8 a,int vn);             /* rules.c */
/* reflect off a surface facing a, when vn (speed along it) is inwards; e: bounciness 1-3 */
static void bounce(u8 a,int vn,u8 e){
    int k=-vn;
    if(k>60){ if(e==2) k+=k>>1; else if(e==1) k+=(k>>2)+(k>>3); else if(e==3) k+=(k>>1)+(k>>3); }
    vx+=mulq7(k,cosq[a]); vy+=mulq7(k,sinq[a]);
}
#define HI(v) (((u8*)&(v))[1])
#define LO(v) (((u8*)&(v))[0])
static int last_vn;
static void hit_static(u8 *p,u8 b){               /* p: this position in the object map, b: its chunk */
    u8 o=*p,id,a,d;
    id=o&31; d=o>>5;
    if(id>=K_T0&&id<=K_T3&&obj_on[O_T0+(id-K_T0)]) return;
    SMS_mapROMBank(ba[b]); LO(p)=(LO(p)&63)|ca[b]; a=*p;
    last_vn=mulq7(vx,cosq[a])+mulq7(vy,sinq[a]);
    if(id>=K_GATE&&last_vn>=0) return;
    if(d){ int c=cosq[a],n=sinq[a]; do{ bx+=c; by+=n; }while(--d); }
    if(last_vn<0){ bounce(a,last_vn,id>=K_GATE?1:id>=K_B0?3:2); if(id!=K_WALL) hit_obj(id,a,last_vn); }
}
/* rt: 0 left, 1 right, 2 the table's upper flipper */
static void hit_flip(u8 rt){
    u8 x,y,d,a,r,mv,m,pos; u8 *p; int sv=0;
    if(rt==2){ y=py_-up_y0; m=up_right; x=m?up_x-px_:px_-up_x; }
    else { y=py_-374; m=rt; x=rt?133-px_:px_-43; }
    if(x>=48||y>=48) return;
    if(m){ pos=fr_pos; mv=fr_mv; } else { pos=fl_pos; mv=fl_mv; }
    a=BANK_FLIP; p=(u8*)0x8000; while(pos>=3){ pos-=3; a++; }
    SMS_mapROMBank(a);
    if(pos){ p+=4608; if(pos==2) p+=4608; }
    p+=((u16)y<<5)+((u16)y<<4)+x;
    d=*p; if(!d) return;
    a=p[2304]; if(m) a=128-a;
    d--;
    if(d){ int c=cosq[a],n=sinq[a]; do{ bx+=c; by+=n; }while(--d); }
    if(mv){ r=x>11?x-11:0; if(r>28) r=28; if(a>128) sv=(u16)r*FLIP_POWER+40; }
    sv=mulq7(vx,cosq[a])+mulq7(vy,sinq[a])-sv;
    if(sv<0) bounce(a,sv,1);
}
/* move the flippers k of their 16 steps; a full stroke takes four frames */
static void flip_step(u8 k){
    fl_mv=fr_mv=0;
    if(keyL){ if(fl_pos<16){fl_pos+=k;fl_mv=1;} } else if(fl_pos) fl_pos-=k;
    if(keyR){ if(fr_pos<16){fr_pos+=k;fr_mv=1;} } else if(fr_pos) fr_pos-=k;
}
static void clampv(void){
    if(vx>VMAX) vx=VMAX; else if(vx<-VMAX) vx=-VMAX;
    if(vy>VMAX) vy=VMAX; else if(vy<-VMAX) vy=-VMAX;
}
/* position units to pixels (same as >>7, but quick on this processor) */
#define PIXELS() { t=HI(by); py_=(u16)t<<1; if(LO(by)&0x80) LO(py_)|=1; t=HI(bx)<<1; if(LO(bx)&0x80) t|=1; px_=t; }
static void ball_free(void){
    static u8 n,i,s,k,b,t; static int m,m2,dx,dy; static u8 *p;
    vy+=grav; clampv();
    m=vx<0?-vx:vx; m2=vy<0?-vy:vy; if(m2>m) m=m2;
    if(m>512){n=4;s=2;} else {n=2;s=1;}
#if FINE_FLIPPERS
    /* near a moving flipper: four small steps, one flipper position each */
    if(((keyL&&fl_pos<16)||(keyR&&fr_pos<16))&&(py_>=370||(up_on&&(u8)(py_-up_y0)<48))){ n=4; s=2; }
    k=n==4?1:2;
#endif
    dx=vx; dy=vy; if(s==2){ dx>>=2; dy>>=2; } else { dx>>=1; dy>>=1; }
    for(i=0;i<n;i++){
#if FINE_FLIPPERS
        flip_step(k);
#else
        if(!i||i==(n>>1)) flip_step(2);
#endif
        bx+=dx; by+=dy;
        PIXELS(); if(py_>=446) return;
        b=HI(by)>>5; b+=b+b; if(t&0x80) b+=2; else if(t&0x40) b++;       /* which chunk */
        SMS_mapROMBank(bo[b]);                     /* the usual case: nothing here, one lookup */
        LO(p)=(t&63)|co[b]; HI(p)=0x80|(LO(py_)&63);
        if(*p) hit_static(p,b);
        else if(py_<374&&!(up_on&&py_<256)) continue;
        if(py_>=374){ if(py_<422) hit_flip(px_<88?0:1); }
        else if(up_on&&(u8)(py_-up_y0)<48&&py_<256) hit_flip(2);
        PIXELS();
        dx=vx; dy=vy; if(s==2){ dx>>=2; dy>>=2; } else { dx>>=1; dy>>=1; }
    }
}
static void balls_touch(void){                   /* equal masses: swap velocities when closing */
    int dx,dy,t;
    if(bmode!=B_FREE||b2.mode!=B_FREE) return;
    dy=(int)py_-(int)b2.ypix; if(dy>10||dy<-10) return;
    dx=(int)px_-(int)(b2.xpix); if(dx>10||dx<-10||(u8)(dx*dx)+(u8)(dy*dy)>110) return;
    if(((vx-b2.sx)>>4)*dx+((vy-b2.sy)>>4)*dy<0){ t=vx;vx=b2.sx;b2.sx=t; t=vy;vy=b2.sy;b2.sy=t; SFX2(sfx_tick); }
    if(dx>=0){ bx+=64; b2.x-=64; } else { bx-=64; b2.x+=64; }
    if(dy>=0){ by+=64; b2.y-=64; } else { by-=64; b2.y+=64; }
}
