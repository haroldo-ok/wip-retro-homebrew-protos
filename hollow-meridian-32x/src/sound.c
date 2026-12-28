/* PWM sound: the slave SH-2 mixes eight sampled voices in its DMA-complete interrupt and streams them from SDRAM.
   DMA set-up as in Doom 32X Resurrection. Runs from SDRAM. */
#include "32x.h"
#include "sound.h"
#include "assets.h"
#define RATE 22050
#define NSMP 368
#define NV 8
#define CENTRE 522
typedef struct{const s8*p;u32 pos,step,end;s16 vl,vr;u8 pri,id;}Voice;
static Voice vo[NV];static u32 buf[2][NSMP] ALIGN16;static s16 mixb[NSMP*2] ALIGN16;static u8 bi;static u16 lastdrum;
typedef struct{vu16 id;volatile s16 pan;vu16 vol,pad;}Req;
static Req req_[16] ALIGN16;static vu32 rq_[4] ALIGN16;static u32 rd;
#define REQ ((Req*)UNCACHED(req_))
#define RQH (((vu32*)UNCACHED(rq_))[0])
static const u8 pri[22]={3,3,2,7,12,9,3,10,2,6,1,8,5,9,11,13,13,13,13,14,14,13};
static void start(u8 id,s16 pan,u16 vol){
  u8 i,b=0;Voice*v;u8 pr=id<22?pri[id]:4;
  if(id==0||id==1)b=7;                              /* the player's cannon restarts on its own voice */
  else if(id>=22)b=(id==22+0)?5:6;                    /* kick, other drums */
  else{u16 best=0xFFFF;for(i=0;i<5;++i){u16 s=vo[i].p?((u16)vo[i].pri<<8)|0:0;if(id>=15&&vo[i].p&&vo[i].id>=15){best=0;b=i;break;}if(s<best){best=s;b=i;}}if(best>>8>pr)return;}
  v=&vo[b];v->p=0;v->pos=0;v->step=(u32)pcm_rate[id]<<4;v->end=(u32)pcm_len[id];v->pri=pr;v->id=id;
  v->vl=(vol*(pan>0?256-pan*3/4:256))>>11;v->vr=(vol*(pan<0?256+pan*3/4:256))>>11;v->p=(const s8*)pcm_data+pcm_off[id];}
static void mix(u32*out){
  s16*m=mixb;u16 i,n;u8 k;Voice*v=vo;
  for(i=NSMP/2;i;--i){((u32*)m)[0]=0;((u32*)m)[1]=0;m+=4;}
  for(k=0;k<NV;++k,++v){
    const s8*p=v->p;u32 pos,st;s16 l,r;if(!p)continue;
    pos=v->pos;st=v->step;l=v->vl;r=v->vr;m=mixb;
    {u32 left=(v->end<<16)-pos;n=NSMP;if(left<st*NSMP){n=0;while(left>st){left-=st;++n;}}}
    for(i=n;i;--i){s16 s=p[pos>>16];pos+=st;m[0]+=s*l;m[1]+=s*r;m+=2;}
    v->pos=pos;if(n<NSMP)v->p=0;
  }
  m=mixb;
  for(i=NSMP;i;--i){s32 a=m[0]>>3,b=m[1]>>3;m+=2;if(a>500)a=500;if(a<-500)a=-500;if(b>500)b=500;if(b<-500)b=-500;*out++=((u32)(a+CENTRE)<<16)|(u32)(b+CENTRE);}
}
void sec_dma1_handler(void){
  u16 d;(void)SH2_DMA_CHCR1;SH2_DMA_CHCR1=0;
  SH2_DMA_SAR1=(u32)UNCACHED(buf[bi]);SH2_DMA_TCR1=NSMP;SH2_DMA_CHCR1=0x18E5;
  bi^=1;
  d=MARS_SYS_COMM6;if(d!=lastdrum){lastdrum=d;if(d&15)start(22+(d&15)-1,0,120);}
  while(rd!=RQH){Req*q=&REQ[rd&15];start(q->id,q->pan,q->vol);++rd;}
  mix(buf[bi]);
}
void slave_sound_init(void){
  u16 s;int i;
  SH2_DMA_SAR0=0;SH2_DMA_DAR0=0;SH2_DMA_TCR0=0;SH2_DMA_CHCR0=0;SH2_DMA_DRCR0=0;SH2_DMA_SAR1=0;SH2_DMA_DAR1=(u32)&MARS_PWM_STEREO;SH2_DMA_TCR1=0;SH2_DMA_CHCR1=0;SH2_DMA_DRCR1=0;SH2_DMA_DMAOR=1;
  SH2_DMA_VCR1=66;SH2_INT_IPRA=(SH2_INT_IPRA&0xF0FF)|0x0400;
  MARS_PWM_MONO=1;MARS_PWM_MONO=1;MARS_PWM_MONO=1;
  MARS_PWM_CYCLE=(MARS_VDP_DISPMODE&MARS_NTSC_FORMAT)?23011361/RATE+1:22801467/RATE+1;MARS_PWM_CTRL=0x0185;
  for(s=1;s<CENTRE;++s)for(i=0;i<8;++i){int g=4000;while((MARS_PWM_MONO&0x8000)&&--g);MARS_PWM_MONO=s;}      /* slow ramp: no click */
  for(i=0;i<NSMP;++i)buf[0][i]=buf[1][i]=((u32)CENTRE<<16)|CENTRE;
  SetSH2SR(2);sec_dma1_handler();
}
/* ---- master side */
void sfx_play(u8 id,s16 pan,u16 vol){static u32 h;Req*q=&REQ[h&15];q->id=id;q->pan=pan;q->vol=vol;++h;RQH=h;}
void music_cmd(u16 c,u16 a){while(MARS_SYS_COMM0);MARS_SYS_COMM2=a;MARS_SYS_COMM0=c;while(MARS_SYS_COMM0);}
u8 sram_read(u16 a){while(MARS_SYS_COMM0);MARS_SYS_COMM2=a;MARS_SYS_COMM0=0x100;while(MARS_SYS_COMM0);return (u8)MARS_SYS_COMM2;}
void sram_write(u16 a,u8 v){while(MARS_SYS_COMM0);MARS_SYS_COMM2=a;MARS_SYS_COMM0=0x200|v;while(MARS_SYS_COMM0);}
