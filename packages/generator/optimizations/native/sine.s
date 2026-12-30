.set noreorder
.set noat
.set mips3
.section .sine,"ax"
 srl $v0,$a0,3
 andi $v1,$a0,0x4000
 bnezl $v1,1f
  xori $v0,$v0,0x7fe
1:
 andi $v0,$v0,0x7fe
 lui $v1,0x8009
 addu $v1,$v1,$v0
 lh $v0,0x75e0($v1)
 andi $v1,$a0,0x8000
 bnezl $v1,2f
  subu $v0,$zero,$v0
2:
 jr $ra
  nop
