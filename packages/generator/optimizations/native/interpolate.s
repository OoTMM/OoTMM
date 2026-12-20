.set noreorder
.set noat
.set mips3
.text
 lbu $t0,1($s0)
 lwc1 $f0,24($s0)
 andi $t0,$t0,1
 beqz $t0,one
  mtc1 $a1,$f4
 cvt.s.w $f4,$f4
 lwc1 $f6,20($s0)
 lui $t1,0x8020
 sub.s $f2,$f0,$f4
 trunc.w.s $f6,$f6
 mfc1 $t0,$f2
 lui $t2,255
 sll $t0,$t0,1
 beqz $t0,one
  ori $t2,$t2,65535
 lui $t3,0x8000
.macro resolve dst,src
 srl $t0,\src,22
 andi $t0,$t0,60
 addu $t0,$t0,$t1
 lw $t0,-32384($t0)
 and \dst,\src,$t2
 addu \dst,\dst,$t0
 addu \dst,\dst,$t3
.endm
 resolve $t4,$a0
 lhu $v1,12($t4)
 li $t0,65535
 beq $v1,$t0,packed
  lw $v0,4($t4)
 lw $a0,8($t4)
 resolve $v0,$v0
 resolve $a0,$a0

 mfc1 $t0,$f6
 addiu $t4,$a1,1
 slt $t1,$t4,$t0
 beqzl $t1,1f
  move $t4,$zero
1:
 sll $a1,$a1,1
 sll $t4,$t4,1
 addu $a1,$a1,$v0
 addu $t4,$t4,$v0
 blez $a2,finish
  nop
.macro axis k
 lhu $t0,\k($a0)
 sltu $t1,$t0,$v1
 bnez $t1,1f
  sll $t0,$t0,1
 addu $t1,$a1,$t0
 addu $t2,$t4,$t0
 lh $t0,0($t1)
 lh $t2,0($t2)
 beq $t0,$t2,2f
  subu $t2,$t2,$t0
 sll $t2,$t2,16
 sra $t2,$t2,16
 mtc1 $t2,$f4
 cvt.s.w $f4,$f4
 mul.s $f4,$f4,$f2
 trunc.w.s $f4,$f4
 mfc1 $t2,$f4
 b 2f
  addu $t0,$t0,$t2
1:
 addu $t0,$t0,$v0
 lhu $t0,0($t0)
2:
 sh $t0,\k($a3)
.endm
loop:
 axis 0
 axis 2
 axis 4
 addiu $a2,$a2,-1
 addiu $a0,$a0,6
 bnez $a2,loop
  addiu $a3,$a3,6
finish:
 j 0x80136fac
  nop
one:
 lui $ra,0x8013
 ori $ra,$ra,0x6fac
packed:
 j 0x80134600
  nop
