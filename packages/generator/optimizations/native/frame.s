.set noreorder
.set noat
.set mips3
.text
.macro seg x
 srl $t0,\x,22
 andi $t0,$t0,60
 addu $t0,$t0,$t1
 lw $t0,-32384($t0)
 and \x,\x,$t2
 addu \x,\x,$t0
 addu \x,\x,$t3
.endm
 blez $a2,done
  lui $t1,0x8020
 lui $t2,255
 ori $t2,$t2,65535
 lui $t3,0x8000
 seg $a0
 lhu $v1,12($a0)
 li $t4,65535
 beq $v1,$t4,packed
  nop
 lw $v0,4($a0)
 lw $a0,8($a0)
 seg $v0
 seg $a0
.macro axis i
 lhu $t0,\i($a0)
 sltu $t1,$t0,$v1
 beqzl $t1,1f
  addu $t0,$t0,$a1
1:
 sll $t0,$t0,1
 addu $t0,$t0,$v0
 lhu $t0,0($t0)
 sh $t0,\i($a3)
.endm
joint:
 axis 0
 axis 2
 axis 4
 addiu $a0,$a0,6
 addiu $a2,$a2,-1
 bnez $a2,joint
  addiu $a3,$a3,6
done:
 jr $ra
  nop
packed:
 j 0x8077f6b0
  nop
