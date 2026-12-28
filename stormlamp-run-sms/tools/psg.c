/* SN76489 (Master System) synthesizer: psglog text ("frame byte") -> 16-bit mono WAV.  psg in.log out.wav [seconds] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
int main(int c,char**v){FILE*f=fopen(v[1],"r"),*o=fopen(v[2],"wb");const double FPS=59.922743,CK=3579545/16.,SR=48000;
  unsigned long fr;unsigned b;int have=fscanf(f,"%lu %x",&fr,&b)==2;double len=c>3?atof(v[3]):0;
  int per[4]={0},vol[4]={15,15,15,15},ctr[4]={1,1,1,1},out[4]={1,1,1,1},la=0,lt=0;unsigned lf=0x8000;double T[16];for(int i=0;i<16;i++)T[i]=i==15?0:pow(10,-i*.1);
  unsigned char h[44]={0};fwrite(h,1,44,o);long n=0,ck=0,cur=0;double acc=0,x1=0,y1=0,lp=0;int cnt=0;float pk=0;
  for(;;){long cf=(long)(ck/CK*FPS);while(have&&(long)fr<=cf){
      if(b&0x80){la=b>>5&3;lt=b>>4&1;if(lt)vol[la]=b&15;else if(la<3)per[la]=(per[la]&0x3f0)|(b&15);else{per[3]=b&7;lf=0x8000;}}
      else{if(lt)vol[la]=b&15;else if(la<3)per[la]=(per[la]&15)|(b&0x3f)<<4;else{per[3]=b&7;lf=0x8000;}}
      cur=fr;have=fscanf(f,"%lu %x",&fr,&b)==2;}
    if(len?ck/CK>=len:(!have&&cf>cur+30))break;
    double s=0;
    for(int i=0;i<3;i++){if(--ctr[i]<=0){ctr[i]=per[i]?per[i]:1024;out[i]=-out[i];}s+=(per[i]<2&&per[i]?1:out[i])*T[vol[i]];}
    if(--ctr[3]<=0){int q=per[3]&3;ctr[3]=q==3?(per[2]?per[2]:1024):16<<q;out[3]=-out[3];if(out[3]>0){int fb=(per[3]&4)?((lf&1)^(lf>>3&1)):(lf&1);lf=lf>>1|fb<<15;}}
    s+=((lf&1)?1:-1)*T[vol[3]];
    acc+=s;cnt++;ck++;
    if(ck/CK*SR>=n+1){double x=acc/cnt;acc=0;cnt=0;y1=x-x1+.9985*y1;x1=x;lp+=.62*(y1-lp);double q=lp*.21;if(fabs(q)>pk)pk=fabs(q);if(q>1)q=1;if(q<-1)q=-1;short z=q*32000;fwrite(&z,2,1,o);n++;}}
  unsigned d=n*2;rewind(o);
  #define W4(x) {unsigned z=x;fwrite(&z,4,1,o);}
  #define W2(x) {unsigned short z=x;fwrite(&z,2,1,o);}
  fwrite("RIFF",1,4,o);W4(d+36);fwrite("WAVEfmt ",1,8,o);W4(16);W2(1);W2(1);W4(48000);W4(96000);W2(2);W2(16);fwrite("data",1,4,o);W4(d);
  fclose(o);printf("%s: %.2fs peak %.2f\n",v[2],n/SR,pk);}
