#include <stdio.h>
#include <string.h>
#include "../src/core/r32.h"
static u8 fb[SW*SH];
static void shot(const char*n){u16 pal[256];char f[99];int i;game_view();for(i=0;i<SH;i+=32)raster(plist,npoly,fb,SW,i,i+32);set_palette(pal,courses[G.pal_track]);game_hud(fb,SW);sprintf(f,"tests/out/%s.ppm",n);{FILE*o=fopen(f,"wb");fprintf(o,"P6\n%d %d\n255\n",SW,SH);for(i=0;i<SW*SH;i++){u16 c=pal[fb[i]];fputc((c&31)*255/31,o);fputc((c>>5&31)*255/31,o);fputc((c>>10&31)*255/31,o);}fclose(o);}}
static void run(int n){while(n--)game_tick(0);}static void tap(int b){game_tick(b);run(12);}
int main(){int t,k,n;char b[20];game_init();run(40);tap(B_START);shot("n0");tap(B_START);tap(B_RIGHT);tap(B_RIGHT);tap(B_RIGHT);shot("n1");G.unlock=7;tap(B_RIGHT);shot("n2");tap(B_RIGHT);shot("n3");tap(B_START);shot("n4");G.scene=SC_UNLOCK;G.newun=9;shot("n5");
 for(t=3;t<6;t++){game_init();G.mode=M_RACE;G.track=t;G.craft=t;G.unlock=7;G.scene=SC_TRACK;run(40);if(t==3)shot("n6");tap(B_START);G.demo=2;for(k=0,n=0;n<5;){game_tick(0);if(G.scene!=SC_RACE)break;k++;
   {const s32*m=courses[t]->mov;int i,near=0;for(i=0;i<courses[t]->nmov;i++,m+=7){int d=m[0]-(G.pos%(courses[t]->N<<8));if(d>700&&d<900+G.spd)near=1;}if((n<3&&near&&k>150)||(n>=3&&k%370==0)){sprintf(b,"t%d%d",t,n++);shot(b);run(12);}}}}
 /* survival and trial with a ghost */
 game_init();G.mode=M_SURV;G.track=4;G.craft=1;G.scene=SC_TRACK;tap(B_START);G.demo=2;run(900);G.shield=1;G.salvo=2;shot("s0");for(k=0;G.scene==SC_RACE&&k<40000;k++)game_tick(0);run(5);shot("s1");printf("survival ended after %d ticks, dist %d hits %d lap %d scene %d\n",k,G.dist,G.hits,G.lap,G.scene);
 game_init();G.mode=M_TRIAL;G.track=3;G.craft=0;G.scene=SC_TRACK;tap(B_START);G.demo=2;while(G.lap<2)game_tick(0);G.demo=0;run(18);G.demo=2;for(k=0;k<60;k++)game_tick(0);shot("s2");while(G.lap<3)game_tick(0);run(20);shot("s3");}
