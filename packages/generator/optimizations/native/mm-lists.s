.set noreorder
.set noat
.set mips3
#include "list-guards.h"

.section .lists,"ax"
ceiling_start:
    addu    $s1,$t7,$t8
    start_list $s2,152,1f
ceiling_node:
    read_node $s2,152,1f
    j       0x800c1c20
     sll    $t0,$v0,4
1:  j       0x800c1d3c
     nop

sphere_start:
    lw      $s2,16($v0)
    start_list $s3,112,1f
sphere_node:
    read_node $s3,112,1f
    j       0x800c216c
     sll    $a0,$v0,4
1:  j       0x800c22d8
     nop

dynamic_reader 0x1400

dyn_floor:
    jal     dynamic_node
     lw     $t9,44($s0)
    sll     $s2,$v0,4
    finish_node 0x800c7784,0x800c7934
dyn_wall_z:
    jal     dynamic_node
     move   $t9,$s2
    lw      $t5,5104($s2)
    finish_node 0x800c7ee8,0x800c8530
dyn_wall_x:
    jal     dynamic_node
     move   $t9,$s2
    lw      $t1,5104($s2)
    finish_node 0x800c821c,0x800c8530
dyn_ceiling:
    jal     dynamic_node
     move   $t9,$s2
    sll     $t2,$v0,4
    finish_node 0x800c8898,0x800c8a10
dyn_line:
    jal     dynamic_node
     move   $t9,$v1
    lw      $t4,5104($v1)
    finish_node 0x800c8c70,0x800c8d94
dyn_sphere:
    jal     dynamic_node
     move   $t9,$s2
    sll     $t9,$v0,4
    finish_node 0x800c9138,0x800c91e4

.section .writers,"ax"
start_insert 0x800c0be4,0x800c0dcc
next_insert 0x800c0cd8,0x800c0dcc
owner_readers 28,24
unlink_owner

.section .meshFail,"ax"
    lw      $t5,116($sp)
    lui     $t0,0x800c
    addiu   $t0,$t0,0x69b8
    lhu     $t1,0x138c($t5)
    sw      $t0,8($s2)
    sh      $zero,22($s2)
    ori     $t1,$t1,4
    sh      $t1,0x138c($t5)
    lbu     $t0,0($s6)
    nop
    ori     $t0,$t0,1
    j       0x800c7318
     sb     $t0,0($s6)
