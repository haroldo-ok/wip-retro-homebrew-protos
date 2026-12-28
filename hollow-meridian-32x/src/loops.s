! Inner loops of the background, SH-2, run from SDRAM. They write words only: longs would trap at odd words.
        .section .data.code,"awx"
        .align  4
! void sky8(u8*d, const s16*columns, const u8*row, int n)   n blocks of 8 pixels, d even
        .global _sky8
_sky8:
1:
        .rept   4
        mov.w   @r5+,r0
        mov.b   @(r0,r6),r1
        mov.w   @r5+,r0
        shll8   r1
        mov.b   @(r0,r6),r2
        extu.b  r2,r2
        or      r2,r1
        mov.w   r1,@r4
        add     #2,r4
        .endr
        dt      r7
        bf      1b
        rts
        nop

! void floor4(u8*d, const u8*tex, int n, u32*s)   s = {u,v,du,dv,mu,mv}; n blocks of 4 pixels, one texel per pixel
        .align  4
        .global _floor4
_floor4:
        mov.l   r8,@-r15
        mov.l   r9,@-r15
        mov.l   r10,@-r15
        mov.l   r11,@-r15
        mov.l   r12,@-r15
        mov.l   r13,@-r15
        mov.l   @r7,r8                  ! u
        mov.l   @(4,r7),r9              ! v
        mov.l   @(8,r7),r10             ! du
        mov.l   @(12,r7),r11            ! dv
        mov.l   @(16,r7),r12            ! mu
        mov.l   @(20,r7),r13            ! mv
2:
        .rept   2
        mov     r9,r0
        shlr16  r0
        mov     r8,r1
        and     r13,r0
        shlr16  r1
        and     r12,r1
        add     r1,r0
        mov.b   @(r0,r5),r2
        add     r10,r8
        add     r11,r9
        mov     r9,r0
        shlr16  r0
        mov     r8,r1
        and     r13,r0
        shlr16  r1
        and     r12,r1
        add     r1,r0
        mov.b   @(r0,r5),r3
        shll8   r2
        add     r10,r8
        extu.b  r3,r3
        or      r3,r2
        mov.w   r2,@r4
        add     r11,r9
        add     #2,r4
        .endr
        dt      r6
        bf      2b
        mov.l   r8,@r7
        mov.l   r9,@(4,r7)
        mov.l   @r15+,r13
        mov.l   @r15+,r12
        mov.l   @r15+,r11
        mov.l   @r15+,r10
        mov.l   @r15+,r9
        rts
        mov.l   @r15+,r8

! void floor8h(u8*d, const u8*tex, int n, u32*s)   n blocks of 8 pixels, one texel per two pixels (du, dv already doubled)
        .align  4
        .global _floor8h
_floor8h:
        mov.l   r8,@-r15
        mov.l   r9,@-r15
        mov.l   r10,@-r15
        mov.l   r11,@-r15
        mov.l   r12,@-r15
        mov.l   r13,@-r15
        mov.l   @r7,r8
        mov.l   @(4,r7),r9
        mov.l   @(8,r7),r10
        mov.l   @(12,r7),r11
        mov.l   @(16,r7),r12
        mov.l   @(20,r7),r13
3:
        .rept   4
        mov     r9,r0
        shlr16  r0
        mov     r8,r1
        and     r13,r0
        shlr16  r1
        and     r12,r1
        add     r1,r0
        mov.b   @(r0,r5),r2
        add     r10,r8
        extu.b  r2,r1
        shll8   r2
        or      r1,r2
        mov.w   r2,@r4
        add     r11,r9
        add     #2,r4
        .endr
        dt      r6
        bf      3b
        mov.l   r8,@r7
        mov.l   r9,@(4,r7)
        mov.l   @r15+,r13
        mov.l   @r15+,r12
        mov.l   @r15+,r11
        mov.l   @r15+,r10
        mov.l   @r15+,r9
        rts
        mov.l   @r15+,r8

! void floorrow(u8*d, const Row*row, const FSeg*segs, int nseg)   a whole row; FSeg = {s16 blocks of 8, s16 row offset in bytes, s32 x-160}
        .align  4
        .global _floorrow
_floorrow:
        mov.l   r8,@-r15
        mov.l   r9,@-r15
        mov.l   r10,@-r15
        mov.l   r11,@-r15
        mov.l   r12,@-r15
        mov.l   r13,@-r15
        mov.l   r14,@-r15
        mov.l   r5,@-r15
1:
        mov.w   @(2,r6),r0
        mov.l   @r15,r14
        add     r0,r14                  ! this block's texture row
        mov.l   @(4,r6),r1
        mov.l   @(12,r14),r10           ! du
        mov.l   @(16,r14),r11           ! dv
        mul.l   r1,r10
        mov.l   @(4,r14),r8
        sts     macl,r2
        add     r2,r8
        mul.l   r1,r11
        mov.l   @(8,r14),r9
        sts     macl,r2
        add     r2,r9
        mov.w   @(20,r14),r0
        extu.w  r0,r12
        mov.w   @(22,r14),r0
        extu.w  r0,r13
        mov.l   @r14,r5
        mov.w   @r6,r14                 ! count
2:
        .rept   4
        mov     r9,r0
        shlr16  r0
        mov     r8,r1
        and     r13,r0
        shlr16  r1
        and     r12,r1
        add     r1,r0
        mov.b   @(r0,r5),r2
        add     r10,r8
        add     r11,r9
        mov     r9,r0
        shlr16  r0
        mov     r8,r1
        and     r13,r0
        shlr16  r1
        and     r12,r1
        add     r1,r0
        mov.b   @(r0,r5),r3
        add     r10,r8
        shll8   r2
        extu.b  r3,r3
        or      r3,r2
        mov.w   r2,@r4
        add     r11,r9
        add     #2,r4
        .endr
        dt      r14
        bf      2b
        dt      r7
        bf/s    1b
        add     #8,r6
        add     #4,r15
        mov.l   @r15+,r14
        mov.l   @r15+,r13
        mov.l   @r15+,r12
        mov.l   @r15+,r11
        mov.l   @r15+,r10
        mov.l   @r15+,r9
        rts
        mov.l   @r15+,r8

! void floorrowh(u8*d, const Row*row, const FSeg*segs, int nseg)   a whole row; FSeg = {s16 blocks of 8, s16 row offset in bytes, s32 x-160}
        .align  4
        .global _floorrowh
_floorrowh:
        mov.l   r8,@-r15
        mov.l   r9,@-r15
        mov.l   r10,@-r15
        mov.l   r11,@-r15
        mov.l   r12,@-r15
        mov.l   r13,@-r15
        mov.l   r14,@-r15
        mov.l   r5,@-r15
1:
        mov.w   @(2,r6),r0
        mov.l   @r15,r14
        add     r0,r14                  ! this block's texture row
        mov.l   @(4,r6),r1
        mov.l   @(12,r14),r10           ! du
        mov.l   @(16,r14),r11           ! dv
        mul.l   r1,r10
        mov.l   @(4,r14),r8
        sts     macl,r2
        add     r2,r8
        mul.l   r1,r11
        mov.l   @(8,r14),r9
        sts     macl,r2
        add     r2,r9
        mov.w   @(20,r14),r0
        extu.w  r0,r12
        mov.w   @(22,r14),r0
        extu.w  r0,r13
        mov.l   @r14,r5
        mov.w   @r6,r14                 ! count
        shll    r10
        shll    r11
2:
        .rept   4
        mov     r9,r0
        shlr16  r0
        mov     r8,r1
        and     r13,r0
        shlr16  r1
        and     r12,r1
        add     r1,r0
        mov.b   @(r0,r5),r2
        add     r10,r8
        extu.b  r2,r1
        shll8   r2
        or      r1,r2
        mov.w   r2,@r4
        add     r11,r9
        add     #2,r4
        .endr
        dt      r14
        bf      2b
        dt      r7
        bf/s    1b
        add     #8,r6
        add     #4,r15
        mov.l   @r15+,r14
        mov.l   @r15+,r13
        mov.l   @r15+,r12
        mov.l   @r15+,r11
        mov.l   @r15+,r10
        mov.l   @r15+,r9
        rts
        mov.l   @r15+,r8
