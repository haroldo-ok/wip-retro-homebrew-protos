// tiny Master System core for the web player: VDP mode 4, PSG, Sega mapper, battery RAM
#include "z80.h"
#define X(n) __attribute__((export_name(#n)))
static z80 z; static uint8_t rom[1<<19],ram[8192],sram[32768],vram[16384],cram[32],reg[16],bank[4];
static uint32_t fb[256*192]; static float snd[2048]; static int romn=1,line,padv=0xFF,lat,rbuf,code,addr,stat,lcnt,lpend; static uint8_t ltmp;
static int tone[3],vol[4],cnt[4],outp[4],nmode,lfsr=0x8000,lreg; static int nsnd; static double sacc; static float vt[16],lp; static double rate=44100;
X(rom_ptr) uint8_t*rom_ptr(void){return rom;} X(fb_ptr) uint32_t*fb_ptr(void){return fb;} X(snd_ptr) float*snd_ptr(void){return snd;} X(sram_ptr) uint8_t*sram_ptr(void){return sram;} X(ram_ptr) uint8_t*ram_ptr(void){return ram;}
static uint8_t rd(void*u,uint16_t a){ if(a<0x400)return rom[a]; if(a<0xC000){int s=a>>14; if(s==2&&(bank[0]&8))return sram[(a&0x3FFF)|((bank[0]&4)<<12)]; return rom[((bank[s+1]%romn)<<14)|(a&0x3FFF)];} return ram[a&0x1FFF]; }
static void wr(void*u,uint16_t a,uint8_t v){ if(a>=0xC000){ ram[a&0x1FFF]=v; if(a>=0xFFFC)bank[a&3]=v; } else if(a>=0x8000&&(bank[0]&8)) sram[(a&0x3FFF)|((bank[0]&4)<<12)]=v; }
static void irq(void){ int on=((stat&0x80)&&(reg[1]&0x20))||(lpend&&(reg[0]&0x10)); if(on) z80_gen_int(&z,0xFF); else z.int_pending=0; }
static uint8_t pin(z80*c,uint8_t p){ if(p<0x40)return 0xFF; if(p<0x80){ if(p&1)return 0; return line>0xDA?line-6:line; } if(p<0xC0){ lat=0; if(p&1){ uint8_t s=stat; stat=0; lpend=0; irq(); return s; } uint8_t v=rbuf; rbuf=vram[addr&0x3FFF]; addr++; return v; } return (p&1)?0xFF:padv; }
static void psg(uint8_t v){ if(v&0x80){ lreg=(v>>4)&7; if(lreg&1) vol[lreg>>1]=v&15; else if(lreg==6){ nmode=v&7; lfsr=0x8000; } else tone[lreg>>1]=(tone[lreg>>1]&0x3F0)|(v&15); } else { if(lreg&1) vol[lreg>>1]=v&15; else if(lreg==6){ nmode=v&7; lfsr=0x8000; } else tone[lreg>>1]=(tone[lreg>>1]&15)|((v&63)<<4); } }
static void pout(z80*c,uint8_t p,uint8_t v){ if(p<0x40)return; if(p<0x80){ psg(v); return; } if(p>=0xC0)return;
 if(p&1){ if(!lat){ ltmp=v; lat=1; addr=(addr&0x3F00)|v; return; } lat=0; code=v>>6; addr=((v&63)<<8)|ltmp; if(code==0){ rbuf=vram[addr&0x3FFF]; addr++; } else if(code==2){ reg[v&15]=ltmp; irq(); } }
 else { lat=0; if(code==3)cram[addr&31]=v; else vram[addr&0x3FFF]=v; rbuf=v; addr++; } }
static uint32_t col(int i){ uint8_t c=cram[i]; return 0xFF000000u|(((c>>4)&3)*85<<16)|(((c>>2)&3)*85<<8)|((c&3)*85); }
static void rend(int y){ uint32_t*o=fb+y*256; uint8_t px[256],pr[256]; uint32_t bk=col(16+(reg[7]&15)); if(!(reg[1]&0x40)){ for(int x=0;x<256;x++)o[x]=0xFF000000u; return; }
 int nt=(reg[2]&0xE)<<10, vy=(y+reg[9])%224, sx=((reg[0]&0x40)&&y<16)?0:reg[8];
 for(int x=0;x<256;x++){ int hx=(x-sx)&255; int a=nt+((vy>>3)*32+(hx>>3))*2; int w=vram[a]|vram[a+1]<<8; int r=vy&7,c=hx&7; if(w&0x400)r=7-r; if(!(w&0x200))c=7-c; uint8_t*t=vram+(w&511)*32+r*4; int v=(t[0]>>c&1)|(t[1]>>c&1)<<1|(t[2]>>c&1)<<2|(t[3]>>c&1)<<3; px[x]=v+((w&0x800)?16:0); pr[x]=(w&0x1000)&&v; }
 int sat=(reg[5]&0x7E)<<7,h=(reg[1]&2)?16:8,n=0; int list[8]; for(int i=0;i<64;i++){ int sy=vram[sat+i]; if(sy==0xD0)break; sy++; if(sy>240)sy-=256; if(y>=sy&&y<sy+h){ if(n==8){stat|=0x40;break;} list[n++]=i; } }
 uint8_t hit[256]={0}; for(int k=0;k<n;k++){ int i=list[k],sy=vram[sat+i]+1; if(sy>240)sy-=256; int x0=vram[sat+128+i*2]-((reg[0]&8)?8:0),t=vram[sat+129+i*2]; if(h==16)t&=~1; if(reg[6]&4)t+=256; uint8_t*p=vram+t*32+(y-sy)*4; for(int j=0;j<8;j++){ int x=x0+j; if(x<0||x>255)continue; int c=7-j; int v=(p[0]>>c&1)|(p[1]>>c&1)<<1|(p[2]>>c&1)<<2|(p[3]>>c&1)<<3; if(!v)continue; if(hit[x]){stat|=0x20;continue;} hit[x]=1; if(!pr[x])px[x]=16+v; } }
 for(int x=0;x<256;x++)o[x]=col(px[x]); if(reg[0]&0x20)for(int x=0;x<8;x++)o[x]=bk; }
static void audio(void){ // one line = 228 cycles = 14.25 psg ticks
 sacc+=rate/(262*59.94); static double pt; while(sacc>=1){ sacc-=1; pt+=3579545.0/16/rate; int k=(int)pt; pt-=k; float s=0; for(int i=0;i<3;i++){ if(tone[i]<2)outp[i]=1; else { cnt[i]-=k; while(cnt[i]<=0){cnt[i]+=tone[i];outp[i]^=1;} } s+=(outp[i]?1:-1)*vt[vol[i]]; }
  int per=(nmode&3)==3?tone[2]:0x10<<(nmode&3); if(per<1)per=1; cnt[3]-=k; while(cnt[3]<=0){ cnt[3]+=per; outp[3]^=1; if(outp[3]){ int b=(nmode&4)?((lfsr^(lfsr>>3))&1):(lfsr&1); lfsr=(lfsr>>1)|(b<<15);} } s+=((lfsr&1)?1:-1)*vt[vol[3]]; lp+=(s-lp)*.45f; if(nsnd<2048)snd[nsnd++]=lp*.16f; } }
X(reset) void reset(int n,double r){ romn=n>>14; rate=r; float v=1; for(int i=0;i<15;i++){vt[i]=v;v*=.794f;} vt[15]=0; for(int i=0;i<4;i++)vol[i]=15; for(int i=0;i<8192;i++)ram[i]=0; bank[0]=0;bank[1]=0;bank[2]=1;bank[3]=2; z80_init(&z); z.read_byte=rd;z.write_byte=wr;z.port_in=pin;z.port_out=pout; z.sp=0xDFF0; }
X(pad) void pad(int v){ padv=v; } X(nmi) void nmi(void){ z80_gen_nmi(&z); }
X(frame) int frame(void){ static long over; nsnd=0; for(line=0;line<262;line++){ if(line<192)rend(line); if(line<=192){ if(--lcnt<0){ lcnt=reg[10]; lpend=1; irq(); } } else lcnt=reg[10]; if(line==193){ stat|=0x80; irq(); } unsigned long e=z.cyc+228-over; while((long)(e-z.cyc)>0)z80_step(&z); over=z.cyc-e; audio(); } return nsnd; }
void*memset(void*d,int c,unsigned long n){char*p=d;while(n--)*p++=c;return d;} void*memcpy(void*d,const void*s,unsigned long n){char*p=d;const char*q=s;while(n--)*p++=*q++;return d;}
