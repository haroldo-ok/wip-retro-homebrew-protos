/* Havoc Helix MD stream decoder. See tools/codec.c for the format. */
/* u16 dec_frame(const u8*src, u32*tiles, u16*nt, u16 attr, const void*pairs, const void*dict, const u16*solid) */
/* dec_frame_m: same, writes the name table backwards with H-flip toggled (mirrored circuits) */
    .text
    .align 2
    .globl dec_frame
    .globl dec_frame_m
    .globl dec_ready
    .globl dec_nt

.macro ROW1
    move.l (%a6)+,%d0
    and.l  %d2,%d0
    eor.l  %d1,%d0
    move.l %d0,(%a1)+
.endm
.macro ROW2
    move.l (%a6)+,%d0
    and.l  %d2,%d0
    eor.l  %d1,%d0
    move.l (%a4)+,%d4
    and.l  %d5,%d4
    eor.l  %d4,%d0
    move.l %d0,(%a1)+
.endm
.macro ROW3
    move.l (%a6)+,%d0
    and.l  %d2,%d0
    eor.l  %d1,%d0
    move.l (%a4)+,%d4
    and.l  %d5,%d4
    eor.l  %d4,%d0
    move.l (%a5)+,%d4
    and.l  %d3,%d4
    eor.l  %d4,%d0
    move.l %d0,(%a1)+
.endm
.macro PUTNT m
    .if \m
    eor.w  #0x800,%d4
    move.w %d4,-(%a3)
    .else
    move.w %d4,(%a3)+
    .endif
.endm
/* first mask: dictionary pointer into a6, name-table entry from flips + palette + running index */
.macro MASK1 m
    moveq  #0,%d0
    move.w (%a0)+,%d0
    moveq  #3,%d4
    and.w  %d0,%d4
    eor.w  %d4,%d0
    ror.w  #5,%d4
    lsl.l  #3,%d0
    lea    (%a4,%d0.l),%a6
    or.w   %d3,%d4
    add.w  %d7,%d4
    addq.w #1,%d7
    PUTNT  \m
.endm
.macro NEXT m
    moveq  #0,%d0
    move.b (%a2)+,%d0
    bmi    p1_\m
    add.w  %d0,%d0
    lea    jt_\m(%pc),%a6
    move.w (%a6,%d0.w),%d0
    jmp    (%a6,%d0.w)
.endm

.macro DECODER m
    movem.l %d2-%d7/%a2-%a6,-(%sp) /* 44 bytes */
    move.l 48(%sp),%a0
    move.l 52(%sp),%a1
    move.l 56(%sp),%a3
    move.w 62(%sp),%d7
    move.l 64(%sp),%a5
    move.l 68(%sp),%a4
    move.l 72(%sp),%a6
    move.l 76(%sp),-(%sp)                    /* 8(sp)=tile library */
    move.l %a6,-(%sp) /* 4(sp)=solid table */
    move.l %a5,-(%sp) /* (sp)=pair table */
    move.l %a4,%d6
    move.w (%a0)+,%d0
    lea    (%a0),%a2
    adda.w %d0,%a2
    adda.w %d0,%a2
    .if \m
    lea    1760(%a3),%a3
    .endif
    NEXT   \m
jt_\m:
    .rept 32
    .word  so_\m-jt_\m
    .endr
    .rept 32
    .word  sr_\m-jt_\m
    .endr
    .word  rp_\m-jt_\m, pe_\m-jt_\m, m2_\m-jt_\m, m3_\m-jt_\m, en_\m-jt_\m, l0_\m-jt_\m, l1_\m-jt_\m
/* single solid cell. d0 is lost by the jump, so the op is read again */
so_\m:
    moveq  #0,%d0
    move.b -1(%a2),%d0
    move.l 4(%sp),%a6
    add.w  %d0,%d0
    move.w (%a6,%d0.w),%d4
    .if \m
    move.w %d4,-(%a3)
    .else
    move.w %d4,(%a3)+
    .endif
    NEXT   \m
sr_\m:
    moveq  #0x1F,%d0
    and.b  -1(%a2),%d0
    move.l 4(%sp),%a6
    add.w  %d0,%d0
    move.w (%a6,%d0.w),%d4
    moveq  #0,%d0
    move.b (%a2)+,%d0
    lsr.w  #1,%d0
    bcc.s  1f
    .if \m
    move.w %d4,-(%a3)
    .else
    move.w %d4,(%a3)+
    .endif
1:  move.w %d4,%d5
    swap   %d5
    move.w %d4,%d5
    bra.s  3f
2:  .if \m
    move.l %d5,-(%a3)
    .else
    move.l %d5,(%a3)+
    .endif
3:  dbra   %d0,2b
    move.l %a1,dec_ready
    move.l %a3,dec_nt
    NEXT   \m
rp_\m:
    move.w (%a0)+,%d4
    add.w  74(%sp),%d4 /* + tile bank and priority (4th argument, low word) */
    PUTNT  \m
    NEXT   \m
pe_\m:
    moveq  #0,%d0
    move.b (%a2)+,%d0
    bra.s  9f
p1_\m:
    and.w  #0x7F,%d0
9:  lsl.w  #4,%d0
    movem.l (%a5,%d0.w),%d1-%d3
    MASK1  \m
    ROW1
    ROW1
    ROW1
    ROW1
    ROW1
    ROW1
    ROW1
    ROW1
    NEXT   \m
m2_\m:
    moveq  #0,%d0
    move.b (%a2)+,%d0
    lsl.w  #4,%d0
    movem.l (%a5,%d0.w),%d1-%d3
    MASK1  \m
    moveq  #0,%d0
    move.b (%a2)+,%d0
    and.w  #0xF0,%d0
    lsr.w  #2,%d0
    lea    rep4,%a5
    move.l (%a5,%d0.w),%d5
    moveq  #0,%d0
    move.w (%a0)+,%d0
    lsl.l  #3,%d0
    add.l  %d0,%a4
    ROW2
    ROW2
    ROW2
    ROW2
    ROW2
    ROW2
    ROW2
    ROW2
    move.l %d6,%a4
    move.l (%sp),%a5
    NEXT   \m
m3_\m:
    moveq  #0,%d0
    move.b (%a2)+,%d0
    lsl.w  #4,%d0
    movem.l (%a5,%d0.w),%d1-%d3
    MASK1  \m
    moveq  #0,%d0
    move.b (%a2)+,%d0
    move.w %d0,%d4
    lsr.w  #4,%d0
    lsl.w  #2,%d0
    and.w  #15,%d4
    lsl.w  #2,%d4
    lea    rep4,%a5
    move.l (%a5,%d0.w),%d5
    move.l (%a5,%d4.w),%d3
    moveq  #0,%d0
    move.w (%a0)+,%d0
    lsl.l  #3,%d0
    move.l %d6,%a5
    add.l  %d0,%a4
    moveq  #0,%d0
    move.w (%a0)+,%d0
    lsl.l  #3,%d0
    add.l  %d0,%a5
    ROW3
    ROW3
    ROW3
    ROW3
    ROW3
    ROW3
    ROW3
    ROW3
    move.l %d6,%a4
    move.l (%sp),%a5
    NEXT   \m
l1_\m:
    move.w (%a0)+,%d0
    moveq  #3,%d4
    and.w  %d0,%d4
    eor.w  %d4,%d0
    ror.w  #5,%d4
    or.w   #0x2000,%d4
    bra.s  7f
l0_\m:
    move.w (%a0)+,%d0
    moveq  #3,%d4
    and.w  %d0,%d4
    eor.w  %d4,%d0
    ror.w  #5,%d4
7:  swap   %d0
    clr.w  %d0
    swap   %d0
    lsl.l  #3,%d0
    move.l 8(%sp),%a6
    add.l  %d0,%a6
    add.w  %d7,%d4
    addq.w #1,%d7
    PUTNT  \m
    .rept 8
    move.l (%a6)+,(%a1)+
    .endr
    NEXT   \m
en_\m:
    move.l %a1,dec_ready
    move.l %a3,dec_nt
    lea    12(%sp),%sp
    move.w %d7,%d0
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
.endm

dec_frame:
    DECODER 0
    .align 2
dec_frame_m:
    DECODER 1

    .align 2
rep4:
    .long 0,0x11111111,0x22222222,0x33333333,0x44444444,0x55555555,0x66666666,0x77777777
    .long 0x88888888,0x99999999,0xAAAAAAAA,0xBBBBBBBB,0xCCCCCCCC,0xDDDDDDDD,0xEEEEEEEE,0xFFFFFFFF

    .bss
    .align 2
dec_ready: .long 0
dec_nt:    .long 0
