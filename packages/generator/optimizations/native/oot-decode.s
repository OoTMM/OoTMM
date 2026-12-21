.set noreorder
.set noat
.set mips3
.text
.macro resolve dst,src,tmp
 srl \tmp,\src,22
 andi \tmp,\tmp,60
 addu \tmp,\tmp,$t8
 lw \tmp,0(\tmp)
 and \dst,\src,$t9
 addu \dst,\dst,\tmp
 addu \dst,\dst,$t7
.endm
 blez $a2,done
  lui $t8,0x8012
 addiu $t8,$t8,0xc38
 lui $t7,0x8000
 lui $t9,255
 ori $t9,$t9,65535
 resolve $v0,$a0,$t0
 lw $t1,4($v0)
 lw $t2,8($v0)
 resolve $t1,$t1,$t0
 resolve $t2,$t2,$t0
 lhu $t3,12($v0)
 sll $t0,$a2,1
 addu $a2,$a2,$t0
 ori $t0,$zero,65535
 beq $t3,$t0,packed
  nop
native:
 lhu $t4,0($t2)
 addiu $t2,$t2,2
 sltu $t0,$t4,$t3
 beqzl $t0,fetch
  addu $t4,$t4,$a1
fetch:
 sll $t4,$t4,1
 addu $t0,$t1,$t4
 lhu $t4,0($t0)
 addiu $a2,$a2,-1
 sh $t4,0($a3)
 bnez $a2,native
  addiu $a3,$a3,2
done:
 jr $ra
  nop
packed:
 lhu $t0,14($v0)
 multu $t0,$a1
 li $t7,24
 mflo $t0
 addu $t1,$t1,$t0
next:
 lhu $t3,2($t2)
 lhu $t4,0($t2)
 andi $t5,$t3,31
 beqz $t5,write
  srl $t6,$t3,8
 addu $t6,$t1,$t6
 lbu $t8,0($t6)
 lbu $t9,1($t6)
 lbu $t6,2($t6)
 sll $t8,$t8,16
 sll $t9,$t9,8
 or $t8,$t8,$t9
 or $t8,$t8,$t6
 srl $t3,$t3,5
 andi $t3,$t3,7
 subu $t0,$t7,$t3
 subu $t0,$t0,$t5
 srlv $t8,$t8,$t0
 li $t9,-1
 sllv $t9,$t9,$t5
 nor $t9,$t9,$zero
 and $t8,$t8,$t9
 addu $t4,$t4,$t8
write:
 sh $t4,0($a3)
 addiu $a2,$a2,-1
 addiu $t2,$t2,4
 bnez $a2,next
  addiu $a3,$a3,2
 jr $ra
  nop
end:
