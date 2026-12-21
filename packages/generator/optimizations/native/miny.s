.set noreorder
.set noat
.set mips3
.text
 lhu $t0,2($a0)
 lhu $t1,4($a0)
 lhu $t2,6($a0)
 andi $t0,$t0,8191
 andi $t1,$t1,8191
.macro idx r,d
 sll $t3,\r,1
 addu $t3,$t3,\r
 sll $t3,$t3,1
 addu $t3,$t3,$a1
 lh \d,2($t3)
.endm
 idx $t0,$v0
 idx $t1,$v1
 idx $t2,$t4
 slt $t5,$v1,$v0
 bnezl $t5,1f
  move $v0,$v1
1:
 slt $t5,$t4,$v0
 bnezl $t5,2f
  move $v0,$t4
2:
 jr $ra
  nop
