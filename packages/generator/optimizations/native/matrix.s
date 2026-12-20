.set noreorder
.set noat
.set mips3
.section .pushmat,"ax"
#ifdef MM
 lui $t0,0x8020
 lw $a1,-16892($t0)
 addiu $a0,$a1,64
 j 0x80181cdc
  sw $a0,-16892($t0)
#else
 lui $t0,0x8012
 lw $a1,0x1204($t0)
 addiu $a0,$a1,64
 j 0x800aba10
  sw $a0,0x1204($t0)
#endif
.section .matrix,"ax"
 lui $t0,0x4780
 mtc1 $t0,$f0
 move $v0,$a1
.macro block k
 lwc1 $f2,\k($a0)
 lwc1 $f4,\k+4($a0)
 lwc1 $f6,\k+8($a0)
 lwc1 $f8,\k+12($a0)
 mul.s $f2,$f2,$f0
 mul.s $f4,$f4,$f0
 mul.s $f6,$f6,$f0
 mul.s $f8,$f8,$f0
 trunc.w.s $f2,$f2
 trunc.w.s $f4,$f4
 trunc.w.s $f6,$f6
 trunc.w.s $f8,$f8
 mfc1 $t0,$f2
 mfc1 $t1,$f4
 mfc1 $t2,$f6
 mfc1 $t3,$f8
 sh $t0,32+\k/2($a1)
 sh $t1,34+\k/2($a1)
 sh $t2,36+\k/2($a1)
 sh $t3,38+\k/2($a1)
 sw $t0,\k/2($a1)
 swl $t1,2+\k/2($a1)
 sw $t2,4+\k/2($a1)
 swl $t3,6+\k/2($a1)
.endm
 block 0
 block 16
 block 32
 block 48
 jr $ra
  nop