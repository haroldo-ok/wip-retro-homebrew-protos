/* XGM2 plays the score and the drum samples on the Z80.  Effects are samples on its two other voices.
   The engine is the PSG noise generator in its periodic mode, clocked by the third square wave: a low, rough
   pulse whose pitch follows the revs.  The score leaves both of those PSG voices alone. */
#include "tg.h"
#include "sound.h"
#define PSGP (*(vu8*)0xC00011)
static u8 cur=255,want_loop=FX_N,loopn=FX_N,eng;static u16 rev,evol;
#define F(n) {fx_##n,sizeof fx_##n}
static const struct{const u8*p;u32 n;}fx[FX_N]={F(count),F(go),F(move),F(ok),F(hit),F(skid),F(rough),F(close),F(check),F(tick),F(close)};
static const u8 pri[FX_N]={9,11,8,10,12,5,5,10,12,8,9};
void snd_init(void){XGM2_loadDriver(TRUE);XGM2_load(songs);engine_off();}
void music(u8 n){if(n==cur&&XGM2_isPlaying())return;cur=n;if(n==MUS_NONE){XGM2_stop();return;}XGM2_playTrack(n);}
void sfx(u8 n){XGM2_playPCMEx(fx[n].p,fx[n].n,SOUND_PCM_CH3,pri[n],FALSE,FALSE);}
void sfx_loop(u8 n){want_loop=n;}
static void psg3(u8 a,u8 b,u8 c){SYS_disableInts();{bool t=Z80_getAndRequestBus(TRUE);PSGP=a;PSGP=b;PSGP=c;if(!t)Z80_releaseBus();}SYS_enableInts();}
void engine_off(void){eng=0;psg3(0xDF,0xFF,0xFF);}
void engine(u16 speed,u8 g,u8 load){static const u8 lo[6]={0,50,95,145,195,255},base[5]={0,14,24,32,38};u8 v=speed>>8;u16 r,p,a;static u8 fl;
  r=base[g]+((u16)(v-lo[g])*(g?88-base[g]:84))/(lo[g+1]-lo[g]);r<<=4;if(rev<r)rev+=(r-rev)*3>>3;else rev-=(rev-r)*3>>3; /* glide through the changes */
  if(!eng){eng=1;rev=0;evol=9;psg3(0xE3,0xDF,0xDF);}
  p=6991/(58+((rev>>4)*17)/10);fl++;if(load&&(fl&1))p++;
  a=load?(track==4&&!demo?1:3):6;if(evol<a)evol++;else if(evol>a)evol--;
  psg3(0xC0|(p&15),p>>4,0xF0|evol);}
void snd_pause(u8 on){if(on)XGM2_pause();else XGM2_resume();}
void snd_frame(void){if(want_loop!=loopn){loopn=want_loop;if(loopn==FX_N)XGM2_stopPCM(SOUND_PCM_CH2);else XGM2_playPCMEx(fx[loopn].p,fx[loopn].n,SOUND_PCM_CH2,pri[loopn],FALSE,TRUE);}want_loop=want_loop;}
