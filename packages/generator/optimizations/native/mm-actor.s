.set noreorder
.set noat
.set mips3

.section .actorDistance,"ax"
 lw $t0,40($sp)
 lwc1 $f6,36($s0)
 lw $t0,20($t0)
 lwc1 $f10,44($s0)
 lwc1 $f4,36($t0)
 lwc1 $f8,44($t0)
 sub.s $f12,$f4,$f6
 sub.s $f14,$f8,$f10
 mul.s $f16,$f12,$f12
 lwc1 $f4,40($t0)
 mul.s $f18,$f14,$f14
 lwc1 $f6,40($s0)
 sub.s $f0,$f4,$f6
 add.s $f2,$f16,$f18
 swc1 $f0,156($s0)
 sqrt.s $f2,$f2
 mul.s $f8,$f0,$f0
 jal 0x800b6e28
  swc1 $f2,152($s0)

.section .actorVectors,"ax"
.macro pair offset,target
 addiu $a0,$a0,\offset
 j \target
  addiu $a1,$a1,\offset
 .space 32
.endm
.macro point target
 j \target
  addiu $a0,$a0,0x24
 .space 28
.endm
 pair 0x24,0x800ffa60
 pair 0x3c,0x800ffa60
 point 0x800ffa60
 pair 0x24,0x800ffa94
 pair 0x3c,0x800ffa94
 point 0x800ffa94
 pair 0x24,0x800ff884
 point 0x800ff884

 addiu $a0,$a0,0x24
 j 0x800ff92c
  addiu $a1,$a1,0x24
 mul.s $f6,$f2,$f2
 add.s $f10,$f6,$f8
 j 0x8017fee4
  swc1 $f10,148($s0)
 .space 16
 point 0x800ff92c

.section .vectorYaw,"ax"
 lwc1 $f4,0($a1)
 lwc1 $f6,0($a0)
 lwc1 $f8,8($a1)
 lwc1 $f10,8($a0)
 sub.s $f12,$f4,$f6
 j 0x8017fee4
  sub.s $f14,$f8,$f10

.section .matrixPut,"ax"
 move $a1,$a0
 lui $a0,0x8020
 j 0x80181cdc
  lw $a0,-16892($a0)

.section .setupDL,"ax"
 j 0x8012bf3c
  nop

.section .matrixAlloc,"ax"
 lw $a1,0x2b4($a0)
 lui $t0,0x8020
 addiu $a1,$a1,-64
 sw $a1,0x2b4($a0)
 j 0x801817fc
  lw $a0,-16892($t0)
 .space 20
 move $a2,$a1
 lw $a1,0x2b4($a2)
 addiu $a1,$a1,-64
 j 0x801817fc
  sw $a1,0x2b4($a2)

.section .actorCull,"ax"
 addiu $a2,$a1,0xec
 j 0x800ba2fc
  lw $a3,0xf8($a1)

.section .project,"ax"
 lwc1 $f0,0($a1)
 lwc1 $f2,4($a1)
 lwc1 $f4,8($a1)
.macro rows offset
 lwc1 $f6,\offset($a0)
 lwc1 $f8,\offset+4($a0)
 lwc1 $f10,\offset+16($a0)
 mul.s $f6,$f0,$f6
 lwc1 $f12,\offset+20($a0)
 mul.s $f8,$f0,$f8
 lwc1 $f14,\offset+32($a0)
 mul.s $f10,$f2,$f10
 lwc1 $f16,\offset+36($a0)
 mul.s $f12,$f2,$f12
 lwc1 $f18,\offset+48($a0)
 mul.s $f14,$f4,$f14
 add.s $f6,$f6,$f10
 mul.s $f16,$f4,$f16
 add.s $f8,$f8,$f12
 lwc1 $f10,\offset+52($a0)
 add.s $f6,$f6,$f14
 add.s $f8,$f8,$f16
 add.s $f6,$f18,$f6
 add.s $f8,$f10,$f8
.endm
 rows 0
 swc1 $f6,0($a2)
 swc1 $f8,4($a2)
 rows 8
 swc1 $f6,8($a2)
 jr $ra
  swc1 $f8,0($a3)

.section .skinAlloc,"ax"
 lw $t0,0x2b4($a0)
 addiu $t0,$t0,-64
 beqz $t0,1f
  sw $t0,0x2b4($a0)
 move $a0,$a1
 j 0x801817fc
  move $a1,$t0
1:
 jr $ra
  move $v0,$zero

.section .matrixGet,"ax"
 lui $a1,0x8020
 j 0x80181cdc
  lw $a1,-16892($a1)
