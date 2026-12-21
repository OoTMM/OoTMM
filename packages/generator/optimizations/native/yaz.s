.set noreorder
.set noat
.set mips3
.text
.globl decode
decode:
 lw $t0,0($a0)
 lui $t1,0x5961
 ori $t1,$t1,0x7a30
 bne $t0,$t1,invalid
  li $v0,-1
 addiu $sp,$sp,-32
 sw $ra,28($sp)
 sw $s0,24($sp)
 sw $s1,20($sp)
 lw $s1,4($a0)
 addiu $a0,$a0,16
 move $s0,$a1
 addu $s1,$s1,$a1
 beq $s1,$s0,done
  nop
group:
 lui $t0,0x800a
 lw $t1,-16868($t0)
 sltu $t1,$t1,$a0
 beqz $t1,have
  lw $t2,-16872($t0)
 beqz $t2,have
  nop
 jal 0x80080ed0
  nop
 move $a0,$v0
have:
 lbu $t3,0($a0)
 li $t4,8
 addiu $a0,$a0,1
token:
 andi $t0,$t3,128
 beqz $t0,match
  lbu $t1,0($a0)
 sb $t1,0($s0)
 addiu $a0,$a0,1
 addiu $s0,$s0,1
next:
 beq $s0,$s1,done
  addiu $t4,$t4,-1
 bnez $t4,token
  sll $t3,$t3,1
 b group
  nop
match:
 lbu $t2,1($a0)
 andi $t5,$t1,15
 sll $t5,$t5,8
 addu $t5,$t5,$t2
 subu $t5,$s0,$t5
 srl $t1,$t1,4
 addiu $a0,$a0,2
 bnez $t1,short
  addiu $t1,$t1,-1
 lbu $t1,0($a0)
 addiu $a0,$a0,1
 addiu $t1,$t1,15
short:
 lbu $t0,-1($t5)
 sb $t0,0($s0)
 lbu $t0,0($t5)
 sb $t0,1($s0)
 lbu $t0,1($t5)
 sb $t0,2($s0)
 addiu $s0,$s0,3
 beqz $t1,next
  addiu $t5,$t5,2
 addu $t2,$s0,$t1
loop:
 lbu $t0,0($t5)
 addiu $s0,$s0,1
 sb $t0,-1($s0)
 bne $s0,$t2,loop
  addiu $t5,$t5,1
 b next
  nop
done:
 lui $t0,0x800a
 sw $s1,-16864($t0)
 lw $ra,28($sp)
 lw $s1,20($sp)
 lw $s0,24($sp)
 move $v0,$zero
 addiu $sp,$sp,32
invalid:
 jr $ra
  nop
