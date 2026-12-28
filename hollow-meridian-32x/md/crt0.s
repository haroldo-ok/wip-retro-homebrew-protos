| HOLLOW MERIDIAN 32X - 68000 side start-up. Layout of the fixed entry points follows Chilly Willy's 32X support code (MIT).
        .text
        .global _start
_start:                                 | 0x880800 reset / cold start
        moveq   #0,d0
        move.w  #0x3FFF,d1
        suba.l  a1,a1
1:      move.l  d0,-(a1)
        dbra    d1,1b
        lea     __text_end,a0
        move.w  #__data_size,d0
        lsr.w   #1,d0
        subq.w  #1,d0
2:      move.w  (a0)+,(a1)+
        dbra    d0,2b
        lea     0x00FFFFF0,sp
        jmp     main                    | runs from work RAM from here on
        .align  64
        addq.l  #4,sp                   | 0x880840 exceptions
        rte
        .align  64
        rte                             | 0x880880 HBlank
        .align  64
        rte                             | 0x8808C0 VBlank (polled instead)
        .align  64
        rte                             | 0x880900 EXT
        .section .rodata
        .align  2
        .global music
music:  .incbin "res/music.bin"
        .align  2
