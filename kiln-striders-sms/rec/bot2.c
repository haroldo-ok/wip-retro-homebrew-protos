/* Scripted player: reads game state, only ever presses buttons. args: rom seed pick mode [video psglog] */
#include "smstest_inc.c"
#include "addr.h"
#include <math.h>
#define R8(a) ram[(a)&0x1FFF]
static int R16(int a){return (int16_t)(R8(a)|R8(a+1)<<8);}
enum{U=1,D=2,L=4,R=8,B1=16,B2=32};
static FILE*out;static unsigned long nf,ticks,late;static int lg=-1,use[8],lt,lf;
static void fr(int pad,int n){while(n--){set_pad(pad);run_frame();nf++;if(out){render_image();fwrite(img,1,sizeof img,out);}
  int s=R8(A_slow);late+=(uint8_t)(s-lt);lt=s;int q=R16(A_frames30);if(q!=lf){ticks++;lf=q;}
  int g=R8(A_gmode)*1000+R8(A_stage)*100+R8(A_pwins)*10+R8(A_ewins);if(g!=lg){lg=g;fprintf(stderr,"[f%lu m%d st%d %d-%d hp%d/%d] ",nf,g/1000,g/100%10,g/10%10,g%10,R16(A_pl+10),R16(A_en+10));}}}
static int rn(int n){return rand()%n;}
static void tap(int b,int w){fr(b,4);fr(0,w);}
int main(int c,char**v){int seed=atoi(v[2]),pick=atoi(v[3]),mode=atoi(v[4]);
 FILE*f=fopen(v[1],"rb");rom_size=fread(rom,1,MAX_ROM,f);fclose(f);rom_banks=rom_size/16384;
 z80_init(&cpu);cpu.read_byte=mem_read;cpu.write_byte=mem_write;cpu.port_in=port_in;cpu.port_out=port_out;cpu.sp=0xDFF0;
 srand(seed); {uint8_t q[6]={75,83,0,0,1,1^0x5A};memcpy(sram,q,6);} if(c>5){out=fopen(v[5],"wb");live_render=1;psg_log=fopen(v[6],"w");}
 fr(0,240+seed%7);tap(B1,60);{int lv=getenv("LV")?atoi(getenv("LV")):1;if(lv!=1){tap(U,14);tap(B1,14);if(lv==0)tap(B1,14);tap(D,14);}} for(int i=0;i<mode;i++)tap(D,14);tap(B1,90);for(int i=0;i<pick;i++)tap(D,60);tap(B1,20);
 if(getenv("LV")){} int tmr=0,mv=R,prev=0,g=0,gx=0;ticks=late=0;
 while(nf<60*60*10){int gm=R8(A_gmode);
  if(gm==5||gm==7){fr(0,420);break;} if(gm==4||gm==0||gm==6)break;
  if(gm!=3||R8(A_over)){fr(0,2);g=0;continue;}
  int P=A_pl,E=A_en,px=R16(P),pz=R16(P+2),ex=R16(E),ez=R16(E+2),h=R16(P+8),st=R8(P+13),t=R8(P+14),heat=R8(P+17),est=R8(E+13),fury=R8(P+22),sk=R8(P+25),vy=R16(P+6);
  double a=atan2(ex-px,ez-pz)*512/M_PI;int df=(((int)a-h)%1024+1536)%1024-512;double ds=hypot(ex-px,ez-pz);
  int danger=0;for(int i=0;i<10;i++){int s=A_sh+16*i;if(R8(s+12)&&R8(s+13)){double dx=px-R16(s),dz=pz-R16(s+2),d=hypot(dx,dz);if(d<1300&&dx*R16(s+6)+dz*R16(s+8)>0)danger=d<800?2:1;}}
  if(--tmr<0){tmr=20+rn(40);int side=rn(2)?L:R;mv=ds>2600?U|side:ds<1400&&rn(3)?D|side:side;}
  int k=mv;
  if(g){g--;k=B1|B2;if(st==7&&g<4&&gx)k|=gx;prev=k;fr(k,2);if(!g){fr(0,2);gx=0;}continue;}
  if(st==0){
   if(fury==100&&est!=6&&ds<2800&&heat>15){g=9;gx=U;use[0]++;fr(0,2);continue;}
   if(heat>70&&!sk&&rn(40)==0&&est!=6){g=9;gx=rn(2)?L:R;use[1]++;fr(0,2);continue;}
   if(danger==2&&heat>20&&rn(3)==0){g=8;gx=0;use[2]++;fr(0,2);continue;}
   if(abs(df)>150)k=B2;
   else if(danger&&rn(10)<6)k=(mv&(L|R)?mv&(L|R):R)|B2;
   else if(ds<1200&&est!=6)k=B1;
   else if(ds<2300&&ds>1200&&heat>40&&rn(26)==0){k=U|B2;use[3]++;}
   else if(ds<1700&&rn(60)==0){k=B2;use[4]++;}
   else if(heat>62&&rn(18)==0)k=mv|B2;
   else if(abs(df)<30&&heat>25&&est!=6)k=mv|B1;
  }else if(st==1){k=mv;if(t<13&&heat>=25)k|=B1;}
  else if(st==2){k=mv;if(ds<1100&&vy<30){k=D|B1;use[5]++;}else if(vy<20&&heat>=25)k|=B1;}
  else if(st==4)k=B1;
  if(prev&k&B2)k&=~B2; if((prev&k&B1)&&(st==1||st==2||st==4||ds<1250))k&=~B1;
  if((k&B1)&&(k&B2))k&=~B1; prev=k;fr(k,2);}
 fprintf(stderr,"\nEND lv%s mode%d pick%d seed%d frames %lu gm %d stage %d wins %d score %d late %lu/%lu super%d skill%d guard%d ram%d hop%d slam%d\n",getenv("LV")?getenv("LV"):"1",mode,pick,seed,nf,R8(A_gmode),R8(A_stage),R8(A_wins),R16(A_score),late,ticks,use[0],use[1],use[2],use[3],use[4],use[5]);
 if(out)fclose(out);if(psg_log)fclose(psg_log);return 0;}
