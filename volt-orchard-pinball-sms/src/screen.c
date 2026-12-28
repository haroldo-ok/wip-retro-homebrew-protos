/* Everything that draws: text, side panel, lamps, scrolling and sprites. */
#define ALT TILE_USE_SPRITE_PALETTE                /* the second text colour (yellow) */
static u8 gl(char c){
    if(c>='0'&&c<='9') return c-'0'+1;
    if(c>='A'&&c<='Z') return c-'A'+11;
    if(c=='!') return 37; if(c=='-') return 38; if(c=='.') return 39; if(c=='+') return 40; if(c=='<') return 41; if(c=='>') return 42;
    return 0;
}
static void put(u8 x,u8 y,const char *s,u16 attr){
    SMS_setNextTileatXY(x,y); while(*s) SMS_setTile(gl(*s++)|attr);
}
static void put8(u8 y,const char *s,u16 attr){           /* padded to the 8-column panel */
    u8 i; SMS_setNextTileatXY(24,y);
    for(i=0;i<8;i++) SMS_setTile((*s?gl(*s++):0)|attr);
}
static void say(const char*a,const char*b,const char*c){ msg1=a;msg2=b;msg3=c;msg_t=150;msg_dirty=1; }
/* n x value as text, in nbuf */
static const char *num(unsigned long v){
    u8 i=8; nbuf[8]=0; do{ nbuf[--i]='0'+(u8)(v%10); v/=10; }while(v&&i); return nbuf+i;
}
static char kbuf[9];
static const char *numk(u16 k){                       /* k thousands as text */
    u8 i=8; kbuf[8]=0; kbuf[7]=kbuf[6]=kbuf[5]='0'; i=5;
    do{ kbuf[--i]='0'+(u8)(k%10); k/=10; }while(k&&i); return kbuf+i;
}
static void bar(u8 y,u8 px){                          /* 0-64 pixels */
    u8 i,k; SMS_setNextTileatXY(24,y);
    for(i=0;i<8;i++){ if(px>=8){k=8;px-=8;} else {k=px;px=0;} SMS_setTile(bar_tiles[k]); }
}
static void small_score(u8 x,u8 y,const u8 *d,u16 attr){
    u8 i,nz=0; SMS_setNextTileatXY(x,y);
    for(i=0;i<8;i++){ if(d[i]||i==7) nz=1; SMS_setTile((nz?d[i]+1:0)|attr); }
}
/* ---- side panel: draws one part per frame so it never costs much ---- */
static void hud(void){
    u8 i;
    if(!(hud_score|msg_dirty|hud_all|hud_st)) return;
    DATA();
    if(hud_score){ u8 nz=0; hud_score=0;
        SMS_setNextTileatXY(24,5); for(i=0;i<8;i++){ if(score[i]||i==7) nz=1; SMS_setTile(nz?dig_tiles[score[i]<<1]:0); }
        nz=0; SMS_setNextTileatXY(24,6); for(i=0;i<8;i++){ if(score[i]||i==7) nz=1; SMS_setTile(nz?dig_tiles[(score[i]<<1)+1]:0); }
        return; }
    if(msg_dirty){ msg_dirty=0; put8(18,msg1,ALT); put8(20,msg2,0); put8(22,msg3,0); return; }
    if(hud_st&&!msg_t){ hud_st=0;                     /* message area idle: show the running mode */
        put8(18,finale?"FINALE":storm?T->storm_now:mb?T->multi_now:hole_lit?T->hole_lit:demo?"DEMO":"",ALT);
        if(storm) bar(20,storm_sec>31?64:storm_sec<<1); else put8(20,"",0);
        put8(22,!storm||finale||T->kind==MODE_TRIPLE?"":T->kind==MODE_ORDERS?T->orders[mode_i].text:numk(mode_k),0); return; }
    if(hud_all){
        const goal_t *g=&T->goals[goal];
        switch(hud_all--){
        case 4: put8(8,players==2?(cur?"P2 BALL":"P1 BALL"):"BALL",ALT); SMS_setTileatXY(31,8,1+ball_no); put8(10,"BONUS X",ALT); SMS_setTileatXY(31,10,1+mult);
            if(players==2){ put8(1,cur?"P1 SCORE":"P2 SCORE",ALT); small_score(24,2,pl[cur^1].pts,0); }
            break;
        case 3: put8(12,T->item,ALT); i=fruit; {u8 t=0; while(i>9){i-=10;t++;} SMS_setTileatXY(30,12,1+t); SMS_setTileatXY(31,12,1+i);} break;
        case 2: put8(14,finale?"FINALE":"GOAL",ALT); if(!finale) SMS_setTileatXY(31,14,2+goal);
            put8(16,!finale?g->text:(T->fin_kind==FIN_CHARGE&&fin_n>=T->fin_count)?T->fin_text2:T->fin_text,0); break;
        case 1: bar(15,finale?((u16)fin_n<<6)/T->fin_count:((u16)goal_n<<6)/g->count); break;
        }
    }
}

/* ---- table parts that change picture: lamps, targets, bumpers. O_NAME comes from art.py ---- */
/* ---- table objects (lamps, targets, bumpers) ---- */
static void obj(u8 i,u8 on){ if(obj_on[i]!=on){obj_on[i]=on; if(!obj_dirty[i]){obj_dirty[i]=1;dirty_n++;}} }
static void flash(u8 i,u8 t){ obj(i,1); if(!obj_t[i]) timed_n++; obj_t[i]=t; }
static void obj_apply(u8 i,u8 vram){
    u8 w,h,x,y,r,c; const u16 *s; u16 *d;
    DATA(); w=obj_w[i]; h=obj_h[i]; x=obj_x[i]; y=obj_y[i]; s=obj_pool+obj_off[i]; d=map+(u16)y*24+x;
    if(obj_on[i]) s+=(u8)(w*h);
    c=w<<1;
    for(r=0;r<h;r++,y++){
        memcpy(d,s,c); s+=w;
        if(vram && (u8)(y-top_row)<25) SMS_loadTileMap(x,y>=28?y-28:y,d,c);
        d+=24;
    }
}
static void flush_objs(u8 n){                     /* redraws about n cells per frame, at least one part */
    static u8 i; u8 c,k;
    if(!dirty_n) return;
    for(c=0;c<N_OBJ;c++){
        if(++i>=N_OBJ) i=0;
        if(!obj_dirty[i]) continue;
        obj_dirty[i]=0; dirty_n--; obj_apply(i,1);
        DATA(); k=obj_w[i]*obj_h[i];
        if(k>=n||!dirty_n) return;
        n-=k;
    }
}
static void draw_flip(const u16 *s,u8 pos,u8 x,u8 y){   /* 5x5 cells, only the rows now loaded */
    u8 r; DATA(); s+=(u8)(pos*25);
    for(r=0;r<5;r++,y++,s+=5) if((u8)(y-top_row)<25) SMS_loadTileMap(x,y>=28?y-28:y,s,10);
}
static void draw_flips(void){
    u8 p;
    p=fl_pos>>2; if(fl_draw!=p){ fl_draw=p; if(top_row>=23) draw_flip(flipL_map,p,6,47); }
    p=fr_pos>>2; if(fr_draw!=p){ fr_draw=p; if(top_row>=23) draw_flip(flipR_map,p,11,47); }
    if(up_on){ p=(up_right?fr_pos:fl_pos)>>2; if(fu_draw!=p){ fu_draw=p; draw_flip(flipU_map,p,up_col,up_row); } }
}
/* ---- scrolling: one 24-tile row plus the tiles that row needs. While the beam is off the
 * picture (lines 192 and up) tiles can use the fast copy; after that, the paced one. ---- */
static void load_tile(u16 src,u16 dst,u8 fast){
    const u8 *p=(const u8*)0x8000;
    if(src&0x200){ SMS_mapROMBank(b_tiles+1); src&=0x1ff; } else SMS_mapROMBank(b_tiles);
    if(fast) UNSAFE_SMS_loadNTiles(p+(src<<5),dst,1); else SMS_loadTiles(p+(src<<5),dst,32);
}
static void row_in(u8 r,u8 dn){
    u16 i,e,a,b; const u16 *of,*src,*to; u8 n=0;
    if(r>=56) return;                             /* below the last row: never visible */
    if(dn){ of=sd_off; src=sd_src; to=sd_dst; } else { of=su_off; src=su_src; to=su_dst; }
    DATA(); i=of[r]; e=of[r+1];
    for(;i!=e;i++){ DATA(); a=src[i]; b=to[i]; n=SMS_getVCount(); load_tile(a,b,n>=192&&n<250); }
    SMS_loadTileMap(0,r>=28?r-28:r,map+(u16)r*24,48);
    if(r>=47&&r<=51) fl_draw=fr_draw=0xff;
    if((u8)(r-up_row)<5) fu_draw=0xff;
}
static u8 scroll_vram(void){                       /* 1 if a new row was loaded */
    u8 t=cam>>3, y;
    y=(cam>=224)?cam-224:cam;
    SMS_setBGScrollY(y);
    if(t>top_row){ top_row++; row_in(top_row+24,1); return 1; }
    else if(t<top_row){ top_row--; row_in(top_row,0); return 1; }
    return 0;
}

/* ---- sprites ---- */
/* ---- sprites ---- */
static void bspr(u8 x,u16 wy,u8 t,u8 wide){           /* world-space 8x16 sprite(s) */
    int y=(int)wy-cam;
    if(y<0||y>190) return;
    SMS_addSprite(x,(u8)y,t); if(wide) SMS_addSprite(x+8,(u8)y,t+2);
}
static void ball_spr(u8 x,u16 y,u8 m){ if(m!=B_DRAIN) bspr(x-5,y-5,SP(0),1); }
static void sprites(void){
    u8 i;
    SMS_initSprites();
    ball_spr(px_,py_,bmode);
    if(mb) ball_spr(b2.xpix,b2.ypix,b2.mode);
    if(pop_t){ pop_t--; bspr(pop_x-8,pop_y-((40-pop_t)>>1),pop_tile,1); }
    if(spk_t){ spk_t--;
        for(i=0;i<4;i++){ u8 d=(8-(spk_t>>1))*2;
            bspr(spk_x0-4+((i&1)?d:(u8)-d),spk_y0-4+((i&2)?(int)d:-(int)d),(spk_t&2)?SP(4):SP(6),0); } }
    if(cam>200) bspr(173,417+(plunge>>3),SP(16),1);
    if(fly_on) bspr(fly_x-8,fly_y-8,(frame&4)?SP(8):SP(12),1);
    if((storm||mb)&&(frame&63)<6) { u8 x=20+(rng&127); for(i=0;i<3;i++) SMS_addSprite(x,i*16+4,SP(20)); }
    SMS_finalizeSprites();
}
static void pop(u8 t){ pop_tile=t; pop_x=px_<16?16:px_; pop_y=py_-14; pop_t=40; }
static void spark(void){ spk_x0=px_; spk_y0=py_; spk_t=16; }
static void no_sprites(void){ SMS_initSprites(); SMS_finalizeSprites(); SMS_copySpritestoSAT(); }
