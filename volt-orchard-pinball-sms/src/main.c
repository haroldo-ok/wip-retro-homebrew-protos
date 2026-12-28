/* VOLT ORCHARD - original pinball for the Sega Master System.
 *
 * To change numbers, texts, layouts, art or music you do not need this folder: see MODDING.md.
 *   game.h     types and variables      sound.c    music and effects
 *   screen.c   panel, lamps, sprites    physics.c  ball and flippers
 *   rules.c    scoring, goals, modes    scores.c   best-five lists
 *   main.c     title, players, main loop
 */
#include <string.h>
#include "SMSlib.h"
#include "PSGlib.h"
#include "tables.h"
#include "snd.h"
#include "game.h"
#define TPAL(n) ((const u8*)(TITLE_META+(n)))
#include "sound.c"
#include "screen.c"
#include "physics.c"
static void ev(u16 e);
#include "rules.c"
#include "scores.c"

volatile u8 vbl;
#ifdef TIMING                                      /* make EXTRA=-DTIMING: screen line reached after each stage */
u8 tm[5];
#define MARK(n) tm[n]=SMS_getVCount()
#else
#define MARK(n)
#endif
static void on_vbl(void){ vbl++; }
static void tick(void){
    if(state==ST_PLAY||state==ST_BONUS) lag+=vbl;           /* frames the game was late for */
    SMS_waitForVBlank(); vbl=0;
}
static void set_table(u8 t){
    u8 i; tbl=t; T=&tables[t]; b_tiles=bk_tiles[t]; b_title=bk_title[t]; b_data=bk_data[t];
    for(i=0;i<21;i++){ bo[i]=bk_obj[t][i]; ba[i]=bk_ang[t][i]; co[i]=col_obj[t][i]; ca[i]=col_ang[t][i]; }
    for(i=0;i<56;i++){                               /* sensors are sorted from top to bottom */
        const zone_t *q=T->zones; u16 a=(u16)i<<3; u8 k=0;
        zrow[i]=255;
        for(;q->y0<a+8;q++,k++) if(q->y1>=a){ zrow[i]=k; break; }
    }
    DATA(); up_on=upper[0]; up_right=upper[1]; up_x=up_right?upper[2]+11:upper[2]-11; up_y0=upper[3]-24; up_col=upper[4]; up_row=up_on?upper[5]:200;
}
/* ---- title screen ---- */
static void menu(void){
    u8 d[8]; const hs_t *h=&hs[tbl*3+diff][0]; u8 i;
    put(2,21,"< TABLE",0); SMS_setTileatXY(10,21,(tbl+2)|ALT); put(12,21,">",0);
    put(16,21,"UP DOWN",0); put(24,21,diff_name[diff],ALT);
    put(2,23,"BEST",0); SMS_setNextTileatXY(7,23); for(i=0;i<3;i++) SMS_setTile(gl(h->who[i])|ALT); unpack(h,d); small_score(11,23,d,ALT);
}
static void title(void){
    SMS_displayOff(); no_sprites();
    SMS_VDPturnOffFeature(VDPFEATURE_LOCKVSCROLL); SMS_setBGScrollY(0); SMS_setBGScrollX(0);
    SMS_mapROMBank(b_title);
    SMS_loadTiles((u8*)title_gfx,0,*(const u16*)(TITLE_META+48)); SMS_loadTileMap(0,0,(u8*)title_map,1536);
    SMS_loadBGPalette(TPAL(0)); SMS_loadSpritePalette(TPAL(16)); SMS_setBackdropColor(0);
    menu();
    state=ST_TITLE; idle=0; demo=0; frame=0; if(mus_now!=MUS_TITLE) music(MUS_TITLE);
    SMS_displayOn();
}
/* ---- starting a game and changing players ---- */
static void clear_player(void){ u8 i; for(i=0;i<8;i++) score[i]=0; goal=goal_n=0; kick=0; extra=0; ball_no=1; next_mode=T->first_multi; luck_n=0; }
static void start_game(u8 n){
    u16 i; u8 r;
    SMS_displayOff(); no_sprites();
    SMS_VDPturnOnFeature(VDPFEATURE_LOCKVSCROLL);
    DATA(); { u16 k=n_slot[0]; for(i=0;i<k;i++){ DATA(); load_tile(tile_init[i],i,0); } }
    SMS_mapROMBank(b_tiles+1); SMS_loadTiles((u8*)0x8000+16384-1536,SPR_BASE,1536);
    DATA();
    for(i=0;i<56*24;i++) map[i]=table_map[i];
    for(r=0;r<N_OBJ;r++) obj_on[r]=obj_dirty[r]=obj_t[r]=0;
    dirty_n=0; timed_n=0;
    for(r=0;r<28;r++){ SMS_setNextTileatXY(24,r); for(i=0;i<8;i++) SMS_setTile(0); }
    cam=256; top_row=32; scroll_vram();
    for(r=32;r<56;r++) SMS_loadTileMap(0,r-28,map+(u16)r*24,48);
    fl_draw=fr_draw=fu_draw=0xff; fl_pos=fr_pos=0; draw_flips(); DATA();
    put(24,1,T->name1,ALT); put(24,2,T->name2,ALT); put(24,4,"SCORE",ALT);
    for(r=3;r<24;r++) if(r==3||r==13||r==17){ SMS_setNextTileatXY(24,r); for(i=0;i<8;i++) SMS_setTile(t_hr[0]); }
    normal_pal(); SMS_setBackdropColor(1);
    players=n; clear_player(); pl[0]=me; pl[1]=me; cur=0;
    hud_score=1; mb=0; goals_done=finale=0; grav=set_grav[diff]; balls=set_balls[diff];
    storm=0; storm_sec=0; spin_v=0; shake=0; spk_t=0; rng|=1; frame=0; idle=0;
    next_ball();
    if(demo) say("DEMO","PRESS A","BUTTON"); else if(n==2) say("PLAYER 1","HOLD","DOWN"); else say("HOLD","DOWN TO","LAUNCH");
    state=ST_PLAY;
    mus_now=255; if(QUIET) music(255); else mode_music();
    SMS_displayOn(); SMS_waitForVBlank(); vbl=0; lag=0;
}
/* a ball is over and its bonus is paid: who plays next? */
static void ball_over(void){
    u8 o=cur^1;
    if(extra){ extra--; next_ball(); say("EXTRA","BALL","SHOOT!"); state=ST_PLAY; return; }
    ball_no++; pl[cur]=me;
    if(players==2&&pl[o].ball<=balls){ cur=o; me=pl[o]; }
    if(ball_no>balls){
        state=ST_OVER; timer=250; cur=0;
        if(demo) return;
        music(MUS_GAMEOVER);
        if(players==2){
            u8 i; for(i=0;i<7&&pl[0].pts[i]==pl[1].pts[i];i++);
            say(pl[0].pts[i]>pl[1].pts[i]?"PLAYER 1":pl[0].pts[i]<pl[1].pts[i]?"PLAYER 2":"A DRAW!",pl[0].pts[i]==pl[1].pts[i]?"":"WINS!","GAMEOVER");
        } else say("GAME","OVER","");
        return;
    }
    hud_score=1; next_ball(); state=ST_PLAY;
    if(players==2) say(cur?"PLAYER 2":"PLAYER 1","YOUR","TURN"); else say("BALL","READY","");
}
/* after a game: initials for each player who made the list, then the list, then the title */
static void after_game(void){
    while(cur<players){
        name_rank=rank_of(tbl*3+diff,pl[cur].pts);
        if(name_rank<RANKS){ name_start(); return; }
        cur++;
    }
    state=ST_SCORES; idle=0; score_page();
}
static void read_pads(void){
    keys=SMS_getKeysStatus(); pressed=SMS_getKeysPressed();
    if(players==2&&cur){ keys|=(keys>>6)&0x3f; pressed|=(pressed>>6)&0x3f; }   /* player 2 may use either pad */
}
static void pause(void){
    SMS_resetPauseRequest();
    if(demo) return;
    PSGStop(); PSGSFXStop(); put8(18,"PAUSED",ALT); put8(20,"",0); put8(22,"",0);
    while(!SMS_queryPauseRequested()) SMS_waitForVBlank();
    SMS_resetPauseRequest(); PSGResume(); say("GO!","",""); keys=SMS_getKeysStatus(); vbl=0;
}
/* ---- guided tour: the camera visits each stop of [tour] in table.ini ---- */
static void tour_stop(void){
    const stop_t *q=&T->tour[page]; bmode=B_DRAIN; px_=q->x; py_=q->y; vy=0; idle=0; say(q->a,q->b,q->c);
}
static void tour_start(void){
    demo=1; start_game(1); demo=0; state=ST_TOUR; page=0; tour_stop();
}
static u8 tour_step(void){                        /* 1 when it is over */
    u8 d;
    msg_t=200; idle++; bmode=B_DRAIN; fly_on=0; fly_wait=200;
    spk_x0=px_; spk_y0=py_; d=frame&15; spk_t=d<8?18-d*2:0;        /* sparks close in on the spot */
    if(pressed&KEY_BTN||idle>230){ if(++page>=T->stops) return 1; tour_stop(); }
    return (pressed&PORT_A_KEY_DOWN)!=0;
}
static void title_step(void){
    u8 i=frame&127;
    rnd();
    if(i==0||i==6||i==2||i==9){ SMS_mapROMBank(b_title); SMS_loadBGPalette(TPAL((i==0||i==6)?32:0)); }
    if(i==1) put(2,19,(idle&128)?"PAUSE BUTTON - HOW TO PLAY ":"BUTTON 1 ONE  2 TWO PLAYERS",0); else if(i==112) put(2,19,"                           ",0);
    if(SMS_queryPauseRequested()){ SMS_resetPauseRequest(); page=0; idle=0; state=ST_HELP; help_page(); return; }
    idle++;
    if(pressed&PORT_A_KEY_RIGHT){ set_table(tbl+1<NTAB?tbl+1:0); title(); return; }
    if(pressed&PORT_A_KEY_LEFT){ set_table(tbl?tbl-1:NTAB-1); title(); return; }
    if(pressed&PORT_A_KEY_UP){ diff=diff?diff-1:DIFFS-1; menu(); idle=0; }
    else if(pressed&PORT_A_KEY_DOWN){ diff=diff+1<DIFFS?diff+1:0; menu(); idle=0; }
    if(pressed&PORT_A_KEY_1) start_game(1);
    else if(pressed&PORT_A_KEY_2) start_game(2);
    else if(idle>900){ demo=1; diff=1; start_game(1); }
}
void main(void){
    u8 r;
    SMS_useFirstHalfTilesforSprites(0); SMS_setSpriteMode(SPRITEMODE_TALL);
    SMS_setFrameInterruptHandler(on_vbl);
    load_scores(); players=1; set_table(0); title();
    for(;;){
        tick(); frame++;
        if(state==ST_TITLE||state==ST_NAME||state==ST_SCORES||state==ST_HELP){       /* the simple screens */
            sound_frame(); read_pads();
            if(state==ST_TITLE) title_step();
            else if(state==ST_NAME){ if(name_step()){ cur++; after_game(); } }
            else if(state==ST_HELP){
                if(SMS_queryPauseRequested()){ SMS_resetPauseRequest(); title(); }
                else if(pressed&KEY_BTN){ if(++page<HELP_PAGES) help_page(); else tour_start(); }
                else if(++idle>1800) title();
            }
            else if(++idle>400||pressed&KEY_BTN){ cur=0; title(); }
            continue;
        }
        /* --- VBlank: everything that touches the video chip, most urgent first --- */
        SMS_copySpritestoSAT();
        r=scroll_vram();
        if(shake){ shake--; SMS_setBGScrollX((shake&1)?2:0); }
        draw_flips(); palette_fx(); flush_objs(r?1:14); if(!r||hud_score) hud();
        MARK(0); sound_frame(); MARK(1);
        /* --- game --- */
        read_pads();
        if(demo&&((pressed&KEY_BTN)||++idle>5400)){          /* the demo shows a table, then its scores */
            if(idle>5400){ set_table(tbl+1<NTAB?tbl+1:0); state=ST_SCORES; demo=0; idle=0; score_page(); } else title();
            continue;
        }
        if(SMS_queryPauseRequested()){ if(state==ST_TOUR){ SMS_resetPauseRequest(); title(); continue; } pause(); }
        switch(state){
        case ST_TOUR: if(tour_step()){ title(); continue; } break;
        case ST_PLAY: play(); break;
        case ST_BONUS:                           /* pay bonus x multiplier per item */
            if(timer){ timer--; break; }
            if(frame&3) break;
            if(fruit){ fruit--; add1(BONUS_PER_ITEM_POS,BONUS_PER_ITEM_N*bonus_x); hud_score=1; if(!(fruit&1)) SFX2(sfx_tick); hud_all=3; break; }
            timer=50; ball_over();
            break;
        case ST_OVER: msg_t=2; if(timer) timer--;
            if(!timer||(timer<190&&pressed&KEY_BTN)){ if(demo) title(); else after_game(); continue; }
            break;
        }
        MARK(2); lamps(); camera(); MARK(3); sprites(); MARK(4);
        if(msg_t&&!--msg_t) hud_st=1;
    }
}
SMS_EMBED_SEGA_ROM_HEADER(9999,0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(4,0,"Volt Orchard project","VOLT ORCHARD","Original pinball for the Sega Master System");
