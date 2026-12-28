#include <stdio.h>
#include <stdlib.h>
#include <math.h>
int main(int c,char**v){FILE*f=fopen(v[1],"r"),*o=fopen(v[2],"wb");double dur=atof(v[3])/60;int reg[8]={1,15,1,15,1,15,0,15},lat=0;double ph[4]={0};int s[4]={1,1,1,1};unsigned lf=0x8000;
 float vol[16];for(int i=0;i<15;i++)vol[i]=.2*pow(10,-i*.1);vol[15]=0;
 unsigned long t;unsigned b;int have=fscanf(f,"%lu %x",&t,&b)==2;const int OS=4;const double ck=3579545./16,sr=44100*OS;double lp=0,hp=0;
 for(long n=0;n<dur*44100;n++){double a=0;while(have&&t/(262.*60)<=n/44100.){if(b&128){lat=b>>4&7;if(lat==6){reg[6]=b&7;lf=0x8000;}else if(lat&1)reg[lat]=b&15;else reg[lat]=reg[lat]&0x3f0|b&15;}else{if(lat==6){reg[6]=b&7;lf=0x8000;}else if(lat&1)reg[lat]=b&15;else reg[lat]=reg[lat]&15|(b&63)<<4;}have=fscanf(f,"%lu %x",&t,&b)==2;}
  for(int k=0;k<OS;k++){double x=0;for(int i=0;i<3;i++){int p=reg[i*2];if(p<6)s[i]=1;else{ph[i]+=ck/sr/p;if(ph[i]>=1){ph[i]-=1;s[i]=-s[i];}}x+=s[i]*vol[reg[i*2+1]];}
   int r=reg[6]&3,p=r==3?reg[4]:16<<r;if(p<1)p=1;ph[3]+=ck/sr/p/2;while(ph[3]>=1){ph[3]-=1;unsigned fb=reg[6]&4?((lf^lf>>3)&1):lf&1;lf=lf>>1|fb<<15;}x+=(lf&1?1:-1)*vol[reg[7]];a+=x;}
  a/=OS;lp+=.6*(a-lp);hp+=.003*(lp-hp);short q=(lp-hp)*26000>32767?32767:(lp-hp)*26000<-32768?-32768:(lp-hp)*26000;fwrite(&q,2,1,o);}
 return 0;}
