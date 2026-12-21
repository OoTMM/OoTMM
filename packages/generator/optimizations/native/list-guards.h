.macro start_list ctx, slot, fail
    lhu     $t6,70(\ctx)
    lhu     $t7,68(\ctx)
    sltu    $at,$t7,$t6
    bnez    $at,\fail
     sh     $t6,\slot($sp)
.endm

.macro read_node ctx, slot, fail
    lw      $t6,72(\ctx)
    lhu     $t7,70(\ctx)
    subu    $t6,$s1,$t6
    sll     $t7,$t7,2
    sltu    $at,$t6,$t7
    beqz    $at,\fail
     lhu    $t9,\slot($sp)
    beqz    $t9,\fail
     lw     $t6,0(\ctx)
    lhu     $v0,0($s1)
    lhu     $t7,20($t6)
    addiu   $t9,$t9,-1
    sltu    $at,$v0,$t7
    beqz    $at,\fail
     sh     $t9,\slot($sp)
.endm

.macro dynamic_reader table
dynamic_node:
    lw      $t6,\table($t9)
    lw      $t7,\table+4($t9)
    subu    $t6,$t8,$t6
    srl     $t6,$t6,2
    sltu    $at,$t6,$t7
    beqz    $at,1f
     lw     $t7,\table+8($t9)
    sltu    $at,$t6,$t7
    beqz    $at,1f
     lw     $t9,\table+16($t9)
    lhu     $t7,2($t8)
    lhu     $v0,0($t8)
    addiu   $t7,$t7,1
    andi    $t7,$t7,0xffff
    sltu    $at,$t6,$t7
    bnez    $at,1f
     sltu   $at,$v0,$t9
    bnez    $at,2f
     nop
1:  li      $v0,-1
2:  jr      $ra
     nop

.endm

.macro finish_node resume, fail
    bltz    $v0,1f
     nop
    j       \resume
     nop
1:  j       \fail
     nop
.endm

.macro start_insert resume, fail
insert_start:
    lhu     $t7,70($s1)
    lhu     $t8,68($s1)
    sltu    $at,$t7,$t8
    beqz    $at,insert_abort
     sh     $t7,40($sp)
    lhu     $t8,0($t6)
    li      $t4,0xffff
    beq     $t8,$t4,1f
     sltu   $at,$t8,$t7
    beqz    $at,insert_abort
     nop
1:  j       \resume
     nop
insert_abort:
    j       \fail
     nop
.endm

.macro next_insert resume, fail
insert_next:
    lhu     $v1,2($t1)
    lhu     $t6,40($sp)
    beq     $v1,$t4,1f
     lhu    $t7,70($s1)
    sltu    $at,$v1,$t7
    beqz    $at,2f
     addiu  $t6,$t6,-1
    blez    $t6,2f
     sh     $t6,40($sp)
1:  j       \resume
     nop
2:  j       \fail
     nop
.endm

.macro owner_readers enter, leave
owner_enter_init:
    sw      $zero,40($sp)
    sw      $zero,44($sp)
    jr      $ra
     lw     $s0,0($v0)
owner_leave_init:
    sw      $zero,32($sp)
    sw      $zero,36($sp)
    jr      $ra
     lw     $s0,0($v0)
owner_enter:
    b       owner_test
     addiu  $t3,$ra,\enter
owner_leave:
    addiu   $t3,$ra,\leave
owner_test:
    beqz    $s0,1f
     lw     $t1,0($t0)
    beq     $s0,$t1,1f
     lw     $t2,4($t0)
    addiu   $t1,$t2,1
    and     $t2,$t2,$t1
    beqzl   $t2,2f
     sw     $s0,0($t0)
2:  sw      $t1,4($t0)
    jr      $t3
     lw     $v0,4($s0)
1:  jr      $ra
     nop
.endm

.macro unlink_owner
owner_unlink:
    move    $t0,$zero
    move    $t1,$zero
1:  lw      $v1,0($v0)
    beqz    $v1,4f
     addiu  $t2,$t1,1
    beq     $t0,$v1,3f
     and    $t1,$t1,$t2
    beqzl   $t1,2f
     move   $t0,$v1
2:  move    $t1,$t2
    beq     $v1,$a0,5f
     nop
    b       1b
     addiu  $v0,$v1,36
5:  lw      $t3,36($v1)
    b       1b
     sw     $t3,0($v0)
3:  sw      $zero,0($v0)
4:
owner_free:
    j       0x80000000
     nop
.endm
