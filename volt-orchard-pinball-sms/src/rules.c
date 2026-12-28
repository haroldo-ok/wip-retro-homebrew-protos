/* The rules of the game: scoring, goals, modes, balls. Texts and numbers come from
 * settings/game.ini and tables/NAME/table.ini. PTS_NAME are the scores in [scores]. */
#define P100 5
#define P1K 4
#define P10K 3
/* add n * 10^(7-pos) to the score; the storm triples everything */
static void add1(u8 pos,u8 n){
    u8 v;
    while(n){
        v=score[pos]+n; n=0;
        while(v>9){v-=10;n++;}
        score[pos]=v;
        if(!pos) return;
        pos--;
    }
}
static void add(u8 pos,u8 n){ if(tilted) return; if(storm&&(finale||T->kind==MODE_TRIPLE)) n+=n+n; add1(pos,n); hud_score=1; }

static void add_k(u16 k){                         /* add thousands, never tripled */
    u8 h=0,t=0; if(tilted) return;
    while(k>=100){k-=100;h++;} while(k>=10){k-=10;t++;}
    add1(2,h); add1(P10K,t); add1(P1K,(u8)k); hud_score=1;
}
/* chance. In a tournament every player gets the same row of numbers. */
static u8 luck(void){
    static const u8 row[16]={0x25,0x9A,0x5F,0x10,0xEB,0x74,0x3D,0xC2,0x89,0x46,0xD7,0x08,0xB3,0x6C,0xF5,0x1E};
    return diff==TOURNEY?row[luck_n++&15]:rnd();
}
static void mode_music(void){
    u8 n=T->music[finale?3:mb?2:storm?1:0];
    if(!QUIET&&n!=mus_now) music(n);
}
static void normal_pal(void){ DATA(); SMS_loadBGPalette(pal_bg); SMS_loadSpritePalette(pal_spr); }
static void storm_pal(void){ DATA(); SMS_loadBGPalette(pal_storm); SMS_loadSpritePalette(pal_sstorm); }
/* the x3 mode ends; so does the finale, which runs on the same clock */
static void storm_end(void){
    normal_pal(); storm=0; storm_sec=0; hud_all=4; hud_st=1; obj(O_MS,0);
    if(finale){
        finale=0; spawn_t=0;
        if(state==ST_PLAY&&!tilted){
            finales++;
            if(fin_won){ fin_wins++; add(PTS_FINALE_WON); say("CHAMPION",STR_FINALE_WON,"WELL WON"); SFX23(sfx_goal); }
            else { add(PTS_FINALE_LOST); say("TIME UP",STR_FINALE_LOST,"SO CLOSE"); }
        }
    }
    mode_music();
}
static void storm_start(u8 sec){ mode_k=T->kind==MODE_HURRY?HURRY_START:0; mode_n=0; mode_i=0; storm=1; storms++; storm_sec=sec; obj(O_MS,1); storm_pal(); hud_st=1; }
/* second ball, fired from the launch lane; only valid while there is one ball */
static void spawn(void){
    b2.x=PX(179); b2.y=PX(405); b2.xpix=179; b2.ypix=405; b2.sx=0; b2.sy=-1100; b2.mode=B_FREE; b2.zone=0; b2.still=0;
    mb=1; mbs++; launches++; obj(O_MH,1); hud_st=1;
}
/* ---- finale: one challenge per table, set in [finale] of table.ini ---- */
static void finale_start(void){
    finale=1; fin_n=0; fin_won=0; fin_left=T->fin_events; storm_start(T->fin_secs); if(!mb) spawn();
    say("FINALE!",T->fin_text,"2 BALLS"); mode_music(); hud_all=4;
}
static void finale_ev(u16 e){
    if(T->fin_kind==FIN_CHARGE&&fin_n>=T->fin_count){ if(!(e&EV_HOLE)) return; goto won; }
    if(T->fin_kind==FIN_EVERY){ if(!(e&fin_left)) return; fin_left&=~e; }
    else if(!(e&T->fin_events)) return;
    fin_n++; add(PTS_FINALE_SHOT); hud_all=2; SFX2(sfx_award);
    if(fin_n<T->fin_count){ if(!(e&EV_BUMP)) say("GOT ONE!",STR_FINALE_SHOT,T->fin_text); return; }
    if(T->fin_kind==FIN_CHARGE){ say(T->fin_text2,"TO","FINISH"); return; }
won: fin_won=1; storm_end();
}
/* ---- the table's special mode (not the finale). Returns nothing but sets spoke when it shows a message ---- */
static void mode_ev(u16 e){
    switch(T->kind){
    case MODE_HURRY:                             /* the prize falls every second until a ramp takes it */
        if(!(e&(EV_RAMP1|EV_RAMP2))) return;
        add_k(mode_k); say("CAUGHT!",numk(mode_k),"AGAIN!"); if(mode_n<4) mode_n++;
        mode_k=HURRY_START+(u16)mode_n*50; break;
    case MODE_ORDERS:                            /* shoot what the panel asks for */
        if(!(e&T->orders[mode_i].events)) return;
        if(mode_n<10) mode_n++; add_k((u16)mode_n*ORDER_STEP); say("SERVED!",numk((u16)mode_n*ORDER_STEP),"NEXT!");
        if(++mode_i==5) mode_i=0; break;
    case MODE_BANK:                              /* hits fill the jar, ramps and the hole empty it */
        if(e&(EV_BUMP|EV_TARGETS|EV_SPIN|EV_LOOPL|EV_LOOPR)){ if(mode_k<900) mode_k+=BANK_HIT; hud_st=1; return; }
        if(!(e&(EV_RAMP1|EV_RAMP2|EV_HOLE))||!mode_k) return;
        add_k(mode_k); say("CASHED!",numk(mode_k),"FILL UP!"); mode_k=0; break;
    default: return;
    }
    spoke=1; hud_st=1; SFX23(sfx_jackpot);
}
/* something happened that a goal or finale may be counting: e is one or more EV_ values */
static void ev(u16 e){
    const goal_t *g;
    if(tilted||state!=ST_PLAY) return;
    spoke=0;
    if(finale){ finale_ev(e); return; }
    if(storm) mode_ev(e);
    g=&T->goals[goal]; if(!(g->events&e)) return;
    goal_n++; if(!hud_all) hud_all=1;
    if(goal_n<g->count) return;
    goal_n=0; goal++; goals_done++; hud_all=4; add(GOAL_POS,GOAL_N*goal); SFX23(sfx_goal);
    spoke=1;
    if(goal<5){ say("GOAL","DONE!",num(GOAL_VAL*goal)); return; }
    goal=0; finale_start();
}
static void swap(void){ ball_t t; t=b1; b1=b2; b2=t; }
static void mb_end(void){
    mb=0; obj(O_MH,0); obj(O_RL,0); obj(O_RR,0); hud_all=4; hud_st=1;
    if(finale){ spawn_t=70; say("HURRY!","BALL","COMING"); return; }      /* the finale keeps feeding balls */
    mode_music(); say(T->multi_now,"OVER","");
}
static void get_fruit(void){ if(fruit<99){fruit++; if(hud_all<3) hud_all=3;} }
/* the ball is in the hole: start a mode, or give a small surprise */
static void award(void){
    const char *who=T->hole; u8 was=finale;
    ev(EV_HOLE);
    if(hole_lit){
        hole_lit=0; obj(O_CELL,0); SFX3(sfx_thunder); add(PTS_MODE_START); bank_reset=60; hud_all=4;
        if(finale||was) return;                  /* the finale has its own messages */
        if(!next_mode||mb){ storm_start(STORM_SECS); obj(O_MH,mb); say(T->storm_title,T->storm_tip,"GO!"); next_mode=1; }
        else { spawn(); next_mode=0; say(T->multi_title,"2 BALLS","RAMPS!"); }
        mode_music(); return;
    }
    if(finale||was||spoke) return;
    SFX2(sfx_award);
    switch(luck()&3){
    case 0: add(PTS_HOLE); say(who,STR_HOLE,T->prize); break;
    case 1: fruit+=10; if(fruit>99) fruit=99; say(who,"+10",T->item); hud_all=4; break;
    case 2: kick=1; obj(O_KICK,1); say(who,"KICKBACK","READY"); break;
    default: if(mult<9) mult++; say(who,"BONUS X","UP!"); hud_all=4;
    }
}
static void hit_obj(u8 id,u8 a,int vn){           /* called by physics.c when the ball touches a part */
    u8 i;
    switch(id){
    case K_SL0: case K_SL1:
        if(vn>-70) return;
        kickv(a,SLING_KICK); flash(id==K_SL0?O_SL0:O_SL1,6); add(PTS_SLINGSHOT); SFX23(sfx_sling); break;
    case K_B0: case K_B1: case K_B2:
        kickv(a,BUMPER_KICK); flash(O_B0+(id-K_B0),7); add(P100,bump_val); if(!pop_t) pop(POP_BUMPER); SFX23(sfx_bump); spark(); ev(EV_BUMP);
        if(++bump_hits==25){ bump_hits=0; if(bump_val<BUMP_BASE*6){bump_val+=BUMP_BASE; say("BUMPERS","WORTH","MORE!");} }
        if(!(bump_hits&3)) get_fruit();
        break;
    case K_T0: case K_T1: case K_T2: case K_T3:
        if(vn>-40) return;
        i=id-K_T0; obj(O_T0+i,1); obj(O_V0+i,1); add(PTS_TARGET); SFX2(sfx_target); spark(); pop(POP_TARGET); ev(EV_TARGETS);
        if(obj_on[O_T0]&&obj_on[O_T1]&&obj_on[O_T2]&&obj_on[O_T3]){
            add(PTS_ALL_TARGETS); SFX2(sfx_award); hole_lit=1; obj(O_CELL,1);
            if(!finale) say(T->hole_lit,"SHOOT IT",(next_mode&&!mb)?T->multi_hint:T->storm_hint); hud_st=1;
            hud_all=4;
        }
        break;
    case K_S0: case K_S1: case K_S2: case K_S3:
        if(vn>-40) return;
        i=O_S0+(id-K_S0); if(obj_on[i]) add(P100,5); else { add(PTS_TARGET); pop(POP_TARGET); ev(EV_TARGETS); } obj(i,1); SFX2(sfx_target); spark();
        if(obj_on[O_S0]&&obj_on[O_S1]){ obj(O_S0,0); obj(O_S1,0); add(PTS_SIDE_TARGET_PAIR); kick=1; obj(O_KICK,1); say("OUTLANE","KICKBACK","READY"); }
        if(obj_on[O_S2]&&obj_on[O_S3]){ obj(O_S2,0); obj(O_S3,0); add(PTS_SIDE_TARGET_PAIR); if(bump_val<BUMP_BASE*6) bump_val+=BUMP_BASE; say("BUMPERS","WORTH","MORE!"); }
        break;
    }
}
static void ramp_shot(u8 r){
    u8 n=T->ramp_n[r];
    bmode=B_RAMP; rampn++; path_i=0; path_r=r; if(ramps<9) ramps++;
    SFX2(sfx_ramp); get_fruit(); get_fruit();
    ev(r?EV_RAMP2:EV_RAMP1);
    if(mb||finale){ add(PTS_JACKPOT); pop(POP_JACKPOT); if(!finale&&!spoke) say("JACKPOT!",STR_JACKPOT,"AGAIN!"); SFX23(sfx_jackpot); return; }
    if(!spoke){                                  /* don't talk over a goal or prize that this shot just won */
        if(combo_t&&combo_r==r&&n<2){
            if(combos<9) combos++; n=combos*COMBO_STEP_N; pop(POP_COMBO); say("COMBO!",num(COMBO_STEP_VAL*combos),"KEEP ON");
            add(COMBO_STEP_POS,n); ev(EV_COMBO);
        } else { combos=0; pop(n<2?POP_10K:POP_COMBO); say(T->ramp_title[r],num(10000UL*n),T->ramp_tip[r]); add(P10K,n); }
    }
    combo_t=250; combo_r=T->ramp_next[r]; obj(O_RL,!combo_r); obj(O_RR,combo_r);
    if(ramps==XTRA_RAMPS&&!xtra_given){ xtra_given=1; SFX23(sfx_extra);
        if(diff==TOURNEY){ add(PTS_JACKPOT); say("RAMPS!",STR_JACKPOT,"BONUS"); } else { extra++; say("RAMPS!","EXTRA","BALL!"); } }
}
static void loop_shot(u16 e){ add(PTS_LOOP); pop(POP_LOOP); get_fruit(); SFX2(sfx_lane); if(!finale) say("LOOP",STR_LOOP,""); ev(e); }
/* rollovers, ramp entrances and the hole: the [sensors] of table.ini */
static void zones(void){
    u8 z=0,i=zrow[(u8)(py_>>3)];
    if(i!=255){
        const zone_t *q=T->zones+i; u16 y=py_; u8 x=px_;
        for(;y>=q->y0;q++) if(x>=q->x0&&x<=q->x1&&y<=q->y1){
            if(q->up&&vy>-q->up) continue;
            z=q->type; break;
        }
    }
    if(z>=Z_RAMP1){ lane_in=0; ramp_shot(z-Z_RAMP1); return; }
    if(z==lane_in) return;
    lane_in=z;
    switch(z){
    case Z_LANE1: case Z_LANE2: case Z_LANE3:
        i=O_L0+z-1; if(obj_on[i]) add(P100,5); else add(PTS_LANE); obj(i,1); SFX2(sfx_lane);
        if(skill){ skill=0; add(PTS_SKILL_SHOT); pop(POP_10K); SFX2(sfx_award); say("SKILL","SHOT",STR_SKILL_SHOT); }
        if(obj_on[O_L0]&&obj_on[O_L1]&&obj_on[O_L2]){
            obj(O_L0,0);obj(O_L1,0);obj(O_L2,0); if(mult<9) mult++; add(PTS_ALL_LANES); SFX2(sfx_award); say(T->lanes_done,"BONUS X","UP!"); hud_all=4; ev(EV_LANES); }
        break;
    case Z_LOOPR: spin_v=(vy<0?-vy:vy)>>4; if(spin_v>60) spin_v=60; ev(EV_SPIN); if(vy<-300) loop_shot(EV_LOOPR); break;
    case Z_LOOPL: if(vy<=-200) loop_shot(EV_LOOPL); break;
    case Z_HOLE: bmode=B_HELD; barns++; held_t=80; vx=vy=0; SFX2(sfx_hole); break;
    case Z_OUTLANE: add(PTS_OUTLANE);
        if(px_<20&&kick&&!tilted){ kick=0; obj(O_KICK,0); vy=-1000; vx=90; bx=PX(12); SFX23(sfx_launch); say("KICKBACK","","SAVED!"); }
        break;
    case Z_INLANE: add(PTS_INLANE); SFX2(sfx_lane); break;
    }
}
/* ---- balls coming and going ---- */
static void new_ball(void){
    bmode=B_LANE; bx=PX(179); by=PX(412); px_=179; py_=412; vx=vy=0; plunge=0; tilted=0; tilt=0; nudge_t=0; lane_in=0; stuck=0; save_t=0; mb=0; skill=1; combo_t=0; pop_t=0; spawn_t=0; hud_st=1;
    if(diff==EASY){ kick=1; obj(O_KICK,1); }          /* Easy: every ball starts with the kickback armed */
    hud_all=4;
}
static void next_ball(void){
    u8 i;
    mult=1; fruit=0; ramps=0; xtra_given=0; combos=0; bump_val=BUMP_BASE; bump_hits=0; hole_lit=0; bank_reset=0;
    for(i=0;i<N_OBJ;i++){ obj(i,0); obj_t[i]=0; } timed_n=0;
    obj(O_KICK,kick); fly_on=0; fly_wait=200; new_ball();
}
static void drain(void){
    lost[tbl]++; drains++;
    if(save_t&&!tilted){ say("BALL","SAVED","GO AGAIN"); new_ball(); SFX2(sfx_award); return; }
    bmode=B_DRAIN; state=ST_BONUS;
    if(storm) storm_end(); timer=60; bonus_x=mult; SFX2(sfx_drain);
    if(tilted){ fruit=0; say("TILT","NO","BONUS"); } else say(T->bonus,"X BONUS",T->item);
    tilted=0;
}
static void lose_ball(void){                     /* current ball is gone */
    if(!mb){ drain(); return; }
    swap(); mb_end(); SFX2(sfx_drain);
}
/* ---- the self-playing demo ---- */
static u8 bot_hold,bot_side;
static void bot_look(u8 m,u8 x,u16 y,int v){
    if(m!=B_FREE||v<-60) return;
    if(up_on&&(u8)(y-up_y0)>=6&&(u8)(y-up_y0)<34&&y<256){ u8 d=up_right?up_x-x:x-up_x; if(d>=21&&d<38){ bot_hold=8; bot_side=up_right; return; } }
    if(y<379||y>=408) return;
    if(x>=62&&x<86){ if(x>69||(rnd()&7)==0){bot_hold=10; bot_side=0;} }
    else if(x>=90&&x<115){ if(x<108||(rnd()&7)==0){bot_hold=10; bot_side=1;} }
}
static void bot(void){                           /* attract-mode player */
    keyL=keyR=0;
    if(bmode==B_LANE){ keys=(frame&0x7f)<100?PORT_A_KEY_DOWN:0; return; }
    if(bot_hold) bot_hold--; else { bot_look(bmode,px_,py_,vy); if(mb) bot_look(b2.mode,b2.xpix,b2.ypix,b2.sy); }
    if(bot_hold){ if(bot_side) keyR=1; else keyL=1; }
}
static void camera(void){
    int t=(int)py_-(vy<-200?112:92),d;
    if(mb){ d=(int)b2.ypix-(b2.sy<-200?112:92); if(d>t&&!(b2.xpix>172&&b2.ypix>94)) t=d; }          /* follow the lower ball */
    if(bmode==B_LANE) t=256;
    if(t<0) t=0; if(t>256) t=256;
    d=t-cam;
    if(d>3||d<-3) d=d/4;
    if(d>8) d=8; if(d<-8) d=-8;
    cam+=d;
}
/* lamps and everything on a timer */
static void lamps(void){
    u8 i,f=(frame>>4)&1;
    if(timed_n) for(i=0;i<N_OBJ;i++) if(obj_t[i]&&!--obj_t[i]){ timed_n--; obj(i,0); }
    if(spin_v){ if(spin_t) spin_t--; else { spin_t=60/spin_v+1; if(spin_t>10) spin_t=10; spin_v--; if(spin_v&1) {obj(O_SPIN,obj_on[O_SPIN]^1); add(PTS_SPINNER); SFX2(sfx_spin);} } }
    if(combo_t&&!--combo_t&&!mb){ obj(O_RL,0); obj(O_RR,0); }
    if(bank_reset&&!--bank_reset) for(i=0;i<4;i++){ obj(O_T0+i,0); obj(O_V0+i,0); }
    if(!(frame&15)){
        if(mb){ obj(O_RL,f); obj(O_RR,f); }
        if(hole_lit){ obj(O_CELL,f); if(next_mode&&!mb) obj(O_MH,f); else if(!storm) obj(O_MS,f); }
        else if(finale&&T->fin_kind==FIN_CHARGE&&fin_n>=T->fin_count) obj(O_CELL,f);
        /* goal pictures: finished ones stay lit, the current one blinks, the finale chases */
        for(i=0;i<5;i++) obj(O_G0+i,finale?i!=((frame>>4)&7)%5:i<goal||(i==goal&&f&&state==ST_PLAY));
    }
    if(storm&&!(frame&63)){ if(storm_sec) storm_sec--; hud_st=1; if(T->kind==MODE_HURRY&&mode_k>20+HURRY_DROP) mode_k-=HURRY_DROP; if(storm_sec<6) SFX2(sfx_tick); if(!storm_sec) storm_end(); }
}
static void palette_fx(void){                    /* storm lightning: one short flash every two seconds */
    u8 p=frame&127;
    if(!storm||p>3) return;
    if(p==0){ DATA(); SMS_loadBGPalette(pal_flash); SMS_loadSpritePalette(pal_sflash); } else if(p==3) storm_pal();
}
/* the firefly, owl or moth that crosses the table */
static void firefly(void){
    int x,y;
    if(!fly_on){ if(!(frame&3)&&!--fly_wait){ fly_on=1; } return; }
    fly_ph++; 
    fly_x=88+(cosq[fly_ph]>>2); fly_y=284+(sinq[(u8)(fly_ph<<1)]>>3);
    if(bmode!=B_FREE) return;
    x=(int)fly_x-px_; y=(int)fly_y-(int)py_;
    if(x<11&&x>-11&&y<12&&y>-12){ fly_on=0; fly_wait=120; add(PTS_FLYING_VISITOR); get_fruit(); get_fruit(); spark(); SFX2(sfx_fly); if(!finale) say(T->visitor,STR_FLYING_VISITOR,T->item2); ev(EV_VISITOR); }
}
static void step_ball(void){
    switch(bmode){
    case B_LANE:
        flip_step(2); flip_step(2);
        if(keys&(PORT_A_KEY_DOWN|KEY_BTN)){ if(plunge<120) plunge+=2; }
        else if(plunge){
            vy=-(int)(LAUNCH_MIN+plunge*LAUNCH_STEP+(luck()&15)); vx=0; plunge=0; bmode=B_FREE; launches++; if(!save_t) save_t=set_save[diff]; SFX23(sfx_launch); by=PX(410); py_=410; break;
        }
        py_=412+(plunge>>3); by=PX(py_);
        break;
    case B_FREE:
        ball_free();
        if(py_>=442) return;
        if(px_>173&&py_>405&&vy>=0&&vy<60){
            if(mb) vy=-1100;                     /* no waiting in the lane during multiball */
            else { bmode=B_LANE; bx=PX(179); plunge=0; }
        } else zones();
        /* rescue a ball that has settled somewhere other than a raised flipper */
        if(vx<40&&vx>-40&&vy<40&&vy>-40&&!keyL&&!keyR){ if(++stuck>150){ stuck=0; stucks++; vy=-300; vx=(rnd()&1)?200:-200; } }
        else stuck=0;
        break;
    case B_RAMP:
        flip_step(2); flip_step(2);
        path_i+=2;
        DATA();
        if(path_i>=path_n[path_r]){ bmode=B_FREE; vx=0; vy=150; }
        else { if(path_r){ px_=path1_x[path_i]; py_=path1_y[path_i]; } else { px_=path0_x[path_i]; py_=path0_y[path_i]; } bx=PX(px_); by=PX(py_); vy=0; }
        break;
    case B_HELD:                                 /* roll into the hole, collect, drop out below */
        flip_step(2); flip_step(2);
        if(px_<T->hold_x-1) px_+=2; else if(px_>T->hold_x+1) px_-=2;
        if(py_<T->hold_y) py_++; else if(py_>T->hold_y+1) py_--;
        if(held_t==50) award();
        if(!--held_t){
            bmode=B_FREE; px_=T->out_x; py_=T->out_y; bx=PX(px_); by=PX(py_); vy=150; lane_in=Z_HOLE; SFX23(sfx_launch);
            vx=T->out_speed+(T->out_speed<0?-(int)(luck()&T->out_random):(int)(luck()&T->out_random)); if(T->out_either&&(luck()&1)) vx=-vx;
        }
        break;
    }
}
static void nudge(u16 side){
    if(bmode!=B_FREE) return;
    if(!side) vy-=NUDGE; else { vy-=NUDGE/2; vx+=(side&PORT_A_KEY_LEFT)?-NUDGE_SIDE:NUDGE_SIDE; }
}
static void play(void){
    u8 a,b;
    if(demo) bot();
    else {
        /* while Up is held, Left and Right steer the nudge and do not start a flip */
        u8 u=(keys&PORT_A_KEY_UP)!=0;
        oldL=(keys&PORT_A_KEY_LEFT)&&(!u||oldL); oldR=(keys&PORT_A_KEY_RIGHT)&&(!u||oldR);
        keyL=oldL; keyR=oldR||(keys&KEY_BTN);
    }
    if(tilted) keyL=keyR=0;
    if(bmode!=B_LANE&&!(keys&PORT_A_KEY_UP)&&pressed&(PORT_A_KEY_LEFT|PORT_A_KEY_RIGHT|KEY_BTN)&&!tilted&&!demo){
        u8 t; SFX3(sfx_flip);                    /* lane change: rotate lit S-A-P lamps */
        if(pressed&PORT_A_KEY_LEFT){ t=obj_on[O_L0]; obj(O_L0,obj_on[O_L1]); obj(O_L1,obj_on[O_L2]); obj(O_L2,t); }
        else { t=obj_on[O_L2]; obj(O_L2,obj_on[O_L1]); obj(O_L1,obj_on[O_L0]); obj(O_L0,t); }
    }
    if(pressed&PORT_A_KEY_UP&&!tilted&&bmode==B_FREE&&!demo) nudge_t=6;
    if(nudge_t){                                 /* a moment to add a direction, then push */
        u16 side=keys&(PORT_A_KEY_LEFT|PORT_A_KEY_RIGHT);
        if(side||!--nudge_t){
            nudge_t=0; shake=6; SFX3(sfx_nudge); tilt+=45;
            nudge(side); if(mb){ swap(); nudge(side); swap(); }
            if(tilt>TILT_LIMIT){ tilted=1; keyL=keyR=0; say("TILT!","",""); SFX2(sfx_drain); }
        }
    }
    if(!(frame&63)&&bmode!=B_LANE) secs[tbl]++;
    a=fl_pos; b=fr_pos;
    step_ball();
    if(mb){                                      /* replay the same flipper stroke for ball two */
        fl_pos=a; fr_pos=b; swap(); step_ball(); swap(); balls_touch();
        if(b2.mode==B_FREE&&b2.ypix>=442) mb_end();
    }
    if(bmode==B_FREE&&py_>=442){ lose_ball(); if(state!=ST_PLAY) return; }
    if(spawn_t&&!mb&&!--spawn_t&&finale) spawn();
    if(tilt&&(frame&1)) tilt--;
    if(save_t&&bmode==B_FREE&&(frame&3)==0) save_t--;
    firefly();
}
