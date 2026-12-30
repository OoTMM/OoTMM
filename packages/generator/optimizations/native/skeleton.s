.set noreorder
.set noat
.set mips3
#ifdef MM
#define CURHI 0x8020
#define CURLO -16892
#define SEGH 0x8020
#define SEGL -32384
#define OPA 688
#define PUSH 0x8018019c
#define ROT 0x801812fc
#define PACK 0x801817fc
#else
#define CURHI 0x8012
#define CURLO 0x1204
#define SEGH 0x8012
#define SEGL 0xc38
#define OPA 704
#define PUSH 0x800aa6ec
#define ROT 0x800ab1bc
#define PACK 0x800ab6bc
#endif

/* A second push isolates draw transforms from child limbs. */
.macro drawLimbs standard,rotation,postList,opa=0,transform=0
 addiu $sp,$sp,-56
 sw $s0,16($sp)
 sw $s1,20($sp)
 sw $s2,24($sp)
 sw $s3,28($sp)
 sw $s4,32($sp)
 sw $s5,36($sp)
 sw $s6,40($sp)
 sw $s7,44($sp)
.if (!\standard && !\opa) || \transform
 sw $s8,48($sp)
.endif
 sw $ra,52($sp)
 move $s0,$a0
 move $s1,$a2
 move $s2,$a3
 lw $s3,72($sp)
 lw $s4,76($sp)
.if \transform
 lw $s8,80($sp) /* transform callback */
 lw $s5,84($sp) /* actor */
 lw $s7,88($sp) /* matrix cursor */
 bal visit\@
  lw $s6,92($sp)
.else
 lw $s5,80($sp)
.if !\opa
 lw $s6,84($sp)
.endif
 lui $s7,CURHI
 bal visit\@
  addiu $s7,$s7,CURLO
.endif
.if \standard
 move $v0,$s6
.endif
 lw $s0,16($sp)
 lw $s1,20($sp)
 lw $s2,24($sp)
 lw $s3,28($sp)
 lw $s4,32($sp)
 lw $s5,36($sp)
 lw $s6,40($sp)
 lw $s7,44($sp)
.if (!\standard && !\opa) || \transform
 lw $s8,48($sp)
.endif
 lw $ra,52($sp)
 jr $ra
  addiu $sp,$sp,56
visit\@:
 addiu $sp,$sp,-72
 sw $ra,68($sp)
next\@:
 sw $a1,60($sp)
 jal PUSH
.if \standard
  sw $s6,64($sp)
.elseif \opa
  lw $s6,0($s0)
.else
  lw $s8,0($s0)
.endif
 lw $a1,60($sp)
 sll $t0,$a1,2
 addu $t0,$t0,$s1
 lw $t0,0($t0)
 addiu $a1,$a1,1
 sw $a1,60($sp)
.if \opa || \transform
 jal 0x80100504 /* Lib_SegmentedToVirtual */
  move $a0,$t0
 lw $a1,60($sp)
 move $t0,$v0
.else
 srl $t1,$t0,22
 andi $t1,$t1,60
 lui $t2,SEGH
 addu $t1,$t1,$t2
 lw $t1,SEGL($t1)
 sll $t0,$t0,8
 srl $t0,$t0,8
 lui $t2,0x8000
 addu $t1,$t1,$t2
 addu $t0,$t0,$t1
.endif
 sw $t0,56($sp)
 lh $t1,0($t0)
 lh $t2,2($t0)
 lh $t3,4($t0)
 mtc1 $t1,$f0
 mtc1 $t2,$f2
 mtc1 $t3,$f4
 sll $t1,$a1,2
 cvt.s.w $f0,$f0
 subu $t1,$t1,$a1
 cvt.s.w $f2,$f2
 sll $t1,$t1,1
 cvt.s.w $f4,$f4
 addu $t1,$t1,$s2
 lwl $t2,0($t1)
 lwr $t2,3($t1)
 lhu $t3,4($t1)
 lw $t4,8($t0)
 sw $t2,\rotation($sp)
 sh $t3,\rotation+4($sp)
 swc1 $f0,32($sp)
 swc1 $f2,36($sp)
 swc1 $f4,40($sp)
 sw $t4,44($sp)
 beqz $s3,draw\@
.if \transform
  sw $t4,28($sp) /* post gets the original display list */
 addiu $t1,$sp,\rotation
.elseif \standard || \opa
  addiu $t1,$sp,\rotation
.else
  sw $t4,48($sp)
 addiu $t1,$sp,\rotation
.endif
.if \standard
 addiu $t2,$sp,64
 sw $t2,24($sp)
.endif
 sw $t1,16($sp)
 sw $s5,20($sp)
 move $a0,$s0
 addiu $a2,$sp,44
 jalr $s3
  addiu $a3,$sp,32
 bnez $v0,post\@
  nop
draw\@:
 addiu $a0,$sp,32
 jal ROT
  addiu $a1,$sp,\rotation
.if \transform
 jal PUSH
  nop
 move $a0,$s0
 lw $a1,60($sp)
 move $a2,$s5
 jalr $s8
  addiu $a3,$sp,64
 lw $t0,44($sp)
 lw $t1,28($sp)
 or $t1,$t1,$t0
 beqz $t1,restore\@
  lui $t2,CURHI
 lw $a0,CURLO($t2)
 jal PACK
  lw $a1,0($s7)
 addiu $t1,$v0,64
 lw $t0,44($sp)
 beqz $t0,restore\@
  sw $t1,0($s7)
 lw $t2,64($sp)
 lui $t3,0xda38
 ori $t3,$t3,3
 lui $t4,0xde00
 sw $t3,0($t2)
 sw $v0,4($t2)
 sw $t4,8($t2)
 sw $t0,12($t2)
 addiu $t2,$t2,16
 sw $t2,64($sp)
restore\@:
 lui $t2,CURHI
 lw $t1,CURLO($t2)
 addiu $t1,$t1,-64
 sw $t1,CURLO($t2)
.elseif \opa
 lw $t0,44($sp)
 beqz $t0,post\@
  move $a0,$s6
 jal 0x80181a40
  nop
 lw $t2,OPA($s6)
 lw $t0,44($sp)
 lui $t3,0xda38
 ori $t3,$t3,3
 lui $t4,0xde00
 sw $t3,0($t2)
 sw $v0,4($t2)
 sw $t4,8($t2)
 sw $t0,12($t2)
 addiu $t2,$t2,16
 sw $t2,OPA($s6)
.elseif \standard
 lw $t0,44($sp)
 beqz $t0,post\@
  lw $a0,0($s0)
 lw $s6,64($sp)
 lui $t3,0xda38
 ori $t3,$t3,3
 jal 0x80181a40
  sw $t3,0($s6)
 lw $t0,44($sp)
 lui $t4,0xde00
 sw $v0,4($s6)
 sw $t4,8($s6)
 sw $t0,12($s6)
 addiu $s6,$s6,16
 sw $s6,64($sp)
.else
 lw $t0,44($sp)
 lw $t1,48($sp)
 or $t1,$t0,$t1
 beqz $t1,post\@
  lw $a0,0($s7)
 jal PACK
  lw $a1,0($s6)
 lw $t0,44($sp)
 move $t1,$v0
 addiu $t2,$t1,64
 beqz $t0,post\@
  sw $t2,0($s6)
 lw $t2,OPA($s8)
 lui $t3,0xda38
 ori $t3,$t3,3
 lui $t4,0xde00
 sw $t3,0($t2)
 sw $t1,4($t2)
 sw $t4,8($t2)
 sw $t0,12($t2)
 addiu $t2,$t2,16
 sw $t2,OPA($s8)
.endif
post\@:
 beqz $s4,child\@
  lw $a1,60($sp)
 sw $s5,16($sp)
.if \standard
 addiu $t1,$sp,64
 sw $t1,20($sp)
.endif
 move $a0,$s0
 addiu $a2,$sp,\postList
 jalr $s4
  addiu $a3,$sp,\rotation
child\@:
.if \standard
 lw $s6,64($sp)
.endif
 lw $t0,56($sp)
 li $t1,255
 lbu $a1,6($t0)
 beq $a1,$t1,pop\@
.if \transform
  lui $t3,CURHI
.else
  lw $t1,0($s7)
.endif
 bal visit\@
  nop
 lw $t0,56($sp)
.if \transform
 lui $t3,CURHI
pop\@:
 lw $t1,CURLO($t3)
.else
 lw $t1,0($s7)
pop\@:
.endif
 lbu $a1,7($t0)
 addiu $t1,$t1,-64
 li $t2,255
 bne $a1,$t2,next\@
.if \transform
  sw $t1,CURLO($t3)
.else
  sw $t1,0($s7)
.endif
 lw $ra,68($sp)
 jr $ra
  addiu $sp,$sp,72
.endm

.section .rig,"ax"
 drawLimbs 0,24,48
#ifdef MM
.section .standard,"ax"
 drawLimbs 1,48,44
.section .opaqueLimb,"ax"
 drawLimbs 0,24,44,1,0
.section .transformLimb,"ax"
 drawLimbs 1,48,28,0,1
#endif

.section .copy,"ax"
 lui $t0,CURHI
 lw $a1,CURLO($t0)
 andi $t1,$a1,7
 addiu $a0,$a1,64
#ifdef MM
 bnez $t1,unaligned
  sw $a0,CURLO($t0)
#else
 bnez $t1,unaligned
  sw $a0,CURLO($t0)
#endif
 ldc1 $f0,0($a1)
 ldc1 $f2,8($a1)
 ldc1 $f4,16($a1)
 ldc1 $f6,24($a1)
 sdc1 $f0,0($a0)
 sdc1 $f2,8($a0)
 sdc1 $f4,16($a0)
 sdc1 $f6,24($a0)
 ldc1 $f0,32($a1)
 ldc1 $f2,40($a1)
 ldc1 $f4,48($a1)
 ldc1 $f6,56($a1)
 sdc1 $f0,32($a0)
 sdc1 $f2,40($a0)
 sdc1 $f4,48($a0)
 jr $ra
  sdc1 $f6,56($a0)
unaligned:
#ifdef MM
 j 0x80181cdc
#else
 j 0x800aba10
#endif
  nop