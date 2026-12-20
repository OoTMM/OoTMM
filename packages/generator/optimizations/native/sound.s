.set noreorder
.set noat
.set mips3

.section .channel,"ax"
read:
 lw $t0,0($s6)
 li $t1,160
 lbu $s2,0($t0)
 addiu $t0,$t0,1
 beq $s2,$t1,loadValue
  sltu $at,$s2,$t1
 sw $t0,0($s6)
 bnez $at,read+(0x80199d88-0x801992f4)
  move $a0,$s2
 sltiu $at,$s2,242
 beqz $at,control
  li $at,199
 beq $s2,$at,writeSequence
  lui $v1,0x801d
decode:
 addu $v1,$v1,$s2
 lbu $v1,0x6100($v1)
 addiu $s0,$sp,112
 andi $s4,$v1,3
 beqz $s4,dispatch
  sll $s3,$s4,2
 addu $s3,$s3,$s0
arg:
 andi $at,$v1,128
 beqz $at,byte
  lbu $v0,0($t0)
 lb $t2,0($t0)
 lbu $v0,1($t0)
 addiu $t0,$t0,1
 sll $t2,$t2,8
 or $v0,$t2,$v0
byte:
 sw $v0,0($s0)
 addiu $s0,$s0,4
 addiu $t0,$t0,1
 bne $s0,$s3,arg
  sll $v1,$v1,1
 sw $t0,0($s6)
dispatch:
 sltiu $at,$s2,242
 beqz $at,flow
  move $s0,$s2
 sll $t9,$s0,2
 lui $at,0x801e
 addu $at,$at,$t9
 lw $t9,856($at)
 move $v0,$zero
 jr $t9
  nop
flow:
 move $a0,$s7
 move $a1,$s6
 move $a2,$s0
 jal 0x80197538
  lw $a3,112($sp)
 beqz $v0,read
  nop
 bnel $v0,$s8,read+(0x8019a060-0x801992f4)
  sh $v0,32($s5)
 jal 0x80197aa4
  move $a0,$s5
 b read+(0x8019a064-0x801992f4)
  move $s0,$zero

.section .channelOps,"ax"
loadValue:
 lbu $t2,0($t0)
 lbu $t3,1($t0)
 addiu $t0,$t0,2
 lw $t4,208($s5)
 sll $t2,$t2,8
 beqz $t4,read
  sw $t0,0($s6)
 or $t2,$t2,$t3
 addu $t4,$t4,$t2
 lbu $t3,0($t4)
 b read
  sb $t3,25($s6)
writeSequence:
 lbu $t2,1($t0)
 lbu $t3,2($t0)
 lbu $t4,0($t0)
 sll $t2,$t2,8
 lw $t5,24($s7)
 or $t2,$t2,$t3
 lbu $t6,25($s6)
 addiu $t0,$t0,3
 sw $t0,0($s6)
 addu $t5,$t5,$t2
 addu $t4,$t4,$t6
 b read
  sb $t4,0($t5)
control:
 sltiu $at,$s2,245
 beqz $at,other
  addiu $t1,$s2,-243
 lb $t3,25($s6)
 lb $t2,0($t0)
 bltzl $t1,select
  slt $t3,$t3,$zero
 sltiu $t3,$t3,1
 or $t3,$t3,$t1
select:
 addiu $t0,$t0,1
 bnezl $t3,1f
  addu $t0,$t0,$t2
1:
 b read
  sw $t0,0($s6)
other:
 li $at,254
 beq $s2,$at,yieldChannel
  li $at,255
 bne $s2,$at,decode
  lui $v1,0x801d
 lbu $t1,24($s6)
 beqz $t1,decode
  sll $t2,$t1,2
 addu $t2,$t2,$s6
 lw $t3,0($t2)
 addiu $t1,$t1,-1
 sb $t1,24($s6)
 b read
  sw $t3,0($s6)
yieldChannel:
 li $t1,1
 j 0x8019a060
  sh $t1,32($s5)
.section .envelope,"ax"
 move $t5,$ra
 lw $t0,124($sp)
 lhu $t1,98($sp)
 subu $v0,$v0,$t5
 sra $a3,$t0,3
 subu $v1,$v1,$t1
 bnez $a3,steps
  or $at,$v0,$v1
 bnez $at,zeroDivisor
  lbu $at,4($a2)
 beql $at,$t2,steps
  li $a3,1
zeroDivisor:
 break 7
steps:
 div $zero,$v0,$a3
 lbu $t3,4($a2)
 lbu $t4,0($s1)
 lbu $t6,1($s1)
 andi $t7,$t3,127
 andi $t8,$t3,128
 andi $t9,$t6,1
 lui $a1,0x801d
 lw $a0,24512($a1)
 mflo $v0
 nop
 nop
 div $zero,$v1,$a3
 beqz $t9,setup
  lui $at,0x0200
 ori $at,$at,1456
 sw $at,0($s0)
 li $at,416
 sw $at,4($s0)
 addiu $s0,$s0,8
 lw $t6,132($sp)
 li $at,1
 beql $t6,$at,setup
  lw $a0,24504($a1)
 li $at,2
 beql $t6,$at,setup
  lw $a0,24508($a1)
setup:
 mflo $v1
 andi $t9,$t4,3
 andi $t6,$t4,12
 beq $t3,$t2,same
  move $at,$zero
 sb $t2,4($a2)
 andi $at,$t2,127
 subu $at,$at,$t7
 sll $at,$at,9
 div $zero,$at,$a3
 mflo $at
same:
 sll $v0,$v0,16
 andi $v1,$v1,0xffff
 or $v0,$v0,$v1
 sw $v0,4($s0)
 sra $v0,$v0,16
 mult $v0,$a3
 li $t3,0x12
 sb $t3,0($s0)
 sll $t7,$t7,1
 sb $t7,1($s0)
 sh $at,2($s0)
 mflo $v0
 addu $v0,$v0,$t5
 sh $v0,20($a2)
 mult $v1,$a3
 lui $at,0x1600
 sw $at,8($s0)
 sh $t5,12($s0)
 sh $t1,14($s0)
 mflo $v1
 addu $v1,$v1,$t1
 sh $v1,22($a2)
 lw $t3,24500($a1)
 lhu $t7,130($sp)
 sll $t9,$t9,2
 srl $t6,$t6,2
 srl $t8,$t8,3
 or $t9,$t9,$t6
 or $t9,$t9,$t8
 andi $t7,$t7,0xff0
 sll $t7,$t7,12
 andi $t0,$t0,255
 sll $t0,$t0,8
 or $t3,$t3,$t7
 or $t0,$t0,$t9
 or $t3,$t3,$t0
 sw $t3,16($s0)
 sw $a0,20($s0)
 addiu $v0,$s0,24
 lw $ra,36($sp)
 lw $s1,32($sp)
 lw $s0,28($sp)
 jr $ra
  addiu $sp,$sp,112

.section .sampleEffects,"ax"
effects:
 move $s6,$s2
 move $s2,$s0
 lw $s4,360($sp)
 lbu $t0,0($s6)
 lw $s1,364($sp)
 sll $s4,$s4,1
 andi $t1,$t0,0x40
 andi $t0,$t0,0xbf
 sb $t0,0($s6)
 srl $t1,$t1,6
 sw $s2,352($sp)
 sw $s6,348($sp)
 sw $t1,304($sp)
 lw $t2,16($s2)
 lhu $t3,302($sp)
 sll $t1,$t1,16
 lw $t4,140($sp)
 beqz $t3,clear
  lhu $t5,174($sp)
 lui $at,0x0800
 or $t5,$t5,$at
 sw $t5,0($s1)
 lui $at,0x03b0
 sw $at,4($s1)
 sh $s4,6($s1)
 lui $at,0x0500
 or $t3,$t3,$t1
 or $t3,$t3,$at
 sw $t3,8($s1)
 addiu $t5,$t2,32
 sw $t5,12($s1)
 b gain
  addiu $s1,$s1,16
clear:
 li $at,0x020003b0
 sw $at,0($s1)
 sw $s4,4($s1)
 addiu $s1,$s1,8
gain:
 li $at,3
 bne $t4,$at,scale
  lbu $t3,2($s6)
 li $at,0x03b003b0
 sw $zero,0($s1)
 sh $s4,2($s1)
 sw $at,4($s1)
 addiu $s1,$s1,8
scale:
 beqz $t3,filter
  sltiu $at,$t3,16
 bnezl $at,1f
  li $t3,16
1:
 lui $at,0x0e00
 addiu $t5,$s4,32
 sw $at,0($s1)
 sb $t3,1($s1)
 sh $t5,2($s1)
 lui $at,0x03b0
 sw $at,4($s1)
 addiu $s1,$s1,8
filter:
 lw $t3,20($s6)
 lui $at,0x0702
 beqz $t3,delay
  lbu $t0,7($s6)
 sw $at,0($s1)
 sh $s4,2($s1)
 sw $t3,4($s1)
 li $at,0x070003b0
 or $t1,$t1,$at
 sw $t1,8($s1)
 addiu $t5,$t2,64
 sw $t5,12($s1)
 addiu $s1,$s1,16
delay:
 beqz $t0,inactive
  lhu $t1,14($s6)
 beqz $t1,inactive
  li $t3,1872
 li $at,0x0a0003b0
 sw $at,0($s1)
 sh $t3,4($s1)
 subu $t3,$t3,$t0
 sh $s4,6($s1)
 lbu $t4,30($s2)
 srl $t5,$t0,4
 sll $t5,$t5,16
 beqz $t4,loadDelay
  addiu $t2,$t2,224
 lui $at,0x0200
 or $at,$at,$t3
 sw $at,8($s1)
 sw $t0,12($s1)
 b saveDelay
  sb $zero,30($s2)
loadDelay:
 lui $at,0x1400
 or $at,$at,$t5
 or $at,$at,$t3
 sw $at,8($s1)
 sw $t2,12($s1)
saveDelay:
 lui $at,0x1500
 or $at,$at,$t5
 addiu $t4,$s4,944
 subu $t4,$t4,$t0
 sw $at,16($s1)
 sh $t4,18($s1)
 sw $t2,20($s1)
 li $t4,12
 sb $t4,24($s1)
 srl $t4,$s4,4
 sb $t4,25($s1)
 sh $t1,26($s1)
 li $at,1872
 sh $at,28($s1)
 sh $t3,30($s1)
 lui $at,0x0a00
 or $at,$at,$t3
 sw $at,32($s1)
 li $at,944
 sh $at,36($s1)
 sh $s4,38($s1)
 b effects+(0x8018a360-0x8018a170)
  addiu $s1,$s1,40
inactive:
 li $at,1
 sb $at,30($s2)

.section .book,"ax"
book:
 lui $t5,0x8020
 lw $t6,12($t9)
 lw $t7,3200($t5)
 addiu $t8,$t6,8
 beq $t7,$t8,checkBlock
  li $at,1
 lw $t7,140($sp)
 lui $v0,0x801d
 beql $t7,$at,1f
  addiu $t8,$v0,22698
1:
 lw $t7,0($t6)
 lw $t6,4($t6)
 sw $t8,3200($t5)
 multu $t6,$t7
 sw $t8,4($s1)
 li $t5,11
 mflo $t6
 sll $t6,$t6,4
 sw $t6,0($s1)
 sb $t5,0($s1)
 addiu $s1,$s1,8
checkBlock:
 bne $v1,$at,slow
  slti $t5,$s5,16
 lw $t6,304($sp)
 lw $t7,136($sp)
 or $t5,$t5,$t6
 or $t5,$t5,$t7
 bnez $t5,slow
  lb $t6,0($t2)
 bltz $t6,slow
  lw $t6,12($t2)
 lw $t7,256($sp)
 subu $t7,$t7,$t6
 slt $t7,$s5,$t7
 beqz $t7,slow
  lw $t8,0($t9)
 srl $v0,$t8,26
 andi $v0,$v0,3
 bne $v0,$at,block
  lui $t5,0x8020
slow:
 b book+(0x80189968-0x801898b8)
  nop

.section .block,"ax"
block:
 beqz $v0,1f
  li $s8,9
 lb $t7,13864($t5)
 bnez $t7,slow
  nop
1:
 bnezl $t1,2f
  li $s8,5
2:
 addiu $t5,$t6,15
 sra $t5,$t5,4
 multu $t5,$s8
 addiu $s3,$t6,-1
 andi $s3,$s3,15
 addu $s7,$t6,$s5
 addu $s2,$s3,$s5
 srl $s2,$s2,4
 lw $t8,272($sp)
 mflo $t5
 addiu $s3,$s3,1
 addu $a0,$t8,$t5
 multu $s2,$s8
 sltu $s6,$zero,$t1
 sll $s6,$s6,18
 move $a2,$zero
 addiu $a3,$t2,1
 mflo $s4
 addiu $s4,$s4,31
 li $at,-16
 and $s4,$s4,$at
 beqz $v0,emit
  move $a1,$s4
 sw $v0,16($sp)
 jal 0x8018ec4c
  nop
 move $a0,$v0
emit:
 beqzl $a0,endBlock
  move $v0,$s1
 lw $s0,352($sp)
 andi $t0,$a0,15
 subu $a0,$a0,$t0
 li $t1,2352
 subu $t1,$t1,$s4
 li $t3,20
 sb $t3,0($s1)
 srl $t3,$s4,4
 sb $t3,1($s1)
 sh $t1,2($s1)
 sw $a0,4($s1)
 addu $t1,$t1,$t0
 li $t3,0x0800
 sh $t3,8($s1)
 sh $t1,10($s1)
 li $t3,1392
 sh $t3,12($s1)
 sll $s2,$s2,5
 sh $s2,14($s1)
 lui $at,0x0100
 or $s6,$s6,$at
 sw $s6,16($s1)
 lw $t1,16($s0)
 sll $s3,$s3,1
 sw $s3,288($sp)
 sw $s8,212($sp)
 sw $t1,20($s1)
 addiu $s3,$s3,1392
 sh $s3,174($sp)
 sw $s7,12($s0)
 addiu $s1,$s1,24
 sw $s1,364($sp)
 lw $s2,348($sp)
 b effects
  li $t1,1
endBlock:
 j 0x8018a484
  nop
