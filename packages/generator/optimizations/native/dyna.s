.set noreorder
.set noat
.section .get,"ax"
.globl getActor
getActor:
    sltiu $t0,$a1,50
    beqz  $t0,empty
     sll  $t1,$a1,1
    addu  $t1,$t1,$a0
    lhu   $t0,0x13dc($t1)
    li    $t2,1
    andi  $t0,$t0,3
    bne   $t0,$t2,empty
     sll  $t1,$a1,2
    subu  $t1,$t1,$a1
    sll   $t1,$t1,3
    addu  $t1,$t1,$a1
    sll   $t1,$t1,2
    addu  $t1,$a0,$t1
    jr    $ra
     lw   $v0,0x54($t1)
empty:
    jr    $ra
     move $v0,$zero
.section .flags,"ax"
.globl clearFlags
clearFlags:
    beqz  $a2,finish
     addiu $t0,$a0,0x884
    addiu $t1,$a1,0x138c
    addiu $t2,$t0,5000
    addiu $t3,$a0,0x1c0c
    li    $t6,1
scan:
    lw    $t4,0($t0)
    addiu $t0,$t0,100
    bne   $t4,$a2,next
     addiu $t1,$t1,2
    lhu   $t4,-2($t1)
    lhu   $t5,0($t3)
    andi  $t4,$t4,1
    beqz  $t4,next
     andi $t5,$t5,3
    beql  $t5,$t6,finish
     sb   $zero,0x158($a2)
next:
    bne   $t0,$t2,scan
     addiu $t3,$t3,2
finish:
    jr    $ra
     nop
