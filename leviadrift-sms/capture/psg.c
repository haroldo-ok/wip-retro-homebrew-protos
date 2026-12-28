/* SN76489 synth: psg <events> <frames> <out.raw s16 mono 48k>; events are "frame hexbyte" lines, 60 frames per second */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
int main(int c,char**v){FILE*f=fopen(v[1],"r"),*o=fopen(v[3],"wb");long N=atol(v[2]);long ef;unsigned eb;int have=fscanf(f,"%ld %x",&ef,&eb)==2;
 int per[4]={1,1,1,0},vol[4]={15,15,15,15},cnt[4]={0},out[4]={1,1,1,1},lat=0,lf=0x8000,nr=0;double T=0,step=223721.5625/48000,x1=0,y1=0,amp[16];
 for(int i=0;i<15;i++)amp[i]=pow(10,-.1*i);amp[15]=0;long sf=0;long S=(long)(N*48000.0/60.0);
 for(long s=0;s<S;s++){while(have&&ef<=s*60.0/48000){if(eb&0x80){lat=(eb>>4)&7;if(lat&1)vol[lat>>1]=eb&15;else if(lat<6)per[lat>>1]=(per[lat>>1]&0x3f0)|(eb&15);else{nr=eb&7;lf=0x8000;}}
   else{if(lat&1)vol[lat>>1]=eb&15;else if(lat<6)per[lat>>1]=(per[lat>>1]&15)|((eb&63)<<4);else{nr=eb&7;lf=0x8000;}} have=fscanf(f,"%ld %x",&ef,&eb)==2;}
  double a=0;int n=0;T+=step;while(T>=1){T-=1;n++;for(int k=0;k<3;k++){if(--cnt[k]<=0){cnt[k]=per[k]?per[k]:1;out[k]^=1;} a+=(per[k]<2?1:out[k]?1:-1)*amp[vol[k]];}
   if(--cnt[3]<=0){int r=nr&3;cnt[3]=r==3?per[2]:16<<r;out[3]^=1;if(out[3]){int fb=(nr&4)?((lf&1)^((lf>>3)&1)):(lf&1);lf=(lf>>1)|(fb<<15);}} a+=((lf&1)?1:-1)*amp[vol[3]];}
  a/=n;double y=a-x1+.9985*y1;x1=a;y1=y;short q=(short)(y*6500);fwrite(&q,2,1,o);} return 0;}
