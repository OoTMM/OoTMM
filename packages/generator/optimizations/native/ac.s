.set noreorder
.set noat
.set mips3
.text
 addiu $sp,$sp,-48
 sw $s0,32($sp)
 sw $s1,36($sp)
 sw $ra,40($sp)
 lui $t0,1
 ori $t0,$t0,0x8884
 addu $t0,$t0,$a0
 bne $a1,$t0,list
  addiu $s0,$a1,208
 lui $s0,%hi(AC_LIST)
 addiu $s0,$s0,%lo(AC_LIST)
list:
 move $s1,$s0
reload:
 lw $t1,204($a1)
 lbu $t2,16($a2)
 sll $t1,$t1,2
 addu $t1,$t1,$s0
 andi $t3,$t2,56
next:
 sltu $t4,$s1,$t1
 beqz $t4,end
  nop
 lw $a3,0($s1)
 beqz $a3,next
  addiu $s1,$s1,4
 lbu $t4,17($a3)
 and $t5,$t4,$t3
 beqz $t5,next
  andi $t4,$t4,1
 beqz $t4,next
  lw $t5,0($a3)
 beq $a3,$a2,next
  andi $t6,$t2,64
 beqz $t5,pair
  nop
 lw $t7,312($t5)
 beqz $t7,next
  nop
 bnez $t6,pair
  lw $t8,0($a2)
 beq $t8,$t5,next
  nop
pair:
 lbu $v0,21($a2)
 lbu $v1,21($a3)
 sll $t7,$v0,2
 addu $t7,$t7,$v0
 addu $t7,$t7,$v1
 sll $t7,$t7,2
 lui $t8,0x801c
 addu $t7,$t7,$t8
 lw $v1,-23620($t7)
 sw $a0,16($sp)
 sw $a1,20($sp)
 jalr $v1
  sw $a2,24($sp)
 lw $a0,16($sp)
 lw $a1,20($sp)
 b reload
  lw $a2,24($sp)
end:
 lw $ra,40($sp)
 lw $s1,36($sp)
 lw $s0,32($sp)
 jr $ra
  addiu $sp,$sp,48
