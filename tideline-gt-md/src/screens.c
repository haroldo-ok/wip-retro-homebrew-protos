/* title, menus, records, route map and endings.  text goes through a shadow of plane A */
#include "tg.h"
static u16 pm[28][40];static u32 pmd;static u16 keys,okeys;static u16 tk;
#define P_W (T_SM+2*N_CH)
#define P_Y (T_SM+3*N_CH)
#define P_G (T_SM+4*N_CH)
#define S_HUD (T_SM+5*N_CH)
#define S_CAR (S_HUD+N_HUDT)
#define S_LOGO 980
#define S_SPR 1160
char*num(u32 v,u8 w){static char b[8];u16 lo;u8 top=0;b[w]=0;while(v>=50000){v-=50000;top+=5;}lo=v;while(w--){if(w==0&&top){b[0]='0'+lo+top;return b;}{u16 q=lo/10;b[w]='0'+(lo-q*10);lo=q;}}return b;}
u8 slen(const char*s){u8 n=0;while(s[n])n++;return n;}
void ttime(char*b,u16 t){u16 s=t/60,c=(t%60)*5/3;if(t==0xFFFF){strcpy(b,"-----");return;}if(s>99)s=99,c=99;b[0]='0'+s/10;b[1]='0'+s%10;b[2]='.';b[3]='0'+c/10;b[4]='0'+c%10;b[5]=0;}
static void row(u8 y){pmd|=1UL<<y;}
static void ptext(u8 x,u8 y,const char*s,u16 set){u16*d=&pm[y][x];while(*s)*d++=AT(3,1,set)+char_ix[(u8)*s++];row(y);}
static void pctext(u8 y,const char*s,u16 set){ptext(20-(slen(s)>>1),y,s,set);}
static void ptall(u8 y,const char*s);
static void clear_a(void){memset(pm,0,sizeof pm);pmd=0x0FFFFFFF;}
static void panel(u8 x,u8 y,u8 w,u8 h){u8 i,j;const u16 b=AT(3,1,S_HUD)+H_PAN;for(j=0;j<h;j++){u16*d=&pm[y+j][x];for(i=0;i<w;i++){u16 t=b;if(!j||j==h-1)t=(i==0||i==w-1)?b+3:b+1;else if(i==0||i==w-1)t=b+2;if(i==w-1)t|=0x800;if(j==h-1)t|=0x1000;*d++=t;}row(y+j);}}
/* one menu frame: input, sound, picture */
static u16 step(void){u8 i;for(i=0;i<28;i++)if(pmd&(1UL<<i))dmaq(pm[i],80,VA+i*128);pmd=0;snd_frame();frame_end();spr_begin();tk++;rnd();okeys=keys;keys=pad_read();return keys&~okeys;}
static void hold(void){keys=0xFFFF;}
static void fade_out(void){u8 i;for(i=0;i<8;i++){fade_step(0);step();step();}}
static void fade_in(void){u8 i;for(i=0;i<8;i++){fade_step(8);step();step();}}
static void picture(const u8*t,u16 n,const u16*m,const u16*p){u8 i;VDP_setEnable(FALSE);vid_race(0);vfill(VA,8192,0);vfill(VB,8192,0);dma_now(font_small,5*N_CH*32,T_SM*32);dma_now(font_hud,N_HUDT*32,S_HUD*32);vfill(0,32,0);
  dma_now(t,n*32,PBASE*32);for(i=0;i<28;i++)dma_now(m+i*40,80,VB+i*128);clear_a();fade_to(0);set_pal(p,0,48);set_pal(pal_cars,48,16);}
static void show_on(void){spr_begin();step();VDP_setEnable(TRUE);}
static void put_logo(void){u8 i,j;for(j=0;j<9;j++){for(i=0;i<32;i++){u16 m=tlogo_map[j*32+i];if((m&0x7FF)>1)pm[1+j][4+i]=m+S_LOGO-1;}row(1+j);}}
static void put_car(void){u8 i,j;for(j=14;j<28;j++){for(i=0;i<40;i++){u16 m=tcar_map[j*40+i];pm[j][i]=(m&0x7FF)>1?m+S_CAR-1:0;}row(j);}}
extern void paint(void);
static u8 on_title;
static void title_pic(void){picture(title_tiles,N_TITLE,title_map,title_pal);dma_now(tcar_tiles,N_TCAR*32,S_CAR*32);dma_now(tlogo_tiles,N_TLOGO*32,S_LOGO*32);paint();put_car();on_title=1;}
/* ---- records */
#define NHI 8
typedef struct{char n[3];u8 route;u16 score10;u16 secs;}Hi;static Hi hi[NHI];static u8 hi_new=NHI; /* route: bits 0-2 right turns, 4-5 forks passed, 6-7 level */
static u16 sum(const u8*p,u16 n){u16 c=0x1D67;while(n--)c=(u16)((c<<1)|(c>>15))+*p++;return c;}
static void store(void){u16 i,c;const u8*p=(const u8*)hi,*q=(const u8*)ta;SRAM_enable();SRAM_writeByte(0,'T');SRAM_writeByte(1,'G');SRAM_writeByte(2,'M');SRAM_writeByte(3,'1');c=sum(p,sizeof hi);SRAM_writeWord(4,c);for(i=0;i<sizeof hi;i++)SRAM_writeByte(8+i,p[i]);c=sum(q,16);SRAM_writeWord(6,c);for(i=0;i<16;i++)SRAM_writeByte(200+i,q[i]);SRAM_disable();}
static void load(void){u16 i;u8*p=(u8*)hi,*q=(u8*)ta;u8 ok;u16 a,b;SRAM_enableRO();ok=SRAM_readByte(0)=='T'&&SRAM_readByte(1)=='G'&&SRAM_readByte(2)=='M'&&SRAM_readByte(3)=='1';a=SRAM_readWord(4);b=SRAM_readWord(6);for(i=0;i<sizeof hi;i++)p[i]=SRAM_readByte(8+i);for(i=0;i<16;i++)q[i]=SRAM_readByte(200+i);SRAM_disable();
  if(!ok||a!=sum(p,sizeof hi)){static const char dn[]="TIDSUNWAVBAYREEFOXKAILUZ";static const u8 ds[NHI]={141,143,146,150,112,108,76,73},dr[NHI]={0x35,0x32,0x37,0x30,0x23,0x20,0x11,0x10};for(i=0;i<NHI;i++){memcpy(hi[i].n,dn+i*3,3);hi[i].score10=6500-i*650;hi[i].secs=ds[i];hi[i].route=dr[i];}ok=0;}
  if(!ok||b!=sum(q,16))memset(ta,0xFF,16);if(!ok)store();sram_ok=ok;}
u16 sram_ok;
static void table(void){u8 i,j;char s[4];panel(4,11,32,13);pctext(12,"BEST TIDELINERS",P_Y);ptext(9,14,"NAME SCORE SECS ROUTE",P_G);s[3]=0;for(i=0;i<NHI;i++){Hi*h=&hi[i];u8 y=15+i;u16 c=i==hi_new?P_Y:P_W;ptext(6,y,num(i+1,1),P_G);memcpy(s,h->n,3);ptext(9,y,s,c);ptext(14,y,num(h->score10,5),c);ptext(21,y,num(h->secs,3),c);for(j=0;j<3;j++)s[j]=j<((h->route>>4)&3)?((h->route>>j)&1?'R':'L'):'-';ptext(26,y,s,c);j=h->route>>6;ptext(31,y,j==2?"H":j?"E":"N",P_G);}}
static u16 table_screen(u16 wait){u16 k;if(!on_title){title_pic();show_on();}clear_a();put_logo();table();fade_in();hold();for(;;){k=step();if(k&(BUTTON_START|BUTTON_A|BUTTON_B|BUTTON_C))return k;if(wait&&!--wait)return 0;}}
static void entry(void){u16 s10=score>65535?65535:score;u8 i,r,cur=0,rep=0;Hi*h;for(r=0;r<NHI;r++)if(s10>hi[r].score10)break;hi_new=r;if(r>=NHI)return;
  for(i=NHI-1;i>r;i--)hi[i]=hi[i-1];h=&hi[r];h->score10=s10;h->secs=total_t/60;h->route=forks<<4|(gl==2?0x80:gl?0:0x40);for(i=0;i<forks;i++)if(route[i])h->route|=1<<i;h->n[0]=h->n[1]=h->n[2]='A';
  clear_a();
  panel(3,4,34,12);pctext(6,"NEW RECORD! RANK  ",P_Y);ptext(28,6,num(r+1,1),P_W);pctext(8,"ENTER YOUR INITIALS",P_W);pctext(13,"UP/DOWN LETTER  B NEXT  A BACK",P_G);hold();
  for(;;){u16 k;char b[2]={0,0};for(i=0;i<3;i++){b[0]=(i==cur&&(tk&24)==24)?' ':h->n[i];ptext(16+i*3,11,b,i==cur?P_Y:P_W);}k=step();
    if(keys&(BUTTON_UP|BUTTON_DOWN)){if(++rep>18){rep=13;k|=keys&(BUTTON_UP|BUTTON_DOWN);}}else rep=0;
    {char*c=&h->n[cur];if(k&BUTTON_UP){*c=*c=='Z'?' ':*c==' '?'A':*c+1;sfx(FX_MOVE);tk=0;}if(k&BUTTON_DOWN){*c=*c=='A'?' ':*c==' '?'Z':*c-1;sfx(FX_MOVE);tk=0;}}
    if(k&(BUTTON_A|BUTTON_LEFT)){if(cur)cur--;}else if(k&(BUTTON_B|BUTTON_C|BUTTON_START|BUTTON_RIGHT)){sfx(FX_OK);if(cur<2)cur++;else if(!(k&BUTTON_RIGHT))break;}}
  store();}
/* ---- menus */
const char*const lv_name[3]={"EASY","NORMAL","HARD"};static const char*const md[3]={"GRAND TOUR","RIVAL DUEL","TIME ATTACK"};
static const char*const trk_name[5]={"SALT SPRAY","LANTERNS OUT","SUNDAY HARBOR","REDLINE MIRAGE","ENGINE ONLY"};
static const u8 trk[5]={MUS_SALT,MUS_LANT,MUS_SUN,MUS_RED,MUS_NONE};
static void arrow(u8 x,u8 y,u8 on){pm[y][x]=on?AT(3,1,S_HUD)+H_ARW:AT(3,1,S_HUD)+H_PAN;row(y);}
static void blank(u8 x,u8 y,u8 n){while(n--)pm[y][x++]=AT(3,1,S_HUD)+H_PAN;row(y);}
#define YES (BUTTON_B|BUTTON_C|BUTTON_START)
static void mode_info(void){u8 i;for(i=0;i<3;i++){arrow(12,5+i*2,i==mode);ptext(14,5+i*2,md[i],i==mode?P_Y:P_W);}blank(5,12,30);blank(5,14,30);
  if(mode==M_TIME){char b[8];pctext(12,stages[course].name,P_Y);ttime(b,ta[course]);ptext(15,14,"BEST",P_G);ptext(20,14,b,P_W);}else{pctext(12,lv_name[level],P_Y);pctext(14,mode?"BEAT MARLOW TO THE FINISH":"FOUR COURSES - THREE FORKS",P_G);}
  ptext(9,12,"-",P_G);ptext(30,12,"-",P_G);}
static u8 mode_select(void){u16 k;clear_a();put_car();panel(4,1,32,16);pctext(3,"CHOOSE YOUR RACE",P_G);mode_info();hold();
  for(;;){u8 d=0;k=step();if(k&BUTTON_UP){mode=mode?mode-1:2;d=1;}if(k&BUTTON_DOWN){mode=mode<2?mode+1:0;d=1;}
    if(k&BUTTON_LEFT){if(mode==M_TIME)course=course?course-1:7;else level=level?level-1:2;d=1;}if(k&BUTTON_RIGHT){if(mode==M_TIME)course=(course+1)&7;else level=level<2?level+1:0;d=1;}
    if(d){sfx(FX_MOVE);mode_info();}if(k&BUTTON_A)return 0;if(k&YES){sfx(FX_OK);return 1;}}}
static const char*const c_name[3]={"TERN","SKUA","PLOVER"},*const c_info[3]={"BALANCED","FAST BUT HEAVY","QUICK AND NIMBLE"};static const u8 c_st[3][3]={{4,3,3},{5,2,2},{3,5,5}};
static void car_info(void){static const char*const n[3]={"TOP SPEED","PICKUP","GRIP"};u8 i,j;blank(5,4,30);blank(5,16,30);pctext(4,c_name[car],P_Y);pctext(16,c_info[car],P_W);
  for(i=0;i<3;i++){ptext(9,18+i,n[i],P_G);for(j=0;j<5;j++){pm[18+i][20+j*2]=AT(3,1,S_HUD)+H_REV+(j<c_st[car][i]?12:0)+(i==0?2:i==1?1:0);pm[18+i][21+j*2]=pm[18+i][20+j*2];}row(18+i);}paint();}
static u8 car_select(void){u16 k;u8 a=1,d=1,t=0;clear_a();panel(4,1,32,22);pctext(2,"CHOOSE YOUR CAR",P_G);ptext(7,10,"-",P_Y);ptext(32,10,"-",P_Y);hold();
  for(;;){u16 f;if(d){d=0;car_info();}if(++t>=12){t=0;a=(a+1)&7;}f=show_frames[car*8+a];if(!t||d||tk<2)dmaq(sprite_tiles+sprite_frames[f].tiles,sprite_frames[f].words*2,S_SPR*32);
    {static u16 cur;if(!t||tk<2)cur=f;draw_at(cur?cur:f,S_SPR,160,86,AT(3,1,0),0);}k=step();
    if(k&(BUTTON_LEFT|BUTTON_UP)){car=car?car-1:2;d=1;t=11;sfx(FX_MOVE);}if(k&(BUTTON_RIGHT|BUTTON_DOWN)){car=car<2?car+1:0;d=1;t=11;sfx(FX_MOVE);}
    if(k&BUTTON_A){spr_begin();return 0;}if(k&YES){sfx(FX_OK);spr_begin();step();return 1;}}}
static void music_info(void){u8 i;for(i=0;i<5;i++){arrow(11,5+i*2,i==track);ptext(13,5+i*2,trk_name[i],i==track?P_Y:P_W);}}
static u8 music_select(void){u16 k;clear_a();put_car();panel(4,1,32,15);pctext(3,"CHOOSE YOUR MUSIC",P_G);music_info();music(trk[track]);hold();
  for(;;){u8 d=0;k=step();if(k&BUTTON_UP){track=track?track-1:4;d=1;}if(k&BUTTON_DOWN){track=track<4?track+1:0;d=1;}if(d){music_info();music(trk[track]);}if(k&BUTTON_A)return 0;if(k&YES){sfx(FX_OK);return 1;}}}
static u8 menus(void){demo=0;for(;;){if(!mode_select())return 0;tk=0;while(car_select()){if(music_select())return 1;music(MUS_TITLE);tk=0;}}}
/* ---- route map between legs */
static void icon(u16 f,u16 tile){dmaq(sprite_tiles+sprite_frames[f].tiles,sprite_frames[f].words*2,tile*32);}
void route_map(void){u8 node[4],i;u16 t;u16 f=traf_frames[12*19+car*19+9];const s16*p=map_pos;node[0]=0;for(i=0;i<leg;i++)node[i+1]=(i<<1)+1+route[i];on_title=0;
  picture(rmap_tiles,N_RMAP,rmap_map,rmap_pal);paint();panel(9,1,22,3);{static char s[]="LEG 2 OF 4";s[4]='1'+leg;pctext(2,s,P_Y);}panel(8,24,24,3);pctext(25,stages[node[leg]].name,P_W);icon(f,S_SPR);icon(fx_frames[1],S_SPR+40);show_on();hold();sfx(FX_CHECK);
  for(t=0;t<150;t++){s16 x0=p[node[leg-1]*2],y0=p[node[leg-1]*2+1],x1=p[node[leg]*2],y1=p[node[leg]*2+1];u16 q=t<24?0:t>=88?64:t-24;fade_step(8);
    draw_at(f,S_SPR,x0+(((x1-x0)*(s16)q)>>6),y0+(((y1-y0)*(s16)q)>>6)+3,AT(3,1,0),0);
    for(i=0;i<leg;i++){u8 j;s16 ax=p[node[i]*2],ay=p[node[i]*2+1],bx=p[node[i+1]*2],by=p[node[i+1]*2+1];for(j=1;j<4;j++){if(i==leg-1&&q<j*16)break;draw_at(fx_frames[1],S_SPR+40,ax+(bx-ax)*j/4,ay+(by-ay)*j/4,AT(3,0,0),0);}}
    if(t>20&&(step()&YES))break;else if(t<=20)step();}
  fade_out();VDP_setEnable(FALSE);}
/* ---- endings: the car drives off under the aurora, or among rising paper lanterns */
static void ending(u8 w){u16 t;u8 last=255,q=0;on_title=0;if(w)picture(endb_tiles,N_ENDB,endb_map,endb_pal);else picture(enda_tiles,N_ENDA,enda_map,enda_pal);paint();for(q=0;q<3;q++)icon(fx_frames[6+q],1444+q*8);icon(fx_frames[9],1468);icon(fx_frames[10],1469);show_on();
  for(t=0;t<540;t++){u16 z=t<300?t:300;s16 y,x;u8 k=4+z/30;u16 f;if(k>13)k=13;f=traf_frames[12*19+car*19+k];if(t<60||(t&3)==0)fade_step(8);
    if(k!=last){last=k;icon(f,(k&1)?1420:1408-HERO_MAX);}
    {s32 r=(s32)36*256*64/((s32)64+z*3);if(w){y=112-(-9)+(s16)((r*46)>>14)*1;x=150-(s16)(((s32)(300-z)*30)/300);y=139+(s16)((84L*64)/(64+z*3));x=161-(s16)((26L*64)/(64+z*3));}else{y=134+(s16)((86L*64)/(64+z*3));x=169+(s16)((10L*64)/(64+z*3));}}
    draw_at(f,(k&1)?1420:1408-HERO_MAX,x,y,AT(3,1,0),0);
    if(w){for(q=0;q<15;q++){s16 yy=200-(s16)((t*(2+(q&3))+q*137)%440)/2;s16 xx=((q*97)%300)+10+(sintab[(t+q*40)&255]>>6);u8 g=(q&3)>2?0:(q&3);if(yy>-10&&(xx<130||xx>190))draw_at(fx_frames[6+g],1444+g*8,xx,yy,AT(3,1,0),0);}}
    else for(q=0;q<24;q++)draw_at(fx_frames[9+(q&1)],1468+(q&1),((q*83+t*(1+(q&1))/2)&511)-100,(q*61+t*(1+(q&3))/2)%224,AT(3,1,0),0);
    if(t==60){pctext(2,w?"THE LAMPS RISE FOR YOU":"ABOVE THE CLOUDS AT LAST",T_SM);}
    if(t>60&&(step()&YES))break;else if(t<=60)step();}
  spr_begin();}
static void wait_yes(void){u16 t=0;hold();for(;;){u16 k=step();if((t&63)==40&&!XGM2_isPlaying())music(MUS_TITLE);if((t&31)==0)pctext(23,(t&32)?"           ":"PRESS START",P_Y);if(++t>30&&(k&YES)){sfx(FX_OK);return;}}}
static void line(u8 y,const char*n,u32 v,u8 w){ptext(9,y,n,P_G);ptext(31-w,y,num(v,w),P_W);}
static void results(void){if(gl==2)score+=score>>2;else if(!gl)score-=score>>2;
  if(finished){music(MUS_FIN);ending(stage==6);clear_a();}else{music(MUS_TITLE);title_pic();show_on();}
  panel(5,3,30,22);pctext(5,finished?(stage==6?"CAUSEWAY CONQUERED":"AURORA PASS CONQUERED"):"OUT OF TIME - TRY AGAIN",P_Y);line(8,"SCORE",score,5);line(10,"DRIVE TIME",total_t/60,3);line(12,"OVERTAKES",overs+close_calls,3);line(14,"CLOSE CALLS",close_calls,3);line(16,"BUMPS",hits,3);line(18,"BEST CHAIN",best_combo,1);ptext(9,20,"LEVEL",P_G);ptext(31-slen(lv_name[gl]),20,lv_name[gl],P_W);
  if(gm==M_DUEL&&finished)pctext(22,rwin?"YOU BEAT MARLOW!":"MARLOW GOT THERE FIRST",P_W);fade_in();wait_yes();}
static void time_results(void){char b[8];u8 nw=total_t<ta[stage];if(nw){ta[stage]=total_t;store();}music(MUS_FIN);title_pic();show_on();panel(5,6,30,19);pctext(8,"TIME ATTACK",P_Y);pctext(11,stages[stage].name,P_W);ttime(b,total_t);ptext(13,14,"TIME",P_G);ptext(20,14,b,P_W);ttime(b,ta[stage]);ptext(13,16,"BEST",P_G);ptext(20,16,b,P_W);if(nw)pctext(19,"NEW BEST TIME!",P_Y);fade_in();wait_yes();}
/* ---- everything outside a race */
void screens(void){u8 again=0;load();
#ifdef MUSICTEST
  title_pic();show_on();{static const u8 o[6]={0,1,2,3,4,5};music(o[MUSICTEST]);}for(;;)step();
#endif
#ifdef AUTOSTAGE
#ifdef AUTOTOUR
  mode=M_TOUR;demo_route=AUTOSTAGE;
#else
  mode=M_TIME;course=AUTOSTAGE;
#endif
  track=AUTOSTAGE&3;for(;;){u8 r=race();if(mode==M_TIME)time_results();else{results();entry();}(void)r;}
#endif
  for(;;){u8 go=0;u16 idle=0,k;title_pic();show_on();music(MUS_TITLE);demo=0;
    if(again){again=0;fade_in();go=menus();}
    while(!go){clear_a();put_logo();put_car();hold();idle=0;
      for(;;){fade_step(8);if((idle&31)==0)pctext(12,(idle&32)?"           ":"PRESS START",T_SM);k=step();
        if(k&YES){sfx(FX_OK);go=menus();break;}
        if(k&BUTTON_A){hi_new=NHI;table_screen(0);break;}
        if(++idle>900){hi_new=NHI;if(!table_screen(420)){demo=1;demo_route=rnd();go=1;}break;}}
      if(!go){music(MUS_TITLE);}}
    fade_out();{u8 r=race();on_title=0;if(demo||r==3||r==4){music(MUS_NONE);continue;}
      if(gm==M_TIME){if(r==1)time_results();again=1;}else{results();entry();fade_out();on_title=0;title_pic();show_on();table_screen(0);}}
    fade_out();}}
