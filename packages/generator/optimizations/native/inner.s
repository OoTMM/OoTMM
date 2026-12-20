.set noreorder
.set noat
.set mips3
.section .sign,"ax"
 lw $t0,0($a0)
 lw $t1,8($a0)
 lw $t2,12($a0)
 lh $v0,8($t0)
 lh $v1,10($t0)
 mtc1 $v0,$f0
 mtc1 $v1,$f2
 lh $v0,12($t0)
 cvt.s.w $f0,$f0
 lh $v1,14($t0)
 cvt.s.w $f2,$f2
 mtc1 $v0,$f4
 mtc1 $v1,$f6
 lwc1 $f8,0($t1)
 cvt.s.w $f4,$f4
 lwc1 $f10,0($t2)
 cvt.s.w $f6,$f6
 mul.s $f18,$f0,$f8
 lwc1 $f8,4($t1)
 mul.s $f12,$f0,$f10
 lwc1 $f10,4($t2)
 mul.s $f8,$f2,$f8
 lui $t3,0x801e
 mul.s $f10,$f2,$f10
 lwc1 $f0,8($t1)
 add.s $f18,$f18,$f8
 lwc1 $f2,8($t2)
 add.s $f12,$f12,$f10
 mul.s $f0,$f4,$f0
 lwc1 $f8,-12992($t3)
 mul.s $f2,$f4,$f2
 lwc1 $f10,-12988($t3)
 add.s $f18,$f18,$f0
 mtc1 $zero,$f14
 add.s $f12,$f12,$f2
 mul.s $f18,$f18,$f8
 mul.s $f12,$f12,$f10
 move $v0,$zero
 add.s $f18,$f6,$f18
 add.s $f12,$f6,$f12
 c.lt.s $f18,$f14
 nop
 bc1t neg
  nop
 c.lt.s $f12,$f14
 nop
 bc1t slow
  nop
 jr $ra
  nop
neg:
 c.lt.s $f12,$f14
 nop
 bc1f slow
  nop
 jr $ra
  nop
slow:
 addiu $sp,$sp,-80
 sw $s0,40($sp)
 move $s0,$a0
 sw $ra,44($sp)
 sw $t0,56($sp)
 lui $at,0x801f
 j 0x800c08f8
  swc1 $f6,-9308($at)