* 68000 loops: terrain tile unpacking and sprite lists
    .section .text
    .align 2
    .globl make_tiles, mt
* make_tiles(count): turns tile records into pixels.  mt: record pointer, pixel pointer, colour sets
make_tiles:
    movem.l %d2-%d7/%a2-%a6,-(%sp)          /* 44 bytes */
    move.w  50(%sp),%d0
    subq.w  #1,%d0
    move.w  %d0,-(%sp)
    lea     mask8,%a5
    movem.l mt,%a0-%a2
    move.l  %a2,%a6
1:  moveq   #0,%d0
    move.b  (%a0)+,%d0
    lsl.w   #4,%d0
    move.b  (%a0)+,%d6                      /* bit 1: four colours */
    movem.l (%a6,%d0.w),%d2-%d5             /* first colour, and what to flip for mask 0, mask 1, both */
    moveq   #0,%d0
    move.w  (%a0)+,%d0
    lsl.l   #3,%d0
    lea     pat1,%a3
    move.l  %a3,%a4
    add.l   %d0,%a3
    btst    #1,%d6
    beq     6f
    moveq   #0,%d0
    move.w  (%a0)+,%d0
    lsl.l   #3,%d0
    add.l   %d0,%a4
    .rept   8
    moveq   #0,%d0
    move.b  (%a3)+,%d0
    add.w   %d0,%d0
    add.w   %d0,%d0
    move.l  (%a5,%d0.w),%d6
    moveq   #0,%d0
    move.b  (%a4)+,%d0
    add.w   %d0,%d0
    add.w   %d0,%d0
    move.l  %d6,%d1
    and.l   %d5,%d1
    eor.l   %d4,%d1
    and.l   (%a5,%d0.w),%d1
    and.l   %d3,%d6
    eor.l   %d6,%d1
    eor.l   %d2,%d1
    move.l  %d1,(%a1)+
    .endr
    subq.w  #1,(%sp)
    bpl     1b
    bra     7f
6:  .rept   8
    moveq   #0,%d0
    move.b  (%a3)+,%d0
    add.w   %d0,%d0
    add.w   %d0,%d0
    move.l  (%a5,%d0.w),%d1
    and.l   %d3,%d1
    eor.l   %d2,%d1
    move.l  %d1,(%a1)+
    .endr
    subq.w  #1,(%sp)
    bpl     1b
7:  addq.l  #2,%sp
    movem.l %a0-%a1,mt
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
* ------------------------------------------------------------------------------------------------
* bit stream reader.  d7: the next bits, highest first; d6: how many of them are good, less 16; a0: next word
* huff: 11 tables of 1024 symbols + 1024 lengths, looked up with the next ten bits
    .globl dec_count, dec_tiles, dec_cells, bs_p, bs_buf, bs_cnt, dec_end, dec_ctx
    .macro REFILL
    bpl.s   99f
    moveq   #0,%d3
    move.w  (%a0)+,%d3
    neg.w   %d6
    lsl.l   %d6,%d3
    or.l    %d3,%d7
    neg.w   %d6
    add.w   #16,%d6
99:
    .endm
    .macro SYMB                             /* d0.b = symbol by the tables at a1 (symbols) and a2 (lengths).  d1 stays below 256 */
    swap    %d7
    move.w  %d7,%d2
    swap    %d7
    lsr.w   #6,%d2
    move.b  (%a2,%d2.w),%d1
    move.b  (%a1,%d2.w),%d0
    lsl.l   %d1,%d7
    sub.w   %d1,%d6
    REFILL
    .endm
    .macro BYTE                             /* d0.b = 8 plain bits */
    rol.l   #8,%d7
    move.b  %d7,%d0
    clr.b   %d7
    subq.w  #8,%d6
    REFILL
    .endm
    .macro TABLE n
    lea     huff+\n*2048,%a1
    lea     1024(%a1),%a2
    .endm
    .macro OPEN
    move.l  bs_p,%a0
    move.l  bs_buf,%d7
    move.w  bs_cnt,%d6
    .endm
    .macro CLOSE
    move.l  %a0,bs_p
    move.l  %d7,bs_buf
    move.w  %d6,bs_cnt
    .endm
* u16 dec_count(void): new tiles in the step that follows
dec_count:
    movem.l %d3/%d6-%d7,-(%sp)
    OPEN
    moveq   #0,%d0
    BYTE
    CLOSE
    movem.l (%sp)+,%d3/%d6-%d7
    rts
* u8*dec_tiles(out,count,kind,slots): records of set, kind, mask, and a second mask for four colours; the slots go to a list of their own
dec_tiles:
    movem.l %d2-%d7/%a2-%a6,-(%sp)          /* 44 bytes */
    move.l  48(%sp),%a3
    move.w  54(%sp),%d5
    movem.l 56(%sp),%a5-%a6
    OPEN
    moveq   #0,%d1
    subq.w  #1,%d5
1:  TABLE   0
    moveq   #0,%d0
    SYMB
    move.b  %d0,(%a3)+
    move.b  (%a5,%d0.w),%d4                 /* bit 7: model palette, bit 1: four colours */
    move.b  %d4,(%a3)+
    TABLE   1
    SYMB
    tst.b   %d0
    beq     5f
    add.w   dec_slot,%d0
21: move.w  %d0,dec_slot
    tst.b   %d4
    bpl     22f
    or.w    #0x4000,%d0
22: move.w  %d0,(%a6)+
    btst    #1,%d4
    bne     3f
    TABLE   2
    SYMB
    move.b  %d0,(%a3)+
    BYTE
    move.b  %d0,(%a3)+
    dbra    %d5,1b
    bra     4f
3:  TABLE   3
    SYMB
    move.b  %d0,(%a3)+
    BYTE
    move.b  %d0,(%a3)+
    TABLE   4
    SYMB
    move.b  %d0,(%a3)+
    BYTE
    move.b  %d0,(%a3)+
    dbra    %d5,1b
4:  CLOSE
    move.l  %a3,%d0
    move.l  %d0,%a0
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
5:  BYTE                                    /* the slot in full */
    lsl.w   #8,%d0
    BYTE
    bra     21b
* dec_cells(most): cell codes, no more than that many, turned into pairs of map offset and map word.
* dcs: next pair, next cell's offset, next new tile's slot, last map word.  dec_end is set when the step is complete
    .macro PUT
    move.w  (%a5)+,(%a3)+
    move.w  %d4,(%a3)+
    .endm
dec_cells:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.w  50(%sp),%d5
    OPEN
    movem.l dcs,%a3/%a5-%a6
    move.w  dcs+12,%d4
    lea     reftab,%a4
    move.l  dec_ctx,%a1
    lea     1024(%a1),%a2
    moveq   #0,%d1
    moveq   #0,%d0
    subq.w  #1,%d5
1:  SYMB
    tst.b   %d0
    bpl     3f
    cmp.b   #0xC0,%d0
    bcs     2f
    TABLE   10
12: sub.w   #0xC0,%d0                       /* a tile in memory */
    add.w   %d0,%d0
    move.w  (%a4,%d0.w),%d4
    moveq   #0,%d0
    BYTE
    move.b  %d0,%d4
    PUT
    subq.w  #1,%d5
    bmi     8f
    SYMB                                    /* most often another follows */
    tst.b   %d0
    bpl     3f
    cmp.b   #0xC0,%d0
    bcc     12b
2:  move.w  %d0,%d2                         /* tiles that came with this picture, in order */
    and.w   #0x30,%d2
    lsl.w   #7,%d2                          /* flips */
    and.w   #15,%d0
21: move.w  (%a6)+,%d4
    or.w    %d2,%d4
    PUT
    dbra    %d0,21b
    moveq   #0,%d0
    TABLE   9
    dbra    %d5,1b
    bra     8f
3:  beq     7f
    cmp.b   #0x40,%d0
    bcc     4f
    add.w   %d0,%d0                         /* skip */
    add.w   %d0,%a5
    moveq   #0,%d0
    TABLE   6
    dbra    %d5,1b
    bra     8f
4:  cmp.b   #0x60,%d0
    bcc     5f
    move.w  %d0,%d4                         /* plain colour of either palette */
    and.w   #15,%d4
    btst    #4,%d0
    bne     41f
    or.w    #0x4000,%d4
41: PUT
    TABLE   7
    dbra    %d5,1b
    bra     8f
5:  and.w   #31,%d0                         /* the last one again */
51: PUT
    dbra    %d0,51b
    moveq   #0,%d0
    TABLE   8
    dbra    %d5,1b
    bra     8f
7:  move.b  #1,dec_end
    TABLE   5
8:  move.l  %a1,dec_ctx
    movem.l %a3/%a5-%a6,dcs
    move.w  %d4,dcs+12
    CLOSE
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
* cells(pairs,count,map): one picture's map changes
    .globl cells, reftab, lean_tab, dcs, dec_slot
cells:
    move.l  4(%sp),%a0
    move.w  10(%sp),%d0
    move.l  12(%sp),%a1
    move.l  %a2,-(%sp)
    move.w  %d0,%d1
    lsr.w   #3,%d0
    and.w   #7,%d1
    bra     2f
1:  .rept   8
    move.w  (%a0)+,%a2
    move.w  (%a0)+,(%a1,%a2.w)
    .endr
2:  dbra    %d0,1b
    bra     4f
3:  move.w  (%a0)+,%a2
    move.w  (%a0)+,(%a1,%a2.w)
4:  dbra    %d1,3b
    move.l  (%sp)+,%a2
    rts
* lean_tab(table,x,step,sky): plane A follows the car more the nearer the ground, plane B turns with the heading
lean_tab:
    movem.l %d2-%d4,-(%sp)
    movem.l 16(%sp),%a0-%a1                 /* table, x */
    move.l  24(%sp),%d2
    move.w  30(%sp),%d3
    move.l  %a1,%d1
    move.w  #111,%d4
2:  .rept   2
    move.l  %d1,%d0
    move.w  %d3,%d0
    move.l  %d0,(%a0)+
    sub.l   %d2,%d1
    .endr
    dbra    %d4,2b
    movem.l (%sp)+,%d2-%d4
    rts
    .bss
    .align 2
dcs: .skip 14
dec_slot: .skip 2
reftab: .skip 128
mt: .skip 22
bs_p: .skip 4
bs_buf: .skip 4
dec_ctx: .skip 4
bs_cnt: .skip 2
dec_end: .skip 2
    .section .text

* ------------------------------------------------------------------------------------------------
* spr_put(frame, x, y, attr): the usual case of drawing a cached frame that is wholly on screen.
*   returns 0 when it needs the slow way (not in video memory, or touching an edge).  attr bit 11 = mirrored
    .globl spr_put
    .macro EMIT miss                        /* d0 frame*2  d1 x  d2 y  d3 attr;  a3 list end  d5 sprites so far;  uses d0-d3/a0-a2 */
    lea     tileof,%a0
    move.w  (%a0,%d0.w),%a1
    move.w  %a1,%d4
    beq     \miss
    lea     ageof,%a0
    move.w  cnow,(%a0,%d0.w)
    lea     sprite_frames,%a0
    move.w  %d0,%d4
    lsl.w   #3,%d4                          /* frame*16; the table is under 32K */
    add.w   %d4,%a0
    move.w  12(%a0),%d4                     /* half width */
    cmp.w   %d4,%d1
    blt     \miss
    add.w   %d1,%d4
    cmp.w   #320,%d4
    bgt     \miss
    move.w  14(%a0),%d4
    cmp.w   %d4,%d2
    blt     \miss
    add.w   %d2,%d4
    cmp.w   #256,%d4
    bgt     \miss
    move.w  10(%a0),%d4                     /* parts */
    move.w  %d4,%d0
    add.w   %d5,%d0
    cmp.w   #79,%d0
    bgt     \miss
    add.w   %a1,%d3
    move.l  4(%a0),%a0
    add.l   #sprite_parts_b,%a0
    subq.w  #1,%d4
    btst    #11,%d3
    bne.s   71f
70: move.w  (%a0)+,%d0
    add.w   %d2,%d0
    move.w  %d0,(%a3)+
    addq.w  #1,%d5
    move.w  (%a0)+,%d0
    or.w    %d5,%d0
    move.w  %d0,(%a3)+
    move.w  (%a0)+,%d0
    add.w   %d3,%d0
    move.w  %d0,(%a3)+
    move.w  (%a0)+,%d0
    add.w   %d1,%d0
    move.w  %d0,(%a3)+
    addq.l  #2,%a0
    dbra    %d4,70b
    bra.s   72f
71: move.w  (%a0)+,%d0
    add.w   %d2,%d0
    move.w  %d0,(%a3)+
    addq.w  #1,%d5
    move.w  (%a0)+,%d0
    or.w    %d5,%d0
    move.w  %d0,(%a3)+
    move.w  (%a0)+,%d0
    add.w   %d3,%d0
    move.w  %d0,(%a3)+
    addq.l  #2,%a0
    move.w  (%a0)+,%d0
    add.w   %d1,%d0
    move.w  %d0,(%a3)+
    dbra    %d4,71b
72:
    .endm
spr_put:
    movem.l %d2-%d5/%a2-%a3,-(%sp)          /* 24 bytes */
    move.w  30(%sp),%d0
    add.w   %d0,%d0
    move.w  34(%sp),%d1
    move.w  38(%sp),%d2
    move.w  42(%sp),%d3
    move.l  satp,%a3
    move.w  sprn,%d5
    EMIT    8f
    move.l  %a3,satp
    move.w  %d5,sprn
    moveq   #1,%d0
    movem.l (%sp)+,%d2-%d5/%a2-%a3
    rts
8:  moveq   #0,%d0
    movem.l (%sp)+,%d2-%d5/%a2-%a3
    rts
