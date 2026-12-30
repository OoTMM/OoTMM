#include <combo.h>

/* Entry +8 returns 2 only for same-side misses. */
PATCH_START 0x8002bcac

    b line
     move t4,zero
    li t4,2
line:
    lh t0,8(a0)
    lh t1,10(a0)
    lh t2,12(a0)
    lh t3,14(a0)
    mtc1 t0,$f0
    mtc1 t1,$f2
    mtc1 t2,$f4
    mtc1 t3,$f6
    cvt.s.w $f0,$f0
    cvt.s.w $f2,$f2
    cvt.s.w $f4,$f4
    cvt.s.w $f6,$f6
    lui t0,0x8010
    lwc1 $f8,0x6a80(t0)
    lwc1 $f10,0(a2)
    lwc1 $f12,4(a2)
    mul.s $f18,$f0,$f10
    lwc1 $f10,0(a3)
    mul.s $f12,$f2,$f12
    lwc1 $f14,4(a3)
    mul.s $f16,$f0,$f10
    lwc1 $f10,8(a2)
    add.s $f18,$f18,$f12
    mul.s $f14,$f2,$f14
    lwc1 $f12,8(a3)
    mul.s $f10,$f4,$f10
    add.s $f16,$f16,$f14
    mul.s $f12,$f4,$f12
    add.s $f18,$f18,$f10
    mtc1 zero,$f14
    add.s $f16,$f16,$f12
    mul.s $f18,$f18,$f8
    mul.s $f16,$f16,$f8
    add.s $f18,$f18,$f6
    add.s $f16,$f16,$f6
    lw t2,20(sp)
    c.lt.s $f18,$f14
    nop
    bc1t negative
     sub.s $f2,$f18,$f16
    c.le.s $f14,$f16
    nop
    bc1f maybe
     lwc1 $f10,0x6a88(t0)
miss:
    jr ra
     move v0,t4
negative:
    c.lt.s $f16,$f14
    nop
    bc1t miss
     lwc1 $f10,0x6a88(t0)
    beqz t2,maybe
     move t4,zero
    c.lt.s $f14,$f16
    nop
    bc1t miss
     nop
maybe:
    move t4,zero
    abs.s $f0,$f2
    nop
    c.lt.s $f0,$f10
    nop
    bc1t miss
     nop
    div.s $f8,$f18,$f2
    j BgCheck_Crossing
     nop
PATCH_END

.text
.align 2
/* Store the plane intersection even on triangle misses. */
BgCheck_Crossing:
    lwc1 $f0,0(a2)
    lwc1 $f2,4(a2)
    lwc1 $f4,8(a2)
    lwc1 $f6,0(a3)
    lwc1 $f10,4(a3)
    lwc1 $f12,8(a3)
    sub.s $f6,$f6,$f0
    sub.s $f10,$f10,$f2
    sub.s $f12,$f12,$f4
    mul.s $f6,$f6,$f8
    lw a2,16(sp)
    mul.s $f10,$f10,$f8
    lw a3,24(sp)
    mul.s $f12,$f12,$f8
    add.s $f0,$f6,$f0
    add.s $f2,$f10,$f2
    add.s $f4,$f12,$f4
    swc1 $f0,0(a2)
    swc1 $f2,4(a2)
    j BgCheck_TestPoint
     swc1 $f4,8(a2)

/* Check shared height bounds first when Y projection is excluded. */
.globl BgCheck_TestPoint
BgCheck_TestPoint:
    lhu t0,2(a0)
    lhu t1,4(a0)
    lhu t2,6(a0)
    andi t0,t0,8191
    andi t1,t1,8191
    lh t7,10(a0)
.macro loadY idx,y
    sll t3,\idx,1
    addu \idx,t3,\idx
    sll \idx,\idx,1
    addu \idx,\idx,a1
    lh t3,2(\idx)
    mtc1 t3,\y
    cvt.s.w \y,\y
.endm
    loadY t0,$f0
    loadY t1,$f2
    loadY t2,$f4
    addiu t7,t7,16383
    andi t7,t7,65535
    sltiu t7,t7,32767
    mtc1 a3,$f6
    beqz t7,within
     lwc1 $f8,4(a2)
    sub.s $f10,$f0,$f6
    c.lt.s $f8,$f10
    sub.s $f10,$f2,$f6
    bc1f upper
     nop
    c.lt.s $f8,$f10
    sub.s $f10,$f4,$f6
    bc1f upper
     nop
    c.lt.s $f8,$f10
    nop
    bc1t outside
     nop
upper:
    add.s $f10,$f0,$f6
    c.lt.s $f10,$f8
    add.s $f10,$f2,$f6
    bc1f within
     nop
    c.lt.s $f10,$f8
    add.s $f10,$f4,$f6
    bc1f within
     nop
    c.lt.s $f10,$f8
    nop
    bc1t outside
     nop
within:
    addiu sp,sp,-80
    sw ra,76(sp)
    sw a0,68(sp)
    sw a2,72(sp)
    sw a3,24(sp)
    sw zero,20(sp)
    lui t3,0x3f80
    sw t3,28(sp)
    swc1 $f0,36(sp)
    swc1 $f2,48(sp)
    swc1 $f4,60(sp)
    j testAxes
     move t4,a0
outside:
    jr ra
     move v0,zero
testAxes:
.macro loadXZ idx,off
    lh t3,0(\idx)
    lh t5,4(\idx)
    mtc1 t3,$f0
    mtc1 t5,$f2
    cvt.s.w $f0,$f0
    cvt.s.w $f2,$f2
    swc1 $f0,\off(sp)
    swc1 $f2,\off+8(sp)
.endm
    loadXZ t0,32
    loadXZ t1,44
    loadXZ t2,56
    move t5,a2
    move v0,zero
.macro project n,u,v,func
    lh t0,\n(t4)
    addiu t0,t0,16383
    andi t0,t0,65535
    sltiu t0,t0,32767
    bnez t0,3f
     lw a3,\u(t5)
    lw t0,\v(t5)
    addiu a0,sp,32
    addiu a1,sp,44
    sw t0,16(sp)
    jal \func
     addiu a2,sp,56
.if \n != 12
    bnez v0,exitPoint
     lw t4,68(sp)
    lw t5,72(sp)
.endif
3:
.endm
    project 8,4,8,Math3D_TriChkPointParaXImpl
    project 10,8,0,Math3D_TriChkPointParaYImpl
    project 12,0,4,Math3D_TriChkPointParaZImpl
exitPoint:
    lw ra,76(sp)
    jr ra
     addiu sp,sp,80

/* Preserve the engine's first-vertex shortcut for +/-32767. */
PATCH_START 0x8002b564
    lhu t0,2(a0)
    lh t1,10(a0)
    andi t0,t0,8191
.macro getY idx,dst
    sll t3,\idx,1
    addu t3,t3,\idx
    sll t3,t3,1
    addu t3,t3,a1
    lh \dst,2(t3)
.endm
    getY t0,v0
    li t2,32767
    beq t1,t2,finish
     li t2,-32767
    beq t1,t2,finish
     lhu t0,4(a0)
    andi t0,t0,8191
    getY t0,t1
    lhu t0,6(a0)
    slt t2,t1,v0
    bnezl t2,2f
     move v0,t1
2:
    getY t0,t1
    slt t2,t1,v0
    bnezl t2,finish
     move v0,t1
finish:
    jr ra
     nop
PATCH_END

PATCH_START 0x80033608
    j BgCheck_MovingLineTest
     nop
PATCH_END

.text
.align 2
/* Validate the head and require descending node indices. */
BgCheck_MovingLineTest:
    lw t0,12(a0)
    lw t1,8(a0)
    lhu t0,0(t0)
    lw t2,0x13fc(t1)
    lw t3,0x1400(t1)
    sltu t2,t0,t2
    sltu t3,t0,t3
    and t2,t2,t3
    li t3,65535
    beq t0,t3,empty
     nop
    beqz t2,empty
     nop
    addiu sp,sp,-88
    sw ra,84(sp)
    sw s8,80(sp)
    sw s7,76(sp)
    sw s6,72(sp)
    sw s5,68(sp)
    sw s4,64(sp)
    sw s3,60(sp)
    sw s2,56(sp)
    sw s1,52(sp)
    sw s0,48(sp)
    move s0,a0
    move s1,t0
    lw s2,0x13f8(t1)
    lw s3,0x13f0(t1)
    lw s4,0x1408(t1)
    lhu s5,4(s0)
    move s6,zero
    move s7,zero
    sll s5,s5,13
    addiu t0,sp,32
    sw t0,16(sp)
    lw t1,40(s0)
    sw t1,24(sp)
    sll t0,s1,2
node:
    addu t0,t0,s2
    lhu t1,0(t0)
    lhu t2,2(t0)
    slt t3,t1,s4
    beqz t3,done
     sll t1,t1,4
    addiu t4,t2,1
    andi t4,t4,65535
    sltu t3,s1,t4
    bnez t3,done
     move s1,t2
    addu s8,s3,t1
    lhu t0,2(s8)
    and t0,t0,s5
    bnez t0,advance
     nop
    beqz s6,test
     lw t0,8(s0)
    /* Reuse same-side misses only for identical normals and distances. */
    ulw t0,8(s8)
    ulw t1,8(s6)
    bne t0,t1,test
     lw t0,8(s0)
    ulw t0,12(s8)
    ulw t1,12(s6)
    beq t0,t1,advance
     lw t0,8(s0)
test:
    lw t1,32(s0)
    move a0,s8
    lw a1,0x13f4(t0)
    lw a2,16(s0)
    lw a3,20(s0)
    jal BgCheck_MovingTriangle
     sw t1,20(sp)
    li t0,2
    beql v0,t0,advance
     move s6,s8
    beqz v0,advance
     lw a0,16(s0)
    jal Math3D_Vec3fDistSq
     addiu a1,sp,32
    lw t0,36(s0)
    lwc1 $f2,0(t0)
    c.lt.s $f0,$f2
    lw t1,24(s0)
    bc1f advance
     lw t2,20(s0)
    swc1 $f0,0(t0)
    lw t0,28(s0)
    lw t3,32(sp)
    lw t4,36(sp)
    lw t5,40(sp)
    sw t3,0(t1)
    sw t4,4(t1)
    sw t5,8(t1)
    sw t3,0(t2)
    sw t4,4(t2)
    sw t5,8(t2)
    /* A closer hit invalidates the cached plane. */
    sw s8,0(t0)
    move s6,zero
    li s7,1
advance:
    li t3,65535
next:
    bne s1,t3,node
     sll t0,s1,2
done:
    move v0,s7
    lw ra,84(sp)
    lw s8,80(sp)
    lw s7,76(sp)
    lw s6,72(sp)
    lw s5,68(sp)
    lw s4,64(sp)
    lw s3,60(sp)
    lw s2,56(sp)
    lw s1,52(sp)
    lw s0,48(sp)
    jr ra
     addiu sp,sp,88
empty:
    jr ra
     move v0,zero
