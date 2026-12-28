// EMBERSHELL - Sega Master System. Pre-rendered 3D worlds streamed as reversible tile deltas.
#include "SMSlib.h"
#include "../gen/data.h"
typedef unsigned char u8;typedef unsigned int u16;typedef signed char s8;
#define ABS(a) ((a)<0?-(a):(a))
// ---------------------------------------------------------------- sound
volatile u8 vb;u8 vbt,pal;static u8 palc;
__sfr __at 0x7F PSG;
static const u8*const*mu;const u8*mp[4];static u8 md[4],mn[4],ma[4];u8 music_on;
static const u8*sfx;u8 sfxpri;
// sfx frames: tone lo|0x80.. stored as period(2), vol, noise(0xff none) ; end = 0xff,0xff
#define SF(p,v,n) (p)&255,(p)>>8,v,n
static const u8 s_jump[]={SF(420,3,255),SF(360,2,255),SF(310,2,255),SF(270,3,255),SF(235,4,255),SF(205,6,255),SF(180,8,255),0xff,0xff};
static const u8 s_roll[]={SF(300,4,0xE5),SF(500,4,0xE5),SF(340,4,0xE5),SF(560,5,0xE5),SF(400,6,0xE6),SF(640,8,0xE6),SF(460,10,0xE6),0xff,0xff};
static const u8 s_gem[]={SF(107,2,255),SF(107,4,255),SF(71,2,255),SF(71,3,255),SF(71,5,255),SF(71,8,255),0xff,0xff};
static const u8 s_brk[]={SF(700,2,0xE4),SF(520,2,0xE5),SF(820,3,0xE4),SF(600,4,0xE5),SF(900,6,0xE5),SF(700,8,0xE6),0xff,0xff};
static const u8 s_hit[]={SF(200,1,0xE4),SF(260,1,0xE4),SF(340,2,0xE5),SF(440,2,0xE5),SF(560,3,0xE5),SF(700,4,0xE6),SF(850,6,0xE6),SF(1000,8,0xE6),0xff,0xff};
static const u8 s_bell[]={SF(143,1,255),SF(143,3,255),SF(113,1,255),SF(113,3,255),SF(95,1,255),SF(95,3,255),SF(71,1,255),SF(71,2,255),SF(71,4,255),SF(71,6,255),SF(71,8,255),SF(71,11,255),0xff,0xff};
static const u8 s_boom[]={SF(900,0,0xE6),SF(1000,0,0xE6),SF(980,1,0xE6),SF(1010,2,0xE6),SF(990,3,0xE6),SF(1020,5,0xE6),SF(1000,7,0xE6),SF(1020,10,0xE6),0xff,0xff};
static const u8 s_tick[]={SF(142,3,255),SF(142,7,255),0xff,0xff};
static const u8 s_spring[]={SF(500,2,255),SF(400,2,255),SF(320,2,255),SF(250,2,255),SF(190,2,255),SF(140,3,255),SF(105,5,255),SF(80,8,255),0xff,0xff};
static const u8 evol[4]={2,6,3,4};static const u8 edec[4]={3,1,3,0};
static void psg_off(void){PSG=0x9f;PSG=0xbf;PSG=0xdf;PSG=0xff;}
static void mus_load(void){u8 i;for(i=0;i<4;i++){mp[i]=mu[i];md[i]=1;mn[i]=0;}}
void play(const u8*const*m){music_on=0;mu=m;mus_load();sfx=0;psg_off();music_on=1;}
void fx(const u8*s){if(sfx&&sfxpri&&s==s_gem)return;sfxpri=(s!=s_gem);sfx=s;}
#define CHN(i,sfxmute,env) \
  if(!--md[i]){v=*mp[i];if(v==255){mp[i]=mu[i];v=*mp[i];} \
    if(v==254){md[i]=255;mn[i]=0;}else{mn[i]=v;md[i]=mp[i][1];mp[i]+=2;ma[i]=0;if(v&&!sfxmute){p=mus_per[v];PSG=0x80|(i<<5)|((u8)p&15);PSG=(u8)(p>>4);}}} \
  if(!sfxmute){if(!mn[i]||md[i]<2)v=15;else{v=env;if(v>13)v=i==1?15:13;}PSG=0x90|(i<<5)|v;} \
  if(ma[i]<120)ma[i]++;
static void snd(void){u8 v;u16 p;static const u8*s;
  if(music_on){u8 bk=*(volatile u8*)0xFFFF;SMS_mapROMBank(MUS_B);
    CHN(0,0,2+(ma[0]>>3))
    if(ma[0]>14&&!(ma[0]&1)&&mn[0]){p=mus_per[mn[0]];if(ma[0]&4)p++;else p--;PSG=0x80|((u8)p&15);PSG=(u8)(p>>4);}
    CHN(1,sfx,6+(ma[1]>>1))
    CHN(2,0,3+(ma[2]>>3))
    if(!--md[3]){v=*mp[3];if(v==255){mp[3]=mu[3];v=*mp[3];}
      if(v==254){md[3]=255;mn[3]=0;}else{mn[3]=v;md[3]=mp[3][1];mp[3]+=2;ma[3]=0;if(v&&!sfx)PSG=v==1?0xE6:v==2?0xE4:0xE5;}}
    if(!sfx){if(!mn[3])v=15;else{v=(mn[3]==2?7:4)+(ma[3]<<1);if(v>15)v=15;}PSG=0xF0|v;}
    if(ma[3]<120)ma[3]++;
    SMS_mapROMBank(bk);}
  if(sfx){s=sfx;if(s[0]==0xff&&s[1]==0xff){sfx=0;PSG=0xbf;PSG=0xff;if(mn[1]){p=mus_per[mn[1]];PSG=0xA0|((u8)p&15);PSG=(u8)(p>>4);}}
    else{p=s[0]|(s[1]<<8);PSG=0xA0|((u8)p&15);PSG=(u8)(p>>4);PSG=0xB0|s[2];if(s[3]!=255){PSG=s[3];PSG=0xF0|s[2];}else PSG=0xff;sfx=s+4;}}
}
__sfr __at 0xDC JOYA;static volatile u8 klat;
void frame_isr(void){klat|=~JOYA;vb++;vbt++;snd();if(pal&&++palc==5){palc=0;snd();}}
// ---------------------------------------------------------------- VDP asm
u8 dispoff;
// tile upload: HL=vram addr|0x4000 DE=src. full-speed while blanked, 28T paced otherwise.
static void up_tile(u16 a,const u8*s) __naked __sdcccall(1){(void)a;(void)s;
__asm
  di
  ld a,l
  out (0xbf),a
  ld a,h
  out (0xbf),a
  ei
  ex de,hl
  ld a,(_dispoff)
  or a
  jr nz,1$
  in a,(0x7e)
  cp #0xc2
  jr c,2$
  cp #0xf6
  jr nc,2$
1$:
  ld c,#0xbe
  .rept 32
  outi
  .endm
  ret
2$:
  ld bc,#0x20be
3$:
  outi
  jr nz,3$
  ret
__endasm;}
static void up_tiles(u16 a,const u8*s,u8 n){while(n--){up_tile(a,s);a+=32;s+=32;}}
// name-table runs: [bytes, addr lo, addr hi, data...]* 0
static void nt_runs(const u8*p) __naked __sdcccall(1){(void)p;
__asm
  ld c,#0xbe
1$:
  ld a,(hl)
  or a
  ret z
  ld b,a
  inc hl
  di
  ld a,(hl)
  out (0xbf),a
  inc hl
  ld a,(hl)
  out (0xbf),a
  ei
  inc hl
2$:
  outi
  jr nz,2$
  jr 1$
__endasm;}
u8 sn,satalt;static u8 sy[66];static u8 sx[132];static u8*sxp;static u8*volatile satp;static volatile u8 satn;
static void sat_push(void){
  satn=sn>10?sn-10:0;
  if(satn&&(satalt^=1)){satp=sy+sn-1;
__asm
  di
  xor a
  out (0xbf),a
  ld a,#0x7f
  out (0xbf),a
  ei
  ld hl,#_sy
  ld bc,#0x0abe
1$:
  outi
  jr nz,1$
  ld hl,(_satp)
  ld a,(_satn)
  ld b,a
2$:
  outd
  jr nz,2$
  ld a,#0xd0
  nop
  nop
  nop
  out (0xbe),a
  di
  ld a,#0x80
  out (0xbf),a
  ld a,#0x7f
  out (0xbf),a
  ei
  ld hl,#_sx
  ld b,#20
3$:
  outi
  jr nz,3$
__endasm;
    satp=sx+(((u16)sn-1)<<1);
__asm
  ld hl,(_satp)
  ld a,(_satn)
  ld d,a
  ld c,#0xbe
4$:
  outi
  nop
  nop
  nop
  outi
  dec hl
  dec hl
  dec hl
  dec hl
  dec d
  jr nz,4$
__endasm;
  }else{
__asm
  di
  xor a
  out (0xbf),a
  ld a,#0x7f
  out (0xbf),a
  ei
  ld hl,#_sy
  ld a,(_sn)
  inc a
  ld b,a
  ld c,#0xbe
5$:
  outi
  jr nz,5$
  ld a,(_sn)
  add a,a
  jr z,7$
  ld b,a
  di
  ld a,#0x80
  out (0xbf),a
  ld a,#0x7f
  out (0xbf),a
  ei
  ld hl,#_sx
6$:
  outi
  jr nz,6$
7$:
__endasm;
  }}
// one entry of a stream upload list. rec in bank b at p
static u8 rb,rn;static const u8*rp;
static void rec_one(void) __naked{
__asm
  ld a,(_rb)
  ld (0xffff),a
  ld hl,(_rp)
  ld c,(hl)
  inc hl
  ld b,(hl)
  inc hl
  ld e,(hl)
  inc hl
  ld d,(hl)
  inc hl
  ld (_rp),hl
  ld a,d
  srl a
  add a,#2
  ld (0xffff),a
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
  ex de,hl
  ld l,c
  ld h,b
  jp _up_tile
__endasm;}
// (|a| * b)>>8 with sign : a in HL, b on stack-> use sdcccall(1): HL=a, E? -> pass b as u16 in DE
static int mulsh(int a,u16 b) __naked __sdcccall(1){(void)a;(void)b;
__asm
  ; HL=a DE=b(8bit in E). result DE
  ld a,h
  or a
  push af
  jp p,1$
  xor a
  sub l
  ld l,a
  sbc a,a
  sub h
  ld h,a
1$:
  ld c,l
  ld b,h
  ld a,e
  ld hl,#0
  ld d,#0        ; D:HL accumulates (a*b); shift-in multiplier A msb first
  .rept 8
  add hl,hl
  rl d
  add a,a
  jr nc,.+6
  add hl,bc
  jr nc,.+3
  inc d
  .endm
  ld e,h         ; >>8
  pop af
  ret p
  xor a
  sub e
  ld e,a
  sbc a,a
  sub d
  ld d,a
  ret
__endasm;}
// ---------------------------------------------------------------- state
enum{CORR,UNUSED_MODE,CHASE,CART,BOSS};
u8 state,level,lives,embers,armor,cpi;           // state: 0 title 1 card 2 play 3 dead 4 won 5 over 6 end 7 map 8 results
int hx,hy,hz,vx,vy,vz,floory;u8 dir,ground,roll,rcool,inv,timer,anim,coyote,jbuf,mode;
u16 keys,pk;u8 tick;
u8 shown,target,vst;int shownz;static u16 stz;int vcam,berr,vcx,vcy,scx,scy;u8 maxlag;static u16 camoff;
u8 ost[112];static int osx[112];static u8 osy[112],osc[112],osq[112];static u8 ofirst,oend,shver;
static const Lev*L;static Strm M;
u8 pfx_t,pfx_k;static int px,py,pz;u8 tickframes;
u8 godmode,got,hits,freeze,flash;u16 tt;static u8 tacc;
u8 bst,bt,bhp;int bx,by,bz,btx;static u8 bfrm,bbuf;
struct{u8 on;int x,z,vx;}orb[3];
int cz;static u8 cfrm;
typedef struct{u8 magic,unl,cur;u8 medal[12];u16 best[12];u8 sec[3];u8 chk;}Save;
Save sv;
// ---------------------------------------------------------------- sprite tile cache
static const u8 cbase[6]={32,44,56,68,72,76};static u16 cid[6];static u8 cus[6],cty[6];static u8 ogen,oforce,cmin;
static u8 cw[6],ch[6];
static u8 cache(u16 id,u8 ty){u8 i,a,b,w,h,bk;const Fr*f;const u8*p;
  for(i=0;i<6;i++)if(cid[i]==id){cus[i]=ogen;return i;}
  SMS_mapROMBank(FRS_B);f=&frs[id];w=f->c;h=f->r;bk=f->b;p=f->p;
  if(w<3&&h<2){a=3;b=6;}else{a=cmin;b=3;}
  for(i=a;i<b;i++)if((u8)(ogen-cus[i])>=2){cid[i]=id;cty[i]=ty;cus[i]=ogen;cw[i]=w;ch[i]=h;SMS_mapROMBank(bk);up_tiles(0x4000|((u16)cbase[i]<<5),p,(w*h)<<1);return i;}
  for(i=0;i<6;i++)if(cty[i]==ty){cus[i]=ogen;return i;}
  return 255;}
static u8*syp;
static void spr(int x,int y,u8 t){if(x<0||x>248||y<-15||y>191||sn>=63)return;*syp++=(u8)(y-1);*sxp++=(u8)x;*sxp++=t;sn++;}
#define RAW(X,Y,T) {*syp++=(u8)(Y);*sxp++=(u8)(X);*sxp++=(T);sn++;}
static void obj_draw(u8 ty,u16 id,int x,int y){u8 c=cache(id,ty),t,i,j,w;if(c==255)return;t=cbase[c];w=cw[c];x-=w<<2;j=ch[c];y-=(u16)j<<4;
  if(sn>55)return;
  if(x>=0&&x<232&&y>0&&y<200){u8*p=sxp,*q=syp;u8 yy=(u8)y-1,x0=(u8)x,xx;sn+=j==2?w<<1:w;
    do{xx=x0;i=w;do{*q++=yy;*p++=xx;*p++=t;t+=2;xx+=8;}while(--i);yy+=16;}while(--j);sxp=p;syp=q;return;}
  for(;j;j--){int q=x;for(i=w;i;i--){spr(q,y,t);t+=2;q+=8;}y+=16;}}
// ---------------------------------------------------------------- world stream
static Step cs;
static void getstep(u8 k){SMS_mapROMBank(M.sb);cs=M.sp[k];}
static void cam_set(void){SMS_mapROMBank(M.cb);scx=M.cp[(u16)shown<<1];scy=M.cp[((u16)shown<<1)+1];shver++;}
static void stream_flip(void){ // first thing in VBlank
  if(vst==2){SMS_mapROMBank(cs.fb);nt_runs((const u8*)cs.fnt);shown++;shownz+=STEPZ;vst=0;cam_set();}
  else if(vst==4){SMS_mapROMBank(cs.bb);nt_runs((const u8*)cs.bnt);rb=cs.bb;rn=cs.bn;rp=(const u8*)cs.bl;shown--;shownz-=STEPZ;vst=3;cam_set();}
}
static void stream_fill(u8 until){
  if(mode==BOSS)return;
  if(!vst){if(target>shown){getstep(shown+1);rb=cs.fb;rn=cs.fn;rp=(const u8*)cs.fl;vst=1;}else if(target<shown){getstep(shown);vst=4;}}
  if(vst==1||vst==3){while(rn){if(vb>=until)return;rec_one();rn--;}
    if(vst==1)vst=2;else{vst=0;if(target<shown){getstep(shown);vst=4;}}}
}
static void seek(const Snap*s){u16 i,v;const u16*p;u16 a=0x4000|(100*32);
  shown=target=s->k;shownz=(int)s->k*STEPZ;stz=shownz;vst=0;
  for(i=0;i<348;i++){SMS_mapROMBank(s->b);p=(const u16*)s->p;v=p[i];SMS_mapROMBank(2+(v>>9));up_tile(a,(const u8*)(0x8000|((v&511)<<5)));a+=32;}
  SMS_mapROMBank(s->b);SMS_VRAMmemcpy(0x3800+3*64,(const u8*)(s->p+696),1344);SMS_mapROMBank(M.cb);scx=M.cp[(u16)shown<<1];scy=M.cp[((u16)shown<<1)+1];shver++;}
#pragma save
#pragma opt_code_size
// ---------------------------------------------------------------- HUD
static const u16 hmap[16]={496,497,498,499,500,501,502,503,92,93,94,95,96,97,98,99};
static u8 hudq;
static void hput(u8 x,u8 t){SMS_setNextTileatXY(x,1);SMS_setTile(hmap[t]|TILE_USE_SPRITE_PALETTE);}
static u8 tm,ts;static u8 tacc2;
static void hud_time(void){hput(21,tm);hput(22,15);hput(23,ts/10);hput(24,ts%10);}
static void hud(void){u8 i;
  if(hudq&2)hud_time();
  if(hudq&1){hput(3,11);hput(4,14);hput(5,lives>9?9:lives);
    if(mode==BOSS)for(i=0;i<3;i++)hput(13+i,i<bhp?12:13);else{hput(13,10);hput(14,14);hput(15,embers/10);hput(16,embers%10);}
    hput(28,armor?12:13);hput(29,armor?12:13);}hudq=0;}
static void hud_init(void){u8 i,x,y;SMS_mapROMBank(ART_B);for(i=0;i<8;i++)up_tile(0x4000|((496+i)*32),hudtiles+i*32);for(;i<16;i++)up_tile(0x4000|((84+i)*32),hudtiles+(u16)i*32);
  for(y=0;y<3;y++){SMS_setNextTileatXY(0,y);for(x=0;x<32;x++)SMS_setTile(97|TILE_USE_SPRITE_PALETTE);}
  for(x=0;x<32;x++){SMS_setNextTileatXY(x,0);SMS_setTile(97|TILE_USE_SPRITE_PALETTE);}
  up_tiles(0x4000|(88*32),shtiles,4);hudq=3;hud();}
#pragma restore
// ---------------------------------------------------------------- physics
static const u8 okind[10]={0,1,2,3,4,5,6,7,9,10};
static u8 ophase(u8 i){return ((u8)(tick+(i<<4))>>1)&63;}
static int swing(u8 i,u8 amp){return mulsh((int)sintab[ophase(i)]<<3,amp);}
#define JON(a) (((u8)(tick+(a))&127)>=84&&((u8)(tick+(a))&127)<118)
static u8 cell(int x,int z){u8 c;if(z<0)return 0;x+=1024;if(x<0||x>=2048)return 0;c=L->gp[((u16)(z>>7)<<5)+(x>>6)];return c;}
static int flr(int x,int z){u8 a,b;
  SMS_mapROMBank(L->gb);
  a=cell(x-36,z-20);b=cell(x+36,z-20);if(b>a)a=b;b=cell(x-36,z+30);if(b>a)a=b;b=cell(x+36,z+30);if(b>a)a=b;return a?((int)a-16)<<4:-2048;}
static void pfx(u8 k,int x,int y,int z){if(k==12&&pfx_t&&pfx_k==8)return;pfx_k=k;pfx_t=k==8?8:6;px=x;py=y;pz=z;oforce=1;}
static void hurt(void){if(inv||godmode||state!=2)return;hits++;flash=3;freeze=3;fx(s_hit);if(armor){armor=0;inv=45;hudq|=1;return;}state=3;timer=0;vy=70;}
static void addember(u8 n){embers+=n;hudq|=1;if(embers>=50){embers-=50;if(lives<9)lives++;fx(s_bell);}else fx(s_gem);}
static const u8 dtab[16]={255,0,4,255,6,7,5,6,2,1,3,2,255,0,4,255};
static const s8 dvx[8]={0,30,43,30,0,-30,-43,-30};static const s8 dvz[8]={43,31,0,-31,-43,-31,0,31};
static int appr(int v,int t,u8 a){if(v<t){v+=a;if(v>t)v=t;}else if(v>t){v-=a;if(v<t)v=t;}return v;}
static void hero_tick(void){u8 d,wasg=ground;int tx,tz,nx,nz,f;
  d=dtab[keys&15];tx=tz=0;
  if(mode==CART){vz=appr(vz,48,4);dir=0;vx=appr(vx,keys&8?38:keys&4?-38:0,9);}
  else{
    if(roll){roll--;if(d!=255)dir=d;tx=dvx[dir];tz=dvz[dir];tx+=tx>>2;tz+=tz>>2;if(!roll)rcool=5;}
    else{if(rcool)rcool--;if(d!=255){dir=d;tx=dvx[d];tz=dvz[d];}
      if((pk&PORT_A_KEY_1)&&!rcool){roll=14;fx(s_roll);}}
    if(roll){vx=tx;vz=tz;}else{vx=appr(vx,tx,ground?12:7);vz=appr(vz,tz,ground?12:7);}
  }
  if(pk&PORT_A_KEY_2)jbuf=5;else if(jbuf)jbuf--;
  if(ground)coyote=5;else if(coyote)coyote--;
  if(jbuf&&coyote){
    vy=84;if(roll){vy=106;fx(s_spring);}else fx(s_jump);ground=0;coyote=jbuf=0;}
  if(!ground){if(vy>56&&!(keys&PORT_A_KEY_2))vy=56;vy-=7;if(vy<-110)vy=-110;hy+=vy;}
  nx=hx+vx;nz=hz+vz;
  if(mode==BOSS){if(nz<1340)nz=1340;if(nz>3420)nz=3420;}
  else{if(nz<1280)nz=1280;if(nz>23800)nz=23800;}
  f=flr(nx,nz);
  if(f>hy+165){f=flr(nx,hz);if(f>hy+165){nx=hx;f=flr(hx,hz);}nz=hz;vz=0;}
  if(nx>1000)nx=1000;if(nx<-1000)nx=-1000;
  hx=nx;hz=nz;floory=f;
  if(ground){if(f<hy-140){ground=0;vy=0;}else hy=f;}
  else if(vy<=0&&hy<=f){hy=f;ground=1;if(vy<-30&&!roll)pfx(12,hx,hy,hz-20);vy=0;}
  if(hy<-900){hy=-900;if(godmode){hy=512;vy=0;}else{hits++;armor=0;inv=0;state=3;timer=12;flash=3;fx(s_hit);}}
  if(inv)inv--;(void)wasg;
}
// ---------------------------------------------------------------- objects
static struct{u8 type,amp;int x,z,y;}o;
static u8 mv_any,ofull;
static void win(void){state=4;timer=0;roll=0;play(mus_win);}
static void collide(void){u8 i,n=L->on,near,bk=L->ob,rl=roll||mode==CART;const Obj*op;int dx,dy,dz,x,lo=hz-150,hi=hz+150;
  SMS_mapROMBank(bk);op=&L->op[ofirst];
  for(i=ofirst;i<n;i++,op++){
    if(op->z<lo)continue;if(op->z>hi)break;
    if(ost[i]==1)continue;
    o.type=op->type;x=op->x;o.z=op->z;o.y=op->y;o.amp=op->amp;
    if((o.type>=2&&o.type<=4)||o.type==9)x+=swing(i,o.amp);
    dx=hx-x;if(dx>=150||dx<=-150)continue;
    dz=hz-o.z;if(dz>=150||dz<=-150)continue;
    dy=hy-o.y;near=dx<118&&dx>-118&&dz<112&&dz>-112;
    switch(o.type){
      case 0:if(dy<120&&dy>-330){ost[i]=1;got++;addember(1);oforce=1;}break;
      case 1:case 6:if(near&&dy<230&&dy>-250){oforce=1;
          if(rl||(vy<0&&dy>90)){ost[i]=1;got++;pfx(8,x,o.y,o.z);if(!rl)vy=76;if(o.type==6){armor=1;hudq|=1;fx(s_bell);}else{fx(s_brk);addember(3);}}
          else{hx-=vx;hz-=vz;if(dz<0&&vz>0)vz=0;if(dz>0&&vz<0)vz=0;if((dx<0)==(vx>0))vx=0;if(ABS(dx)>ABS(dz)){hx+=dx<0?-6:6;}else hz+=dz<0?-6:6;}}break;
      case 2:case 3:case 4:if(near&&dy<220&&dy>-300){
          if((o.type!=3&&vy<0&&dy>70)||(o.type!=4&&rl&&!(mode==CART&&o.type==3))){ost[i]=1;pfx(8,x,o.y,o.z);fx(s_brk);freeze=2;if(!rl)vy=76;oforce=1;}
          else hurt();}break;
      case 5:if(!ost[i]&&dy<300&&dy>-100){ost[i]=2;cpi=1;fx(s_bell);oforce=1;}break;
      case 7:if(ground||dy<200)win();break;
      case 8:if(JON(o.amp)&&dx<90&&dx>-90&&dz<90&&dz>-90&&dy<330&&dy>-60)hurt();break;
      case 9:if(near&&dy<260&&dy>-280)hurt();break;
    }}}
static u16 oid(u8 i,u8 sc,u8 mv){u8 k=okind[o.type];u16 id;
  id=fbase[k]+(u16)sc*fnum[k];
  switch(o.type){
    case 5:if(ost[i])id++;break;
    case 7:case 4:id+=(tick>>2)&3;break;
    case 2:case 3:id+=((tick>>2)&3)+(mv==1?0:4);break;
    case 8:{u8 t=(tick+o.amp)&127,f=0;if(t>=64&&t<80)f=(t>>1)&1;else if(t>=80&&t<84)f=1;else if(t>=84&&t<118)f=2+((t>>2)&1);else if(t>=118&&t<122)f=1;id+=(L->world<<2)+f;}break;
    case 9:id+=L->world;break;}
  return id;}
static u8 lift_y(u8 i){s8 s=sintab[ophase(i)];u8 a=s<0?-s:s;return (u8)(((u16)a*a)>>8);}
static void ember_draw(int x,u8 yy,u8 S){if(sn>58)return;
  if(S<92){if(x>3&&x<252)RAW(x-4,yy,80)}else if(S<150){if(x>3&&x<252)RAW(x-4,yy,82)}else if(x>7&&x<248){RAW(x-8,yy,84)RAW(x,yy,86)}}
static void pfx_draw(void){int dz=pz-shownz;if(dz>1330&&dz<3900){u8 S=stab[(u16)dz>>4];int x=128+(mulsh(px-scx,S)>>3),y=HORY+(mulsh(scy-py,S)>>3);
  if(pfx_k==8)obj_draw(8,fbase[8]+((8-pfx_t)>>1),x,y+3);else obj_draw(12,fbase[12]+((6-pfx_t)>>1),x,y+1);}}
static void chaser_draw(void);
static void objects(void){u8 i,n,bk=L->ob;int x,dz;const Obj*op;u8 mv;
  SMS_mapROMBank(bk);
  while(ofirst<L->on&&L->op[ofirst].z<shownz+1330)ofirst++;
  while(ofirst&&L->op[ofirst-1].z>=shownz+1330)ofirst--;
  if(!oforce&&ofull==shver&&((tick&3)||!mv_any))return;
  ofull=shver;oforce=pfx_t?1:0;ogen++;sn=10;syp=sy+10;sxp=sx+20;mv_any=0;
  if(mode==CHASE)chaser_draw();
  n=L->on;SMS_mapROMBank(bk);op=&L->op[ofirst];
  for(i=ofirst;i<n;i++,op++){u8 sc;
    if(ost[i]==1)continue;
    SMS_mapROMBank(bk);dz=op->z-shownz;if(dz>15*256)break;
    o.type=op->type;o.amp=op->amp;x=op->x;mv=0;
    if((o.type>=2&&o.type<=4)||o.type==9){u8 p=ophase(i);mv_any=1;x+=swing(i,o.amp);mv=((p+16)&63)<32?1:2;}else if(o.type>=7)mv_any=1;
    if(osq[i]!=shver||mv){u8 S;if(osq[i]!=shver){S=stab[(u16)dz>>4];osc[i]=S;osq[i]=shver;osy[i]=HORY+((mulsh(scy-op->y,S)+4)>>3);}else S=osc[i];
      osx[i]=128+((mulsh(x-scx,S)+4)>>3);}
    if(!o.type){ember_draw(osx[i],osy[i]-13,osc[i]);continue;}
    sc=sctab[(u16)dz>>6];
    obj_draw(o.type,oid(i,sc,mv),osx[i],o.type==9?osy[i]-(lift_y(i)>>2):osy[i]);
  }
  if(pfx_t)pfx_draw();
  oend=sn;
}
// ---------------------------------------------------------------- the pursuer (chase stages)
static u8 csy;static int csx;
static void block(int x,int y,u8 t,u8 w,u8 h){u8 i,j;for(j=h;j;j--){int q=x;for(i=w;i;i--){if(q>=0&&q<=248&&y>0&&y<190&&sn<62)RAW(q,y-1,t)t+=2;q+=8;}y+=16;}}
static void chaser_draw(void){int dz=cz-shownz;u8 S,f;mv_any=1;
  if(dz<1400||dz>3900)return;S=stab[(u16)dz>>4];
  f=(L->world?2:0)+((tick>>3)&1);if(f!=cfrm){cfrm=f;SMS_mapROMBank(cfr[f].b);up_tiles(0x4000|(32*32),cfr[f].p,24);}
  csx=128+(mulsh((hx>>1)-scx,S)>>3);block(csx-16,HORY+(mulsh(scy-(floory>-1000?floory:0)-(((tick>>3)&1)?0:60),S)>>3)-46,32,4,3);}
static void chaser_tick(void){int g=cz-hz,s=39;if(timer<30){timer++;return;}
  if(g>1100)s=50;else if(g<600)s=36;cz-=s;
  if(g<150){hurt();cz=hz+1000;}if(!(tick&15)&&!sfx)fx(s_boom);}
#pragma save
#pragma opt_code_size
// ---------------------------------------------------------------- bosses
static void boss_hit(void){if(!roll)vy=76;roll=0;vz=-43;hz-=60;bhp--;hudq|=1;bst=5;bt=0;freeze=5;flash=2;fx(s_boom);pfx(8,bx,200,bz-100);}
static void boss_tick(void){u8 w=L->world,i;int dx,dz;
  bt++;
  switch(bst){
    case 0:if(bt>50){bst=1;bt=0;}break;
    case 1:dx=mulsh((int)sintab[tick&63]<<3,170);bx=appr(bx,dx,34);bz=appr(bz,3072,44);by=appr(by,0,60);
      if(bt>38+bhp*8){bst=2;bt=0;}break;
    case 2:btx=hx;if(bt>16){bst=3;bt=0;}break;
    case 3:
      if(w==0){if(bt==1||bt==21||bt==41||(bhp==1&&bt==61)){for(i=0;i<3;i++)if(!orb[i].on){orb[i].on=1;orb[i].x=bx;orb[i].z=bz-160;dx=(hx-bx)>>5;if(dx>34)dx=34;if(dx<-34)dx=-34;orb[i].vx=dx;fx(s_roll);break;}}
        if(bt>(bhp==1?76:56)){bst=4;bt=0;}}
      else if(w==1){bx=appr(bx,btx,16);bz-=bhp==1?66:54;if(!(bt&3))fx(s_tick);if(bz<1560){bst=4;bt=0;freeze=3;fx(s_boom);}}
      else{if(bt<14)by+=64;else if(bt<46){bx=appr(bx,hx,bhp==1?38:30);bz=appr(bz,hz,bhp==1?38:30);}
        else if(bt>52){by-=120;if(by<=0){by=0;bst=4;bt=0;freeze=3;fx(s_boom);pfx(8,bx,0,bz-60);dx=ABS(hx-bx);dz=ABS(hz-bz);if(ground&&dx<420&&dz<420)hurt();}}}
      break;
    case 4:if(bt>44+bhp*9){bst=1;bt=0;}break;
    case 5:if(bt>26){bt=0;bst=bhp?1:6;}break;
    case 6:if(!(bt&7)){pfx(8,bx+((bt&8)?90:-90),((int)bt<<3)&255,bz-100);fx(s_brk);}if(bt>50)win();return;
  }
  dx=hx-bx;dz=hz-bz;
  if(dx<250&&dx>-250&&dz<190&&dz>-190&&hy<by+420&&hy>by-260){
    if(bst==4){if(roll||(vy<0&&hy>by+110))boss_hit();}else if(bst==3||(bst&&bst<3&&bz>2900))hurt();}
  for(i=0;i<3;i++)if(orb[i].on){orb[i].z-=46;orb[i].x+=orb[i].vx;if(orb[i].z<1360){orb[i].on=0;continue;}
    dx=hx-orb[i].x;dz=hz-orb[i].z;if(dx<115&&dx>-115&&dz<100&&dz>-100&&hy<140){orb[i].on=0;pfx(8,orb[i].x,0,orb[i].z);if(roll)fx(s_brk);else hurt();}}
}
static void boss_draw(void){u8 S,sc,f,i;int x,y;const Bf*b;
  ogen++;sn=10;syp=sy+10;sxp=sx+20;
  if(pfx_t)pfx_draw();
  for(i=0;i<3;i++)if(orb[i].on){int dz=orb[i].z;S=stab[(u16)dz>>4];obj_draw(13,fbase[13]+(u16)sctab[(u16)dz>>6]*6+(L->world<<1)+((tick>>2)&1),128+(mulsh(orb[i].x-scx,S)>>3),HORY+(mulsh(scy,S)>>3)+2);}
  if(!(bst==6&&bt>40)){
    S=stab[(u16)bz>>4];sc=bz>2700?0:bz>2150?1:2;f=bst==2||bst==3?2:bst>=4?3:((tick>>3)&1);
    f+=L->world*12+(sc<<2);
    if(f!=bfrm){bfrm=f;bbuf^=1;b=&bfr[f];SMS_mapROMBank(b->b);up_tiles(0x4000|((bbuf?136:100)*32),b->p,36);}
    x=128+(mulsh(bx-scx,S)>>3);y=HORY+(mulsh(scy-by,S)>>3);
    if(bst==2)x+=(tick&2)-1;
    if(bst==3&&by>300){S=stab[(u16)bz>>4];i=(u8)(HORY+(mulsh(scy,S)>>3)-6);RAW((u8)x-12,i,88)RAW((u8)x-4,i,90)RAW((u8)x+4,i,90)}
    if(!(bst==5&&(tick&1)))block(x-24,y-46,bbuf?136:100,6,3);
  }
  oend=sn;}
#pragma restore
// ---------------------------------------------------------------- hero
static int shsx,shsy;static u8 hbuf;static u8 hfr;u8 herosx,herosy;
static void hero_draw(void){u8 f,t,i,j;u8 S;int x,y,dz,q;
  {
    berr+=shownz-vcam-(berr>>3);dz=hz-vcam-(berr>>3);if(dz<1300)dz=1300;if(dz>6000)dz=6000;S=stab[(u16)dz>>4];
    x=128+((mulsh(hx-vcx,S)+4)>>3);y=HORY+((mulsh(vcy-hy,S)+4)>>3);
    if(floory>-1000&&hy>=floory){shsx=x-8;shsy=HORY+((mulsh(vcy-floory,S)+4)>>3)-5;}else shsy=-100;}
  if(state==3)f=120+(timer>19?4:timer>>2);
  else if(mode==CART)f=125+(!ground&&!coyote?4:vx>12?3:vx<-12?2:((tick>>1)&1));
  else if(state==4){f=(u8)((dir<<3)+(dir<<2))+((timer>>2)&1?10:8);}
  else if(roll){u8 r=(roll>>1)%6;f=96+(dir&3)*6+(dir<4?5-r:r);}
  else{f=(u8)((dir<<3)+(dir<<2));if(!ground&&!coyote)f+=vy>0?10:11;else if(keys&15){anim++;f+=(anim>>1)&7;}else f+=8+((tick>>4)&1);}
  if(f!=hfr){hfr=f;hbuf^=1;SMS_mapROMBank(HERO_B+((f+HERO_O)>>5));up_tiles(0x4000|(hbuf?512:0),(const u8*)(0x8000|((u16)((f+HERO_O)&31)<<9)),16);}
  sn=0;syp=sy;sxp=sx;if(!(inv&2)){t=hbuf?16:0;q=y-31;if(x>=16&&x<240&&q>0&&q<170){u8 xx;u8 yy=(u8)q-1;for(j=2;j;j--){xx=(u8)x-16;for(i=4;i;i--){RAW(xx,yy,t)t+=2;xx+=8;}yy+=16;}}else for(j=2;j;j--){for(i=0;i<4;i++){spr(x-16+(i<<3),q,t);t+=2;}q+=16;}}
  while(sn<8)RAW(0,224,0)
  herosx=(u8)x;herosy=(u8)y;
}
// ---------------------------------------------------------------- frame
__sfr __at 0x7E VCNT;
static void camera(void){int t,d;
  if(mode==BOSS)return;
  t=hz-camoff+vz*6;if(t<0)t=0;
  while(t>(int)stz+STEPZ/2+20&&target<M.nst-1){target++;stz+=STEPZ;}
  while(t<(int)stz-STEPZ/2-20&&target){target--;stz-=STEPZ;}
  d=(int)stz-vcam;t=d>>3;if(d>0&&!t)t=1;if(t>52)t=52;if(t<-52)t=-52;vcam+=t;
  d=scx-vcx;vcx+=(d+(d>0?3:0))>>2;d=scy-vcy;vcy+=(d+(d>0?3:0))>>2;
  t=target>shown?target-shown:shown-target;if((u8)t>maxlag)maxlag=t;}
static void shadow(void){sn=8;syp=sy+8;sxp=sx+16;if(shsy>30&&shsy<180&&shsx>=0&&shsx<240){RAW(shsx,shsy-1,88)RAW(shsx+8,shsy-1,90)}else{RAW(0,224,0)RAW(0,224,0)}}
static void draw_all(void){hero_draw();shadow();if(mode==BOSS)boss_draw();else objects();sn=oend;sy[sn]=0xD0;}
static void sync(u8 n){if(vb>=n){u8 v=VCNT;if(vb>n||v<0xc0||v>0xd8)n=vb+1;}while(vb<n);tickframes=vb;vb=0;}
static void keysread(void){static u16 old;u8 l=klat;klat=0;keys=SMS_getKeysStatus()&63;pk=(keys|(l&63))&~old;old=keys;}
static void blank(void){vb=0;sync(1);SMS_displayOff();dispoff=1;sn=0;sy[0]=0xD0;sat_push();}
static void unblank(void){vb=0;sync(1);sat_push();SMS_displayOn();dispoff=0;vb=0;}
#pragma save
#pragma opt_code_size
static void screen(u8 n){u8 b=scrb[n];blank();SMS_loadSpritePalette(spal);SMS_mapROMBank(b);SMS_VRAMmemcpy(0,(const u8*)0x8000,446*32);SMS_VRAMmemcpy(0x3800,(const u8*)(0x8000+446*32),1536);
  SMS_loadBGPalette((const u8*)(0x8000+446*32+1536));SMS_setBackdropColor(1);unblank();}
static void spawn(void){const Snap*s=&L->sn[cpi];u8 i;
  blank();mode=L->type;
  SMS_loadBGPalette(M.pal);SMS_loadSpritePalette(spal);seek(s);bhp=3;hud_init();
  hx=s->x;hy=s->y;hz=s->z;vx=vy=vz=0;dir=mode==CHASE?4:0;ground=1;roll=rcool=inv=timer=coyote=jbuf=pfx_t=freeze=flash=0;floory=hy;vcam=shownz;berr=0;vcx=scx;vcy=scy;hfr=255;ofirst=0;
  camoff=mode==CHASE?2125:1792;cmin=mode==CHASE?2:0;cfrm=bfrm=255;
  cz=hz+950;bst=bt=0;bx=by=0;bz=3072;for(i=0;i<3;i++)orb[i].on=0;
  if(mode==BOSS)armor=1,hudq|=1;
  for(i=0;i<6;i++){cid[i]=0xffff;cus[i]=ogen-9;cty[i]=0;}for(i=0;i<112;i++){osq[i]=shver-1;if(ost[i]>2)ost[i]=0;}
  SMS_mapROMBank(EMB_B);up_tiles(0x4000|(80*32),(const u8*)emb_p[0],8);
  state=2;oforce=1;oend=10;draw_all();if(hudq)hud();unblank();}
static void waitbtn(void){do{sync(1);keysread();}while(!(pk&0x30));}
// ---------------------------------------------------------------- text, saves, map, results
static u8 glyph(u8 c){if(c>='A'&&c<='Z')return c-'A';if(c>='0'&&c<='9')return c-'0'+26;switch(c){case ':':return 36;case '.':return 37;case '/':return 38;case '!':return 39;case '-':return 40;case '+':return 41;}return 42;}
static void txt(u8 x,u8 y,const char*s){SMS_setNextTileatXY(x,y);while(*s)SMS_setTile(392+glyph(*s++));}
static void clr(u8 x,u8 y,u8 n){SMS_setNextTileatXY(x,y);while(n--)SMS_setTile(392+42);}
static void num(u8 x,u8 y,u8 v){SMS_setNextTileatXY(x,y);SMS_setTile(v>9?392+26+v/10:392+42);SMS_setTile(392+26+v%10);}
static void timetxt(u8 x,u8 y,u16 t){u8 d,s,m=0;while(t>=600){t-=600;m++;}d=t%10;s=t/10;SMS_setNextTileatXY(x,y);SMS_setTile(418+m);SMS_setTile(392+36);SMS_setTile(418+s/10);SMS_setTile(418+s%10);SMS_setTile(392+37);SMS_setTile(418+d);}
static u8 sum(void){u8 i,c=0x5a;const u8*p=(const u8*)&sv;for(i=0;i<sizeof(Save)-1;i++)c=(c<<1|c>>7)^p[i];return c;}
static void save(void){u8 i;u8*p=(u8*)&sv;sv.chk=sum();__asm di __endasm;SMS_enableSRAM();for(i=0;i<sizeof(Save);i++)SMS_SRAM[i]=p[i];SMS_disableSRAM();__asm ei __endasm;}
static void wipe(void){u8 i,*p=(u8*)&sv;for(i=0;i<sizeof(Save);i++)p[i]=0;sv.magic=0xE6+NLEV;}
static void load(void){u8 i,*p=(u8*)&sv;__asm di __endasm;SMS_enableSRAM();for(i=0;i<sizeof(Save);i++)p[i]=SMS_SRAM[i];SMS_disableSRAM();__asm ei __endasm;
  if(sv.magic==0xE6+OLDN&&sv.chk==sum()){Save n;u8 u=0,c=0;          // 2.0 save: drop the removed stages, keep the rest
    p=(u8*)&n;for(i=0;i<sizeof(Save);i++)p[i]=0;
    for(i=0;i<NLEV;i++){n.medal[i]=sv.medal[okeep[i]];n.best[i]=sv.best[okeep[i]];if(okeep[i]<sv.unl)u=i+1;if(okeep[i]<sv.cur)c=i+1;}
    n.magic=0xE6+NLEV;n.unl=u<NLEV?u:NLEV-1;n.cur=c<=n.unl?c:n.unl;sv=n;save();return;}
  if(sv.magic!=0xE6+NLEV||sv.chk!=sum()||sv.unl>=NLEV)wipe();}
static const char*const mname[4]={"          ","BRONZE    ","SILVER    ","GOLD      "};
static void mapinfo(void){u8 l=sv.cur;char b[8];sync(1);clr(0,19,32);clr(0,21,32);b[0]='1'+levs[l].world;b[1]=0;txt(2,19,"WORLD");txt(8,19,b);txt(11,19,lname[l]);
  if(sv.medal[l]){txt(2,21,mname[sv.medal[l]]);txt(13,21,"BEST");timetxt(18,21,sv.best[l]);}else txt(2,21,"PRESS 1 TO PLAY");}
static void herotiles(u8 f){SMS_mapROMBank(HERO_B+((f+HERO_O)>>5));up_tiles(0x4000,(const u8*)(0x8000|((u16)((f+HERO_O)&31)<<9)),16);}
static void worldmap(void){u8 i,j,x,y,f=255,k,t=0;
  state=7;screen(6);if(mu!=mus_map)play(mus_map);SMS_mapROMBank(ART_B);up_tiles(0x4000|(16*32),medt,12);txt(2,1,"EMBERSHELL");txt(20,1,"LIVES");num(26,1,lives);mapinfo();vb=0;
  x=nodex[sv.cur];y=nodey[sv.cur];
  for(;;){sync(1);sat_push();keysread();t++;
    k=55+((t>>4)&1)+1;if(((t>>4)&1)+56!=f){f=((t>>4)&1)+56;herotiles(f);}
    i=sv.cur;if(pk&(8|1)){if(i<sv.unl)i++;}else if(pk&(4|2)){if(i)i--;}
    if(i!=sv.cur){sv.cur=i;fx(s_tick);mapinfo();}
    if(pk&0x30)break;
    x+=nodex[sv.cur]>x?(nodex[sv.cur]-x>3?3:1):x>nodex[sv.cur]?(x-nodex[sv.cur]>3?-3:-1):0;y+=nodey[sv.cur]>y?1:y>nodey[sv.cur]?-1:0;
    sn=0;syp=sy;sxp=sx;{u8 q=0,yy=y-31;for(j=2;j;j--){u8 xx=x<16?0:x>232?216:x-16;for(i=4;i;i--){RAW(xx,yy,q)q+=2;xx+=8;}yy+=16;}}
    while(sn<10)RAW(0,224,0)
    for(i=0;i<=sv.unl;i++)if(sv.medal[i]&&i!=sv.cur)RAW(nodex[i]-4,nodey[i]-15,22-(sv.medal[i]<<1))
    sy[sn]=0xD0;(void)k;}
  fx(s_bell);}
static void results(void){u8 l=level,m,i,tot=L->tot,nb=0;
  if(L->type==BOSS)m=hits?hits<2?2:1:3;else m=got>=tot?3:got>=(u8)(tot-(tot>>2))?2:1;
  state=8;screen(7);SMS_mapROMBank(ART_B);up_tiles(0x4000|(16*32),medt,12);
  txt(3,6,"STAGE CLEAR!");txt(3,8,lname[l]);
  if(L->type==BOSS){txt(3,11,"HITS TAKEN");num(15,11,hits);}
  else{txt(3,11,"EMBERS+URNS");for(i=0;;i++){sync(2);num(15,11,i);if(i>=got)break;if(!(i&1))fx(s_tick);}txt(17,11,"/");num(18,11,tot);}
  sync(12);txt(3,13,"TIME");timetxt(14,13,tt);
  if(!sv.best[l]||tt<sv.best[l]){if(sv.best[l])nb=1;sv.best[l]=tt;}
  txt(3,15,nb?"NEW BEST!":"BEST");timetxt(14,15,sv.best[l]);
  sync(20);txt(3,18,mname[m]);if(m>sv.medal[l])sv.medal[l]=m;fx(s_bell);
  sn=0;syp=sy;sxp=sx;while(sn<10)RAW(0,224,0)RAW(88,142,22-(m<<1))sy[sn]=0xD0;sync(1);sat_push();
  i=l+1;if(i<NLEV&&i>sv.unl)sv.unl=i;if(l+1<NLEV)sv.cur=l+1;save();
  waitbtn();}
static const u8*const*const lmus[3]={mus_l1,mus_l2,mus_l3};
static void newlevel(void){u8 i;level=sv.cur;L=&levs[level];M=strms[L->strm];cpi=0;got=hits=0;tt=0;tm=ts=tacc=tacc2=0;for(i=0;i<112;i++)ost[i]=0;
  if(!(L->type)&&NSCR>3){state=1;screen(1+L->world);timer=0;while(timer<110){sync(1);keysread();timer++;if(timer>20&&(pk&0x30))break;}}
  spawn();play(mode==BOSS?mus_boss:mode==CHASE||mode==CART?mus_chase:lmus[L->world]);}
static const u8 white[16]={0,0,63,63,63,63,63,63,63,63,63,63,63,63,63,63};
static const u8 dimt[4]={0,0,1,1};
static u8 pausegame(void){u8 p[16],i,c;music_on=0;psg_off();
  for(i=0;i<16;i++){c=M.pal[i];p[i]=dimt[c&3]|dimt[(c>>2)&3]<<2|dimt[c>>4]<<4;}sync(1);SMS_loadBGPalette(p);
  for(;;){sync(1);keysread();if(SMS_queryPauseRequested()){SMS_resetPauseRequest();break;}if((keys&0x30)==0x30)return 1;}
  SMS_loadBGPalette(M.pal);music_on=1;return 0;}
#pragma restore
// one stage; returns 1 cleared, 2 out of lives, 0 left
static u8 stage(void){u8 need=2;newlevel();SMS_resetPauseRequest();
  for(;;){
    sync(need);need=2;             // 30 Hz logic tick, two VBlanks
    sat_push();stream_flip();if(flash){flash--;SMS_loadSpritePalette(flash?white:spal);}if(hudq)hud();
    keysread();
    if(SMS_queryPauseRequested()){SMS_resetPauseRequest();if(pausegame())return 0;continue;}
    if(state==2){tacc+=tickframes;while(tacc>=(pal?5:6)){tacc-=pal?5:6;if(tt<5999)tt++;if(++tacc2==10){tacc2=0;if(++ts==60){ts=0;if(tm<9)tm++;}hudq|=2;}}}
    if(freeze){freeze--;stream_fill(2);continue;}
    tick++;
    if(state==2)hero_tick();
    else if(state==3){timer++;vy-=9;if(timer<20)hy+=vy;if(timer>34){armor=0;hudq|=1;if(!lives)return 2;lives--;spawn();continue;}}
    else if(state==4){timer++;if(timer>75)return 1;}
    if(state==2){if(mode==BOSS)boss_tick();else collide();if(mode==CHASE)chaser_tick();}if(pfx_t)pfx_t--;
    camera();draw_all();
    if(!(tick&3)&&vb<2&&mode!=BOSS){SMS_mapROMBank(EMB_B);up_tiles(0x4000|(80*32),(const u8*)emb_p[(tick>>2)&3],8);}
    need=2;if(mode!=BOSS){u8 g=target>shown?target-shown:shown-target;if(g>2)need=3;}
    stream_fill(need);
  }}
// the V counter jumps back 5 lines on NTSC (DA->D5) and 56 on PAL (F2->BA)
static u8 ispal(void){u8 a=0,b,d;for(;;){b=VCNT;if(b<a){d=a-b;if(a!=0xff&&d<12)return 0;if(d>40&&d<70)return 1;}a=b;}}
void main(void){u8 r,h;
  SMS_displayOff();dispoff=1;SMS_useFirstHalfTilesforSprites(1);SMS_setSpriteMode(SPRITEMODE_TALL);SMS_loadSpritePalette(spal);SMS_setBackdropColor(1);
  pal=ispal();psg_off();SMS_setFrameInterruptHandler(frame_isr);__asm ei __endasm;
  load();
  for(;;){
    state=0;screen(0);play(mus_title);h=0;
    for(;;){sync(1);keysread();if((keys&0x30)==0x30){if(++h>120){wipe();save();fx(s_boom);h=0;}}else{if(h&&h<30&&!(keys&0x30))break;if(keys&0x30)h++;else h=0;if(h>40)h=31;}}
    lives=4;embers=0;armor=0;
    for(;;){worldmap();r=stage();
      if(r==1){results();if(level==NLEV-1){state=6;screen(5);play(mus_title);waitbtn();}}
      else if(r==2){state=5;screen(4);play(mus_over);waitbtn();lives=4;embers=0;}
    }
  }
}
SMS_EMBED_SEGA_ROM_HEADER(9999,0);
SMS_EMBED_SDSC_HEADER(2,1,2026,12,27,"Claude","EMBERSHELL","Original pre-rendered 3D platform adventure");
