/* dashboard, text, sky objects, pads, music */
#include "game.h"
u16 wmap[6][40]; static u8 wd[6];
void wdirty(u16 r){wd[r]=1;}
void win_flush(void){u16 r;for(r=0;r<6;r++)if(wd[r]){wd[r]=0;job(wmap[r],V_WIN+(22+r)*128,40);}}
void panel_now(void){u16 r;SYS_disableInts();for(r=0;r<6;r++){wd[r]=0;dma(wmap[r],V_WIN+(22+r)*128,40);}SYS_enableInts();}
#define WA(t) TILE_ATTR_FULL(PAL2,1,0,0,t)
void win_menu(void){u16 r,c;for(r=0;r<6;r++){for(c=0;c<40;c++)wmap[r][c]=WA(T_PANEL+g_panelmap[r*40+5]);wd[r]=1;}}
void win_race(void){u16 r,c;for(r=0;r<6;r++){for(c=0;c<40;c++)wmap[r][c]=c<5?(v_mir?TILE_ATTR_FULL(PAL2,1,0,1,T_MMAP+r*5+4-c):WA(T_MMAP+r*5+c)):WA(T_PANEL+g_panelmap[r*40+c]);wd[r]=1;}}
void wputs(u16 x,u16 y,const char*s){u16*d=&wmap[y][x];u16 ch=0;while(*s){u16 a=WA(T_FONT+(*s++-32));if(*d!=a){*d=a;ch=1;}d++;}if(ch)wd[y]=1;}
/* sprite text: lines 0-5 (24 characters) live in the car area, line 6 (20) in the message area. Tiles go up with the next picture */
static u8 tbuf[7][24*64]; static u8 tlen[7],tdirty[7];
#define TL(l) ((l)==6?T_MSG:T_CARS+(l)*48)
void tline(u16 l,const char*s,u16 gold){u16 n=0,mx=l==6?20:24;u8*d=tbuf[l];const u8*f=g_font16+(gold?4096:0);
  while(*s&&n<mx){memcpy(d,f+((u16)(*s++-32)<<6),64);d+=64;n++;} tlen[l]=n;while(n&3){memset(d,0,64);d+=64;n++;} tdirty[l]=n;}
void tshow(u16 l,s16 x,s16 y){u16 k,n=(tlen[l]+3)>>2;if(tdirty[l]){job(tbuf[l],TL(l)*32,tdirty[l]*32);tdirty[l]=0;}
  for(k=0;k<n;k++)spr(x+k*32,y,SPRITE_SIZE(4,2),TILE_ATTR_FULL(PAL2,1,0,0,TL(l)+k*8));}
void tcenter(u16 l,s16 y){tshow(l,160-tlen[l]*4,y);}
void bspr(s16 x,s16 y,u16 w,u16 h,u16 attr,u16 flip){u16 i,j;if(flip)attr|=TILE_ATTR_HFLIP_MASK;
  for(j=0;j<h;j+=4)for(i=0;i<w;i+=4){u16 a=w-i>4?4:w-i,b=h-j>4?4:h-j;spr(flip?x+((w-i-a)<<3):x+(i<<3),y+(j<<3),SPRITE_SIZE(a,b),attr);attr+=a*b;}}
/* sun, clouds and stars sit behind the scenery (low priority sprites) */
static const u8 ski[6][3]=SKYOBJ_INFO;
void sky_load(void){load(g_skyobj+(u32)trk*SKYOBJ_TILES*32,T_SKYO,SKYOBJ_TILES);}
void sky_sprites(const side_t*s){
  u16 k;const u8*in=ski[trk];
  for(k=0;k<8;k++){s16 x,y;if(s->oy[k]==255)continue;x=s->ox[k];y=(s16)s->oy[k]-40;if(v_mir)x=319-x;
    if(k==0)bspr(x-32,y-32,8,8,TILE_ATTR_FULL(in[0]+2,0,0,0,T_SKYO),0);
    else if(in[2]){if(k&1)bspr(x-32,y-12,8,3,TILE_ATTR_FULL(in[1]+2,0,0,0,T_SKYO+64),0);else bspr(x-24,y-8,6,2,TILE_ATTR_FULL(in[1]+2,0,0,0,T_SKYO+88),k&2);}
    else{u16 a=TILE_ATTR_FULL(PAL3,0,0,0,T_SKYO+100);spr(x,y,0,a);spr(x+46,y-21,0,a+1);spr(x-33,y+17,0,a+1);if(k&1)spr(x+19,y+24,0,a+1);}
  }
}
u16 readkeys(void){u16 j,k=0;SYS_disableInts();j=klatch|JOY_readJoypad(JOY_1);klatch=0;SYS_enableInts();
  if(j&BUTTON_B)k|=K1|KB;if(j&(BUTTON_A|BUTTON_C))k|=K2|KA;if(j&BUTTON_LEFT)k|=KL;if(j&BUTTON_RIGHT)k|=KR;if(j&BUTTON_UP)k|=KU;if(j&BUTTON_DOWN)k|=KD;if(j&BUTTON_START)k|=KS|KA;return k;}
void music(u16 m){static u16 cur=99;static const u8*const t[6]={mus_title,mus_rust,mus_neon,mus_ice,mus_win,mus_done};if(m==cur&&m<4)return;cur=m;XGM2_stop();XGM2_setLoopNumber(m<4?-1:0);XGM2_play(t[m]);}
u8 rand8(void){rnd=(rnd>>1)^((rnd&1)?0xB400:0);return (u8)rnd;}
char*ftime(u16 t){static char b[8];u16 q;if(t==0xFFFF){strcpy(b,"-:--.--");return b;}q=t/1800;t%=1800;b[0]='0'+q;b[1]=':';q=t/30;t%=30;b[2]='0'+q/10;b[3]='0'+q%10;b[4]='.';q=t*10/3;b[5]='0'+q/10;b[6]='0'+q%10;b[7]=0;return b;}
