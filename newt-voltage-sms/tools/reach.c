/* Breadth-first search over the real movement code: is each stage completable
   without touching spikes or pits?  Prints furthest x and writes an input log. */
#define HOST
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/player.c"
#include "../gen/host.h"
typedef struct{u16 px;s16 py,vx,vy;u8 f,g,c,d,ad,b,l,h,tt,td,pk,ga;int par;u8 act;}St;
#define MAXN 12000000
static St*q; static int n; static uint64_t*hs; 
#define HS (1u<<25)
static void ld(St*s){px=s->px;py=s->py;vx=s->vx;vy=s->vy;facing=s->f;grounded=s->g;cling=s->c;dash_t=s->d;air_dash=s->ad;boost=s->b;lock_t=s->l;hurt_t=s->h;tap_t=s->tt;tap_dir=s->td;prev_keys=s->pk;ground_a=s->ga;}
static void sv(St*s){s->px=px;s->py=py;s->vx=vx;s->vy=vy;s->f=facing;s->g=grounded;s->c=cling;s->d=dash_t;s->ad=air_dash;s->b=boost;s->l=lock_t;s->h=hurt_t;s->tt=tap_t;s->td=tap_dir;s->pk=prev_keys;s->ga=ground_a;}
static int seen(void){uint64_t k=1; 
 k=k*4096+(px>>5);k=k*256+((py>>5)&255);k=k*32+((vy+100)>>4);k=k*4+(boost?1:0)+(dash_t?2:0);k=k*2+grounded;k=k*2+(lock_t>0);k=k*2+(prev_keys>>5&1);k=k*2+(air_dash?1:0);if(ground_a==0x81)k=k*64+((vx>>2)&63);
 uint32_t h=(k*0x9E3779B97F4A7C15ull)>>39; while(hs[h]){if(hs[h]==k)return 1;h=(h+1)&(HS-1);} hs[h]=k;return 0;}
static const u8 A[]={0,K_RIGHT,K_LEFT,K_RIGHT|K_JUMP,K_LEFT|K_JUMP,K_JUMP,K_DOWN|K_JUMP,K_DOWN|K_JUMP|K_RIGHT};
int main(int c,char**v){int ok=1;
 q=malloc(sizeof(St)*(size_t)MAXN);hs=malloc(8ull*HS);
 for(int L=0;L<13;L++){memset(lvl_attr,0,sizeof lvl_attr);memcpy(lvl_attr,HM[L],HE[L][0]*11);grav=HE[L][1];wind=HE[L][2];sh_n=HE[L][3]?3:0;sh_x0=HE[L][3]*16;if(c>1)grav=atoi(v[1]);memset(hs,0,8ull*HS);n=0;
  min_x=12<<4;max_x=(HE[L][0]*16-6)<<4;can_airdash=0;   /* prove it without the upgrade */
  player_reset(24,144);sv(&q[n]);q[n].par=-1;n++; int goal=(HE[L][0]*16-256+40),best=0,win=-1;
  for(int i=0;i<n&&win<0;i++)for(int a=0;a<8&&n<MAXN-1;a++){ld(&q[i]);int dead=0;
    for(int f=0;f<4;f++){player_step(A[a]);if(on_spike||py>(182<<4)){dead=1;break;}}
    if(dead||seen())continue; sv(&q[n]);q[n].par=i;q[n].act=a;int X=px>>4;if(X>best)best=X;if(X>=goal){win=n;n++;break;}n++;}
  printf("stage %d: %s  best x=%d of %d  states=%d",L,win>=0?"COMPLETABLE":"BLOCKED",best,goal,n);
  if(win>=0){int len=0;for(int i=win;i>0;i=q[i].par)len++;printf("  route %d frames\n",len*4);
   u8*p=malloc(len);int k=len;for(int i=win;i>0;i=q[i].par)p[--k]=A[q[i].act];char fn[40];sprintf(fn,"tests/route%d.txt",L);FILE*o=fopen(fn,"w");for(k=0;k<len;k++)fprintf(o,"%d\n",p[k]);fclose(o);free(p);}
  else{printf("\n");ok=0;}
 }return !ok;}
