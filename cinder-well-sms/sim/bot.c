/* plays thousands of real runs. usage: bot */
#include "../src/main.c"
int trace;
static unsigned long long dig=1469598103934665603ull;
static void dg(const void*p,int n){const u8*q=p;while(n--){dig^=*q++;dig*=1099511628211ull;}}
static void dgs(const char*s){dg(s,strlen(s)+1);}
u8 rnd(u8 n){rnd_s^=rnd_s<<7;rnd_s^=rnd_s>>9;rnd_s^=rnd_s<<8;return (u8)(((u16)(u8)(rnd_s>>3)*n)>>8);}
static unsigned cutseed=9;
static void maybe_cut(void){if(cut_pct&&run_on&&rand_r(&cutseed)%1000<cut_pct){cuts++;longjmp(power,1);}}
static void impact(void){if(imp_who==2)return;if(imp_who==0){ehp-=imp_val;if(ehp<0)ehp=0;}else{hp-=imp_val;if(hp<0)hp=0;}imp_who=2;}
static long said,longest;static char lbuf[400];
static void say(const char*s){dgs(s);if(strchr(s,'%'))dg(arg_n,2);long n=strlen(s);said++;if(n>longest){longest=n;strncpy(lbuf,s,399);} /* 4 rows of 30 paged by the console */}
static int skillv; /* 0 random buttons, 1 casual, 2 careful */
static int R(int n){return rand()%n;}
static long nrounds;
int bot_door(void){int i,b=R(3);if(replay){printf("door asked during playback\n");exit(6);}if(!skillv)return b;for(i=0;i<3;i++){if(hp<maxhp*.5&&(door[i]==T_CAMP||door[i]==T_FOUNTAIN))return i;}
 if(skillv==2)for(i=0;i<3;i++)if(room_no==5&&door[i]==T_CAMP)return i;return b;}
int bot(int n){
 for(int i=0;i<n;i++)dgs(mitem[i]);
 if(skillv==0)return R(n);
 switch(m_id&63){
 case 1:{nrounds++;if(oil&&!st_dark&&mv[1]==1&&oil>1&&(intent==I_HEAVY||intent==I_REEL))return 1;int fl=5+2*wit+(HAS(R_HEART)?4:0);int f=enemies[en].flare;fl=f==2?fl*3/2:f==0?fl/2:fl;int st=might+1-(st_acid?3:0)-(intent==I_REEL?0:armour);
   if(mv[0]==1)st+=3;if(mv[0]==2)st=st*5/4;int hit=(oil&&!st_dark&&(fl>st||(phase&&armour&&oil>1)))?1:0;if(en==E_WINTER&&oil<2&&(intent==I_ATT||intent==I_SPEC))return 2;if(en==E_WINTER)hit=oil>1;if(st_dark&&oil)oil=oil;int a=enemies[en].atk;
   if(skillv==1){ /* reads the obvious tell, not the tricks; drinks when low */
     if(hp<maxhp*.35&&tonics&&intent!=I_REEL)return 3;if(intent==I_HEAVY&&R(100)<75)return 2;if(R(100)<15)return 2;return R(100)<70?hit:(oil&&!st_dark?R(2):0);}
   if(intent==I_HEAVY)return 2;if(intent==I_REEL||intent==I_REST||intent==I_CHARGE){if(intent==I_CHARGE&&hp<maxhp*.5&&tonics)return 3;return hit;}
   if(intent==I_SPEC)switch(en){case E_KNIGHT:return oil?1:2;case E_WRAITH:case E_WINTER:return oil?1:0;case E_LOST:return 2;case E_EYE:return oil?1:0;case E_MIMIC:return hit;case E_MURK:return 2;default:return 2;}
   if(hp<=a*1.7&&tonics)return 3;if(!oil&&R(3)==0)return 2;if(st_burn)return 2;return hit;}
 case 2:{int i;static const int lo[6]={2,0,3,1,4,5},hi[6]={0,1,3,2,4,5};const int*p=hp<maxhp*.5?lo:hi;if(skillv==1)return R(n);for(i=0;i<6;i++)for(int k=0;k<3;k++)if(menu_data[k]==p[i])return k;return 0;}
 case 21:return R(2);
 case 23:return oil>=2?0:hp>12?1:0;
 case 3:return skillv==2?1:R(2);
 case 4:return gold>=15?1:hp>20?(R(2)?0:2):3;
 case 5:return crown&&R(2)?3:hp<maxhp*.6?0:1;
 case 6:{int sold=m_id>>6;if(gold>=menu_data[2]&&!sold)return 2;if(gold>=menu_data[1])return 1;if(gold>=menu_data[0])return 0;return n-1;}
 case 7:return hp<maxhp*.65?0:R(2)?1:2;
 case 8:return gold>=10?1:hp>12?(R(2)*2):2;
 case 9:return wit>=4?1:2;
 case 10:return R(3);
 case 11:return hp>14?1:0;
 case 12:return R(100)<45?3:!borrowed&&R(100)<25?2:gold>=10?0:3;
 case 13:return might<wit?0:hp>25?1:3;
 case 14:return gold>=45?0:1;
 case 17:{for(int i=0;i<3;i++)if(!(relics&(1u<<menu_data[i])))return i;return 3;}
 case 18:return hp<maxhp*.6?1:0;
 case 19:return R(2);
 case 20:return 1;
 }
 return R(n);}
static u8 pick_(void){if(rp_skip()){printf("door reached with choices still to replay\n");exit(6);}int i=bot_door();if(crack&&skillv&&!(been&(2<<zone))){been|=2<<zone;return crack;}return door[i];}
static void mig(int v){int n=old_size[v-1];memset(&sv,0,sizeof sv);u8*p=(u8*)&sv;p[0]='C';p[1]='W';p[2]=v;p[3]=3;p[6]=2;sv.cinders=321;sv.depth=2;sv.wins=2;sv.runs=17;if(v>1){sv.unlocks=3;sv.endings=2;sv.hero=1;}if(v>2){sv.vows=5;sv.story=4;sv.beat[10]=2;sv.best[2].score=777;}if(v>3){sv.guided=1;sv.rushes=0;}p[n]=sum_of(p,n);
 fix_save();printf("%s save: %s\n",v==1?"1.0":v==2?"1.1":v==3?"2.0":"2.1",sv.magic[2]==5&&sv.cinders==321&&sv.runs==17&&sv.upg[3]==2&&sv.unlocks==3&&sv.endings==(v>1?2:1)&&sv.vows==(v>2?5:0)&&sv.best[2].score==(v>2?777:0)&&sv.guided&&!sv.rushes?"carried over":"LOST");
 p[4]^=1;fix_save();printf(" then damaged: %s\n",sv.runs==0&&sv.cinders==0?"reset cleanly":"ACCEPTED");}
static void migrate(void){mig(1);mig(2);mig(3);mig(4);unsigned n=2;for(int i=0;i<N_FIELDS;i++)n+=run_fields[i].n;printf("run save uses %u of %d bytes; sizeof(save_t) %zu\n",n,RUN_MAX,sizeof(save_t));if(n>RUN_MAX)exit(4);}
/* the same run with and without power cuts must end identically */
static void fresh(int s){memset(&sv,0,sizeof sv);sv.upg[0]=4;sv.upg[1]=2;sv.upg[2]=2;sv.hero=s%3;sv.guided=1;vows=0;seeded=0;rush=s%7==0;guide=s%11==0;skillv=1+s%2;}
static void powercuts(void){int bad=0,N=6000;long total=0;for(int s=0;s<N;s++){unsigned long res[2];for(int q=0;q<2;q++){fresh(s);rnd_s=s*31+7;srand(s+1);cut_pct=q?60:0;volatile int again=0;
   if(setjmp(power)){total++;memset(&hp,0x55,2);memset(&ehp,0x55,2);for(int i=0;i<N_FIELDS;i++)memset(run_fields[i].p,0xAA,run_fields[i].n);replay=0;again=1;if(!load_run()){printf("no run to resume\n");exit(7);}}
   int r=one_run(again);res[q]=r+hp*7ul+maxhp*1009ul+gold*100003ul+score*1000003ul+kills*13ul+relics*999983ul+rnd_s*7919ul;}
   if(res[0]!=res[1]){if(!bad)printf("run %d differs\n",s);bad++;}}cut_pct=0;printf("%d runs, %ld power cuts, %d ended differently\n",N,total,bad);}
static struct{const char*n;int s,u,h,d,v;}CASE[]={{"random  fresh",0,0,0,0,0},{"random  max",0,3,0,0,0},{"casual  fresh",1,0,0,0,0},{"casual  fresh sexton",1,0,1,0,0},{"casual  fresh chandler",1,0,2,0,0},{"casual  some",1,1,0,0,0},{"casual  mid",1,2,0,0,0},{"casual  max",1,3,0,0,0},
 {"careful fresh",2,0,0,0,0},{"careful some",2,1,0,0,0},{"careful mid",2,2,0,0,0},{"careful max",2,3,0,0,0},{"careful max depth2",2,3,0,2,0},{"careful max depth4",2,3,0,4,0},
 {"careful max dry",2,3,0,0,1},{"careful max half lamp",2,3,0,0,2},{"careful max glass",2,3,0,0,4},{"careful max winter",2,3,0,0,16},{"careful max empty",2,3,0,0,32},{"careful max all vows",2,3,0,0,63},{"casual  mid   RUSH",1,2,0,-1,0},{"careful max   RUSH",2,3,0,-1,0},{"casual  first, guided",1,0,0,-2,0}};
int main(void){migrate();powercuts();rush=guide=0;static const u8 up[4][5]={{0},{2,1,1,1,0},{4,2,2,2,0},{6,4,4,3,1}};int N=4000;srand(5);long ends[5]={0},tot=0;
 printf("%-24s %6s %6s %6s %7s %7s %7s %8s\n","","boss1","boss2","win","below?","thaw","cinders","score");
 for(int k=0;k<sizeof CASE/sizeof*CASE;k++){long w=0,z1=0,z2=0,op=0,th=0;double cin=0,sc=0;for(int i=0;i<N;i++){memset(&sv,0,sizeof sv);memcpy(sv.upg,up[CASE[k].u],5);sv.hero=CASE[k].h;sv.depth=CASE[k].d>0?CASE[k].d:0;rush=CASE[k].d==-1;guide=CASE[k].d==-2;rnd_s=rand()|1;vows=CASE[k].v;skillv=CASE[k].s;nrounds=0;
    int r=one_run(0);tot++;{u16 v[]={r,hp,maxhp,gold,relics,score,luck,rnd_s,kills,zone,room_no};dg(v,sizeof v);}w+=r>0;th+=r==2;op+=went_below;z1+=zone>=1;z2+=zone>=2;cin+=sv.cinders;sc+=score;if(r)for(int e=0;e<5;e++)ends[e]+=sv.endings>>e&1;
    if(maxhp<8||maxhp>300||gold>1100||wit<-3||oil>60){printf("odd state maxhp %d gold %u wit %d oil %d\n",maxhp,gold,wit,oil);return 3;}}
   printf("%-24s %5.1f%% %5.1f%% %5.1f%% %6.1f%% %6.1f%% %7.0f %8.0f\n",CASE[k].n,100.*z1/N,100.*z2/N,100.*w/N,100.*op/N,100.*th/N,cin/N,sc/N);}
 /* a marked well must be identical twice */
 int same=1;for(int t=0;t<50;t++){u8 a[2][18];for(int q=0;q<2;q++){srand(t*7+q);seeded=1;guide=0;for(int i=0;i<5;i++)seed[i]='A'+(t*(i+3)+i)%26;zone=t%3;been=0;journal=0;last_type=255;for(room_no=1;room_no<=5;room_no++){u16 h=0x1D2B;for(int r=0;r<5;r++)h=h*31+seed[r];rnd_s=h^((u16)(zone*8+room_no)*0x9E37u);make_doors();memcpy(a[q]+(room_no-1)*3,door,3);}}same&=!memcmp(a[0],a[1],15);}
 printf("digest %016llx\n",dig);printf("%ld runs; endings %ld %ld %ld %ld %ld; same seed, same doors: %s; longest text %ld\n",tot,ends[0],ends[1],ends[2],ends[3],ends[4],same?"yes":"NO",longest);}
