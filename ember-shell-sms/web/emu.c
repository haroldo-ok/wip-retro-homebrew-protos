// Minimal Sega Master System core (mode 4, Sega mapper, PSG) around superzazu's MIT Z80.
#include "z80.h"
#include <string.h>
#define EX __attribute__((visibility("default"),used))
static uint8_t rom[4<<20],sram[32768],sctl,pal50,ram[8192],vram[16384],cram[32],reg[16],pg[3];static uint32_t banks=1;
EX uint32_t fb[256*192];EX float snd[4096];EX int nsnd;
static z80 z;static uint8_t latch,first=1,code,rbuf,status,pad=0xff;static uint16_t addr;static int line,lc;static uint8_t lirq;
static uint16_t tp[4];static uint8_t vol[4],pl;static int tc[4],to[4];static uint16_t lfsr=0x8000;static double sacc;static unsigned long lastw;static int badw;EX int bad_writes(void){int n=badw;badw=0;return n;}static float srate=44100;
static uint8_t rd(void*u,uint16_t a){if(a<0x400)return rom[a];if(a>=0x8000&&a<0xC000&&(sctl&8))return sram[((sctl&4)<<12)|(a&16383)];if(a<0xC000)return rom[((uint32_t)(pg[a>>14]%banks)<<14)|(a&16383)];return ram[a&8191];}
static void wr(void*u,uint16_t a,uint8_t v){if(a>=0x8000&&a<0xC000&&(sctl&8))sram[((sctl&4)<<12)|(a&16383)]=v;if(a>=0xC000){if(a==0xFFFC)sctl=v;ram[a&8191]=v;if(a>=0xFFFD)pg[a-0xFFFD]=v;}}
static uint8_t in(z80*q,uint8_t p){if(p>=0x40&&p<0x80){if(p&1)return 0;{if(pal50)return line>0xF2?line-57:line;return line>0xDA?line-6:line;}}
 if(p>=0x80&&p<0xC0){first=1;if(p&1){uint8_t s=status;status=0;lirq=0;q->int_pending=0;return s;}uint8_t r=rbuf;rbuf=vram[addr++&16383];return r;}
 if(p>=0xC0)return p&1?0xff:pad;return 0xff;}
static void out(z80*q,uint8_t p,uint8_t v){if(p>=0x40&&p<0x80){if(v&0x80){pl=(v>>4)&7;}int c=pl>>1;
   if(pl&1)vol[c]=v&15;else if(c==3){tp[3]=v&7;lfsr=0x8000;}else if(v&0x80)tp[c]=(tp[c]&0x3f0)|(v&15);else tp[c]=(tp[c]&15)|((v&63)<<4);return;}
 if(p>=0x80&&p<0xC0){if(p&1){if(first){latch=v;addr=(addr&0x3f00)|v;first=0;}else{first=1;code=v>>6;addr=((v&63)<<8)|latch;if(code==0)rbuf=vram[addr++&16383];else if(code==2)reg[v&15]=latch;}}
  else{first=1;if((reg[1]&0x40)&&line<192&&q->cyc-lastw<26)badw++;lastw=q->cyc;if(code==3)cram[addr&31]=v;else vram[addr&16383]=v;addr++;rbuf=v;}}}
static uint32_t pal(int i){int c=cram[i];int r=(c&3)*85,g=((c>>2)&3)*85,b=((c>>4)&3)*85;return 0xff000000u|(b<<16)|(g<<8)|r;}
static void draw(int y){uint32_t*o=fb+y*256;uint32_t bd=pal(16+(reg[7]&15));if(!(reg[1]&0x40)){for(int x=0;x<256;x++)o[x]=bd;return;}
 uint8_t pr[256];int nt=(reg[2]&14)<<10;int yy=(y+reg[9])%224;for(int x=0;x<256;x++){int sx=((reg[0]&0x40)&&y<16)?x:(x-reg[8])&255;uint16_t e=vram[nt+(yy>>3)*64+(sx>>3)*2]|vram[nt+(yy>>3)*64+(sx>>3)*2+1]<<8;int ty=yy&7,tx=sx&7;if(e&0x400)ty=7-ty;if(!(e&0x200))tx=7-tx;uint8_t*t=vram+(e&511)*32+ty*4;int c=((t[0]>>tx)&1)|((t[1]>>tx)&1)<<1|((t[2]>>tx)&1)<<2|((t[3]>>tx)&1)<<3;pr[x]=(e&0x1000)&&c;o[x]=pal(c+((e&0x800)?16:0));}
 int sat=(reg[5]&0x7e)<<7,h=reg[1]&2?16:8,n=0;uint8_t used[256]={0};int base=(reg[6]&4)?256:0;
 for(int i=0;i<64;i++){int sy=vram[sat+i];if(sy==0xD0)break;sy++;if(sy>240)sy-=256;if(y<sy||y>=sy+h)continue;if(++n>8){status|=0x40;break;}int sx=vram[sat+128+i*2],t=vram[sat+129+i*2];if(h==16)t&=~1;uint8_t*q=vram+((base+t)&511)*32+(y-sy)*4;
  for(int b=0;b<8;b++){int x=sx+b;if(x>255)break;int s=7-b,c=((q[0]>>s)&1)|((q[1]>>s)&1)<<1|((q[2]>>s)&1)<<2|((q[3]>>s)&1)<<3;if(!c||used[x])continue;used[x]=1;if(!pr[x])o[x]=pal(16+c);}}
 if(reg[0]&0x20)for(int x=0;x<8;x++)o[x]=bd;}
static float vt[16]={.25f,.1986f,.1577f,.1253f,.0995f,.0791f,.0628f,.0499f,.0396f,.0315f,.025f,.0199f,.0158f,.0125f,.01f,0};
static float hp,lpv;static void psg(int cyc){static int rem;rem+=cyc;while(rem>=16){rem-=16;for(int c=0;c<3;c++){if(--tc[c]<=0){tc[c]=tp[c]?tp[c]:1;to[c]^=1;}}
  if(--tc[3]<=0){int m=tp[3]&3;tc[3]=m==3?(tp[2]?tp[2]:1):16<<m;to[3]^=1;if(to[3]){int b=(tp[3]&4)?((lfsr^(lfsr>>3))&1):(lfsr&1);lfsr=(lfsr>>1)|(b<<15);}}
  static float a;static int na;float s=0;for(int c=0;c<3;c++)s+=(to[c]?1:-1)*vt[vol[c]];s+=((lfsr&1)?1:-1)*vt[vol[3]];a+=s;na++;
  sacc+=srate/223721.6;if(sacc>=1){sacc-=1;float v=a/na;a=0;na=0;hp+=(v-hp)*.003f;lpv+=((v-hp)-lpv)*.55f;if(nsnd<4096)snd[nsnd++]=lpv;}}}
EX uint8_t*rom_ptr(void){return rom;}EX uint8_t*ram_ptr(void){return ram;}EX uint8_t*vram_ptr(void){return vram;}EX uint32_t*fb_ptr(void){return fb;}EX float*snd_ptr(void){return snd;}EX int snd_n(void){int n=nsnd;nsnd=0;return n;}
EX uint8_t*sram_ptr(void){return sram;}EX void set_pal(int p){pal50=p;}EX void reset(int size,float rate){sctl=0;banks=size>>14;srate=rate;memset(ram,0,8192);memset(vram,0,16384);memset(reg,0,16);pg[0]=0;pg[1]=1;pg[2]=2;vol[0]=vol[1]=vol[2]=vol[3]=15;z80_init(&z);z.read_byte=rd;z.write_byte=wr;z.port_in=in;z.port_out=out;z.on_call=0;z.on_ret=0;z.sp=0xdff0;}
EX void pause_btn(void){z80_gen_nmi(&z);}
EX void frame(int keys,int render){static unsigned long end;pad=~keys;if(!end)end=z.cyc;for(line=0;line<(pal50?313:262);line++){end+=228;
  if(line<192&&render)draw(line);if(line==192)status|=0x80;if((status&0x80)&&(reg[1]&0x20)&&line==192)z80_gen_int(&z,0xff);
  if(line==193&&(status&0x80)&&(reg[1]&0x20)&&!z.int_pending&&0)z80_gen_int(&z,0xff);
  unsigned long s=z.cyc;while((long)(end-z.cyc)>0)z80_step(&z);psg((int)(z.cyc-s));}}
