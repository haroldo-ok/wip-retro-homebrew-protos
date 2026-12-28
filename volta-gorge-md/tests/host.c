/* desktop oracle: runs the same core, asserts whole races, writes screenshots */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/core/r32.h"
void raster_ref(const Poly*,int,u8*,int,int,int);extern int gap_over;static long diff;static void bands(u8*f){int y;for(y=0;y<SH;y+=32)raster(plist,npoly,f,SW,y,y+32);}
static u8 fb[SW*SH],fb2[SW*SH];static int maxp;static long gaps,chk,sump,frames,fill;
static void view(void){game_view();if(npoly>maxp)maxp=npoly;sump+=npoly;frames++;}
static void shot(const char*n){u16 pal[256];char f[99];int i;view();memset(fb,15,sizeof fb);memset(fb2,15,sizeof fb2);raster_ref(plist,npoly,fb,SW,0,SH);
bands(fb2);
 if(memcmp(fb,fb2,sizeof fb)){puts("FAIL: split raster differs");exit(1);}
 {int k=0,x0=999,x1=0,y0=999,y1=0;for(i=0;i<SW*SH;i++)if(fb[i]==15){int x=i%SW,y=i/SW;k++;if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;}fill+=k;if(k)printf("  gap in %s: %d px, x %d-%d y %d-%d\n",n,k,x0,x1,y0,y1);}
 set_palette(pal,courses[G.pal_track]);game_hud(fb,SW);sprintf(f,"shots/%s.ppm",n);{FILE*o=fopen(f,"wb");fprintf(o,"P6\n%d %d\n255\n",SW,SH);for(i=0;i<SW*SH;i++){u16 c=pal[fb[i]];fputc((c&31)*255/31,o);fputc((c>>5&31)*255/31,o);fputc((c>>10&31)*255/31,o);}fclose(o);}}
static void tap(int b){game_tick(b);game_tick(0);}
int main(void){int t,c;char n[40];game_init();for(t=0;t<40;t++)game_tick(0);shot("title");tap(B_START);shot("mode");tap(B_START);for(t=0;t<12;t++)game_tick(0);shot("craft");tap(B_START);shot("track");
 for(t=0;t<6;t++)for(c=0;c<6;c+=t<3&&c<2?1:t<3?4:2){int k=0,g=0;game_init();G.mode=M_RACE;G.track=t;G.craft=c;G.scene=SC_TRACK;tap(B_START);G.demo=2;
  maxp=0;sump=frames=0;while(G.scene==SC_RACE&&k<20000){game_tick(0);k++;if(k%2==0)view();if(k%7==0){int i;memset(fb,15,sizeof fb);memset(fb2,15,sizeof fb2);bands(fb);raster_ref(plist,npoly,fb2,SW,0,SH);diff+=memcmp(fb,fb2,sizeof fb)!=0;chk++;for(i=0;i<SW*SH;i++)if(fb[i]==15)gaps++;}if(c==0&&(k==60||(k>110&&k%110==0&&g<14))){sprintf(n,"r%d_%02d",t,g++);shot(n);}}
  printf("track %d craft %d: done %d ticks %d (%d.%ds) place %d hits %d coils %d kills %d best %d | polys avg %ld max %d drop %d\n",t,c,G.scene==SC_RESULT,k,G.time/30,G.time%30/3,G.place,G.hits,G.coils,G.kills,G.best[t],sump/frames,maxp,poly_drop);
  if(G.scene!=SC_RESULT)return 1;if(c==0){sprintf(n,"result%d",t);shot(n);}}
 printf("gap pixels %ld, frames differing from the reference %ld, span overflows %d, over %ld full frames\n",gaps,diff,gap_over,chk);if(gaps||diff)return 1;return 0;}
