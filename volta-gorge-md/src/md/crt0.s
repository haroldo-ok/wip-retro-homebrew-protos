        .text
        .global _start
_start:                                 | 0x880800, from the security block or a reset
        move.w  #0x2700,%sr
        lea     0x1000000,%sp
        lea     __data_start,%a1
        lea     __text_end,%a0
        move.l  #__data_size,%d0
        lsr.l   #1,%d0
1:      move.w  (%a0)+,(%a1)+
        subq.l  #1,%d0
        bne.s   1b
        lea     __bss_start,%a1
        move.l  #__bss_size,%d0
        lsr.l   #1,%d0
        beq.s   3f
2:      clr.w   (%a1)+
        subq.l  #1,%d0
        bne.s   2b
3:      jmp     md_main
        .org    0x40
        bra.s   .
        .org    0x80
        rte
        .org    0xC0
        rte
        .org    0x100
        rte
