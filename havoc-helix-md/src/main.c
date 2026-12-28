/* HAVOC HELIX for the Mega Drive / Genesis - front end */
#include "game.h"
static const char*const car_nm[3]={"MANTIS","ANVIL","COMET"}; static const char*const trk_nm[6]={"RUST CANYON","NEON DOCKS","GLACIER WORKS","CANYON DUSK","DOCKS DAWN","GLACIER NIGHT"};
static const char*const rv_nm[6]={"EMBER","WASP","TUSK","VEX","GLINT","YOU"}; static const u8 ptab[6]={10,6,4,3,2,1};
static const char*const lv_nm[3]={"EASY  ","NORMAL","HARD  "}; static const u8 bars[3][3]={{6,4,4},{3,3,6},{5,6,2}};
static const char*const up_nm[3]={"GRIP  ","POWER ","ARMOUR"}; static const u8 up_cost[3]={4,6,9}; static u8 order[NR+1];
void race_assets(void);
/* menus float over a live fly-through of a circuit */
static u16 bp,kp;
static void scene(u16 t,u16 p,u16 dim){fade_out();video_dim(dim);trk=t;video_scene(t);sky_load();bp=p;kp=0xFFFF;}
static void begin(void){pic_begin();}
static void end(u16 adv){win_flush();sky_sprites(side_at(bp));pic_show(bp,2);bp+=adv;if(bp>=v_len)bp-=v_len;}
static u16 pressed(void){u16 k=readkeys(),e=k&~kp;kp=k;rand8();return e;}
static void put2(char*d,u16 v){d[0]=v>=10?'0'+v/10:' ';d[1]='0'+v%10;}
static void show_now(void){pic_flush();fade_in();readkeys();kp=0xFFFF;}
static u8 title(void){
  u16 f=0,idle=0;static u8 t;
  scene(t,30,0);t=(t+1)%6;load(g_logo,T_CARS,240);win_menu();wputs(9,2,"ORIGINAL STUNT RACING");wputs(5,4,"SIX CIRCUITS  LOOPS AND HELIXES");tline(6,"PRESS START",0);music(0);
  for(;;){
    s16 y=f<24?-72+f*4:24;s16 x=f<24?(24-f)*8:0;
    begin();if(f>=24&&(f&31)<22)tcenter(6,140);
    bspr(68-x,y<8?y:20,20,6,TILE_ATTR_FULL(PAL2,1,0,0,T_CARS),0);bspr(92+x,y<8?y+48:66,20,6,TILE_ATTR_FULL(PAL3,1,0,0,T_CARS+120),0);
    end(1);if(f==1)show_now();f++;
    if(pressed()&(KA|KS)){SFX(ok,SOUND_PCM_CH2);return 0;}if(++idle==720)return 1;}
}
static u8 mode_select(void){
  static const char*const nm[4]={"SINGLE RACE","HAVOC CUP","TIME TRIAL","RECORDS"};static const char*const ds[4]={"  THREE LAPS  FIVE RIVALS   ","  SIX RACES AND A WORKSHOP  ","   BEAT YOUR OWN GHOST      ","    BEST LAPS AND RACES     "};
  u16 i,ch=1,f=0,k;scene(trk,60,1);win_menu();wputs(4,4,"UP/DOWN CHOOSE  A OK  B BACK");tline(6,"CHOOSE A MODE",0);
  for(;;){if(ch){for(i=0;i<4;i++)if(ch==1||i==mode||i==(ch-2))tline(i,nm[i],i==mode);wputs(6,2,ds[mode]);ch=0;}
    begin();tcenter(6,22);for(i=0;i<4;i++)tcenter(i,56+i*24);end(1);if(f++==1)show_now();
    k=pressed();if(k&KU){ch=2+mode;mode=(mode-1)&3;SFX(tick,SOUND_PCM_CH2);}if(k&KD){ch=2+mode;mode=(mode+1)&3;SFX(tick,SOUND_PCM_CH2);}
    if(k&KA){SFX(ok,SOUND_PCM_CH2);return 1;}if(k&KB){SFX(back,SOUND_PCM_CH2);return 0;}}
}
static void pad(char*b,const char*s,u16 n){while(*s&&n){*b++=*s++;n--;}while(n--)*b++=' ';*b=0;}
static void records(void){
  static const char*const sn[6]={"CANYON","DOCKS","GLACIER","DUSK","DAWN","NIGHT"};
  u16 i,f=0;char b[30];scene(trk,200,1);win_menu();wputs(6,2,"SAVED ON THE CARTRIDGE");wputs(14,4,"PRESS A OR B");tline(6,"LAP     RACE",1);
  for(i=0;i<6;i++){pad(b,sn[i],9);strcat(b,ftime(recs[i].lap));strcat(b," ");strcat(b,ftime(recs[i].race));tline(i,b,0);}
  for(;;){begin();tshow(6,144,10);for(i=0;i<6;i++){tshow(i,64,32+i*23);}end(1);if(f++==1)show_now();if(pressed()&(KA|KB))break;}SFX(back,SOUND_PCM_CH2);}
static void workshop(void){
  u16 s=0,ch=1,i,k,f=0;char b[30];scene(trk,20,1);win_menu();wputs(5,2,"SPEND YOUR CUP WINNINGS");wputs(3,4,"UP/DOWN CHOOSE  A BUY  B NEXT RACE");tline(6,"WORKSHOP",0);
  for(;;){
    if(ch){ch=0;strcpy(b,"WINNINGS   ");put2(b+9,cash);tline(4,b,1);
      for(i=0;i<3;i++){strcpy(b,up_nm[i]);strcat(b," ");for(k=0;k<3;k++)strcat(b,k<up[i]?"+":"-");if(up[i]<3){strcat(b,"  COST   ");put2(b+17,up_cost[up[i]]);}else strcat(b,"  FULL   ");tline(i,b,i==s);}tline(3,"NEXT RACE",s==3);}
    begin();tcenter(6,14);tcenter(4,36);for(i=0;i<3;i++)tshow(i,84,64+i*22);tshow(3,84,130);end(1);if(f++==1)show_now();
    k=pressed();if(k&KU){s=(s-1)&3;ch=1;SFX(tick,SOUND_PCM_CH2);}if(k&KD){s=(s+1)&3;ch=1;SFX(tick,SOUND_PCM_CH2);}
    if((k&KB)||((k&KA)&&s==3)){SFX(ok,SOUND_PCM_CH2);return;}
    if(k&KA){if(up[s]<3&&cash>=up_cost[up[s]]){cash-=up_cost[up[s]];up[s]++;ch=1;SFX(buy,SOUND_PCM_CH2);}else SFX(no,SOUND_PCM_CH2);}}
}
static void statbar(u16 x,u16 y,const char*s,u16 v){u16 i;wputs(x,y,s);for(i=0;i<6;i++)wmap[y][x+6+i]=TILE_ATTR_FULL(PAL2,1,0,0,T_BARS+(i<v?26:18));wdirty(y);}
#define T_TURN T_CNT
static u8 car_select(void){
  u16 a=2,part=0,buf=0,ch=1,k,f=0,shown=0,fl=0;static const u8 plp[3]=PL_PAL;
  scene(trk,2,1);win_menu();if(mode!=2)wputs(22,4,"LEVEL");wputs(3,5,"A OK  B BACK");tline(6,"CHOOSE A CAR",1);
  /* the sky objects sit where the big model goes, so this screen leaves them out */
  for(;;){
    if(ch){ch=0;part=0;wputs(3,1,"<        >");wputs(5,1,car_nm[carsel]);statbar(20,1,"GRIP ",bars[carsel][0]);statbar(20,2,"PUNCH",bars[carsel][1]);statbar(20,3,"HULL ",bars[carsel][2]);if(mode!=2)wputs(29,4,lv_nm[level]);}
    begin();
    if(part<3){u16 q=a>12?24-a:a;job(g_turn+(u32)(carsel*13+q)*198*32+(u32)part*66*32,(T_TURN+(buf?0:198)+part*66)*32,66*16);
      if(++part==3){buf^=1;shown=1;fl=a>12;}}
    else if(++part==5){part=0;a=a==23?0:a+1;}
    tcenter(6,14);
    if(shown)bspr(88,60,18,11,TILE_ATTR_FULL(plp[carsel],1,0,0,T_TURN+(buf?0:198)+0),fl);
    win_flush();pic_show(bp,2);if(f++==4)show_now();
    k=pressed();
    if(k&KL){carsel=carsel?carsel-1:2;ch=1;}if(k&KR){carsel=carsel==2?0:carsel+1;ch=1;}if(ch){shown=0;SFX(tick,SOUND_PCM_CH2);}
    if(mode!=2){if((k&KU)&&level<2){level++;SFX(tick,SOUND_PCM_CH2);wputs(29,4,lv_nm[level]);}if((k&KD)&&level){level--;SFX(tick,SOUND_PCM_CH2);wputs(29,4,lv_nm[level]);}}
    if(k&KA){SFX(ok,SOUND_PCM_CH2);return 1;}if(k&KB){SFX(back,SOUND_PCM_CH2);return 0;}}
}
static u8 trk_select(void){
  static u8 s=0;u16 ch=1,k,f=0;
  for(;;){
    if(ch){ch=0;f=0;scene(s,10,0);load(g_minimap+(u32)v_tb*960,T_MMAP,30);win_menu();{u16 r,c;for(r=0;r<6;r++)for(c=0;c<5;c++)wmap[r][c]=v_mir?TILE_ATTR_FULL(PAL2,1,0,1,T_MMAP+r*5+4-c):TILE_ATTR_FULL(PAL2,1,0,0,T_MMAP+r*5+c);}
      wputs(7,2,"BEST LAP ");wputs(16,2,ftime(recs[s].lap));wputs(7,3,"BEST RACE");wputs(17,3,ftime(recs[s].race));wputs(7,4,"LEFT/RIGHT  A START  B BACK");tline(6,"CHOOSE A CIRCUIT",0);tline(0,trk_nm[s],1);}
    begin();tcenter(6,10);tcenter(0,150);end(1);if(f++==1)show_now();
    k=pressed();if(k&KL){s=s?s-1:5;ch=1;}if(k&KR){s=s==5?0:s+1;ch=1;}if(ch)SFX(tick,SOUND_PCM_CH2);
    if(k&KA){trk=s;SFX(ok,SOUND_PCM_CH2);return 1;}if(k&KB){SFX(back,SOUND_PCM_CH2);return 0;}}
}
static void results(u8 final){
  u16 i,j,f=0;u8 t;char b[30];
  if(!final){for(i=0;i<NR;i++)order[i]=i;for(i=0;i<NR;i++)for(j=i+1;j<NR;j++)if(rpos[order[j]]>rpos[order[i]]){t=order[i];order[i]=order[j];order[j]=t;}
    for(i=NR;i>=frank;i--)order[i]=order[i-1];order[frank-1]=NR;for(i=0;i<6;i++)pts[order[i]]+=ptab[i];if(cup)cash+=ptab[frank-1];}
  else{for(i=0;i<6;i++)order[i]=i;for(i=0;i<6;i++)for(j=i+1;j<6;j++)if(pts[order[j]]>pts[order[i]]||(pts[order[j]]==pts[order[i]]&&order[j]==NR)){t=order[i];order[i]=order[j];order[j]=t;}}
  scene(trk,100,1);win_menu();wputs(14,4,"PRESS A");if(final)wputs(9,2,order[0]==NR?"YOU ARE CUP CHAMPION!":" THE CUP GOT AWAY...");else if(newrec)wputs(12,2,"NEW RACE RECORD!");
  tline(6,final?"HAVOC CUP TABLE":trk_nm[trk],0);
  for(i=0;i<6;i++){t=order[i];b[0]='1'+i;b[1]=b[2]=' ';pad(b+3,rv_nm[t],8);put2(b+11,(final||cup)?pts[t]:ptab[i]);strcpy(b+13," PTS");tline(i,b,t==NR);}
  for(;;){begin();tcenter(6,8);for(i=0;i<6;i++)tshow(i,92,34+i*22);end(1);if(f++==1)show_now();if(f>20){if(pressed()&KA)break;}else pressed();}
  SFX(ok,SOUND_PCM_CH2);
}
int main(bool hard){
  u16 i;(void)hard;video_init();memset(pal,0,sizeof pal);memcpy(pal+32,g_sprpal,64);PAL_setColors(0,palette_black,64,CPU);VDP_setEnable(TRUE);JOY_init();
  XGM2_loadDriver(TRUE);load(g_font8,T_FONT,64);race_assets();recs_read();
  for(;;){
    game_state=0;demo=0;mode=0;
#ifdef AUTOTEST
    ttauto=1;
#endif
   cup=0;up[0]=up[1]=up[2]=0;
    if(title()){demo=1;demot=1100;carsel=(u8)rnd%3;trk=(u8)(rnd>>4)%6;game_state=3;race_assets();race();demo=0;continue;}
    while(game_state=5,mode_select()){
      if(mode==3){game_state=6;records();continue;}
      while(game_state=1,car_select()){
        for(i=0;i<6;i++)pts[i]=0;up[0]=up[1]=up[2]=cash=0;cup_round=0;cup=mode==1;if(cup)trk=0;
        if(!cup){game_state=2;if(!trk_select())continue;}
        for(;;){
          game_state=3;race();if(!finished||mode==2)break;
          game_state=4;results(0);if(!cup)break;
          if(++cup_round==6){music(0);results(1);break;}
          music(0);game_state=7;workshop();trk=cup_round;}
        music(0);cup=0;up[0]=up[1]=up[2]=0;if(mode==1&&cup_round==6)break;
      }
    }
  }
}
