.set noreorder
.set noat
.set mips3
#include "slots.h"
.section .move,"ax"
#ifdef MM
#define WALL 0x800c8588
#define LINE 0x800c8ef4
#else
#define WALL 0x80033014
#define LINE 0x800338b0
#endif
.globl gwall
gwall:
 slot_count $t1,81,$a0
 sb $t1,0($sp)
 lw $t0,16($sp)
 lwc1 $f2,20($sp)
 lwc1 $f0,0($t0)
 trunc.w.s $f2,$f2
 trunc.w.s $f0,$f0
 mfc1 $t3,$f2
 mfc1 $t0,$f0
 sltiu $t1,$t3,1024
 beqz $t1,wall
  li $t4,1
 b test
  addiu $t3,$t3,4
 .org 72
.globl gline
gline:
 slot_count $t1,81,$a0
 sb $t1,0($sp)
 lwc1 $f0,0($a2)
 lwc1 $f2,0($a3)
 trunc.w.s $f0,$f0
 trunc.w.s $f2,$f2
 mfc1 $t0,$f0
 mfc1 $t3,$f2
 move $t4,$zero
 subu $t3,$t3,$t0
 addiu $t3,$t3,128
 sltiu $t3,$t3,257
 beqz $t3,line
  li $t3,132
test:
#ifdef MM
 sltiu $t5,$t3,133
 beqz $t5,scan
  lbu $t6,80($a0)
 bnez $t6,scan
  lui $t5,%hi(MM_BANDS)
 lw $t6,%lo(MM_BANDS+32)($t5)
 bne $t6,$a0,scan
  srl $t7,$t0,10
 andi $t7,$t7,28
 addu $t5,$t5,$t7
 lw $t7,%lo(MM_BANDS)($t5)
 srl $t8,$t0,7
 srlv $t7,$t7,$t8
 andi $t7,$t7,1
 beqz $t7,empty
  nop
scan:
#endif
 lbu $t1,0($sp)
 move $t2,$a0
1:
 lh $t5,168($t2)
 lhu $t6,174($t2)
 subu $t5,$t5,$t0
 addu $t6,$t6,$t3
 addu $t5,$t5,$t6
 sll $t6,$t6,1
 sltu $t5,$t6,$t5
 beqz $t5,resume
  addiu $t1,$t1,-1
 bnez $t1,1b
  addiu $t2,$t2,100
empty:
 jr $ra
  move $v0,$zero
resume:
 beqz $t4,line
  nop
wall:
 addiu $sp,$sp,-160
 j WALL
  sw $s8,96($sp)
line:
#ifdef MM
 addiu $sp,$sp,-160
 j LINE
  sw $s8,96($sp)
#else
 addiu $sp,$sp,-152
 j LINE
  sw $s8,88($sp)
#endif
