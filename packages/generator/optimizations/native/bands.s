.set noreorder
.set noat
.set mips3
.section .bands,"ax"
 lui $t0,0x8078
 addiu $t0,$t0,-64
 sw $zero,0($t0)
 sw $zero,4($t0)
 sw $zero,8($t0)
 sw $zero,12($t0)
 sw $zero,16($t0)
 sw $zero,20($t0)
 sw $zero,24($t0)
 sw $zero,28($t0)
 addiu $t8,$a0,-80
 sw $t8,32($t0)
 lbu $t1,1($a0)
 li $t2,1
outer:
 lh $t3,88($a0)
 lhu $t4,94($a0)
 addiu $t4,$t4,132
 subu $t5,$t3,$t4
 addu $t4,$t3,$t4
 sra $t5,$t5,7
 sra $t4,$t4,7
inner:
 srl $t6,$t5,3
 andi $t6,$t6,28
 addu $t6,$t6,$t0
 lw $t7,0($t6)
 sllv $t8,$t2,$t5
 or $t7,$t7,$t8
 sw $t7,0($t6)
 bne $t5,$t4,inner
  addiu $t5,$t5,1
 addiu $t1,$t1,-1
 bnez $t1,outer
  addiu $a0,$a0,100
 lw $ra,60($sp)
 j 0x800c7548
  lw $s0,28($sp)
.section .clearfast,"ax"
#ifdef MM
#define BG 0x884
#define OFF 0x158
#define FLAGS 0x1c0c
#else
#define BG 0x814
#define OFF 0x150
#define FLAGS 0x1b9c
#endif
 addiu $t0,$a0,BG
 lbu $t1,1($a1)
1:
 lw $t2,0($t0)
 beq $t2,$a2,check
  lw $t2,100($t0)
 beq $t2,$a2,check
  lw $t2,200($t0)
 beq $t2,$a2,check
  lw $t2,300($t0)
 beq $t2,$a2,check
  lw $t2,400($t0)
 beq $t2,$a2,check
  addiu $t1,$t1,-5
 bgtz $t1,1b
  addiu $t0,$t0,500
 b done
check:
  addiu $t0,$a0,BG
 beqz $a2,done
  lbu $t6,1($a1)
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