.set noreorder
.set noat
.set mips3
.text
 blez $a0,done
  lui $t0,0x3f80
 lwc1 $f0,16($sp)
 mtc1 $t0,$f2
 mfc1 $t1,$f0
 c.lt.s $f0,$f2
 sll $t1,$t1,1
 bc1f copy
  nop
 bnez $t1,joint
  nop
 beq $a1,$a2,done
  move $a3,$a2
 b copy
  nop
joint:
 lh $t0,0($a2)
 lh $t3,0($a3)
 lh $t1,2($a2)
 lh $t4,2($a3)
 lh $t2,4($a2)
 lh $t5,4($a3)
 subu $t3,$t3,$t0
 subu $t4,$t4,$t1
 subu $t5,$t5,$t2
 or $t6,$t3,$t4
 or $t6,$t6,$t5
 addiu $a2,$a2,6
 addiu $a3,$a3,6
 beqz $t6,store
  addiu $a0,$a0,-1
 sll $t3,$t3,16
 sll $t4,$t4,16
 sll $t5,$t5,16
 sra $t3,$t3,16
 sra $t4,$t4,16
 mtc1 $t3,$f2
 sra $t5,$t5,16
 mtc1 $t4,$f4
 cvt.s.w $f2,$f2
 mtc1 $t5,$f6
 cvt.s.w $f4,$f4
 cvt.s.w $f6,$f6
 mul.s $f2,$f2,$f0
 mul.s $f4,$f4,$f0
 mul.s $f6,$f6,$f0
 trunc.w.s $f2,$f2
 trunc.w.s $f4,$f4
 trunc.w.s $f6,$f6
 mfc1 $t3,$f2
 mfc1 $t4,$f4
 mfc1 $t5,$f6
 addu $t0,$t0,$t3
 addu $t1,$t1,$t4
 addu $t2,$t2,$t5
store:
 sh $t0,0($a1)
 sh $t1,2($a1)
 sh $t2,4($a1)
 bnez $a0,joint
  addiu $a1,$a1,6
done:
 jr $ra
  nop
copy:
 lh $t0,0($a3)
 lh $t1,2($a3)
 lh $t2,4($a3)
 addiu $a0,$a0,-1
 addiu $a3,$a3,6
 sh $t0,0($a1)
 sh $t1,2($a1)
 sh $t2,4($a1)
 bnez $a0,copy
  addiu $a1,$a1,6
 jr $ra
  nop
