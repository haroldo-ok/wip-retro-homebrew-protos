/* Everything that happens in a duel: moves, shots, hazards, rival brains. Runs from ROM bank 2. */
#include "common.h"
const int stx0[4]={-1900,1900,-2100,2000}, stz0[4]={1500,2100,-1900,-1500};
/* per-machine tuning                 EMBER COBBLE HERON QUERN LORD */
const u8 walkspd[5]={44,34,50,47,36}, dashspd[5]={128,104,146,134,112}, turn[5]={16,12,18,16,14};
const u8 sdmg[5]={7,10,6,6,6}, scool[5]={7,17,5,5,11}, sspd[5]={225,170,250,235,200}, sheat[5]={13,26,8,10,12}, bdmg[5]={15,9,17,17,11}, armor[5]={7,7,6,5,8};
/* ---- combat ---- */
Shot *spawn(Mech *m,int h,u8 v,u8 dmg,u8 big,u8 life){ /* big: 0 small 1 homing heavy 2 straight heavy 3 homing shard */
	u8 i,a=h>>2; Shot *s=sh;
	for(i=0;i<NS;i++,s++)if(!s->life){
		if(m->buff)dmg+=dmg>>1;
		s->own=(m==&en); s->big=big; s->dmg=dmg; s->life=life;
		s->vx=sr6(muls(sin64[a],v)); s->vz=sr6(muls(sin64[a+64],v)); s->x=m->x+(s->vx<<1); s->z=m->z+(s->vz<<1); s->y=m->y+360; s->vy=0;
		return s; }
	return 0;
}
void shoot(Mech *m,Mech *o,int h,u8 big){
	u8 k=m->kind; int d; Shot*s=big?spawn(m,h,190,bdmg[k],1,60):spawn(m,h,sspd[k],sdmg[k],k==1,44);
	if(s){ d=o->y-m->y; if(d>200)s->vy=26; else if(d<-200)s->vy=-30; }
}
void ring(Mech *m,int a){ u8 i; Shot*s; for(i=0;i<8;i++){ s=spawn(m,a&1023,150,14,2,34); if(s)s->y=90; a+=128; } } /* hugs the floor: jump it */
void hazard(int x,int z,u8 kind,u8 life,u8 own){ u8 i; Haz*q=hz; for(i=0;i<NH;i++,q++)if(!q->life){q->x=x;q->z=z;q->kind=kind;q->life=life;q->own=own;return;} }
void boom(int x,int z,int y){ boomx=x;boomz=z;boomy=y;boomt=6; }
void addfury(Mech *m,u8 v){ m->fury+=v; if(m->fury>100)m->fury=100; }
void bigmsg(const char*t){ msg(t); msgt=36; }
void drop(int x,int z){ itx=x;itz=z;itk=rnd()%3;itt=250; }
void warn(void){ tell=12; PSGSFXPlay(sfx_warn,SFX_CHANNEL2); }
void pillar(u8 j,u8 d){ if(sth[j]>d)sth[j]-=d; else { sth[j]=0; boom(stx[j],stz[j],300); shake=6; PSGSFXPlay(sfx_boom,SFX_CHANNELS2AND3); if(!itt)drop(stx[j],stz[j]);
	if(arena==0){ /* Glazeworks: kilns blow up */ if(pl.y<400&&dist(pl.x-stx[j],pl.z-stz[j])<1250)hurt(&pl,11,1,bearing(pl.x-stx[j],pl.z-stz[j])); if(en.y<400&&dist(en.x-stx[j],en.z-stz[j])<1250)hurt(&en,11,1,bearing(en.x-stx[j],en.z-stz[j])); } } }
void hurt(Mech *m,u8 d,u8 heavy,int kh){ /* heavy: 1 knocks down, 2 also breaks a guard */
	Mech *o=(m==&pl)?&en:&pl; u8 big;
	if(m->inv||over)return;
	d=(u8)(((u16)d*armor[m->kind])>>3); if(m==&pl){ if(!diff)d-=d>>2; if(!level)d-=d>>1; else if(level==2)d+=d>>2; }
	if(m->st==ST_GUARD&&heavy<2){ d>>=2; heavy=0; addfury(m,4); PSGSFXPlay(sfx_guard,SFX_CHANNELS2AND3); }
	else { PSGSFXPlay(sfx_hit,SFX_CHANNELS2AND3); addfury(m,(d>>1)+1); addfury(o,d);
		if(m==&en){ if(cmbt)cmbn++; else cmbn=1; cmbt=45; score+=d+cmbn; } }
	if(m->ward){ d>>=1; if(heavy<2)heavy=0; }
	if(m->kind==K_BOSS&&heavy){heavy=0; if(m->st!=ST_SUPER){m->st=ST_HIT;m->t=9;} shake=5;}
	m->hp-=d; if(m->hp<0)m->hp=0;
	if(!m->hp&&m->kind==K_BOSS&&!bossp){ /* second wind: hotter, faster, angrier */
		bossp=1; m->hp=60; itx=(pl.x+stx0[1])>>1; itz=pl.z>>1; itk=0; itt=250; m->fury=0; m->st=ST_SUPER; m->t=42; m->ward=m->inv=42; stop=14; shake=16; palreq=1; m->y=0; bigmsg("IT BURNS HOTTER"); msgt=50; boom(m->x,m->z,300); PSGSFXPlay(sfx_boom,SFX_CHANNELS2AND3); return; }
	boom(m->x,m->z,m->y+300); big=heavy||!m->hp; if(big){shake=5;stop=3;}
	if(big){m->st=ST_DOWN;m->t=m->hp?18:90;m->inv=m->hp?34:0;m->dir=(u8)(((kh-m->h+64)>>7)&7);}
	else if((m->st<ST_HIT&&m->st!=ST_JUMP||m->st==ST_LUNGE)&&!m->ward&&m->kind!=K_BOSS){m->st=ST_HIT;m->t=7;}
}
const u8 dirtab[16]={8,0,4,8,6,7,5,6,2,1,3,2,8,0,4,8};
void move(Mech *m,u8 dir,u8 spd){ u8 a=(u8)(m->h>>2)+(dir<<5); m->x+=sr6(muls(sin64[a],spd)); m->z+=sr6(muls(sin64[a+64],spd)); }
void ability(Mech *m,Mech *o,u8 up,u8 d,int want){
	u8 i,a=m->h>>2,own=m==&en; int x,z;
	if(up){ m->fury=0; m->st=ST_SUPER; m->t=m->kind==0?28:42; m->ward=m->t; stop=10; if(own)warn(); bigmsg(spn[m->kind]); PSGSFXPlay(sfx_super,SFX_CHANNELS2AND3); return; }
	m->heat-=40; m->skcd=own&&m->kind==K_BOSS?45:80; PSGSFXPlay(sfx_big,SFX_CHANNELS2AND3); if(!own){msg(skn[m->kind]);msgt=20;}
	m->st=ST_FIRE; m->t=8;
	switch(m->kind){
	case K_BOSS: case 0: x=sin64[a]*9; z=sin64[a+64]*9; for(i=1;i<4;i++)hazard(m->x+x*i,m->z+z*i,HZ_FIRE,150,own); break;
	case 1: m->ward=120; break;
	case 3: /* reel the rival in, unless it guards */
		if(gap<4200&&o->st!=ST_GUARD&&!o->inv&&o->st!=ST_DOWN){ i=(u8)(want>>2); boom(o->x,o->z,o->y+300); o->x=m->x+sin64[i]*15; o->z=m->z+sin64[i+64]*15; o->y=0; if(!o->ward){o->st=ST_HIT;o->t=13;} m->t=4; } break;
	default: boom(m->x,m->z,300); i=(u8)(want>>2)+(d>4?64:d<4?192:0); /* reappear beside or behind the rival */
		m->x=o->x+sin64[i]*17; m->z=o->z+sin64[i+64]*17; m->h=bearing(o->x-m->x,o->z-m->z); m->inv=10; m->st=ST_WALK; }
}
void step(Mech *m,Mech *o,u8 ctl){
	int dx,dz; static int want,df,q; static u16 ds; ds=gap; u8 d=dirtab[ctl&15],edge=ctl&~m->old,k=m->kind,i,tr=turn[k],own=m==&en;
	m->old=ctl; m->anim++; if(m->cool)m->cool--; if(m->inv)m->inv--; if(m->ward)m->ward--; if(m->buff)m->buff--; if(m->skcd)m->skcd--;
	if(m->heat<100&&m->st!=ST_FIRE&&m->st!=ST_GUARD)m->heat++;
	want=own?brg^512:brg; df=((want-m->h+512)&1023)-512;
	/* 1+2 with the pad centred: guard (forgives presses a few ticks apart) */
	if((ctl&BOTH)==BOTH&&(edge&BOTH)&&d==8&&m->heat>8&&(m->st==ST_WALK||m->st==ST_FIRE||(m->st==ST_MELEE&&m->t>6)||(m->st==ST_JUMP&&m->vy>75&&m->y<400&&!m->did))){ m->st=ST_GUARD;m->t=0;m->y=0; }
	switch(m->st){
	case ST_WALK:
		if(d<8)move(m,d,walkspd[k]);
		if(edge&C_DASH){ m->did=0; if(d<8){m->st=ST_DASH;m->dir=d;m->t=15;PSGSFXPlay(sfx_dash,SFX_CHANNEL3);} else {m->st=ST_JUMP;m->vy=106;m->air=0;PSGSFXPlay(sfx_jump,SFX_CHANNEL2);} break; }
		if((ctl&C_FIRE)&&!m->cool){
			if(ds<1250&&(edge&C_FIRE)&&df<150&&df>-150){m->st=ST_MELEE;m->t=own?12:9;m->cmb=0;m->did=0;PSGSFXPlay(sfx_melee,SFX_CHANNELS2AND3);break;}
			if(m->heat>=sheat[k]){m->heat-=sheat[k];m->cool=scool[k];m->st=ST_FIRE;m->t=5;shoot(m,o,(df<40&&df>-40)?want:m->h,0);PSGSFXPlay(sfx_shot,SFX_CHANNEL2);}
		} break;
	case ST_DASH:
		move(m,m->dir,dashspd[k]); tr=0;
		if((edge&C_FIRE)&&!m->did&&m->heat>=25){
			m->did=1;m->heat-=25;
			if(m->dir==0&&ds<2600){m->st=ST_LUNGE;m->t=own?17:12;m->h=want;if(own)warn();PSGSFXPlay(sfx_melee,SFX_CHANNELS2AND3);break;}
			PSGSFXPlay(sfx_big,SFX_CHANNELS2AND3);
			if(m->dir>2&&m->dir<6)hazard(m->x,m->z,HZ_MINE,255,own);
			else { q=(df<90&&df>-90)?want:m->h; shoot(m,o,q,1); if(k==1){shoot(m,o,(q+50)&1023,1);shoot(m,o,(q-50)&1023,1);} }
		}
		if((edge&C_DASH)&&m->t<11){m->st=ST_JUMP;m->vy=100;m->did=0;m->air=0;PSGSFXPlay(sfx_jump,SFX_CHANNEL2);break;}
		if(!--m->t){m->st=ST_WALK;m->cool=4;} break;
	case ST_LUNGE: /* rivals wind up first, so it can be read */
		tr=2; if(m->t>11){m->t--;break;} if(ds>560)move(m,0,190); if(ds<900&&o->y<400){hurt(o,m->buff?21:14,1,m->h);m->st=ST_WALK;m->cool=8;} else if(!--m->t){m->st=ST_HIT;m->t=5;} break;
	case ST_JUMP:
		tr=44;
		if(m->air){m->air--;tr=0;move(m,m->dir,dashspd[k]);}
		else { if(d<8)move(m,d,(walkspd[k]*3)>>1); m->vy-=7; }
		m->y+=m->vy;
		if((edge&C_DASH)&&!(m->did&2)){ m->did|=2; if(d<8){m->air=9;m->dir=d;m->vy=0;PSGSFXPlay(sfx_dash,SFX_CHANNEL3);} else {m->vy=84;PSGSFXPlay(sfx_jump,SFX_CHANNEL2);} }
		if(edge&C_FIRE){
			if(ctl&C_D){m->st=ST_SLAM;m->vy=-150;m->air=own?7:0;if(own)warn();PSGSFXPlay(sfx_melee,SFX_CHANNELS2AND3);break;}
			if(!(m->did&1)&&m->heat>=20){m->did|=1;m->heat-=20;shoot(m,o,want,1);PSGSFXPlay(sfx_big,SFX_CHANNELS2AND3);} }
		if(m->y<=0){m->y=0;m->st=ST_WALK;m->cool=3;} break;
	case ST_SLAM:
		tr=44; if(m->air){m->air--;break;} if(ds>500)move(m,0,60); m->y+=m->vy;
		if(m->y<=0){ m->y=0; m->st=ST_HIT; m->t=9; shake=8; boom(m->x,m->z,60); PSGSFXPlay(sfx_boom,SFX_CHANNELS2AND3);
			if(ds<1250&&o->y<250)hurt(o,m->buff?24:16,2,want);
			for(i=0;i<4;i++)if(sth[i]&&dist(m->x-stx[i],m->z-stz[i])<1100)pillar(i,9); }
		break;
	case ST_FIRE: tr=5; if(d<8)move(m,d,walkspd[k]>>1); if(!--m->t)m->st=ST_WALK; break;
	case ST_MELEE: /* three swings, the last one floors */
		tr=12; if(m->t>4&&ds>600)move(m,0,96); m->t--; if((edge&C_FIRE)&&m->t<8)m->did=1;
		if(m->t==4&&ds<1000&&o->y<400){ i=m->cmb==2?13:6; if(m->buff)i+=i>>1; hurt(o,i,m->cmb==2,m->h); }
		if(!m->t){ if(m->did&&m->cmb<2){m->cmb++;m->t=8;m->did=0;PSGSFXPlay(sfx_melee,SFX_CHANNELS2AND3);} else {m->st=ST_WALK;m->cool=9;} } break;
	case ST_GUARD:
		if(m->t<200)m->t++; if((m->anim&1)&&m->heat)m->heat--;
		if((ctl&BOTH)!=BOTH||!m->heat){m->st=ST_WALK;m->cool=3;break;}
		if(d<8&&(edge&15)){ if(d==0&&m->fury==100)ability(m,o,1,d,want); else if(m->heat>=40&&!m->skcd)ability(m,o,0,d,want); } break;
	case ST_SUPER:
		tr=20; i=--m->t;
		if(k==0){ if(i==16||i==5){ring(m,i<<2);shake=8;PSGSFXPlay(sfx_boom,SFX_CHANNELS2AND3);} }
		else if(k==1){ if(!(i&7))hazard(o->x+(((int)rnd()-128)<<1),o->z+(((int)rnd()-128)<<1),HZ_SHELL,20,own); }
		else if(k==3){ if(i%3==0){ Shot*q=spawn(m,((u16)i*37)&1023,170,9,2,40); if(q)q->y=m->y+200; q=spawn(m,((u16)i*37+512)&1023,170,9,2,40); if(q)q->y=m->y+200; PSGSFXPlay(sfx_shot,SFX_CHANNEL2);} }
		else if(k==K_BOSS){ if(i==26||i==8){ring(m,i<<3);shake=8;PSGSFXPlay(sfx_boom,SFX_CHANNELS2AND3);} else if(bossp&&!(i&7))hazard(o->x+(((int)rnd()-128)<<1),o->z+(((int)rnd()-128)<<1),HZ_SHELL,24,own); }
		else if(!(i%5)){ spawn(m,(want+((i&1)?150:-150))&1023,210,6,3,48); PSGSFXPlay(sfx_shot,SFX_CHANNEL2); }
		if(!i){m->st=ST_WALK;m->cool=6;} break;
	case ST_HIT: tr=0; if(!--m->t)m->st=ST_WALK; break;
	case ST_DOWN: tr=0; if(m->t>10&&m->hp)move(m,m->dir,70); if(m->y>0){m->y-=60;if(m->y<0)m->y=0;} if(!--m->t)m->st=m->hp?ST_WALK:ST_DOWN; break;
	}
	if(m->hp==0&&m->st!=ST_DOWN){m->st=ST_DOWN;m->t=90;}
	if(df>(int)tr)df=tr; else if(df<-(int)tr)df=-(int)tr; if(tr)m->h=(m->h+df)&1023;
	if(m->x>LIM)m->x=LIM; if(m->x<-LIM)m->x=-LIM; if(m->z>LIM)m->z=LIM; if(m->z<-LIM)m->z=-LIM;
	if(m->y<800)for(i=m->anim&1;i<4;i+=2)if(sth[i]){ dx=m->x-stx[i]; if(dx<420&&dx>-420){ dz=m->z-stz[i]; if(dz<420&&dz>-420){ if((dx<0?-dx:dx)>(dz<0?-dz:dz))m->x=stx[i]+(dx<0?-420:420); else m->z=stz[i]+(dz<0?-420:420);} } }
	if(ds<620&&m->y<500&&o->y<500){ dx=m->x-o->x;dz=m->z-o->z; if((dx<0?-dx:dx)>(dz<0?-dz:dz))m->x+=dx<0?-60:60; else m->z+=dz<0?-60:60; }
	if(itt&&m->y<300){ dx=m->x-itx; if(dx<460&&dx>-460){ dz=m->z-itz; if(dz<460&&dz>-460){ itt=0; PSGSFXPlay(sfx_item,SFX_CHANNEL2);
		if(itk==0){m->hp+=20;if(m->hp>100)m->hp=100;} else if(itk==1)addfury(m,40); else m->buff=200;
		if(!own){ msg(itk==0?"REPAIR":itk==1?"FURY UP":"OVERDRIVE"); msgt=24; } } } }
}
/* x,z,y += vx,vz,vy */
void adv(Shot *s) __naked { (void)s; __asm
	ld	e,l
	ld	d,h
	ld	bc,#6
	add	hl,bc
	ld	b,#3
1$:	ld	a,(de)
	add	a,(hl)
	ld	(de),a
	inc	de
	inc	hl
	ld	a,(de)
	adc	a,(hl)
	ld	(de),a
	inc	de
	inc	hl
	djnz	1$
	ret
	__endasm; }
void step_shots(void){
	u8 i,j,v; Haz*q=hz; static Shot*s; static Mech*t; static int dx,dz,h,w,sx,sz,sy; s=sh;
	for(i=0;i<NS;i++,s++)if(s->life){
		s->life--; adv(s); sx=s->x; sz=s->z; sy=s->y; if(sy<0){s->life=0;continue;}
		if(s->own){t=&pl;dx=pl.x-sx;dz=pl.z-sz;}else{t=&en;dx=en.x-sx;dz=en.z-sz;}
		if(dx<300&&dx>-300&&dz<300&&dz>-300){ h=sy-t->y; if(h>-120&&h<900&&t->st!=ST_DOWN&&!t->inv){
			if(t->st==ST_GUARD&&t->t<9){ /* just guard: send it straight back */
				s->own^=1; s->vx=-s->vx; s->vz=-s->vz; s->life=40; s->big=2; addfury(t,12); PSGSFXPlay(sfx_guard,SFX_CHANNELS2AND3); if(!s->own){msg("REFLECT");msgt=20;} continue; }
			hurt(t,s->dmg,s->dmg>8,bearing(s->vx,s->vz)); s->life=0; continue; } }
		else if((s->big==1&&(s->life&3)==0&&s->life>30)||(s->big==3&&(s->life&3)==(i&3)&&s->life<40)){
			v=s->big==3?70:22; w=bearing(dx,dz);h=bearing(s->vx,s->vz);w=((w-h+512)&1023)-512; if(w>(int)v)w=v;if(w<-(int)v)w=-(int)v; h=((h+w)&1023)>>2; s->vx=sr6(muls(sin64[h],190)); s->vz=sr6(muls(sin64[h+64],190)); }
		if(sy<950)for(j=s->life&1;j<4;j+=2)if(sth[j]){ dx=sx-stx[j];if(dx<260&&dx>-260){dz=sz-stz[j];if(dz<260&&dz>-260){s->life=0;boom(sx,sz,sy);pillar(j,s->big?4:1);break;}} }
	}
	for(i=0;i<NH;i++,q++)if(q->life){
		q->life--; t=q->own==1?&pl:&en;
		if(q->kind==HZ_VENT){ if(q->life>50||(q->life&15))continue; if(q->life==48)PSGSFXPlay(sfx_big,SFX_CHANNELS2AND3);
			if(pl.y<300&&dist(pl.x-q->x,pl.z-q->z)<520)hurt(&pl,8,0,pl.h); if(en.y<300&&en.kind!=K_BOSS&&dist(en.x-q->x,en.z-q->z)<520)hurt(&en,8,0,en.h); continue; }
		if(q->kind==HZ_SHELL){ if(q->life)continue; boom(q->x,q->z,80); shake=4; PSGSFXPlay(sfx_boom,SFX_CHANNELS2AND3); if(t->y<300&&dist(t->x-q->x,t->z-q->z)<620)hurt(t,9,0,t->h); }
		else if(!((q->life^i)&1)&&t->y<150){ dx=t->x-q->x; if(dx<430&&dx>-430){ dz=t->z-q->z; if(dz<430&&dz>-430){
			if(q->kind==HZ_MINE){q->life=0;hurt(t,14,1,bearing(dx,dz));} else if(!(q->life&14))hurt(t,5,0,t->h); } } }
	}
	if(itt)itt--; else if((frames30&255)==200)drop(((int)rnd()-128)*24,((int)rnd()-128)*24);
}
/* rival personalities                 EMBER rushes, COBBLE shells from afar, HERON circles, QUERN reels in, LORD advances */
const u16 rmin[5]={0,2300,1300,800,700}, rmax[5]={1500,3900,2700,2500,2600};
const u8 pfire[5]={7,12,10,9,6}, pdash[5]={110,40,90,70,60}, pskill[5]={10,12,16,18,14};
u8 ai(void){
	static u8 side; u16 ds; u8 r,i,c,k=en.kind; int df;
	if(mode>=MO_TRAIN)return 0;
	if(agt){ agt--; return (en.st==ST_GUARD&&!agt)?BOTH|agx:BOTH; } /* holding a guard, ending in a skill if agx */
	if(en.st==ST_MELEE)return ((en.t&1)&&(rnd()<90+diff*30))?C_FIRE:0;
	ds=gap; r=rnd();
	if(en.st==ST_JUMP){ if(ds<1100&&en.vy<20&&pl.y<200&&r<40+diff*20)return C_D|C_FIRE; if(en.vy<-10&&r<8+diff*5)return (r&1?C_L:C_R)|C_DASH; }
	if(ait){ait--;} else {
		if(!(r&(k==2?15:3)))side^=1; /* Heron keeps circling the same way */
		c=side?C_L:C_R; i=rnd();
		if(ds>rmax[k]){ c=C_U|((r&4)?0:c); if(i<pdash[k])c=C_U|C_DASH; }
		else if(ds<1250&&k!=1&&i<90+diff*35)c=C_FIRE;
		else if(ds<rmin[k]){ c|=C_D; if(i<100)c=C_D|C_DASH; else if(i<130)c=C_DASH; }
		else if(i<pdash[k]>>1)c|=C_DASH;
		else if(i<pdash[k]>>1|32&&ds<2600&&k!=1)c=C_U|C_DASH;
		else if(i>240)c=C_DASH;
		else if(k==1&&i>120)c=0;
		aic=c; ait=9+(rnd()&15)-(diff<<1);
		if(en.st==ST_WALK){ r=rnd(); agx=0;
			if(en.fury==100&&r<90+diff*30){agt=5;agx=C_U;return BOTH;}
			if(en.heat>60&&!en.skcd&&(k!=3||ds>1600)&&(k!=2||ds<3500)&&r<pskill[k]+diff*9){agt=5;agx=(r&1)?C_L:C_R;return BOTH;} }
	}
	c=aic; if(en.old&C_DASH)c&=~C_DASH;
	df=(((brg^512)-en.h+512)&1023)-512; r=rnd();
	if(en.st==ST_WALK&&df<30&&df>-30&&r<pfire[k]+diff*12)c|=C_FIRE;
	if((en.st==ST_DASH||en.st==ST_JUMP)&&r<9+diff*15)c|=C_FIRE;
	if(en.st==ST_WALK&&r<8+diff*14)for(i=0;i<NS;i++)if(sh[i].life&&!sh[i].own&&dist(sh[i].x-en.x,sh[i].z-en.z)<1300){ if((r&6)==0&&en.heat>30){agt=10;agx=0;return BOTH;} c=(side?C_L:C_R)|C_DASH;break;}
	return c;
}
/* ---- arena features ---- */
const s8 wdx[4]={18,0,-18,0}, wdz[4]={0,-18,0,18};
void arena_tick(void){
	u8 t=(u8)frames30,i; int v;
	switch(arena){
	case 1: /* Salt Terrace: gusts push machines, more so in the air */
		if(t==130&&!msgt){i=(u8)(frames30>>8)&3;wx=wdx[i];wz=wdz[i];msg("THE WIND RISES");msgt=30;}
		wind=t>=160&&(wx|wz);
		if(wind){ v=wx; pl.x+=pl.y?v<<1:v; en.x+=en.y?v<<1:v; v=wz; pl.z+=pl.y?v<<1:v; en.z+=en.y?v<<1:v; } break;
	case 2: /* Night Dock: two crates run on rails */
		v=(frames30&256)?11:-11; stx[0]+=v; stz[2]-=v; break;
	case 3: /* The Crucible: vents smoke, then erupt */
		if((t&127)==60)hazard(pl.x+(((int)rnd()-128)<<1),pl.z+(((int)rnd()-128)<<1),HZ_VENT,95,2);
		else if((t&127)==100)hazard(((int)rnd()-128)*26,((int)rnd()-128)*26,HZ_VENT,95,2); break;
	}
}
void begin_fight(void){
	u8 i,h=pl.hp; for(i=0;i<NS;i++)sh[i].life=0; for(i=0;i<NH;i++)hz[i].life=0; for(i=0;i<4;i++){sth[i]=8;stx[i]=stx0[i];stz[i]=stz0[i];}
	if(arena==2){stx[0]+=1400;stz[2]-=0;frames30=0;}
	itt=shake=stop=msgt=cmbt=cmbn=agt=tell=wind=palreq=tuts=0; wx=wz=0; bossp=(mode==MO_SURVIVAL); pl.ward=en.ward=pl.buff=en.buff=pl.skcd=en.skcd=pl.cmb=en.cmb=0;
	pl.x=0;pl.z=-2300;pl.h=0;en.x=0;en.z=1600;en.h=512; pl.y=en.y=0;pl.hp=en.hp=100;pl.st=en.st=ST_WALK;pl.heat=en.heat=100;pl.cool=en.cool=0;pl.inv=en.inv=0;pl.kind=ptype;en.kind=etype;pl.old=en.old=0xff; if(mode==MO_SURVIVAL&&wins){ pl.hp=h+35; if(pl.hp>100)pl.hp=100; }pl.t=en.t=0;
	secs=etype==K_BOSS?99:80;tick=0;over=0;ait=0;aic=0;boomt=0;brg=0;
}
void combat(u8 ctl){
	if(tell)tell--;
	if(stop){stop--;return;}
	brg=bearing(en.x-pl.x,en.z-pl.z); gap=dist(en.x-pl.x,en.z-pl.z);
	step(&pl,&en,ctl); step(&en,&pl,over?0:ai()); step_shots(); if(!over&&mode<MO_TRAIN)arena_tick(); if(cmbt)cmbt--;
}
