/* Music (XGM2: YM2612 + PSG, drums on PCM channel 1) and prioritised sound effects on PCM channels 2 and 3. */
#include "game.h"
#include "sound.h"
#include "audio.h"
typedef struct{const u8*p;u32 n;u8 pri;}Sfx;
#define S(x,p) {x,sizeof(x),p}
static const Sfx tab[NSND]={S(sfx_fire,2),S(sfx_fire2,2),S(sfx_efire,3),S(sfx_boom,7),S(sfx_bigboom,12),S(sfx_hit,9),S(sfx_ping,3),S(sfx_pickup,10),S(sfx_ricochet,2),S(sfx_missile,6),S(sfx_lock,1),S(sfx_alarm,8),S(sfx_select,5),S(sfx_launch,9),S(sfx_roar,11),
  S(vo_ready,13),S(vo_clear,13),S(vo_warning,13),S(vo_shield,13),S(vo_over,14),S(vo_win,14),S(vo_missile,13)};
static u8 cp[2];
u16 dbg_sfx[NSND];
void sound_init(void){XGM2_loadDriver(TRUE);XGM2_load(bgm);XGM2_setLoopNumber(-1);}
/* two effect channels: use a free one, otherwise replace the less important sound (never a more important one) */
void sfx(u8 k){
  const Sfx*s=&tab[k];u8 i,b=2;
  for(i=0;i<2;++i)if(!XGM2_isPlayingPCM(i?SOUND_PCM_CH3_MSK:SOUND_PCM_CH2_MSK))cp[i]=0;
  if(k==S_FIRE||k==S_FIRE2)b=1;            /* own cannon always restarts on its own channel, unless something bigger is there */
  else if(!cp[0])b=0;else if(!cp[1])b=1;else b=cp[0]<=cp[1]?0:1;
  if(cp[b]>s->pri)return;
  cp[b]=s->pri;++dbg_sfx[k];XGM2_playPCMEx(s->p,s->n,b?SOUND_PCM_CH3:SOUND_PCM_CH2,8+(s->pri>7?7:s->pri),FALSE,FALSE);
}
void snd(u8 k){if(demo!=1)sfx(k);}
void play_music(u8 t){XGM2_stop();XGM2_setLoopNumber(t>=9?0:-1);XGM2_setFMVolume(t==0||t>=8?100:88);XGM2_setPSGVolume(t==0||t>=8?100:88);XGM2_playTrack(t);}
void stop_music(void){XGM2_stop();}
void pause_music(void){XGM2_pause();}
void resume_music(void){XGM2_resume();}
