.set noreorder
.set noat
.set mips3
.section .lists,"ax"

#include "list-guards.h"

line_start:
    addiu   $s3,$sp,132
    start_list $s2,124,1f
line_node:
    read_node $s2,124,1f
line_epoch:
    j       0x80000000
     lhu    $t0,162($sp)
1:  j       0x8002d36c
     nop

floor_start:
    addu    $s1,$a1,$t6
    start_list $s3,96,1f
floor_node:
    read_node $s3,96,1f
    j       0x8002c3ac
     andi   $t8,$s6,1
1:  j       0x8002c510
     nop

ceiling_start:
    addu    $s1,$t6,$t7
    start_list $s2,160,1f
ceiling_node:
    read_node $s2,160,1f
    j       0x8002d05c
     move   $a1,$s7
1:  j       0x8002d13c
     nop

sphere_start:
    lw      $s2,16($v0)
    start_list $s3,72,1f
sphere_node:
    read_node $s3,72,1f
    j       0x8002d5a0
     sll    $v1,$v0,4
1:  j       0x8002d6c8
     nop

empty_cell:
    b       progress
     c.olt.s $f16,$f8
occupied_cell:
    c.olt.s $f6,$f18
progress:
    nop
    bc1f    1f
     nop
    j       0x8002f204
     nop
1:  j       0x8002f28c
     nop

dynamic_reader 0x13f8

dyn_floor:
    jal     dynamic_node
     lw     $t9,40($s1)
    andi    $t2,$s7,6
    finish_node 0x8003234c,0x80032464
dyn_wall_z:
    jal     dynamic_node
     move   $t9,$s2
    lw      $t5,5104($s2)
    finish_node 0x800329ec,0x80032fbc
dyn_wall_x:
    jal     dynamic_node
     move   $t9,$s2
    lw      $t3,5104($s2)
    finish_node 0x80032ce4,0x80032fbc
dyn_ceiling:
    jal     dynamic_node
     move   $t9,$s2
    move    $a1,$s7
    finish_node 0x80033310,0x80033454
dyn_line:
    jal     dynamic_node
     lw     $t9,8($s0)
    sll     $t8,$v0,4
    finish_node 0x80033674,0x80033764
dyn_sphere:
    jal     dynamic_node
     move   $t9,$s2
    move    $a2,$s5
    finish_node 0x80033ad4,0x80033b4c

start_insert 0x8002c080,0x8002c268

.section .writers,"ax"
next_insert 0x8002c174,0x8002c268

dynamic_mesh:
    lw      $t6,376($sp)
    lhu     $t8,20($s8)
    lw      $t6,0($t6)
    lw      $t9,0x1408($s5)
    addu    $t6,$t6,$t8
    sltu    $at,$t9,$t6
    bnez    $at,1f
     lw     $t6,372($sp)
    lhu     $t8,12($s8)
    lw      $t6,0($t6)
    lw      $t9,0x140c($s5)
    addu    $t6,$t6,$t8
    sltu    $at,$t9,$t6
    bnez    $at,1f
     andi   $t8,$t7,1
    j       0x800317b4
     nop
1:  j       0x80031ff0
     nop

.section .oldOwners,"ax"
owner_readers 44,40

compact_link:
    lw      $at,0($s0)
    lhu     $at,20($at)
    sltu    $at,$s3,$at
    beqz    $at,1f
     sltu   $at,$a2,$s7
    beq     $a2,$s5,2f
     nop
    beqz    $at,1f
     nop
2:  addiu   $ra,$ra,-0x174
    jr      $ra
     move   $a2,$s7
1:  addiu   $ra,$ra,-0xd0
    jr      $ra
     nop

.section .oldUnlink,"ax"
unlink_owner
