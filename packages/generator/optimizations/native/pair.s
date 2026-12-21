.set noreorder
.set noat
.set mips3
.section .pair,"ax"
 sll $s2,$s0,2
 addu $s2,$s2,$s1
reload:
 lw $t0,448($a1)
 lbu $t1,18($a2)
 lbu $t2,19($a2)
 lbu $t3,21($a2)
 lw $t4,0($a2)
 sll $t0,$t0,2
 addu $t0,$t0,$s1
 andi $t1,$t1,56
 andi $t5,$t2,56
 sll $t6,$t3,2
 addu $t6,$t6,$t3
 sll $t6,$t6,2
 addu $t6,$t6,$s3
 li $t7,1
 bne $t3,$t7,test
  nop
 lh $t8,70($a2)
 lh $t9,64($a2)
test:
 sltu $v0,$s2,$t0
 beqz $v0,done
  nop
 lw $a3,0($s2)
 beqz $a3,test
  addiu $s2,$s2,4
 lbu $v0,21($a3)
 bne $t3,$t7,check
  lbu $v1,18($a3)
 bne $v0,$t7,check
  nop
 lh $at,70($a3)
 lh $v1,64($a3)
 subu $at,$at,$t8
 addu $v1,$v1,$t9
 addu $at,$at,$v1
 sll $v1,$v1,1
 sltu $at,$v1,$at
 bnez $at,test
  lbu $v1,18($a3)
check:
 andi $at,$v1,1
 beqz $at,test
  and $at,$v1,$t5
 beqz $at,test
  lbu $v1,19($a3)
 and $at,$v1,$t1
 beqz $at,test
  lw $at,0($a3)
 beq $at,$t4,test
  sll $at,$v1,1
 andi $at,$at,4
 and $at,$at,$t2
 bnez $at,test
  srl $at,$v1,1
 andi $at,$at,2
 and $at,$at,$t2
 bnez $at,test
  sll $v0,$v0,2
 addu $v0,$v0,$t6
 lw $v0,0($v0)
 beqz $v0,test
  sw $a2,16($sp)
 sw $a1,52($sp)
 jalr $v0
  sw $a0,48($sp)
 lw $a0,48($sp)
 lw $a1,52($sp)
 b reload
  lw $a2,16($sp)
done:
 j 0x80000000
  nop
.section .sine,"ax"
 srl $v0,$a0,3
 andi $v1,$a0,0x4000
 bnezl $v1,1f
  xori $v0,$v0,0x7fe
1:
 andi $v0,$v0,0x7fe
 lui $v1,0x8009
 addu $v1,$v1,$v0
 lh $v0,0x75e0($v1)
 andi $v1,$a0,0x8000
 bnezl $v1,2f
  subu $v0,$zero,$v0
2:
 jr $ra
  nop