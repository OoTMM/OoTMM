.set noreorder
.set noat
.set mips3
#include "slots.h"
#ifdef MM
#define BG 0x884
#define OFF 0x158
#define FLAGS 0x1c0c
#define INDEX $s1
#define LOOP 0x800c79b4
#define END 0x800c7b58
#define CYL 0x800e6f98
#else
#define BG 0x814
#define OFF 0x150
#define FLAGS 0x1b9c
#define INDEX $s2
#define LOOP 0x800324e0
#define END 0x80032678
#define CYL 0x8004ffac
#endif
.section .fast,"ax"
.globl farAway
farAway:
 lw $t0,20($s0)
 slot_count $t1,81,$a2
 sb $t1,288($sp)
 move $t2,$a2
 lwc1 $f4,0($t0)
 move INDEX,$zero
 trunc.w.s $f4,$f4
 move $s3,$zero
 mfc1 $t0,$f4
1:
 lh $t3,168($t2)
 lhu $t4,174($t2)
 subu $t3,$t3,$t0
 addiu $t4,$t4,2
 addu $t3,$t3,$t4
 sll $t4,$t4,1
 sltu $t4,$t4,$t3
 beqz $t4,2f
  addiu $t1,$t1,-1
 bnez $t1,1b
  addiu $t2,$t2,100
 j END
  nop
2:
 j LOOP
  nop

.section .ceiling,"ax"
#ifdef MM
 slot_count $t0,81,$s3
 sb $t0,136($sp)
 j 0x800c8ab8
  move $s6,$zero
#else
 slot_count $s8,81,$s3
 j 0x80033508
  lw $s7,152($sp)
#endif

.section .cylinder,"ax"
.globl farCylinder
farCylinder:
 lh $t0,70($a2)
 lh $t1,70($a3)
 lh $t2,64($a2)
 lh $t3,64($a3)
 subu $t0,$t0,$t1
 addu $t2,$t2,$t3
 addu $t0,$t0,$t2
 sll $t2,$t2,1
 sltu $t0,$t2,$t0
 bnez $t0,skip
  nop
 addiu $sp,$sp,-88
 j CYL
  sw $s1,40($sp)
skip:
 jr $ra
  nop
.section .clear,"ax"
 beqz $a2,done
  lbu $t6,1($a1)
 addiu $t0,$a0,BG
 addiu $t1,$a1,0x138c
 addiu $t3,$a0,FLAGS
 li $t7,1
again:
 lw $t4,0($t0)
 addiu $t0,$t0,100
 bne $t4,$a2,next
  addiu $t6,$t6,-1
 lhu $t4,0($t1)
 lhu $t5,0($t3)
 andi $t4,$t4,1
 beqz $t4,next
  andi $t5,$t5,3
 beql $t5,$t7,done
  sb $zero,OFF($a2)
next:
 addiu $t1,$t1,2
 bnez $t6,again
  addiu $t3,$t3,2
done:
 jr $ra
  nop