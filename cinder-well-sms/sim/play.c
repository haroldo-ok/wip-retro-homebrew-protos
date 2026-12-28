/* the real game rules in a terminal: make play [ROOM=altar] [SEED=7] */
#define PLAY
#include "../src/main.c"
#include <time.h>
int trace;static int force=-1;
static const char *const rid[]={ROOM_IDS};
static void out(const char*s){              /* the console's 30-letter lines, with its icons spelled out */
 char b[600],*d=b;int an=0;
 for(;*s;s++){if(*s=='%')d+=sprintf(d,"%u",arg_n[an++]);else if(*s=='~')d+=sprintf(d,"%s",arg_s);else if(*s=='@')d+=sprintf(d,"(cinders)");else if(*s=='&')d+=sprintf(d," oil");else *d++=*s;}
 *d=0;int x=0;printf("   ");for(char*p=b;*p;){if(*p=='\n'){printf("\n   ");x=0;p++;continue;}int n=strcspn(p," \n");if(x+n>60){printf("\n   ");x=0;}printf("%.*s",n,p);x+=n;p+=n;if(*p==' '){putchar(' ');x++;p++;}}
 printf("\n");}
static char in[80];
static int ask(void){fflush(stdout);if(!fgets(in,80,stdin)){printf("\n");exit(0);}if(in[0]=='q'){printf("You climb back out.\n");exit(0);}return atoi(in);}
static void p_line(const char*s){if(s&&*s)out(s);}
static const char*const pics[]={SET_NAMES};
static void p_show(int s){printf("\n--- [picture: %s]\n",pics[s]);}
static void p_ok(void){}
static void p_status(void){printf("   on you:");if(st_poison)printf(" poison %d",st_poison);if(st_burn)printf(" burning %d",st_burn);if(st_acid)printf(" acid");if(st_dark)printf(" snuffed");if(st_frost)printf(" frozen");printf("\n");}
static void p_descend(void){if(rp_skip())return;printf("\n==================================================\n");out(zone_txt[zone]);}
static void p_walk(void){if(rp_skip())return;printf("\n");out(walk_txt[zone][rnd(walk_n[zone])]);}
static void say(const char*s){printf("\n");out(s);}
static void impact(void){if(imp_who==2)return;if(imp_who==0){ehp-=imp_val;if(ehp<0)ehp=0;printf("   >> %s loses %d\n",enemies[en].name,imp_val);}else{hp-=imp_val;if(hp<0)hp=0;if(imp_val)printf("   >> you lose %d\n",imp_val);else printf("   >> blocked\n");}imp_who=2;}
u8 rnd(u8 n){rnd_s^=rnd_s<<7;rnd_s^=rnd_s>>9;rnd_s^=rnd_s<<8;return (u8)(((u16)(u8)(rnd_s>>3)*n)>>8);}
static void maybe_cut(void){}
static void bars(void){printf("\n   [life %d/%d  oil %d/%d  gold %u  tonics %d  might %d  wit %d  luck %d%s]\n",hp,maxhp,oil,maxoil,gold,tonics,might,wit,luck,ally==1?"  +wisp":ally==2?"  +Tam":"");if(fight_on)printf("   [%s%s %d/%d%s]\n",trait_name[trait],enemies[en].name,ehp,emax,armour?", armoured":"");}
int bot(int n){bars();for(int i=0;i<n;i++)printf("    %d) %s\n",i+1,mitem[i]);for(;;){printf(" > ");int r=ask();if(r>0&&r<=n)return r-1;printf("   type a number from 1 to %d (q quits)\n",n);}}
int bot_door(void){return 0;}
static u8 pick_(void){static const char*const nm[3]={"Left","Middle","Right"};
 rp_skip();bars();printf("\n--- Level %d, door %d of %d\n",zone+1,room_no,LAST_ROOM);
 for(int i=0;i<3;i++){printf("    %d) %-7s %s\n",i+1,nm[i],hints[door[i]][hintv[i]]);if(journal>zone)printf("               %s\n",room_name[door[i]]);}
 if(crack)printf("    4) A draught. This wall is hollow\n");if(robbed)printf("   Something is following you.\n");
 for(;;){printf(" > ");int r=ask();if(r==4&&crack){been|=2<<zone;return crack;}if(r>0&&r<4)return force>=0?force:door[r-1];printf("   type 1, 2 or 3 (q quits)\n");}}
int main(int c,char**v){unsigned s=time(0);
 if(c>1&&strcmp(v[1],"-")){for(int i=0;i<T_ALL;i++)if(!strcmp(v[1],rid[i]))force=i;if(force<0){printf("There is no room \"%s\". There are:",v[1]);for(int i=0;i<T_ALL;i++)printf(" %s",rid[i]);printf("\n");return 1;}printf("Every door leads to: %s\n",v[1]);}
 if(c>2)s=atoi(v[2]);
 memset(&sv,0,sizeof sv);sv.guided=1;sv.runs=9;rnd_s=s*40503u+1;if(!rnd_s)rnd_s=1;
 printf("CINDERWELL in a terminal. Type a number and Enter; q quits.\n\n");for(int i=0;i<3;i++)printf("    %d) %s  life %d, might %d, wit %d, oil %d\n",i+1,hname[i],heroes[i].hp,heroes[i].might,heroes[i].wit,heroes[i].oil);
 for(;;){printf(" > ");int r=ask();if(r>0&&r<4){sv.hero=r-1;break;}}
 int w=one_run(0);printf("\n%s  (score %u)\n",w==2?"You ended the winter.":w?"You lit the flame.":"The well keeps you.",score);return 0;}
