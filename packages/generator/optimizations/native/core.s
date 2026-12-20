.set noreorder
.set noat
.set mips3
.section .regslot,"ax"
 move $t0,$zero
 lw $t8,44($sp)
 li $a0,50
 move $v1,$t8
1:
 lhu $v0,0x138c($v1)
 andi $t6,$v0,1
 beqz $t6,2f
  ori $t7,$v0,1
 addiu $t0,$t0,1
 bne $t0,$a0,1b
  addiu $v1,$v1,2
 .word 0x1000001b
  li $v0,50
2:
 lbu $t6,1($t8)
 sh $t7,0x138c($v1)
 sltu $t6,$t0,$t6
 bnez $t6,3f
  addiu $t7,$t0,1
 sb $t7,1($t8)
3:
 li $t7,100
 multu $t7,$t0
 mflo $t9
 nop