!-----------------------------------------------------------------------
! SEGA 32X support code for SH2
! by Chilly Willy
! Rom header and SH2 init/exception code - must be first in object list
!-----------------------------------------------------------------------

        .text

! 68000 exception vector table at 0x000

!-----------------------------------------------------------------------
! Initial exception vectors - when the console is first turned on, it is
! in MegaDrive mode. All vectors just point to the code to start up the
! Mars adapter. After the adapter is enabled, none of these vectors will
! appear as the adapter uses its own vector table to route exceptions to
! the jump table at 0x200.
!-----------------------------------------------------------------------

        .long   0x01000000,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0
        .long   0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0,0x000003F0

! Standard MegaDrive ROM header at 0x100

        .ascii  "SEGA 32X        "
        .ascii  "(C)2026.DEC     "
        .ascii  "VOLTA GORGE 32X                                 "
        .ascii  "VOLTA GORGE 32X                                 "
        .ascii  "GM VG32X001-00"
        .word   0x0000
        .ascii  "J               "
        .long   0x00000000,0x003FFFFF
        .long   0x00FF0000,0x00FFFFFF
        .ascii  "RA"
        .byte   0xF8,0x20
        .long   0x00200001,0x002001FF
        .ascii  "            "
        .ascii  "                                        "
        .ascii  "JUE             "

! Mars 68000 exception jump table at 0x200

        .macro  jump address
        .word   0x4EF9,\address>>16,\address&0xFFFF
        .endm

        .macro  call address
        .word   0x4EB9,\address>>16,\address&0xFFFF
        .endm

        jump    0x880800    /* reset = hot start */
        call    0x880840    /* EX_BusError */
        call    0x880840    /* EX_AddrError */
        call    0x880840    /* EX_IllInstr */
        call    0x880840    /* EX_DivByZero */
        call    0x880840    /* EX_CHK */
        call    0x880840    /* EX_TrapV */
        call    0x880840    /* EX_Priviledge */
        call    0x880840    /* EX_Trace */
        call    0x880840    /* EX_LineA */
        call    0x880840    /* EX_LineF */
        .space  72          /* reserved */
        call    0x880840    /* EX_Spurious */
        call    0x880840    /* EX_Level1 */
        jump    0x880900    /* EX_Level2 EXT */
        call    0x880840    /* EX_Level3 */
        jump    0x880880    /* EX_Level4 HBlank */
        call    0x880840    /* EX_Level5 */
        jump    0x8808C0    /* EX_Level6 VBlank */
        call    0x880840    /* EX_Level7 */
        call    0x880840    /* EX_Trap0 */
        call    0x880840    /* EX_Trap1 */
        call    0x880840    /* EX_Trap2 */
        call    0x880840    /* EX_Trap3 */
        call    0x880840    /* EX_Trap4 */
        call    0x880840    /* EX_Trap5 */
        call    0x880840    /* EX_Trap6 */
        call    0x880840    /* EX_Trap7 */
        call    0x880840    /* EX_Trap8 */
        call    0x880840    /* EX_Trap9 */
        call    0x880840    /* EX_TrapA */
        call    0x880840    /* EX_TrapB */
        call    0x880840    /* EX_TrapC */
        call    0x880840    /* EX_TrapD */
        call    0x880840    /* EX_TrapE */
        call    0x880840    /* EX_TrapF */
        .space  166         /* reserved */

! Standard Mars Header at 0x3C0

        .ascii  "VOLTA GORGE     "      /* module name */
        .long   0x00000000              /* version */
        .long   __text_end-0x02000000   /* Source (in ROM) */
        .long   0x00000000              /* Destination (in SDRAM) */
        .long   __data_size             /* Size */
        .long   pri_start               /* Primary SH2 Jump */
        .long   sec_start               /* Secondary SH2 Jump */
        .long   pri_vbr                 /* Primary SH2 VBR */
        .long   sec_vbr                 /* Secondary SH2 VBR */

! Standard 32X startup code for MD side at 0x3F0

        .word   0x287C,0xFFFF,0xFFC0,0x23FC,0x0000,0x0000,0x00A1,0x5128
        .word   0x46FC,0x2700,0x4BF9,0x00A1,0x0000,0x7001,0x0CAD,0x4D41
        .word   0x5253,0x30EC,0x6600,0x03E6,0x082D,0x0007,0x5101,0x67F8
        .word   0x4AAD,0x0008,0x6710,0x4A6D,0x000C,0x670A,0x082D,0x0000
        .word   0x5101,0x6600,0x03B8,0x102D,0x0001,0x0200,0x000F,0x6706
        .word   0x2B78,0x055A,0x4000,0x7200,0x2C41,0x4E66,0x41F9,0x0000
        .word   0x04D4,0x6100,0x0152,0x6100,0x0176,0x47F9,0x0000,0x04E8
        .word   0x43F9,0x00A0,0x0000,0x45F9,0x00C0,0x0011,0x3E3C,0x0100
        .word   0x7000,0x3B47,0x1100,0x3B47,0x1200,0x012D,0x1100,0x66FA
        .word   0x7425,0x12DB,0x51CA,0xFFFC,0x3B40,0x1200,0x3B40,0x1100
        .word   0x3B47,0x1200,0x149B,0x149B,0x149B,0x149B,0x41F9,0x0000
        .word   0x04C0,0x43F9,0x00FF,0x0000,0x22D8,0x22D8,0x22D8,0x22D8
        .word   0x22D8,0x22D8,0x22D8,0x22D8,0x41F9,0x00FF,0x0000,0x4ED0
        .word   0x1B7C,0x0001,0x5101,0x41F9,0x0000,0x06BC,0xD1FC,0x0088
        .word   0x0000,0x4ED0,0x0404,0x303C,0x076C,0x0000,0x0000,0xFF00
        .word   0x8137,0x0002,0x0100,0x0000,0xAF01,0xD91F,0x1127,0x0021
        .word   0x2600,0xF977,0xEDB0,0xDDE1,0xFDE1,0xED47,0xED4F,0xD1E1
        .word   0xF108,0xD9C1,0xD1E1,0xF1F9,0xF3ED,0x5636,0xE9E9,0x9FBF
        .word   0xDFFF,0x4D41,0x5253,0x2049,0x6E69,0x7469,0x616C,0x2026
        .word   0x2053,0x6563,0x7572,0x6974,0x7920,0x5072,0x6F67,0x7261
        .word   0x6D20,0x2020,0x2020,0x2020,0x2020,0x2043,0x6172,0x7472
        .word   0x6964,0x6765,0x2056,0x6572,0x7369,0x6F6E,0x2020,0x2020
        .word   0x436F,0x7079,0x7269,0x6768,0x7420,0x5345,0x4741,0x2045
        .word   0x4E54,0x4552,0x5052,0x4953,0x4553,0x2C4C,0x5444,0x2E20
        .word   0x3139,0x3934,0x2020,0x2020,0x2020,0x2020,0x2020,0x2020
        .word   0x2020,0x2020,0x2020,0x2020,0x2020,0x2020,0x2020,0x2020
        .word   0x2020,0x2020,0x2020,0x524F,0x4D20,0x5665,0x7273,0x696F
        .word   0x6E20,0x312E,0x3000,0x48E7,0xC040,0x43F9,0x00C0,0x0004
        .word   0x3011,0x303C,0x8000,0x323C,0x0100,0x3E3C,0x0012,0x1018
        .word   0x3280,0xD041,0x51CF,0xFFF8,0x4CDF,0x0203,0x4E75,0x48E7
        .word   0x81C0,0x41F9,0x0000,0x063E,0x43F9,0x00C0,0x0004,0x3298
        .word   0x3298,0x3298,0x3298,0x3298,0x3298,0x3298,0x2298,0x3341
        .word   0xFFFC,0x3011,0x0800,0x0001,0x66F8,0x3298,0x3298,0x7000
        .word   0x22BC,0xC000,0x0000,0x7E0F,0x3340,0xFFFC,0x3340,0xFFFC
        .word   0x3340,0xFFFC,0x3340,0xFFFC,0x51CF,0xFFEE,0x22BC,0x4000
        .word   0x0010,0x7E09,0x3340,0xFFFC,0x3340,0xFFFC,0x3340,0xFFFC
        .word   0x3340,0xFFFC,0x51CF,0xFFEE,0x4CDF,0x0381,0x4E75,0x8114
        .word   0x8F01,0x93FF,0x94FF,0x9500,0x9600,0x9780,0x4000,0x0080
        .word   0x8104,0x8F02,0x48E7,0xC140,0x43F9,0x00A1,0x5180,0x08A9
        .word   0x0007,0xFF80,0x66F8,0x3E3C,0x00FF,0x7000,0x7200,0x337C
        .word   0x00FF,0x0004,0x3341,0x0006,0x3340,0x0008,0x4E71,0x0829
        .word   0x0001,0x000B,0x66F8,0x0641,0x0100,0x51CF,0xFFE8,0x4CDF
        .word   0x0283,0x4E75,0x48E7,0x8180,0x41F9,0x00A1,0x5200,0x08A8
        .word   0x0007,0xFF00,0x66F8,0x3E3C,0x001F,0x20C0,0x20C0,0x20C0
        .word   0x20C0,0x51CF,0xFFF6,0x4CDF,0x0181,0x4E75,0x41F9,0x00FF
        .word   0x0000,0x3E3C,0x07FF,0x7000,0x20C0,0x20C0,0x20C0,0x20C0
        .word   0x20C0,0x20C0,0x20C0,0x20C0,0x51CF,0xFFEE,0x3B7C,0x0000
        .word   0x1200,0x7E0A,0x51CF,0xFFFE,0x43F9,0x00A1,0x5100,0x7000
        .word   0x2340,0x0020,0x2340,0x0024,0x1B7C,0x0003,0x5101,0x2E79
        .word   0x0088,0x0000,0x0891,0x0007,0x66FA,0x7000,0x3340,0x0002
        .word   0x3340,0x0004,0x3340,0x0006,0x2340,0x0008,0x2340,0x000C
        .word   0x3340,0x0010,0x3340,0x0030,0x3340,0x0032,0x3340,0x0038
        .word   0x3340,0x0080,0x3340,0x0082,0x08A9,0x0000,0x008B,0x66F8
        .word   0x6100,0xFF12,0x08E9,0x0000,0x008B,0x67F8,0x6100,0xFF06
        .word   0x08A9,0x0000,0x008B,0x6100,0xFF3C,0x303C,0x0040,0x2229
        .word   0x0020,0x0C81,0x5351,0x4552,0x6700,0x0092,0x303C,0x0080
        .word   0x2229,0x0020,0x0C81,0x5344,0x4552,0x6700,0x0080,0x21FC
        .word   0x0088,0x02A2,0x0070,0x303C,0x0002,0x7200,0x122D,0x0001
        .word   0x1429,0x0080,0xE14A,0x8242,0x0801,0x000F,0x660A,0x0801
        .word   0x0006,0x6700,0x0058,0x6008,0x0801,0x0006,0x6600,0x004E
        .word   0x7020,0x41F9,0x0088,0x0000,0x3C28,0x018E,0x4A46,0x6700
        .word   0x0010,0x3429,0x0028,0x0C42,0x0000,0x67F6,0xB446,0x662C
        .word   0x7000,0x2340,0x0028,0x2340,0x002C,0x3E14,0x2C7C,0xFFFF
        .word   0xFFC0,0x4CD6,0x7FF9,0x44FC,0x0000,0x6014,0x43F9,0x00A1
        .word   0x5100,0x3340,0x0006,0x303C,0x8000,0x6004,0x44FC,0x0001

!-----------------------------------------------------------------------
! At this point (0x800), the Work RAM is clear, the VDP initialized, the
! VRAM/VSRAM/CRAM cleared, the Z80 initialized, the 32X initialized,
! both 32X framebuffers cleared, the 32X palette cleared, the SH2s
! checked for a startup error, the adapter TV mode matches the MD TV
! mode, and the ROM checksum checked. If any error is detected, the
! carry is set, otherwise it is cleared. The 68000 main code is now
! entered.
!-----------------------------------------------------------------------

        .incbin "build/m68k.bin"
        .align  4

        .section .sdata,"aw",@progbits
        .equ    pri_stack, 0x0603E000
        .equ    sec_stack, 0x06040000
        .macro  vectors start,stack,err,vres,dma
        .long   \start,\stack,\start,\stack,\err,0,\err,0,0,\err,\err,\err,\err
        .space  76
        .rept   32
        .long   \err
        .endr
        .long   \err,\err,\dma,\err,\err,\err,\err,\vres
        .endm
        .align  4
pri_vbr: vectors pri_start,pri_stack,pri_err,pri_vres,pri_err
sec_vbr: vectors sec_start,sec_stack,sec_err,sec_vres,sec_dma

! after the RESET button only the 68000 restarts: repeat the BIOS handshake
pri_vres:
        mov.l   l_comm0,r1
        mov.l   l_mok,r0
        mov.l   r0,@r1
pri_start:
        mov.w   l_f0,r0
        ldc     r0,sr
        mov.l   l_pstk,r15
        mov.l   l_pvbr,r0
        ldc     r0,vbr
        bsr     common
        nop
        mov.l   l_bss0,r1
        mov.l   l_bss1,r2
        mov     #0,r0
1:      mov.l   r0,@r1
        add     #4,r1
        cmp/hs  r2,r1
        bf      1b
        mov.l   l_comm0,r1
        mov.l   l_mok,r2
2:      mov.l   @r1,r0
        cmp/eq  r2,r0
        bt      2b
        mov.w   l_d0,r0
        ldc     r0,sr
        mov.l   l_cctl,r1
        mov     #0x11,r0
        mov.b   r0,@r1
        mov.l   l_main,r0
        jmp     @r0
        nop
sec_vres:
        mov.l   l_comm4,r1
        mov.l   l_sok,r0
        mov.l   r0,@r1
sec_start:
        mov.w   l_f0,r0
        ldc     r0,sr
        mov.l   l_sstk,r15
        mov.l   l_svbr,r0
        ldc     r0,vbr
        bsr     common
        nop
        mov.l   l_comm4,r1
        mov.l   l_sok,r2
3:      mov.l   @r1,r0
        cmp/eq  r2,r0
        bt      3b
        mov.l   l_cctl,r1
        mov     #0x11,r0
        mov.b   r0,@r1
        mov.l   l_smain,r0
        jmp     @r0
        nop
! clear pending interrupts, set up the free running timer, cache off
common:
        mov.l   l_iclr,r1
        mov.w   r0,@-r1
        mov.w   r0,@r1
        mov.w   r0,@-r1
        mov.w   r0,@r1
        mov.w   r0,@-r1
        mov.w   r0,@r1
        mov.w   r0,@-r1
        mov.w   r0,@r1
        mov.w   r0,@-r1
        mov.w   r0,@r1
        mov.l   l_frt,r1
        mov     #0,r0
        mov.b   r0,@(0,r1)
        mov     #0xE2,r0
        mov.b   r0,@(7,r1)
        mov     #0,r0
        mov.b   r0,@(4,r1)
        mov     #1,r0
        mov.b   r0,@(5,r1)
        mov     #0,r0
        mov.b   r0,@(6,r1)
        mov     #1,r0
        mov.b   r0,@(1,r1)
        mov     #0,r0
        mov.b   r0,@(3,r1)
        mov.b   r0,@(2,r1)
        mov.l   l_cctl,r1
        mov     #0x10,r0
        rts
        mov.b   r0,@r1
pri_err:
        bra     pri_err
        nop
sec_err:
        bra     sec_err
        nop
sec_dma:
        mov.l   r0,@-r15
        mov.l   r1,@-r15
        mov.l   r2,@-r15
        mov.l   r3,@-r15
        mov.l   r4,@-r15
        mov.l   r5,@-r15
        mov.l   r6,@-r15
        mov.l   r7,@-r15
        sts.l   pr,@-r15
        sts.l   mach,@-r15
        sts.l   macl,@-r15
        mov.l   l_frt,r1                /* toggle FRT output: SH-2 interrupt erratum */
        mov     #0xE0,r0
        mov.b   r0,@(7,r1)
        mov     #0xE2,r0
        mov.b   r0,@(7,r1)
        mov.b   @(7,r1),r0
        mov.l   l_mix,r0
        jsr     @r0
        nop
        lds.l   @r15+,macl
        lds.l   @r15+,mach
        lds.l   @r15+,pr
        mov.l   @r15+,r7
        mov.l   @r15+,r6
        mov.l   @r15+,r5
        mov.l   @r15+,r4
        mov.l   @r15+,r3
        mov.l   @r15+,r2
        mov.l   @r15+,r1
        mov.l   @r15+,r0
        rte
        nop
l_f0:   .word   0x00F0
l_d0:   .word   0x00D0
        .align  2
l_iclr: .long   0x2000401E
l_frt:  .long   0xFFFFFE10
l_cctl: .long   0xFFFFFE92
l_comm0: .long  0x20004020
l_comm4: .long  0x20004024
l_mok:  .ascii  "M_OK"
l_sok:  .ascii  "S_OK"
l_pstk: .long   pri_stack
l_sstk: .long   sec_stack
l_pvbr: .long   pri_vbr
l_svbr: .long   sec_vbr
l_bss0: .long   __bss_start
l_bss1: .long   __bss_end
l_main: .long   _main
l_smain: .long  _slave_main
l_mix:  .long   _slave_mix
        .global _start
_start:
