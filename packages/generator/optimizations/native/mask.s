.set noreorder
.set noat
.set mips3
.text
 beqz $a0,done
  move $v0,$zero
 lui $t0,%hi(LOADED)
 lui $t1,%hi(TABLES)
 lw $t2,%lo(LOADED)($t0)
 lw $t3,%lo(TABLES)($t1)
 bne $t2,$t3,original
  srl $t4,$a0,16
 beqz $t2,original
  xor $t4,$t4,$a0
 srl $t5,$t4,8
 xor $t4,$t4,$t5
 srl $t5,$t4,4
 xor $t4,$t4,$t5
 andi $t4,$t4,15
 sll $t5,$t4,1
 addu $t4,$t4,$t5
 sll $t4,$t4,2
 lui $t5,%hi(MASK_CACHE)
 addu $t4,$t4,$t5
 addiu $t4,$t4,%lo(MASK_CACHE)
 lw $t5,0($t4)
 lw $t6,4($t4)
 bne $t5,$a0,miss
  nop
 beq $t6,$t2,done
  lw $v0,8($t4)
miss:
 addiu $sp,$sp,-32
 sw $ra,28($sp)
 sw $a0,24($sp)
 sw $t4,20($sp)
 jal MASK_BODY
  sw $t2,16($sp)
 lw $t4,20($sp)
 lw $t2,16($sp)
 lw $a0,24($sp)
 lw $ra,28($sp)
 sw $v0,8($t4)
 sw $t2,4($t4)
 sw $a0,0($t4)
 addiu $sp,$sp,32
done:
 jr $ra
  nop
original:
 j MASK_BODY
  nop
