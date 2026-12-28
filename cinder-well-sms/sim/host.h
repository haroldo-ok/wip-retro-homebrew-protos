/* PC stand-ins for the console layer: src/main.c compiled with -DHOST plays itself through bot() */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char u8; typedef unsigned short u16; typedef signed char s8; typedef short s16;
#define T(x) x
#define NONE 0xFFFFu
extern int bot(int n); extern int bot_door(void); extern int trace;
static u8 v_clock;
#define float_num(a,b) ((void)0)
#define sfx(n) ((void)(n))
#define music(m) ((void)0)
#define jingle(m) ((void)0)
#define idle() ((void)0)
#define hud() ((void)0)
#define wait(n) ((void)0)
#define clear_rows(a,b) ((void)0)
#define save() ((void)0)
#ifdef PLAY                             /* sim/play.c: the game in a terminal */
static void p_line(const char *s),p_show(int set),p_ok(void),p_walk(void),p_descend(void);
#define show(s) p_show(s)
#define ok() p_ok()
#define ok_still() p_ok()
#define put_t(x,y,s) p_line(s)
#define status() p_status()
static void p_status(void);
#define para(y,s,r) p_line(s)
#define enter_fight(s) (game_state=4,p_show(s))
#define back_to_fight(s) ((void)0)
#define tonic_scene() p_line("(You drink the tonic.)")
#define one_shot(a,b) p_show(a)
#define walk() p_walk()
#define descend() p_descend()
#else
#define show(s) ((void)0)
#define ok() ((void)0)
#define ok_still() ((void)0)
#define put_t(x,y,s) ((void)(s))
#define status() ((void)0)
#define para(y,s,r) ((void)(s))
#define enter_fight(s) (game_state=4)
#define back_to_fight(s) ((void)0)
#define tonic_scene() ((void)0)
#define one_shot(a,b) ((void)0)
#define walk() rp_skip()
#define descend() rp_skip()
#endif
static u8 hud_on;static u8 hud_dirty;
#include <setjmp.h>
static u8 sram[1024];static jmp_buf power;static int cut_pct,cuts;
/* pull the plug, sometimes, right after a save or a logged choice */
static void maybe_cut(void);
static void sr_write(u16 at,const void*p,u8 n){memcpy(sram+at,p,n);}
static void sr_read(u16 at,void*p,u8 n){memcpy(p,sram+at,n);}
#define replay_show() (replay=0)
#define scene(a,b) ((void)0)
#define leap() ((void)0)
#define leap_back() ((void)0)
#define retint() ((void)0)
u8 rp_skip(void);
#define pick_door() pick_()
static u8 pick_(void);
#define act(c) impact()
static void impact(void);
static void say(const char *s);
u8 rp_menu(u8*out);void rp_log(u8 v);
static u8 menu(u8 n){u8 q;if(rp_menu(&q)){if(q>=n){printf("replay out of step %d/%d\n",q,n);exit(5);}return q;}int r=bot(n);if(r<0||r>=n){printf("bad choice %d/%d\n",r,n);exit(2);}rp_log(r);maybe_cut();return r;}
static u8 fetch(char *d,const char *s,u8 max){u8 n=0;while(*s&&n<max){*d++=*s++;++n;}*d=0;return n;}
static char *num(char *d,u16 v){return d+sprintf(d,"%u",v);}
