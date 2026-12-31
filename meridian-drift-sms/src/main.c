#define EXT
#include "drift.h"
u16 gs; s8 vs_[3]; u16 hist[8]; u8 post,marg,good; u8 npoly; extern volatile u8 padacc; __sfr __at 0xDC PADPORT;
const u16*const pl_offs[6]={pl_off0,pl_off1,pl_off2,pl_off3,pl_off4,pl_off5};
const u8*const pl_dats[6]={pl_dat0,pl_dat1,pl_dat2,pl_dat3,pl_dat4,pl_dat5};
const u8*const t_mdl[9]={0,mdl_station,mdl_shrike,mdl_bulwark,mdl_warden,mdl_freighter,mdl_crate,mdl_missile,mdl_umbral};
const u16 t_size[9]={0,400,100,140,100,190,44,30,110};
const u8 t_grp[9]={0,0,1,2,3,0,2,0,3};
const u8 t_hp[9]={0,255,24,60,40,60,4,1,70};
const u8 t_bounty[9]={0,0,22,65,0,0,0,0,140};
const u8 bgpal[16]={0,RGB(1,1,1),RGB(2,2,2),RGB(3,3,3),RGB(0,0,1),RGB(1,0,0),RGB(3,1,0),RGB(3,3,1),RGB(0,1,2),RGB(0,1,1),RGB(0,2,1),RGB(1,3,2),RGB(0,1,0),RGB(1,0,2),RGB(1,1,3),RGB(2,3,3)};
const u8 titlepal[16]={0,RGB(1,1,1),RGB(2,2,2),RGB(3,3,3),RGB(0,0,1),RGB(1,0,1),RGB(3,1,0),RGB(3,3,1),RGB(0,1,2),RGB(0,1,1),RGB(0,2,1),RGB(1,3,2),RGB(0,1,0),RGB(0,0,2),RGB(0,1,3),RGB(2,3,3)};

/* ---- text ---- */
void prt(u8 x,u8 y,const char*s,u8 hi){ u16 a=0x7800+(((u16)y<<5)+x)*2; u16 f=hi?0x0800:0; while(*s){ vword(a,(u16)cmap[*s++]|f); a+=2; } }
void prn(u8 x,u8 y,u16 v,u8 w,u8 hi){ u16 a=0x7800+(((u16)y<<5)+x+w-1)*2; u16 f=hi?0x0800:0; u8 z=0;
  while(w--){ vword(a,(z&&!v)?69:((70+(v%10))|f)); v/=10; a-=2; z=1; } }
void clr(u8 y0,u8 n){ vfill(0x7800+((u16)y0<<6),(u16)n<<5); }
void msg(const char*s){ clr(18,1); prt(2,18,s,0); msgt=90; }

void music(const u8*m){ PSGStop(); if(m) PSGPlay((void*)m); }

/* ---- galaxy: 64 systems from a seeded generator ---- */
u8 grnd(void){ gs^=gs<<7; gs^=gs>>9; gs^=gs<<8; return (u8)(gs>>3); }
const char syl[32][4]={"VEL","ORA","TYN","KES","MAR","ILO","DUN","SAE","BRO","NIM","QUA","RHE","ZOL","ASH","PEL","UMA","COR","EVI","GAL","HYN","JAS","LUR","OST","TAV","WEN","XAN","YRI","FEN","THO","CAI","SUL","NEX"};
const char*const eco[8]={"GARDEN","HARVEST","RANCH","MIXED","MINING","FOUNDRY","ORBITAL","TECHWORKS"};
const char*const dng[4]={"PATROLLED","QUIET","UNEASY","LAWLESS"};
void sysgen(u8 n){ u8 i,k; char*d=sname; const char*q;
  gs=0x5A17+(u16)n*0x3D09; if(!gs)gs=1; for(i=0;i<4;i++)grnd();
  sysx=20+(n&7)*27+(grnd()&15); sysy=30+(n>>3)*14+(grnd()%11);
  syseco=grnd()&7; sysdng=grnd()&3; if(!n) sysdng=0; syspl=grnd()%6; if(!n)syspl=0; systech=1+(syseco>>1)+(grnd()&7);
  k=2+(grnd()&1); while(k--){ q=syl[grnd()&31]; if(k&&(grnd()&1)){*d++=q[0];*d++=q[1];} else {*d++=q[0];*d++=q[1];*d++=q[2];} } *d=0; }
const char*const goods[10]={"GRAIN","WATER ICE","ORE","TEXTILES","MACHINES","MEDICINE","CIRCUITS","ARTWORK","WEAPONS","STARGLASS"};
const u8 gbase[10]={8,5,14,20,42,55,78,96,110,160};
const s8 gslope[10]={1,1,-1,2,-4,-4,-7,3,-8,12};
void mkmarket(void){ u8 i,r; int p; sysgen(C.sys); gs^=C.mrng; if(!gs)gs=77;
  for(i=0;i<10;i++){ r=grnd(); p=gbase[i]+gslope[i]*(int)(syseco*2-7)/2+(int)(r&7)-3; if(p<2)p=2; mkp[i]=p;
    p=(int)(gslope[i]>0?18-syseco*2:4+syseco*2)+(grnd()&7); if(i>7)p-=6; if(p<0)p=0; mkq[i]=p; } sysgen(C.sys); }
u8 isq(u16 v){ u8 r=0,b=128; while(b){ r|=b; if((u16)r*r>v) r^=b; b>>=1; } return r; }
u8 dist(u8 a,u8 b){ u8 x,y; int dx,dy; sysgen(a); x=sysx;y=sysy; sysgen(b); dx=(int)x-sysx; dy=(int)y-sysy; if(dx<0)dx=-dx; if(dy<0)dy=-dy; if(dx>150||dy>150)return 255; return isq(dx*dx+dy*dy); }
u8 cargo_n(void){ u8 i,n=0; for(i=0;i<10;i++) n+=C.cargo[i]; return n; }

/* ---- save (battery RAM) ---- */
u8 csum(u8*p){ u8 i,s=0x5A; for(i=0;i<sizeof(C)-1;i++) s=(s<<1|s>>7)^p[i]; return s; }
void cpy(u8*d,u8*s,u8 n){ while(n--)*d++=*s++; }
void save(void){ C.magic=MAGIC; C.sum=csum((u8*)&C); SMS_enableSRAM(); cpy((u8*)0x8000,(u8*)&C,sizeof(C)); SMS_disableSRAM(); }
u8 load(void){ SMS_enableSRAM(); cpy((u8*)&C,(u8*)0x8000,sizeof(C)); SMS_disableSRAM(); return C.magic==MAGIC&&C.sum==csum((u8*)&C); }
void newgame(void){ u8 i,*p=(u8*)&C; for(i=0;i<sizeof(C);i++)p[i]=0; C.cr=120; C.fuel=70; C.hold=20; C.mis=2; C.mrng=1; }

/* ---- vector helpers ---- */
void rotab(int*a,int*b,s8 t){ u8 i; r2t=t; for(i=0;i<3;i++){ r2a=a++; r2b=b++; rot2(); } }
#define HI(v) ((s8)(((v)+128)>>8))
void side(Obj*o){ s8 nx=HI(o->n[0]),ny=HI(o->n[1]),nz=HI(o->n[2]),ux=HI(o->u[0]),uy=HI(o->u[1]),uz=HI(o->u[2]);
  vs_[0]=(mul8(uy,nz)-mul8(uz,ny)+256)>>9; vs_[1]=(mul8(uz,nx)-mul8(ux,nz)+256)>>9; vs_[2]=(mul8(ux,ny)-mul8(uy,nx)+256)>>9; }
void scal(int*v,s8 t){ u8 i; int d=0; r2t=t; for(i=0;i<3;i++){ d=0; r2a=&d; r2b=v; rot2(); *v+=d; v++; } }
int dot3(int*a,int*b){ return mul8(HI(a[0]),HI(b[0]))+mul8(HI(a[1]),HI(b[1]))+mul8(HI(a[2]),HI(b[2])); }
void fix(Obj*o){ int d; d=(31752-dot3(o->n,o->n))>>8; if(d>12)d=12; if(d<-12)d=-12; if(d) scal(o->n,d);
  d=(31752-dot3(o->u,o->u))>>8; if(d>12)d=12; if(d<-12)d=-12; if(d) scal(o->u,d);
  d=dot3(o->n,o->u)>>8; if(d>12)d=12; if(d<-12)d=-12; if(d){ int t; u8 i; r2t=d; for(i=0;i<3;i++){ t=0; r2a=&t; r2b=&o->n[i]; { int k=o->n[i]; rot2(); o->n[i]=k; } o->u[i]-=t<<1; } } }

/* ---- objects ---- */
Obj* spawn(u8 ty,int x,int y,int z){ u8 i; Obj*o=ob; for(i=0;i<NOBJ;i++,o++) if(!o->type) goto ok; return 0;
ok: o->type=ty; o->flags=0; o->p[0]=x;o->p[1]=y;o->p[2]=z; o->n[0]=o->n[1]=0;o->n[2]=-ONE; o->u[0]=o->u[2]=0;o->u[1]=ONE; o->spd=10; o->hp=t_hp[ty]; o->t=0; o->mode=0; o->k=0; return o; }

void begin_list(void){ opad=pad; pad^=1; g_ocnt=lastn; g_cnt=0; g_list=lists[pad]; g_mark=pad+1;  sat_n=0; }
void sync_flush(void){ u8 t=tick,d;
 lastn=g_cnt; while(tick==t||(u8)(tick-lasttick)<2){ if(tick!=t&&(u8)(tick-lasttick)<2) t=tick; }
  d=tick-lasttick; fps_vs=d; hist[d>7?7:d]++; if(d>2){ if(marg<100) marg+=8; good=0; } else if(++good>20){ good=0; if(marg) marg--; } lasttick=tick; flush(lists[opad],lists[pad]); frame++; }

/* time-sliced renderer: every object keeps its last image in VRAM (a tile slot) and in the
   previous cell list. Each game frame spends a self-tuning budget on refreshing images. */
u8 im_slot[NOBJ],im_off[NOBJ],im_cnt[NOBJ],im_age[NOBJ]; u8 pend,pendk,pendp,slotn; u8 ks[NOBJ]; int zs[NOBJ];
void images_reset(void){ u8 i; for(i=0;i<NOBJ;i++){ im_cnt[i]=0; im_age[i]=9; im_slot[i]=0xFF; } rt_init(); pend=0xFF; npoly=0; }
// if(pend!=0xFF){ if(pendp<3)render_f(); trow=100; g_left=0; render_b(); } pend=0xFF; npoly=0; }
u8 proj_obj(Obj*o){ int z=o->p[2],x=o->p[0],y=o->p[1],c; u16 k; u8 r=o->type&0x7F;
  o->flags&=~F_VIS; o->k=0; if(z<80) return 0;
  c=z+(z>>2); if(iabs(x)>c||iabs(y)>c) return 0;
  o->sx=c=128+proj(x,z); if(c<-40||c>296) return 0; o->sy=c=st_cy+proj(y,z); if(c<-40||c>st_h+40) return 0;
  if(r==T_STATION) k=33000u/((u16)z>>2); else k=(t_size[r]*330u)/(u16)z;
  if(k>54)k=54; o->k=k; o->flags|=F_VIS; if(k>=5) return 2;
  if(o->sx>=8&&o->sx<255&&o->sy>=0&&o->sy<st_h-1){ dot_x=o->sx; dot_y=o->sy; dot_t=32; dot(); dot_x++; dot(); dot_y++; dot(); dot_x--; dot(); } return 1; }
/* start refreshing object i: free tile slot + matrices; the task does the rest */
void job(u8 i){ Obj*o=&ob[i]; u8 k,s=slotn; side(o); r_model=t_mdl[o->type]; r_cx=o->sx; r_cy=o->sy; r_K=o->k; r_grp=(o->t&0x80)?1:t_grp[o->type];
  r_S[0]=vs_[0];r_S[1]=vs_[1];r_S[2]=vs_[2]; r_U[0]=HI(o->u[0]);r_U[1]=HI(o->u[1]);r_U[2]=HI(o->u[2]); r_N[0]=HI(o->n[0]);r_N[1]=HI(o->n[1]);r_N[2]=HI(o->n[2]);
  do{ if(++s>=nslot)s=0; for(k=0;k<NOBJ;k++) if(im_cnt[k]&&im_slot[k]==s) break; }while(k<NOBJ);
  slotn=s; g_tile=trg; while(s--)g_tile+=ndyn; g_left=ndyn; pend=i; pendk=o->type; rt_done=0; }
void draw_all(void){ u8 ord[NOBJ],i,j,n=0,t,c,old,fin=0xFF; int z; Obj*o=ob;
  for(i=0;i<NOBJ;i++,o++){ if(o->type&&proj_obj(o)==2){ if(im_age[i]<200) im_age[i]++; zs[i]=z=o->p[2]; j=n++; while(j&&zs[t=ord[j-1]]>z){ ord[j]=t; j--; } ord[j]=i; } else if(im_age[i]!=9||im_cnt[i]){ im_cnt[i]=0; im_age[i]=9; if(pend==i) pendk=0xFE; } }
  if(n>nslot-1){ for(i=nslot-1;i<n;i++) im_cnt[ord[i]]=0; n=nslot-1; }
  npoly=n; { int l=258-(int)post-marg; for(i=0;i<n;i++) l-=im_cnt[ord[i]]; rt_lim=l<4?4:l>250?250:l; } rt_hold=0;
  for(;;){ if(pend==0xFF){ c=0; old=0xFF; for(i=0;i<n;i++){ t=ord[i]; if(im_age[t]>c&&t!=fin){ c=im_age[t]; old=t; } } if(old==0xFF) break; job(old); }
    rt_run(); if(!rt_done) break; 
    if(pendk==ob[pend].type){ fin=pend; im_slot[fin]=slotn; im_age[fin]=0; rt_hold=1; hist[1]++; } pend=0xFF; }
  for(i=0;i<n;i++){ t=ord[i]; j=g_cnt; if(t==fin){ re_n=b_cnt; reemit(b_buf); } else { re_n=im_cnt[t]; reemit(lists[opad]+((u16)im_off[t]<<2)); } im_off[t]=j; im_cnt[t]=g_cnt-j; } }
/* ---- planet as pre-rendered sprites ---- */
void planet_load(u8 si){ u8 s,w,h,n; const u8*d; u16 t=392; s=8+(si<<2); w=(s+7)>>3; h=(s+15)>>4; n=w*h*2; BANK(6+pltype); d=pl_dats[pltype]+pl_offs[pltype][si];
  vc_n=n; vcopy(d,t); pl_w=w; pl_h=h; plshown=si; }
void setplpal(u8 t){ u8 i; const u8*p=planet_pal_+t*11; for(i=0;i<11;i++) SMS_setSpritePaletteColor(i+1,p[i]); pltype=t; plshown=99; }
void draw_planet(void){ int x,y,s; if(pl[2]<200) return; if(iabs(pl[0])>pl[2]||iabs(pl[1])>pl[2]) return;
  s=4+(plsize<<1); x=128+proj(pl[0],pl[2]); y=st_cy+proj(pl[1],pl[2]); pl_x=x-(pl_w<<2); pl_y=y-s; pl_t=PLT; planet(); }

/* ---- screen set-up ---- */
void vram_base(void){ BANK(3); vc_n=116; vcopy(base_tiles,1); vc_n=18; vcopy(misc_sprites,374); }
void palettes(const u8*bg){ u8 i; for(i=0;i<16;i++) SMS_setBGPaletteColor(i,bg[i]); SMS_setSpritePaletteColor(0,0); SMS_setSpritePaletteColor(12,RGB(0,3,1)); SMS_setSpritePaletteColor(13,RGB(3,2,0)); SMS_setSpritePaletteColor(14,RGB(3,1,0)); SMS_setSpritePaletteColor(15,RGB(3,3,0)); }
void reset_lists(void){ u16 i; for(i=0;i<768;i++) occ[i]=0; lastn=0; g_cnt=0; pad=0; }
void stars_init(u8 n,u8 h){ u8 i; st_n=n>>2; st_h=h; st_cy=h>>1; g_max=h>>3; pl_max=h-9; if(!st_seed)st_seed=0xACE1; for(i=0;i<n;i++){ stars[i*2]=rnd(); stars[i*2+1]=(int)rnd()>>1; } st_roll=0; st_pit=0; }
void nosprites(void){ sat_n=0; lastn=0; g_ocnt=0; g_cnt=0; flush(lists[0],lists[0]); }
void st_speed(u8 q){ st_q[0]=16+(q>>1); st_q[1]=16+q-(q>>2); st_q[2]=16+q-(q>>1); st_q[3]=16+q; if(q&&q<2) st_q[0]=17; }

void readkeys(void){ okeys=keys; { u8 k=~PADPORT; __asm__("di"); k|=padacc; padacc=0; __asm__("ei"); keys=k&0x3F; } }

/* ---- title ---- */
void title(void){ u8 i,x,y,sel=0,hs; Obj*o=ob; static const u8 ships[5]={T_UMBRAL,T_RAIDER,T_BULWARK,T_WARDEN,T_FREIGHT}; u8 shp=0; u16 tm=0;
  SMS_displayOff(); music(mus_title); vram_base(); palettes(titlepal); reset_lists(); clr(0,28);
  BANK(3); vc_n=logo_n; vcopy(logo_tiles,117); i=0; { const u16*m=logo_map; for(y=0;y<8;y++) for(x=0;x<23;x++) { u16 v=*m++; if(v) vword(0x7800+(((u16)(y+1)<<5)+x+4)*2,v|0x1000); } }
  trg=273; nslot=2; ndyn=50; images_reset(); for(i=0;i<NOBJ;i++) ob[i].type=0;
  stars_init(24,192); for(i=0;i<24;i++) if(i<9||i==21||i==23) for(x=3;x<28;x++) occ[(u16)i*32+x]=0x80;
  setplpal(2); plsize=12; planet_load(12); pl[0]=-1400; pl[1]=700; pl[2]=2800; hs=load();
  spawn(T_RAIDER,300,110,900); o->n[2]=-ONE;
  prt(6,21,"PRESS BUTTON 1 TO FLY",0); prt(4,23,"AN ORIGINAL SPACE TRADER",0);
  if(hs){ prt(6,21," 1 CONTINUE   2 NEW   ",0);} lasttick=tick; SMS_displayOn(); alpha=0;beta=0; st_speed(2);
  for(;;){ readkeys(); if(HIT(PORT_A_KEY_1)){ if(!hs)newgame(); break; } if(HIT(PORT_A_KEY_2)&&hs){ newgame(); break; }
    begin_list(); post=66; draw_planet();
    side(o); { int s[3]; s[0]=vs_[0]<<8;s[1]=vs_[1]<<8;s[2]=vs_[2]<<8; rotab(o->n,s,5); } side(o); { int s[3]; s[0]=vs_[0]<<8;s[1]=vs_[1]<<8;s[2]=vs_[2]<<8; if(tm&64) rotab(o->u,s,3); else rotab(o->n,o->u,2);} if(!(tm&15))fix(o);
    if(++tm>=240){ tm=0; if(++shp==5)shp=0; o->p[2]=4000; } if(o->p[2]>700) o->p[2]-=(o->p[2]-660)>>4;
    o->type=ships[shp];
    o->p[0]=o->p[2]>>2; o->p[1]=o->p[2]>>2; draw_all(); stars_run(); sync_flush(); }
  SFX(sfx_beep); }

/* ---- docked screens ---- */
const char*const menu[6]={"LAUNCH","MARKET","SHIPYARD","STAR CHART","PILOT LOG","SAVE GAME"};
void frame_box(const char*t){ clr(0,28); reset_lists(); prt(2,1,t,1); { u8 x; for(x=1;x<31;x++) vword(0x7800+(64+x)*2,64+0x1000); } }
void curs(u8 x,u8 y0,u8 y,u8 n,u8 st){ u8 i; for(i=0;i<n;i++) vword(0x7800+(((u16)(y0+i*st)<<5)+x)*2,(i==y)?(cmap['>']|0x0800):0); }
void money(void){ prt(18,23,"CREDITS",0); prn(26,23,C.cr,5,1); }
void wait_vb(void){ SMS_waitForVBlank(); readkeys(); }
const char*const ranks[8]={"DRIFTER","COURIER","SCRAPPER","WAYFARER","PATHFINDER","VANGUARD","LUMINARY","MERIDIAN"};
const u16 rankk[8]={0,4,12,30,64,128,256,512};
u8 rank(void){ u8 r=7; while(C.kills<rankk[r]) r--; return r; }

void docked_draw(void){ u8 i; SMS_displayOff(); palettes(bgpal); vram_base(); nosprites(); sysgen(C.sys); frame_box("DOCKED AT"); prt(12,1,sname,0); prt(2,23,eco[syseco],0); money(); for(i=0;i<6;i++) prt(4,6+i*2,menu[i],0);
  prt(2,20,"ALL CLEAR, PILOT.",0); trg=197; nslot=4; ndyn=44; images_reset(); stars_init(16,192);
  for(i=0;i<24;i++){ u8 x; for(x=0;x<32;x++) if(x<16||i<3||(i>21&&x<32)) occ[(u16)i*32+x]=0x80; }
  setplpal(syspl); plsize=12; planet_load(12); pl[0]=1300; pl[1]=-100; pl[2]=3000; for(i=0;i<NOBJ;i++) ob[i].type=0;
  { Obj*o=spawn(T_STATION,1450,950,2900); o->n[0]=-9000; o->n[1]=5000; o->n[2]=-12300; o->u[0]=0; o->u[1]=14900; o->u[2]=6000; fix(o); fix(o); } lasttick=tick; alpha=beta=0; st_speed(0); SMS_displayOn(); }
void docked(void){ u8 y=0; Obj*o=ob; C.mrng=C.mrng*5+rnd(); target=C.sys; music(mus_dock); docked_draw();
  for(;;){ readkeys(); if(HIT(PORT_A_KEY_UP)) y=y?y-1:5; if(HIT(PORT_A_KEY_DOWN)) y=y==5?0:y+1;
    if(HIT(PORT_A_KEY_1)){ SFX(sfx_beep); switch(y){ case 0: return; case 1: BANK(12); market(); break; case 2: BANK(12); yard(); break; case 3: BANK(12); chart(); break; case 4: BANK(12); logs(); break; case 5: save(); prt(2,20,"JOURNEY RECORDED. ",1); SFX(sfx_chime); break; } if(y<5) docked_draw(); }
    begin_list(); post=66; draw_planet(); side(o); { int s[3]; s[0]=vs_[0]<<8;s[1]=vs_[1]<<8;s[2]=vs_[2]<<8; rotab(o->u,s,3); } if(!(frame&31)) fix(o); draw_all(); stars_run(); sync_flush(); curs(2,6,y,6,2); } }

/* ---- flight ---- */
u8 bc[24]; u16 bcr;
void bar(u8 row,u8 col,u8 v,u8 warm){ u16 a; u8 i; i=row+(col>12?-14:0); if(bc[i]==v)return; bc[i]=v; a=0x7800+(((u16)row<<5)+col)*2; for(i=0;i<6;i++){ vword(a,(u16)117+(warm?9:0)+(v>8?8:v)+0x1000); v=v>8?v-8:0; a+=2; } }
void explode(int x,int y){ u8 i; for(i=0;i<16;i++){ px[i]=x<<4; py[i]=y<<4; vx[i]=(s8)rnd()>>1; vy[i]=(s8)rnd()>>1; } part_t=34; boomx=x-8; boomy=y-8; boomt=12; SFX(sfx_boom); }
void killed(Obj*o){ u8 ty=o->type; if(o->flags&F_VIS) explode(o->sx,o->sy); else SFX(sfx_boom);
  if(ty==T_RAIDER||ty==T_BULWARK||ty==T_UMBRAL){ C.kills++; if(C.cr<65000u) C.cr+=t_bounty[ty]; msg("BOUNTY PAID"); prn(15,18,t_bounty[ty],3,0); if(rnd()&1){ o->type=T_CRATE; o->flags=0; o->hp=4; o->spd=1; o->t=0; o->mode=0; return; } }
  else if(ty==T_WARDEN||ty==T_FREIGHT){ C.legal=C.legal>200?255:C.legal+50; msg("YOU ARE NOW WANTED"); } o->type=0; }
void damage(u8 d,u8 rear){ int*s=rear?&rsh:&fsh; SFX(sfx_hit); shake=4; if(C.eq&E_SHLD) d=(d>>1)+1; *s-=d; if(*s<0){ energy+=*s*2; *s=0; if(energy<0){ energy=0; dead=1; } } }
void steer(Obj*o,s8 sgn){ int d[3],m; u8 i; d[0]=o->p[0];d[1]=o->p[1];d[2]=o->p[2]; m=iabs(d[0])|iabs(d[1])|iabs(d[2]); while(m<8192){ m<<=1; d[0]<<=1;d[1]<<=1;d[2]<<=1; if(!m)break; } 
  if(m&0x4000){ d[0]>>=1;d[1]>>=1;d[2]>>=1; }
  for(i=0;i<3;i++) d[i]=sgn>0?-d[i]:d[i];
  if(frame&1){ m=dot3(o->u,d); if(m>1200) rotab(o->n,o->u,5); else if(m<-1200) rotab(o->n,o->u,-5); }
  else { int s[3]; side(o); s[0]=vs_[0]<<8;s[1]=vs_[1]<<8;s[2]=vs_[2]<<8; m=dot3(s,d); if(m>1200) rotab(o->n,s,5); else if(m<-1200) rotab(o->n,s,-5); 
    if(sgn>0&&(o->flags&F_HOST)&&dot3(o->n,d)>9000&&iabs(o->p[2])<5200&&(rnd()&63)<3+sysdng&&!dead){ damage(o->type==T_RAIDER?7:12,o->p[2]<0); if(o->flags&F_VIS){ elx=o->sx; ely=o->sy; elt=4; } SFX(sfx_elaser);} } }
void move_objs(void){ u8 i; Obj*o=ob; u16 r; massl=0; hasst=0; lockd=0;
  for(i=0;i<NOBJ;i++,o++){ if(!o->type) continue;
    adv_s=(o->type!=T_STATION&&o->type!=T_MISSILE)?o->spd:0; adv_f=pspd; advance(o->p); if(alpha|beta){ rotv(o->p); rotv(o->n); rotv(o->u); }
    r=vmag(o->p); if(r&0xC000){ o->type=0; continue; }
    if(((frame+i*5)&31)==0) fix(o);
    if(o->t&0x7F) o->t--; else o->t=0; 
    switch(o->type){
    case T_STATION: hasst=1; massl=1; if(frame&1){ int s[3]; side(o); s[0]=vs_[0]<<8;s[1]=vs_[1]<<8;s[2]=vs_[2]<<8; rotab(o->u,s,5); }
      if(r<2048&&o->p[2]>0&&o->p[2]<1450){ if(!dead){ if(HI(o->n[2])<-52&&iabs(o->p[0])<260&&iabs(o->p[1])<260) state=2; else { damage(40,0); o->p[2]=1700; pspd=2; msg("COLLISION. USE THE FRONT PORT"); } } } break;
    case T_CRATE: if(frame&1) rotab(o->n,o->u,7); if(r<1024&&o->p[2]<350&&o->p[2]>-100&&iabs(o->p[0])<180&&iabs(o->p[1])<180){ o->type=0; if((C.eq&E_SCOOP)&&cargo_n()<C.hold){ u8 g=rnd()&7; C.cargo[g]++; msg("SALVAGED"); prt(11,18,goods[g],0); SFX(sfx_chime);} else msg("CRATE LOST. NO SCOOP OR SPACE"); } break;
    case T_MISSILE: { Obj*q=&ob[o->mode]; u8 k; if(!q->type||++o->hp>120){ o->type=0; break; } r=0; for(k=0;k<3;k++){ int d=q->p[k]-o->p[k]; if(iabs(d)>90){ r=1; o->p[k]+=d>0?55+(k==2?pspd:0):-55; } else o->p[k]=q->p[k]; } if(!r){ o->type=0; q->hp=0; killed(q);} } break;
    default: if(o->flags&F_HOST){ massl=1; if(o->mode){ o->mode--; steer(o,-1); } else { steer(o,1); if(r<1024) o->mode=50+(rnd()&31); } }
      if(o->p[2]>0&&o->p[2]<150&&iabs(o->p[0])<120&&iabs(o->p[1])<120){ damage(40,0); killed(o); } }
  } }
void fire(void){ u8 i; Obj*o=ob; Obj*b=0; int bz=9000; SFX(sfx_laser); firing=3; heat+=C.eq&E_TWIN?7:6;
  for(i=0;i<NOBJ;i++,o++) if(o->type&&(o->flags&F_VIS)&&o->type!=T_MISSILE&&o->p[2]<bz){ int k=(o->k>>1)+3; if(iabs(o->sx-128)<k&&iabs(o->sy-72)<k){ b=o; bz=o->p[2]; } }
  if(b){ if(b->type==T_STATION){ C.legal=60; msg("CEASE FIRE, PILOT"); return; } if(!(b->flags&F_HOST)&&b->type!=T_CRATE){ b->flags|=F_HOST; } b->t=0x83; i=C.eq&E_TWIN?15:8; if(b->hp<=i) killed(b); else { b->hp-=i; SFX(sfx_hit);} } }
void hostile(void){ u8 r=rnd()&15; Obj*o; int x=(int)rnd()>>3,y=(int)rnd()>>4; u8 ty=T_RAIDER; if(sysdng>1&&r<5+sysdng) ty=T_BULWARK; if(C.kills>20&&r==15) ty=T_UMBRAL; if(C.legal>40&&r<8) ty=T_WARDEN; else if(r==14||(sysdng==0&&r<9)) ty=T_FREIGHT;
  o=spawn(ty,x,y,7000); if(!o) return; o->spd=ty==T_FREIGHT?8:11+(r&3)+(rank()>>1); if(ty==T_FREIGHT){ o->n[0]=x>0?-11000:11000; o->n[2]=-11700; msg("TRADER ON SCOPE"); } else { o->flags|=F_HOST; msg(ty==T_WARDEN?"WARDENS CLOSING IN":"HOSTILE CONTACT"); SFX(sfx_nope); } }
void dashboard(void){ u8 x; switch(frame&7){ case 0: bar(19,4,fsh>>1,0); break; case 1: bar(20,4,rsh>>1,0); break; case 2: bar(21,4,energy>>2,energy<60); break; case 3: bar(22,4,(C.fuel*11)>>4,0); break;
    case 4: bar(23,4,heat>>1,heat>66); break; case 5: bar(19,24,cruise?48:pspd*2,cruise); break; case 6: if(bcr!=C.cr){ bcr=C.cr; prn(25,20,C.cr,5,0);} break; case 7: if(bc[0]!=C.mis){ bc[0]=C.mis; prn(25,21,C.mis,1,0);} x=cargo_n(); if(bc[1]!=x){ bc[1]=x; prn(25,22,x,2,0);}  if(msgt){ if(msgt<9){ clr(18,1); msgt=0; } else msgt-=8; } break; }
}
extern u8 sat_y[64],sat_x[128];
void radar(void){ u8 i; Obj*o; int x; u8 s=sat_n;
  if(!(frame&3)){ s8 y; o=ob; sat_n=4; for(i=0;i<NOBJ;i++,o++) if(o->type&&o->type!=T_MISSILE&&sat_n<9){ x=o->p[0]>>8; y=-(s8)((u8)(o->p[2]>>8))>>1; if(x>34||x<-34||y>15||y<-15) continue; spr_t=(o->flags&F_HOST)?MISC+2:MISC+4; spr(127+x,171+y+(s8)((u8)(o->p[1]>>8))/4); }
    while(sat_n<9) spr(0,225); sat_n=s; }
  else if((frame&3)==2){ sat_n=3; { int*v=pl; int a; s8 n=0,q; o=ob; for(i=0;i<NOBJ;i++,o++) if(o->type==T_STATION) v=o->p; a=iabs(v[2])|iabs(v[0])|iabs(v[1]); while(a>15){ a>>=1; n++; } x=v[0]>>n; q=v[1]>>n; if(x>13)x=13; if(x<-13)x=-13; if(q>9)q=9; if(q<-9)q=-9; spr_t=v[2]>0?MISC+4:MISC+2; spr(230+x,(v[2]>0||(frame&8))?179+q:225); }
    sat_n=s; } }
void beams(void){ u8 i; u8 c=firing; for(i=0;i<9;i++){ cell_w=52|(0); /* solid */ dot_t=32; } for(i=0;i<34;i+=1){ dot_y=140-i*2; dot_t=32; dot_x=54+i*2+((i>28)?0:0); if(i<33){ dot(); dot_x=201-i*2; dot(); } } if(C.eq&E_TWIN) for(i=0;i<33;i++){ dot_y=142-i*2; dot_x=90+i; dot_t=16; dot(); dot_x=165-i; dot(); } c; }
void flightdash(void){ u8 x,y; const u8*m=dash_map; BANK(3); for(x=0;x<24;x++)bc[x]=255; bcr=65535u; vc_n=80; vcopy(dash_tiles,117); for(y=18;y<24;y++) for(x=0;x<32;x++) vword(0x7800+(((u16)y<<5)+x)*2,(u16)*m+++0x1000); clr(18,1); }
void flight_enter(void){ u8 i; SMS_displayOff(); palettes(bgpal); vram_base(); nosprites(); clr(0,28); flightdash(); reset_lists(); images_reset(); trg=197; nslot=4; ndyn=44; images_reset(); stars_init(20,144); setplpal(syspl); for(i=0;i<NOBJ;i++)ob[i].type=0; part_t=boomt=elt=0; msgt=0; firing=0; keys=0xFFFF; }
void tunnel(u8 n,u8 q){ /* star-rush transition */ u8 i; alpha=8; for(i=0;i<n;i++){ begin_list(); st_q[0]=st_q[1]=st_q[2]=st_q[3]=q+(i>>3); if(st_q[0]>63)st_q[0]=st_q[1]=st_q[2]=st_q[3]=63; st_roll=6; st_pit=0; stars_run(); sync_flush(); SMS_setBGPaletteColor(15,(i&2)?RGB(1,2,3):RGB(3,3,3)); SMS_setBGPaletteColor(2,(i&4)?RGB(2,0,3):RGB(0,2,3)); } SMS_setBGPaletteColor(15,bgpal[15]); SMS_setBGPaletteColor(2,bgpal[2]); st_roll=0; alpha=0; }
void arrive(void){ pl[0]=(int)rnd()>>4; pl[1]=(int)rnd()>>5; pl[2]=12000; plsize=1; spawnt=60; stationZ=0; pspd=14; lasttick=tick; }
void do_jump(void){ u8 d=dist(C.sys,target),i; if(target==C.sys){ msg("NO COURSE SET"); SFX(sfx_nope); return; } if(d>C.fuel){ msg("NOT ENOUGH FUEL"); SFX(sfx_nope); return; }
  msg("JUMP DRIVE ENGAGED"); for(i=0;i<NOBJ;i++) ob[i].type=0; SFX(sfx_jump); tunnel(90,34); C.fuel-=d; C.sys=target; C.mrng=C.mrng*5+rnd(); if(C.legal)C.legal--; sysgen(C.sys); setplpal(syspl); arrive(); msg("ARRIVED AT"); prt(13,18,sname,0); if(sysdng>1||C.cargo[8]){ spawnt=20; } }
void paused(void){ u8 y=UI(pausemenu());
  if(y==2) (void)UI((chart(),0)); if(y==3){ dead=1; energy=0; } 
  SMS_displayOff(); sat_n=0; nosprites(); clr(0,28); flightdash(); reset_lists(); images_reset(); palettes(bgpal); sysgen(C.sys); setplpal(syspl); stars_init(20,144); lasttick=tick; SMS_displayOn(); if(y==1) jumping=1; keys=0xFFFF; SMS_resetPauseRequest(); }
void autopilot(void){ /* fly to the station's front port */ Obj*o=ob; u8 i; int x,y; for(i=0;i<NOBJ;i++,o++) if(o->type==T_STATION) break; if(i==NOBJ){ x=pl[0];y=pl[1]; if(pl[2]<0){ beta=4; return; } alpha=0; x=proj(x,pl[2]); y=proj(y,pl[2]); beta=y>3?-(y>20?4:1):y<-3?(y<-20?4:1):0; if(x>3)pl[0]-=pl[2]>>7; if(x<-3)pl[0]+=pl[2]>>7; pspd=20; return; }
  if(o->p[2]<0){ beta=5; pspd=2; return; } x=proj(o->p[0],o->p[2]); y=proj(o->p[1],o->p[2]); beta=y>2?-(y>20?4:1):y<-2?(y<-20?4:1):0; alpha=0; if(x>2) o->p[0]-=12+(x>30?30:0); if(x<-2) o->p[0]+=12+(x<-30?30:0); if(HI(o->n[2])>-60||o->n[0]>1500||o->n[0]<-1500||o->n[1]>1500||o->n[1]<-1500){ i=0; o->n[0]-=o->n[0]>>5; o->n[1]-=o->n[1]>>5; o->n[2]-=(o->n[2]+ONE)>>5; { int d=dot3(o->n,o->u)>>8; (void)d; } fix(o); } pspd=o->p[2]>3000?18:9; }
void flight(void){ u8 i,rep=0; int d; u8 lk=0; sysgen(C.sys); flight_enter(); music(mus_flight); fsh=rsh=95; energy=190; heat=0; alpha=beta=0; pspd=10; cruise=0; dead=0; autod=0; jumping=0; state=1; sat_x[0]=124; sat_x[1]=MISC; frame=0;
  { Obj*o=spawn(T_STATION,0,0,-1500); o->n[2]=ONE; } pl[0]=1500; pl[1]=-500; pl[2]=2900; plsize=12; spawnt=200; SFX(sfx_launch); SMS_displayOn(); lasttick=tick; tunnel(24,28); msg("LAUNCHED. GOOD HUNTING"); lasttick=tick; SMS_resetPauseRequest(); keys=0xFFFF;
  for(;;){ readkeys();
    if(!dead){ s8 ta=0,tb=0; if(keys&PORT_A_KEY_2){ if(++rep>=3){ rep=0; if(keys&PORT_A_KEY_UP){ if(pspd<20)pspd++; else if(!cruise){ if(massl) { if(msgt<40) msg("CRUISE BLOCKED BY MASS"); } else { cruise=1; msg("CRUISE DRIVE ON"); } } } if(keys&PORT_A_KEY_DOWN){ if(cruise){cruise=0;pspd=20;} else if(pspd>1)pspd--; } }
        if(HIT(PORT_A_KEY_LEFT)){ if(C.mis&&lk<NOBJ&&ob[lk].type&&ob[lk].type!=T_STATION){ Obj*m=spawn(T_MISSILE,0,60,200); if(m){ m->n[2]=ONE; m->mode=lk; m->hp=1; C.mis--; ob[lk].flags|=F_HOST; msg("MISSILE AWAY"); SFX(sfx_launch);} } else SFX(sfx_nope); }
        if(HIT(PORT_A_KEY_RIGHT)) jumping=1;
        if(HIT(PORT_A_KEY_1)){ if(C.eq&E_AUTO){ autod^=1; msg(autod?"AUTOPILOT ON":"AUTOPILOT OFF"); } else { msg("NO AUTOPILOT FITTED"); SFX(sfx_nope);} } }
      else { rep=0; if(keys&PORT_A_KEY_LEFT) ta=-9; if(keys&PORT_A_KEY_RIGHT) ta=9; if(keys&PORT_A_KEY_UP) tb=-6; if(keys&PORT_A_KEY_DOWN) tb=6;
        if((keys&PORT_A_KEY_1)&&heat<92&&(frame&7)==0) fire(); }
      if(ta>alpha)alpha+=alpha<0?3:1; else if(ta<alpha)alpha-=alpha>0?3:1; if(!ta&&iabs(alpha)<3)alpha=0; if(tb>beta)beta+=beta<0?2:1; else if(tb<beta)beta-=beta>0?2:1; if(!tb&&iabs(beta)<2)beta=0;
      if(autod){ if(ta|tb){ autod=0; msg("AUTOPILOT OFF"); } else autopilot(); } }
    if(cruise&&massl){ cruise=0; pspd=16; msg("CRUISE OFF"); }
    begin_list(); move_objs();
    /* planet + station logic */
    if(alpha|beta) rotv(pl); if(!hasst){ pl[2]-=cruise?26:(frame&1)?pspd>>3:0; d=iabs(pl[2]); { int a=iabs(pl[0]); if(a>d)d=a; a=iabs(pl[1]); if(a>d)d=a; } i=42000u/((u16)d>>2); i=i<8?0:(i-8)>>2; if(i>12)i=12; plsize=i;
      if(d<3000){ Obj*o=spawn(T_STATION,((int)rnd()>>5)+(pl[0]>>1),((int)rnd()>>6)+(pl[1]>>1),7600); if(o){ hasst=1; o->n[0]=((int)rnd()>>4); o->n[2]=-ONE; fix(o); msg("STATION IN SIGHT"); SFX(sfx_chime); } if(pl[2]<2400) pl[2]=2900; } }
    if(!hasst&&--spawnt==0){ spawnt=90+(rnd()&63)-sysdng*20; { u8 n=0; for(i=0;i<NOBJ;i++) if(ob[i].type) n++; if(n<(sysdng>2?3:2)) hostile(); } }
    if(state==2) break;
    sat_n=3; if(!dead) { sat_y[0]=63; } else sat_y[0]=224; sat_y[1]=sat_y[2]=224; radar(); sat_n=9;
    { static int ox,oy,oz; static u8 os,on; if(ox==pl[0]&&oy==pl[1]&&oz==pl[2]&&os==plsize&&plshown==plsize&&frame>4) sat_n=on; else { draw_planet(); on=sat_n; ox=pl[0];oy=pl[1];oz=pl[2];os=plsize; } }
    
 post=part_t?115:48; if(firing) post+=50; draw_all();
    if(!(frame&3)){ int bz=8000; lk=99; Obj*o=ob; for(i=0;i<NOBJ;i++,o++) if((o->flags&F_VIS)&&o->type>=T_RAIDER&&o->type<=T_FREIGHT&&o->p[2]<bz&&iabs(o->sx-128)<70){ bz=o->p[2]; lk=i; } if(o->type==T_UMBRAL) lk=i; }
    if(firing){ firing--; beams(); } if(elt){ int ex=elx,ey=ely; elt--; for(i=0;i<20;i++){ ex+=((elx<128?20:235)-(int)elx)/18; ey+=(140-(int)ely)/18; if(ex>8&&ex<255&&ey>0&&ey<143){ dot_x=ex; dot_y=ey; dot_t=32; dot(); } } }
    if(part_t){ part_t--; for(i=0;i<16;i++){ int x,y; px[i]+=vx[i]; py[i]+=vy[i]; x=px[i]>>4; y=py[i]>>4; if(x>8&&x<256&&y>=0&&y<144){ dot_x=x; dot_y=y; dot_t=part_t>16?32:part_t>8?16:0; dot(); } } }
    if(boomt){ boomt--; i=sat_n; sat_n=1; spr_t=MISC+6+((11-boomt)>>2)*4; if(boomy<128){ spr(boomx,boomy); spr_t+=2; spr(boomx+8,boomy);} sat_n=i; }
    
    st_n=npoly?3:5; st_roll=alpha; st_pit=(int)beta*160; st_speed(cruise?30:(pspd+2)>>2); {
 stars_run();
 }
    sync_flush();

    if(shake){ shake--; SMS_setBackdropColor(0); SMS_setBGPaletteColor(0,shake>2?RGB(1,0,0):0); }
    dashboard(); if(!hasst&&plsize!=plshown) planet_load(plsize); else if(plshown==99) planet_load(plsize);
    if(heat)heat--; if(!(frame&7)){ if(fsh<95)fsh++; if(rsh<95)rsh++; if(energy<190)energy+=(C.eq&E_SHLD)?2:1; }
    if(dead){ if(dead==1){ dead=2; deadt=0; explode(128,72); music(0); msg("SHIP DESTROYED"); pspd=0; cruise=0; } if((deadt&15)==0) explode(60+(rnd()&127),30+(rnd()&63)); if(++deadt>100) { state=3; return; } }
    if(jumping){ jumping=0; if(massl&&!hasst){ msg("JUMP BLOCKED IN COMBAT"); SFX(sfx_nope);} else { cruise=0; do_jump(); } }
    if(SMS_queryPauseRequested()){ SMS_resetPauseRequest(); paused(); }
  }
  SFX(sfx_launch); for(i=0;i<NOBJ;i++)ob[i].type=0; tunnel(24,40); 
  if(C.cargo[8]&&sysdng==0&&(rnd()&1)){ C.legal+=10; } }

void main(void){ u8 r;
  SMS_displayOff(); SMS_useFirstHalfTilesforSprites(0); SMS_setSpriteMode(SPRITEMODE_TALL); SMS_VDPturnOnFeature(VDPFEATURE_LEFTCOLBLANK); SMS_setBackdropColor(0);
  BANK(2); pend=0xFF; rt_init(); marg=40; st_seed=0xACE1; tick=0; vfill(0x4000,0x1C00); SMS_setLineInterruptHandler(&line_isr); SMS_setLineCounter(143); SMS_enableLineInterrupt();
  for(;;){ title(); state=0; r=0; do { docked(); flight(); if(state==2){ save(); } } while(state==2); 
    /* lost ship: reload last save */ SMS_displayOff(); nosprites(); frame_box("SIGNAL LOST"); prt(3,8,"YOUR ESCAPE POD DRIFTS HOME.",0); prt(3,10,"YOUR LAST SAVE IS RESTORED.",0); prt(3,14,"PRESS 1",1); SMS_displayOn(); music(mus_dock); do wait_vb(); while(!HIT(PORT_A_KEY_1)); } }
SMS_EMBED_SEGA_ROM_HEADER(9999,0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(1,0,"Claude","Meridian Drift","Original space trading and combat game");
