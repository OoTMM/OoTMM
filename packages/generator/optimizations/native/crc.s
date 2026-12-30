.set noreorder
.set noat
.set mips3
.text
 move $a2,$zero
 li $v1,-1
 beqz $a1,out
  addu $v0,$a0,$a2
loop:
 lbu $v0,0($v0)
 lui $a3,%hi(MM_CRC_TABLE)
 xor $v0,$v1,$v0
 andi $v0,$v0,255
 sll $v0,$v0,2
 addu $v0,$a3,$v0
 lw $v0,%lo(MM_CRC_TABLE)($v0)
 addiu $a2,$a2,1
 srl $v1,$v1,8
 xor $v1,$v1,$v0
 bne $a2,$a1,loop
  addu $v0,$a0,$a2
out:
 jr $ra
  nor $v0,$v1,$zero
