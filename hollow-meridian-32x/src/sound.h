#pragma once
#include "types.h"
void sfx_play(u8 id,s16 pan,u16 vol);       /* pan -256..256, vol 0..256 */
void slave_sound_init(void);void music_cmd(u16 cmd,u16 arg);
#define play_music(t) music_cmd(0x300,t)
#define stop_music() music_cmd(0x400,0)
#define pause_music() music_cmd(0x500,0)
#define resume_music() music_cmd(0x600,0)
u8 sram_read(u16 a);void sram_write(u16 a,u8 v);
