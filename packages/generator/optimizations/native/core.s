.set noreorder
.set noat
.set mips3
#include "slots.h"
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
 addiu $t6,$t6,-1
 sltu $t6,$t6,$t0
 beqz $t6,3f
  addiu $t7,$t0,1
 sb $t7,1($t8)
3:
 li $t7,100
 multu $t7,$t0
 mflo $t9

.section .updateSlots,"ax"
 slot_count $s7,1,$s3
 j 0x800c7424
  move $s0,$s7

.section .waterSlots,"ax"
 slot_count $a2,81,$a1
 j 0x800c9f08
  lui $t2,2
