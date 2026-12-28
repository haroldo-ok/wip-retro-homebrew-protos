/* display plumbing: one DMA batch per vertical blank, road tables swapped with it, a cache for scaled sprites */
#include "tg.h"
#define CTL ((vu32*)0xC00004)
#define CTW ((vu16*)0xC00004)
#define VCMD(a) (0x40000080UL|((u32)((a)&0x3FFF)<<16)|((a)>>14))
u16 pal[64];static u16 cram[64];u8 paldirty;u16 cram_fade=8;static u8 fade_cur=8;
volatile u8 vready;volatile u16 vbn;u16 missed;static u8 racing;
u16 win[8][40];u8 windirty;
typedef struct{u16 l0,l1,a0,a1,a2,pad;u32 cmd;}Dq;static Dq dq[130];static u16 dqn;u16 dmabytes;
static u16 sat[2][80*4];static u8 satb;static u16 satn;u16 sprn;
static void put1(const void*src,u16 bytes,u16 vram){Dq*q=&dq[dqn++];union{u32 l;u8 b[4];}a;u16 n=bytes>>1;a.l=(u32)src>>1;q->l0=0x9300|(u8)n;q->l1=0x9400|(n>>8);q->a0=0x9500|a.b[3];q->a1=0x9600|a.b[2];q->a2=0x9700|(a.b[1]&127);
  ((u16*)&q->cmd)[0]=0x4000|(vram&0x3FFF);((u16*)&q->cmd)[1]=0x80|((vram&0x8000)?((vram&0x4000)?3:2):((vram&0x4000)?1:0));}
bool dmaq(const void*src,u16 bytes,u16 vram){u32 a=(u32)src;u32 room=0x20000-(a&0x1FFFF);if(dqn>126)return FALSE;dmabytes+=bytes;if(bytes>room){put1(src,room,vram);src=(const u8*)src+room;bytes-=room;vram+=room;}put1(src,bytes,vram);return TRUE;}
static void flush(void){Dq*q=dq;u16 n=dqn;vu32*c=CTL;vu32 cmd;*CTW=0x8F02;while(n--){c[0]=((u32)q->l0<<16)|q->l1;c[0]=((u32)q->a0<<16)|q->a1;*CTW=q->a2;cmd=q->cmd;*CTW=cmd>>16;*CTW=cmd;q++;}dqn=0;dmabytes=0;}
/* outside a race, or with the display off: transfer straight away */
void dma_now(const void*src,u16 bytes,u16 vram){while(bytes){u16 b=bytes>4096?4096:bytes;u16 old=dqn;(void)old;SYS_disableInts();while(!(*CTW&8)&&(VDP_getEnable()));dqn=0;dmaq(src,b,vram);Z80_setBusProtection(TRUE);flush();Z80_setBusProtection(FALSE);SYS_enableInts();src=(const u8*)src+b;vram+=b;bytes-=b;}}
void vfill(u16 vram,u16 bytes,u8 v){SYS_disableInts();*CTW=0x8F02;*CTL=0x40000000UL|((u32)(vram&0x3FFF)<<16)|(vram>>14);{u16 n=bytes>>2;u32 w=v*0x01010101UL;while(n--)*(vu32*)0xC00000=w;}SYS_enableInts();}
static void vblank(void){vbn++;
  if(vready){Z80_setBusProtection(TRUE);flush();if(paldirty){const u16*p=cram;u16 i;*CTL=0xC0000000;for(i=0;i<32;i++){*(vu32*)0xC00000=*(const u32*)p;p+=2;}paldirty=0;}Z80_setBusProtection(FALSE);vready=0;if(racing){*CTL=0x40000010;*(vu32*)0xC00000=(u16)vs_sky;}}}
static void mkfade(void){u16 i;const u16*s=pal;u16*d=cram;u16 f=fade_cur;if(f>=8){for(i=0;i<64;i++)*d++=*s++;}
  else for(i=0;i<64;i++){u16 c=*s++;u16 r=c&14,g=(c>>4)&14,b=(c>>8)&14;*d++=((r*f)>>3&14)|(((g*f)>>3&14)<<4)|(((b*f)>>3&14)<<8);}paldirty=1;}
void set_pal(const u16*p,u8 first,u8 n){while(n--)pal[first++]=*p++;mkfade();}
void fade_to(u8 l){fade_cur=l;mkfade();}
void fade_step(u8 t){if(fade_cur<t)fade_cur++;else if(fade_cur>t)fade_cur--;else return;mkfade();}
void frame_wait(void){while(vready);}
/* close the frame: sprite list, window rows and scroll table join the queue, then hand over to the blank */
void frame_end(void){u16 n=sprn,i;u16*s=sat[satb];
  if(n)s[(n-1)*4+1]&=0xFF00;else{s[0]=0;s[1]=0;s[2]=0;s[3]=0;n=1;}
  dmaq(s,n*8,VS);satb^=1;satn=n;
  if(racing&&hs_dirty){hs_dirty=0;dmaq(hs_tab,896,VH);}
  vready=1;if(racing)while(vready)road_work();while(vready);}
/* ---- the HUD is a set of sprites over a canvas of tiles; win[][] says which glyph each cell should show */
typedef struct{u8 x,y,w,h;u16 t;}Hr;   /* cells; the tile numbers run down the columns like a sprite's */
static const Hr hr[]={{1,0,4,4,HUDV},{18,0,4,4,HUDV+16},{22,0,1,4,HUDV+32},{33,0,4,4,HUDV+36},{37,0,2,4,HUDV+52},{29,4,4,2,HUDV+60},{33,4,4,2,HUDV+68},{37,4,3,2,HUDV+76},{13,4,4,1,HUDV+82},{17,4,4,1,HUDV+86},{21,4,4,1,HUDV+90},{6,3,2,1,HUDV+94},{17,0,1,4,HUDV+96},{16,0,1,4,HUDV+100},
 {10,6,4,2,MSGV},{14,6,4,2,MSGV+8},{18,6,4,2,MSGV+16},{22,6,4,2,MSGV+24},{26,6,4,2,MSGV+32}};
#define NHR 19
static u16 shown[NHR][16];static u8 inkn[NHR];static u8 hpos;
static const u8*glyph(u16 c){u16 t=c&0x7FF;if(t<T_SM)return font_small;if(t<T_TALL)return font_small+(t-T_SM)*32;if(t<T_HUD)return font_tall+(t-T_TALL)*32;return font_hud+(t-T_HUD)*32;}
void hud_reset(void){memset(win,0,sizeof win);memset(shown,0,sizeof shown);memset(inkn,0,sizeof inkn);windirty=0;hpos=0;}
/* copy changed cells to the canvas, a few per frame, then list the sprites that hold anything */
static void hud_put(void){u16 r,left=20;u16*s=satp;u16 k=sprn;
  /* a few rectangles a frame, in turn */
  {static u8 todo;u8 go=3;if(windirty){todo=NHR;if(windirty&0xC0){hpos=14;go=6;left=44;}windirty=0;}   /* a message goes up in one piece */
    while(todo&&go--&&left){const Hr*q=&hr[hpos];u16*sh=shown[hpos];const u16*pw=&win[q->y][q->x];u8 i=q->w,h=q->h,j;u16 t=q->t<<5;bool full=TRUE;
      do{const u16*pc=pw++;j=h;do{u16 c=*pc,o=*sh;if(c!=o){if(!left||!dmaq(glyph(c),32,t)){full=FALSE;goto out;}left--;*sh=c;if(c&&!o)inkn[hpos]++;else if(!c&&o)inkn[hpos]--;}pc+=40;sh++;t+=32;}while(--j);}while(--i);
      out:if(!full)break;if(++hpos==NHR)hpos=0;todo--;}}
  {static u16 kept[NHR*4];static u8 nk;static u32 was;u32 now=0;for(r=0;r<NHR;r++)now=(now<<1)|(inkn[r]!=0);
    if(now!=was||!nk){u16*d=kept;was=now;nk=0;for(r=0;r<NHR;r++)if(inkn[r]){const Hr*q=&hr[r];*d++=128+8+q->y*8;*d++=((q->w-1)<<2|(q->h-1))<<8|++nk;*d++=0xE000|q->t;*d++=128+q->x*8;}}
    {const u32*p=(const u32*)kept;u32*d=(u32*)s;u16 n=nk;while(n--){*d++=*p++;*d++=*p++;}s=(u16*)d;k+=nk;}}
  satp=s;sprn=k;}
void spr_begin(void){sprn=0;satp=sat[satb];if(racing)hud_put();}
/* ---- metasprites */
u16*satp;extern u16 spr_put(u16 f,s16 x,s16 y,u16 attr);
bool draw_at(u16 f,u16 tile,s16 x,s16 y,u16 attr,u8 flip){const Frame*F=&sprite_frames[f];const Part*p=(const Part*)(sprite_parts_b+F->part);u16 n=F->n;u16 k=sprn;u16*s=satp;
  attr+=tile;if(k+n>79)return FALSE;n--;if(flip)attr|=0x800;
  do{s16 px=x+(flip?p->fx:p->dx),py=y+p->dy;if(px>96&&px<448&&py>96&&py<352){s[0]=py;s[1]=p->size|++k;s[2]=attr+p->tile;s[3]=px;s+=4;}p++;}while(n--);
  sprn=k;satp=s;return TRUE;}
/* ---- sprite tile cache: a ring of 4-tile blocks.  tileof[] says where a frame sits, ageof[] when it was last shown */
#define NBLK 190
u16 tileof[N_FRAMES],ageof[N_FRAMES],cnow;static u16 own[NBLK],cbase,cblk,head,nofit;static u8 tries,blen[NBLK];   /* own: frame+1 at its first block */
#define STREAM_MAX 5700
void cache_init(u16 a,u16 b){cbase=a;cblk=(b-a)>>2;if(cblk>NBLK)cblk=NBLK;memset(own,0,sizeof own);memset(tileof,0,sizeof tileof);cnow=100;head=0;}
void cache_begin(void){cnow++;nofit=999;tries=0;}
/* carry on from the last upload, stepping over whatever this frame or the last one still shows */
static s16 find(u16 need){u16 h=head,p=h,g=0;
  for(;;){if(p-h>=need){head=p;return h;}
    if(p>=cblk){if(g>=200)return -1;g+=200;h=p=0;continue;}
    {u16 s=own[p];if(!s)p++;else{u16 e=p+blen[p];if((u16)(cnow-ageof[s-1])<2)h=e;p=e;}}
    if(++g>600)return -1;}}
static u16 load(u16 f){const Frame*F=&sprite_frames[f];u16 bytes=F->words<<1,need=(F->words+63)>>6,i;s16 b;
  if(need>=nofit||tries>3||dmabytes+bytes>STREAM_MAX)return 0;tries++;b=find(need);if(b<0){nofit=need;return 0;}
  /* whoever owned these blocks is gone; an owner that only partly overlaps leaves free blocks behind */
  for(i=b;i<b+need;){u16 s=own[i];if(s){u16 l=blen[i];tileof[s-1]=0;own[i]=0;i+=l;}else i++;}
  if(!dmaq(sprite_tiles+F->tiles,bytes,(cbase+(b<<2))<<5))return 0;
  own[b]=f+1;blen[b]=need;for(i=1;i<need;i++)own[b+i]=0;tileof[f]=cbase+(b<<2);ageof[f]=cnow;return tileof[f];}
bool cache_draw(const u16*row,u8 k,s16 x,s16 y,u16 attr,u8 flip){u16 f,t;static const s8 alt[6]={1,-1,2,3,-2,4};u16 i;
  if(k>18)return FALSE;f=row[k];if(f==0xFFFF)return FALSE;
  if(spr_put(f,x,y,flip?attr|0x800:attr))return TRUE;
  t=tileof[f];if(!t)t=load(f);
  if(!t){for(i=0;i<6;i++){s8 q=k+alt[i];if(q<0||q>18)continue;f=row[q];if(f==0xFFFF)continue;t=tileof[f];if(t)break;}if(!t)return FALSE;}
  ageof[f]=cnow;return draw_at(f,t,x,y,attr,flip);}
/* ---- set-up */
void vid_init(void){  SYS_disableInts();VDP_setScreenWidth320();VDP_setPlaneSize(64,32,FALSE);VDP_setBGAAddress(VA);VDP_setBGBAddress(VB);VDP_setHScrollTableAddress(VH);VDP_setSpriteListAddress(VS);VDP_setBackgroundColor(0);VDP_setAutoInc(2);VDP_setWindowHPos(FALSE,0);VDP_setWindowVPos(FALSE,0);VDP_setHilightShadow(FALSE);
  SYS_setVIntCallback(vblank);SYS_enableInts();}
/* race display: a scroll value per line for the terrain.  otherwise plain planes */
void vid_race(u8 on){SYS_disableInts();racing=0;vready=0;dqn=0;dmabytes=0;sprn=0;
  if(on){VDP_setScrollingMode(HSCROLL_LINE,VSCROLL_PLANE);racing=1;hs_dirty=1;}
  else{VDP_setScrollingMode(HSCROLL_PLANE,VSCROLL_PLANE);*CTL=0x40000010;*(vu32*)0xC00000=0;vfill(VH,4,0);}
  SYS_enableInts();}
/* three-button pad on port 1 */
u16 pad_read(void){vu8*p=(vu8*)0xA10003;u8 a,b;u16 r=0;*p=0x40;__asm__ volatile("nop\n nop\n nop\n nop");a=~*p;*p=0;__asm__ volatile("nop\n nop\n nop\n nop\n nop\n nop");b=~*p;*p=0x40;r=a&0x3F;if(b&0x10)r|=BUTTON_A;if(b&0x20)r|=BUTTON_START;return r;}
