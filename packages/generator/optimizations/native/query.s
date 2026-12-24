.set noreorder
.set noat
.set mips3
.section .water,"ax"
 move $t0,$zero
 move $t1,$a1
 addiu $t4,$a1,84
scan:
 lhu $t8,5084($t1)
 li $t9,1
 andi $t8,$t8,5
 bne $t8,$t9,next
  addiu $t4,$t4,100
 lw $t5,-96($t4)
 addiu $a0,$t4,-100
 lhu $t8,36($t5)
 move $t2,$a0
 beqz $t8,next
  nop
 lw $t9,40($t5)
 nop
 bnez $t9,boxes
  nop
next:
 j 0x800ca194
  nop
 .org 0x5c
boxes:

.section .angle,"ax"
 mtc1 $zero,$f0
 mfc1 $t0,$f12
 c.eq.s $f12,$f0
 mfc1 $t1,$f14
 bc1t zeroX
  abs.s $f2,$f12
 c.eq.s $f14,$f0
 abs.s $f4,$f14
 bc1t zeroY
  nop
 c.lt.s $f4,$f2
 lui $t4,0x4480
 bc1t swapped
  mtc1 $t4,$f6
 div.s $f8,$f2,$f4
 b sample
  move $t2,$zero
swapped:
 div.s $f8,$f4,$f2
 li $t2,0x4000
sample:
 mul.s $f8,$f8,$f6
 lui $v0,0x801d
 trunc.w.s $f10,$f8
 mfc1 $t3,$f10
 li $t4,0x8000
 sll $t3,$t3,1
 addu $v0,$v0,$t3
 lhu $v0,0x15d0($v0)
 bnezl $t2,1f
  subu $v0,$t2,$v0
1:
 bltzl $t1,2f
  subu $v0,$t4,$v0
2:
 bltzl $t0,wrap
  subu $v0,$zero,$v0
wrap:
 sll $v0,$v0,16
 jr $ra
  sra $v0,$v0,16
zeroY:
 sra $t0,$t0,31
 ori $t0,$t0,1
 jr $ra
  sll $v0,$t0,14
zeroX:
 c.le.s $f0,$f14
 move $v0,$zero
 bc1fl 4f
  li $v0,-32768
4:
 jr $ra
  nop
