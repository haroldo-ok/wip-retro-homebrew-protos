// plays every room through the real rules; writes joypad scripts for the emulator
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <queue>
#include <cstring>
#include "../src/logic.h"
using namespace std;
struct S{u16 px,pz;s16 py,vy,spd;u8 hd,power,squash,camlvl,on_plat,turn,tc,door_open;u16 cl;};
S sv(){return {px,pz,py,vy,spd,hd,power,squash,camlvl,on_plat,turn,tc,door_open,coils_left};}
struct P{float x,z,y;};
P pl(int i){const u8*p=plats[L.geom][i];return {(p[0]+p[1])/2.f,(p[2]+p[3])/2.f,(float)p[4]};}
P doorp(){float u=door_u[L.geom],y=door_y[L.geom]+12;switch(L.door){case 0:return{128+u,275,y};case 1:return{275,128-u,y};case 2:return{128-u,-19,y};default:return{-19,128+u,y};}}
int frames_=0;vector<u8> log_;
bool step(u8 in){ if(L.mirror){u8 a=in&12;if(a==4||a==8)in^=12;} tick(in);log_.push_back(in);return ev_exit;}
u8 steer(P t,bool boost){ float dx=t.x-px/256.f,dz=t.z-pz/256.f,d=hypot(dx,dz);u8 in=boost?I_B1:0;
 float want=atan2(dx,dz)*128/M_PI;int e=(int)lround(want-hd)&255;if(e>127)e-=256;
 float v=spd/256.f; float stop=v*v*8+2;
 if(d>5){ if(abs(e)>8)in|=e>0?I_RIGHT:I_LEFT; if(abs(e)<34&&d>stop)in|=I_UP; else if(v>.1)in|=I_DOWN; }
 else if(v>.05)in|=I_DOWN; else if(v<-.05)in|=I_UP; return in;}
int main(){int bad=0;
 for(int n=0;n<NLEV;n++){start_level(n);log_.clear();bool won=false;int cur=-1;int cap=60*180;
  while(!won&&(int)log_.size()<cap){
   // BFS over platforms from the current one (-1 = floor)
   auto reach=[&](int a,int b){float ay=a<0?0:pl(a).y;P q=pl(b);if(q.y==0)return false;float lim=a<0?31:40;if(q.y-ay>lim)return false;if(a<0)return true;P p=pl(a);return hypot(p.x-q.x,p.z-q.z)<=(q.y-ay<30?96:80);};
   int src=cur; vector<int> from(18,-9);queue<int>Q;Q.push(src);auto ix=[](int a){return a<0?17:a;};from[ix(src)]=src;vector<int> ord;
   while(!Q.empty()){int a=Q.front();Q.pop();ord.push_back(a);for(int b=0;b<17;b++)if(from[b]==-9&&reach(a,b)){from[b]=a;Q.push(b);}}
   int goal=-9;P D=doorp();
   for(int a:ord){ if(a<0)continue; if(door_open){P p=pl(a);if(hypot(p.x-D.x,p.z-D.z)<95&&D.y-p.y<54&&D.y-p.y>-40){goal=a;break;}}else if(a<16&&(coils_left>>a&1)){goal=a;break;}}
   P t;bool boost=true; bool exitrun=false;
   if(goal==-9){t={128,128,0};if(cur>=0){t={128,250,0};}}
   else if(goal==cur){ if(door_open){t=D;exitrun=true;}else t=pl(cur);} else {int g=goal;while(from[g]!=src)g=from[g];t=pl(g);}
   // first centre up on the current platform and build bounce power, then hop
   int start=log_.size(); if(getenv("V")&&n==atoi(getenv("V")))printf("t%d cur %d goal %d tgt %.0f %.0f %.0f pos %d %d y%d hd%d\n",start,cur,goal,t.x,t.z,t.y,px>>8,pz>>8,py>>8,hd);
   if(cur>=0&&(t.y>pl(cur).y-60)){ P c=pl(cur); while((int)log_.size()<cap){ u8 in=steer(c,true); 
       float want=atan2(t.x-c.x,t.z-c.z)*128/M_PI;int e=(int)lround(want-hd)&255;if(e>127)e-=256;
       float dd=hypot(c.x-px/256.f,c.z-pz/256.f);
       if(dd<9){in=I_B1;if(abs(e)>8)in|=e>0?I_RIGHT:I_LEFT;if(spd>20)in|=I_DOWN;}
       ev_bounce=0; if(step(in)){won=true;break;}
       if(ev_bounce){int nc=on_plat==255?-1:on_plat;if(nc!=cur){cur=nc;break;} if(power==3&&abs(e)<=12&&dd<10)break;} if(log_.size()-start>900)break;}
     if(won)break; if(log_.size()-start>900||cur<0){if(getenv("V"))printf(" stuck t%zu cur %d goal %d hd %d y %d pos %d %d pw %d\n",log_.size(),cur,goal,hd,py>>8,px>>8,pz>>8,power);continue;} 
     if((on_plat==255?-1:on_plat)!=cur)continue; }
   // the hop: wait until high enough, then go
   for(int k=0;k<400;k++){ u8 in; bool hi=py/256.f>t.y+2||cur<0||exitrun; if(exitrun)hi=py/256.f>D.y-22||vy>0&&py/256.f+40>D.y; in=steer(t,true); if(!hi)in&=~I_UP; ev_bounce=0; if(step(in)){won=true;break;} if(ev_bounce){cur=on_plat==255?-1:on_plat;break;} }
  }
  printf("room %2d geom %d%s: %s in %.1f s (coils left %x)\n",n+1,L.geom,L.mirror?"m":" ",won?"CLEARED":"FAILED",log_.size()/60.,coils_left);if(!won)bad++;
  char fn[64];sprintf(fn,"build/bot%02d.bin",n);FILE*f=fopen(fn,"wb");fwrite(log_.data(),1,log_.size(),f);fclose(f);}
 return bad;}
