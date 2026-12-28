// dither pal.bin(16 bytes, SMS colours) in.raw out.idx : ordered pair dithering to a fixed 16-colour palette
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static float P[16][3];static unsigned char A[32768],B[32768],K[32768];
static const int by[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
int main(int c,char**v){unsigned char p[16];FILE*f=fopen(v[1],"rb");fread(p,1,16,f);fclose(f);
 for(int i=0;i<16;i++)for(int k=0;k<3;k++)P[i][k]=((p[i]>>(2*k))&3)*85.f;
 for(int q=0;q<32768;q++){float t[3]={(q&31)*8.226f,((q>>5)&31)*8.226f,(q>>10)*8.226f};float best=1e18;
  for(int a=0;a<16;a++)for(int b=a;b<16;b++){float d[3],dd=0,dt=0;for(int k=0;k<3;k++){d[k]=P[b][k]-P[a][k];dd+=d[k]*d[k];dt+=d[k]*(t[k]-P[a][k]);}
   float r=dd>0?dt/dd:0;int kk=(int)floorf(r*16+.5f);if(kk<0)kk=0;if(kk>16)kk=16;r=kk/16.f;static const float w[3]={.9f,1.25f,.75f};float e=0;for(int k=0;k<3;k++){float x=P[a][k]+d[k]*r-t[k];e+=w[k]*x*x;}
   {float m=(d[0]+d[1]+d[2])/3,ch=0;for(int k=0;k<3;k++)ch+=(d[k]-m)*(d[k]-m);e+=(.10f*dd+.13f*ch)*r*(1-r);}if(e<best){best=e;A[q]=a;B[q]=b;K[q]=kk;}}}
 static unsigned char in[112][256][3],o[112][256];
 for(int j=2;j+1<c;j+=2){f=fopen(v[j],"rb");FILE*g=fopen(v[j+1],"wb");while(fread(in,1,sizeof in,f)==sizeof in){for(int y=0;y<112;y++)for(int x=0;x<256;x++){int q=(int)(in[y][x][0]/8.226f+.5f)|(int)(in[y][x][1]/8.226f+.5f)<<5|(int)(in[y][x][2]/8.226f+.5f)<<10;o[y][x]=by[y&3][x&3]<K[q]?B[q]:A[q];}fwrite(o,1,sizeof o,g);}fclose(f);fclose(g);}
}
