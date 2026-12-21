.set noreorder
.set noat
.set mips3
.text
 lhu $v0,164($s0)
 lui $t0,0x8012
 lw $t1,-18128($t0)
 li $t2,0x4f
 bne $v0,$t2,normal
  li $t2,4
 beq $t1,$t2,base
  li $a3,1000
 b base
  li $a3,1150
normal:
 li $t2,0x17
 beq $v0,$t2,base
  li $a3,1050
 li $t2,0x19
 beq $v0,$t2,base
  li $t2,0x44
 bnel $v0,$t2,base
  li $a3,1000
base:
 sltiu $t2,$t1,4
 beqz $t2,clear
  sll $a3,$a3,10
 lw $t3,176($s0)
 ori $t4,$v0,0x1480
 addiu $t5,$t3,32
loop:
 lhu $t6,72($t3)
 beq $t6,$t4,found
  lw $t6,-23084($t0)
 bne $t3,$t5,loop
  addiu $t3,$t3,8
 b clear
  nop
found:
 lhu $t2,74($t3)
 addu $t3,$t3,$t1
 lbu $t5,76($t3)
 sltiu $t7,$t6,2
 beqz $t7,clear
  sll $t6,$t6,3
 lui $t7,0x8010
 addu $t6,$t6,$t7
 lw $t7,-28516($t6)
 lw $t6,-28520($t6)
 addu $t5,$t5,$t2
 sll $t5,$t5,10
 subu $t7,$t7,$t6
 subu $t5,$t5,$t7
 bgtzl $t5,clear
  subu $a3,$a3,$t5
clear:
 sw $zero,8($a2)
 addiu $v0,$a2,12
 addiu $v1,$v0,1292
zero:
 addiu $v0,$v0,68
 bne $v0,$v1,zero
  sh $zero,-68($v0)
end:
