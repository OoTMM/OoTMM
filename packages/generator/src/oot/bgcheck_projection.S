#include <combo.h>

/* Only the first two vertex indices carry flags. */
PATCH_START 0x8002b824
    addiu t0,a0,6
    li t1,8191
again:
    lhu t2,2(a0)
    addiu a0,a0,2
    and t2,t2,t1
    sll t3,t2,1
    addu t2,t3,t2
    sll t2,t2,1
    addu t2,t2,a1
    lh t3,0(t2)
    lh t4,2(t2)
    lh t5,4(t2)
    mtc1 t3,$f0
    mtc1 t4,$f2
    mtc1 t5,$f4
    cvt.s.w $f0,$f0
    cvt.s.w $f2,$f2
    cvt.s.w $f4,$f4
    addiu t3,a0,2
    swc1 $f0,0(a2)
    swc1 $f2,4(a2)
    bne t3,t0,2f
     swc1 $f4,8(a2)
    li t1,65535
2:
    bne a0,t0,again
     addiu a2,a2,12
    jr ra
     nop
PATCH_END

/* Preserve rounding when expanding the projected triangle bounds. */
.macro Project axis,i,j
PATCH_START \axis
.if \i == 8
li t0,2
.elseif \i == 4
li t0,1
.else
li t0,0
.endif
lwc1 $f0,\i(a0)
lwc1 $f2,\j(a0)
lwc1 $f4,\i(a1)
lwc1 $f6,\j(a1)
lwc1 $f8,\i(a2)
j testPoint
 lwc1 $f10,\j(a2)
PATCH_END
.endm

Project 0x800a782c,0,4
Project 0x800a719c,4,8
Project 0x800a6a28,8,0

.text
.align 2

testPoint:
    mtc1 a3,$f12
    lwc1 $f14,16(sp)
    lwc1 $f16,24(sp)
    move v0,zero
/* Reject points beyond all three expanded vertex coordinates. */
.macro bounds a,b,c,p
    sub.s $f18,\a,$f16
    c.lt.s \p,$f18
    nop
    bc1f 4f
     sub.s $f18,\b,$f16
    c.lt.s \p,$f18
    nop
    bc1f 4f
     sub.s $f18,\c,$f16
    c.lt.s \p,$f18
    nop
    bc1t reject
     nop
4:
    add.s $f18,\a,$f16
    c.lt.s $f18,\p
    nop
    bc1f 5f
     add.s $f18,\b,$f16
    c.lt.s $f18,\p
    nop
    bc1f 5f
     add.s $f18,\c,$f16
    c.lt.s $f18,\p
    nop
    bc1t reject
     nop
5:
.endm
    bounds $f0,$f4,$f8,$f12
    bounds $f2,$f6,$f10,$f14
    mul.s $f16,$f16,$f16
    sub.s $f0,$f0,$f12
    sub.s $f2,$f2,$f14
    sub.s $f4,$f4,$f12
    sub.s $f6,$f6,$f14
    sub.s $f8,$f8,$f12
    sub.s $f10,$f10,$f14
.macro vertex a,b
    mul.s $f12,\a,\a
    mul.s $f14,\b,\b
    add.s $f12,$f12,$f14
    c.lt.s $f12,$f16
    nop
    bc1t accept
     nop
.endm
    vertex $f0,$f2
    vertex $f4,$f6
    vertex $f8,$f10
    mul.s $f12,$f0,$f6
    mul.s $f14,$f2,$f4
    mul.s $f18,$f4,$f10
    mul.s $f16,$f6,$f8
    sub.s $f12,$f12,$f14
    mul.s $f8,$f8,$f2
    mul.s $f10,$f10,$f0
    sub.s $f14,$f18,$f16
    lwc1 $f0,20(sp)
    sub.s $f16,$f8,$f10
    neg.s $f2,$f0
    c.le.s $f12,$f0
    nop
    bc1f other
     nop
    c.le.s $f14,$f0
    nop
    bc1f other
     nop
    c.le.s $f16,$f0
    nop
    bc1t accept
     nop
other:
    c.le.s $f2,$f12
    nop
    bc1f slow
     nop
    c.le.s $f2,$f14
    nop
    bc1f slow
     nop
    c.le.s $f2,$f16
    nop
    bc1f slow
     nop
accept:
    li v0,1
reject:
    jr ra
     nop
slow:
    /* Pass original vertices and axis to edge tests. */
    addiu sp,sp,-48
    sw ra,44(sp)
    lw t1,64(sp)
    lw t2,72(sp)
    lw t3,76(sp)
    sw t1,16(sp)
    sw t2,24(sp)
    sw t3,28(sp)
    jal BgCheck_ProjectEdges
     sw t0,32(sp)
    lw ra,44(sp)
    jr ra
     addiu sp,sp,48
