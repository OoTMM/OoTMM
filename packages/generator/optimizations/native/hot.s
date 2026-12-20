.set noreorder
.set noat
.section .scan,"ax"
scan:
    addiu $t0,$a0,0x884
    addiu $t1,$t0,5000
    lw $t2,0($t0)
loop:
    beq $t2,$a2,slow
     lw $t2,100($t0)
    beq $t2,$a2,slow
     lw $t2,200($t0)
    beq $t2,$a2,slow
     lw $t2,300($t0)
    beq $t2,$a2,slow
     lw $t2,400($t0)
    beq $t2,$a2,slow
     addiu $t0,$t0,500
    bnel $t0,$t1,loop
     lw $t2,0($t0)
    jr $ra
     nop
slow:

.section .animation,"ax"
frame:
    .irp xy,0,2,4
    lhu $t0,\xy($a1)
    sltu $t2,$t0,$v1
    beqzl $t2,1f
     addu $t0,$t0,$s0
1:
    sll $t0,$t0,1
    addu $t0,$v0,$t0
    lhu $t0,0($t0)
    sh $t0,\xy($a3)
    .endr
    addiu $a1,$a1,6
    addiu $s1,$s1,-1
    bnez $s1,frame
     addiu $a3,$a3,6
    b 2f
     nop
    .org 0xbc
2:
    nop
