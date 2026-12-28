/* Best-five lists with initials, one per table and difficulty, kept in battery RAM.
 * A score is packed two digits to a byte. */
#define RANKS 5
#define LISTS (NTAB*DIFFS)
#define LIST(t,d) ((t)*DIFFS+(d))
typedef struct { char who[3]; u8 v[4]; } hs_t;
hs_t hs[LISTS][RANKS]; char last_who[2][3]; u8 name_i,name_rank;
#define HS_BYTES sizeof(hs)
#define SAVE_AT 512                                /* version 4 used 64-390 */
#define OLD_LISTS 9                                /* its three tables with three difficulties */

static void unpack(const hs_t *h,u8 *d){ u8 i; for(i=0;i<4;i++){ d[i<<1]=h->v[i]>>4; d[(i<<1)+1]=h->v[i]&15; } }
static void put_score(hs_t *h,const u8 *d){ u8 i; for(i=0;i<4;i++) h->v[i]=(d[i<<1]<<4)|d[(i<<1)+1]; }
static u16 hs_sum(const u8 *p,u8 lists){ u16 i,n=(u16)lists*(RANKS*sizeof(hs_t)),s=0x55AA+lists; for(i=0;i<n;i++) s=(s<<1)+(s>>15)+p[i]; return s; }
static void save_scores(void){
    u16 i,s; u8 *p=(u8*)hs;
    s=hs_sum(p,LISTS); SMS_enableSRAM();
    for(i=0;i<HS_BYTES;i++) SMS_SRAM[SAVE_AT+8+i]=p[i];
    SMS_SRAM[SAVE_AT]='V'; SMS_SRAM[SAVE_AT+1]='5'; SMS_SRAM[SAVE_AT+2]=(u8)s; SMS_SRAM[SAVE_AT+3]=s>>8; SMS_disableSRAM();
}
static u8 rank_of(u8 list,const u8 *d){            /* 0-4, or 5 when it is not good enough */
    hs_t t; u8 r,i; put_score(&t,d);
    for(r=0;r<RANKS;r++) for(i=0;i<4;i++){ if(t.v[i]>hs[list][r].v[i]) return r; if(t.v[i]<hs[list][r].v[i]) break; }
    return RANKS;
}
static void insert_score(u8 list,u8 r,const u8 *d,const char *who){
    u8 i; for(i=RANKS-1;i>r;i--) hs[list][i]=hs[list][i-1];
    put_score(&hs[list][r],d); for(i=0;i<3;i++) hs[list][r].who[i]=who[i];
}
static void load_scores(void){
    static const char names[]="ACEKITBEALEOZOE";
    u8 i,j,k; u16 n; u8 *p=(u8*)hs;
    for(k=0;k<2;k++) for(i=0;i<3;i++) last_who[k][i]='A';
    SMS_enableSRAM();
    for(n=0;n<HS_BYTES;n++) p[n]=SMS_SRAM[SAVE_AT+8+n];
    n=SMS_SRAM[SAVE_AT+2]|((u16)SMS_SRAM[SAVE_AT+3]<<8);
    if(SMS_SRAM[SAVE_AT]!='V'||SMS_SRAM[SAVE_AT+1]!='5'||n!=hs_sum(p,LISTS)){
        for(i=0;i<LISTS;i++) for(j=0;j<RANKS;j++){                          /* first run: 500000 down to 100000 */
            for(k=0;k<3;k++) hs[i][j].who[k]=names[j*3+k];
            hs[i][j].v[0]=0; hs[i][j].v[1]=(5-j)<<4; hs[i][j].v[2]=hs[i][j].v[3]=0; }
        n=SMS_SRAM[66]|((u16)SMS_SRAM[67]<<8);                              /* bring version 4 lists along */
        if(SMS_SRAM[64]=='V'&&SMS_SRAM[65]=='4'&&n==hs_sum((u8*)&SMS_SRAM[72],OLD_LISTS)){
            const u8 *q=(const u8*)&SMS_SRAM[72];
            for(i=0;i<OLD_LISTS&&i/3<NTAB;i++,q+=RANKS*sizeof(hs_t)) memcpy(hs[LIST(i/3,i%3)],q,RANKS*sizeof(hs_t));
        }
    }
    SMS_disableSRAM();
}
static const char *const diff_name[]={"EASY   ","NORMAL ","HARD   ","TOURNEY"};
/* full-screen list on the title's font; also used to type initials */
static void score_line(u8 r){
    const hs_t *h=&hs[LIST(tbl,diff)][r]; u8 d[8],y=8+r*2,i; u16 a=(state==ST_NAME&&r==name_rank)?ALT:0;
    SMS_setNextTileatXY(7,y); SMS_setTile((2+r)|a); SMS_setTile(0); SMS_setTile(0);
    for(i=0;i<3;i++) SMS_setTile(gl(h->who[i])|a);
    unpack(h,d); small_score(17,y,d,a);
}
static void blank_page(void){                      /* black screen with the title's font; display stays off */
    u16 n;
    SMS_displayOff(); no_sprites();
    SMS_VDPturnOffFeature(VDPFEATURE_LOCKVSCROLL); SMS_setBGScrollY(0); SMS_setBGScrollX(0);
    SMS_mapROMBank(b_title); SMS_loadTiles((u8*)title_gfx,0,44*32);
    SMS_loadBGPalette(TPAL(0)); SMS_loadSpritePalette(TPAL(16)); SMS_setBackdropColor(0);
    SMS_setNextTileatXY(0,0); for(n=0;n<32*28;n++) SMS_setTile(0);
}
static void score_page(void){
    u8 r;
    blank_page();
    { const char *a=T->name1,*b=T->name2; u8 l;               /* both names on one centred line */
      while(*a==' ') a++; while(*b==' ') b++;
      l=strlen(a)+strlen(b)+1; r=16-(l>>1); put(r,2,a,ALT); put(r+strlen(a)+1,2,b,ALT); }
    put(11,4,"BEST FIVE",0); put(13,6,diff_name[diff],ALT);
    for(r=0;r<RANKS;r++) score_line(r);
    SMS_displayOn();
}
/* one page of settings/howto.txt */
static void help_page(void){
    u8 i; const char *l;
    blank_page();
    for(i=0;i<10;i++){ l=help[page*10+i]; if(*l=='*') put(2,2+i*2,l+1,ALT); else put(2,2+i*2,l,0); }
    SMS_displayOn();
}
/* a finished player made the list */
static void name_start(void){
    state=ST_NAME; name_i=0; idle=0; insert_score(LIST(tbl,diff),name_rank,pl[cur].pts,last_who[cur]);
    score_page();
    if(players==2) put(12,19,cur?"PLAYER 2":"PLAYER 1",ALT);
    put(5,21,"UP DOWN CHANGE LETTER",0); put(10,23,"BUTTON NEXT",0);
}
/* returns 1 when the initials are done */
static u8 name_step(void){
    char *c=&hs[LIST(tbl,diff)][name_rank].who[name_i]; u8 i;
    if(pressed&PORT_A_KEY_UP||(keys&PORT_A_KEY_UP&&!(frame&7)&&idle>20)){ *c=*c=='Z'?' ':*c==' '?'A':*c+1; SFX2(sfx_tick); }
    if(pressed&PORT_A_KEY_DOWN||(keys&PORT_A_KEY_DOWN&&!(frame&7)&&idle>20)){ *c=*c=='A'?' ':*c==' '?'Z':*c-1; SFX2(sfx_tick); }
    if(!(keys&(PORT_A_KEY_UP|PORT_A_KEY_DOWN))) { if(idle<1000) idle=0; else idle++; }
    idle++; score_line(name_rank);
    SMS_setNextTileatXY(10,9+name_rank*2); for(i=0;i<3;i++) SMS_setTile(i==name_i&&(frame&16)?gl('-')|ALT:0);
    if(pressed&(KEY_BTN|PORT_A_KEY_RIGHT)){ SFX2(sfx_target); if(++name_i==3){ for(i=0;i<3;i++) last_who[cur][i]=hs[LIST(tbl,diff)][name_rank].who[i]; save_scores(); return 1; } }
    else if(pressed&PORT_A_KEY_LEFT&&name_i) name_i--;
    return 0;
}
