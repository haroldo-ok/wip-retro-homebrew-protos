/* prints the desktop picture for track T, craft 0 at the paused tick K */
#include <stdio.h>
#include <stdlib.h>
#include "../src/core/r32.h"
void raster_ref(const Poly*,int,u8*,int,int,int);static u8 fb[SW*SH];
int main(int c,char**v){int i,k=atoi(v[2]);u16 pal[256];FILE*o;game_init();G.mode=1;G.track=atoi(v[1]);G.scene=SC_TRACK;game_tick(B_START);G.demo=2;while(G.t<k){if(G.t==atoi(v[4]))G.rs=1000;game_tick(0);}G.paused=1;game_view();raster_ref(plist,npoly,fb,SW,0,SH);game_hud(fb,SW);
 set_palette(pal,courses[G.track]);o=fopen(v[3],"wb");for(i=0;i<SW*SH;i++){fputc(pal[fb[i]]&255,o);fputc(pal[fb[i]]>>8,o);}fclose(o);printf("%d\n",G.flash);return 0;}
