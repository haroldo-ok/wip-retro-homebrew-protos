/* Music and effects. Songs are music/NAME.txt and are called MUS_NAME here. */
u8 mus_b=BANK_SND, mus_now=255;
static void sfx(void *p,u8 ch){ if(QUIET) return; SMS_mapROMBank(BANK_SND); PSGSFXPlay(p,ch); }
#define SFX2(n) sfx(n,SFX_CHANNEL2)
#define SFX3(n) sfx(n,SFX_CHANNEL3)
#define SFX23(n) sfx(n,SFX_CHANNELS2AND3)
static void music(u8 n){
    mus_now=n; PSGStop(); if(n==255) return;
    mus_b=BANK_SND+mus_bank[n]; SMS_mapROMBank(mus_b);
    if(mus_loop[n]) PSGPlay((void*)mus_addr[n]); else PSGPlayNoRepeat((void*)mus_addr[n]);
}
static void sound_frame(void){ SMS_mapROMBank(mus_b); PSGFrame(); SMS_mapROMBank(BANK_SND); PSGSFXFrame(); }
