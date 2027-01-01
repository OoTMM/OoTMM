#include <combo.h>

PATCH_GROUP PG_ER_DOORS
/* Tail-call from func_808A0900 with the actor and the original side test. */
PATCH_START 0x808a096c
  j DoorShutter_UseBackSide
   move a1,v0
PATCH_END
PATCH_GROUP_END

/* Extend shutter interaction depth for Fierce Deity. */
DoorShutter_SetInteractionDepth:
  lbu t0,0x14b(t2) /* Player.transformation, Fierce Deity = 0 */
  bnez t0,1f
   lui t1,0x4248 /* 50.0f */
  lui t1,0x4280 /* 64.0f */
1:
  jr ra
   mtc1 t1,$f18

PATCH_START 0x808a0ec0
  jal DoorShutter_SetInteractionDepth
   lw t2,0x24(sp) /* Player */
PATCH_END

/* Remove secret shrine requirements */
PATCH_START 0x808a11b0
  li t6,0x280
PATCH_END

/* Use our own "locked door" hook */
PATCH_START 0x808a0c94
  move a1,s0
PATCH_END

PATCH_START 0x808a0c9c
  jal comboDoorIsUnlocked
   nop
PATCH_END

DoorShutter_HomeKeyCount:
  addiu sp,sp,-0x20
  sw ra,0x1c(sp)
  sw a0,0x14(sp)
  sw a2,0x18(sp)
  jal Door_KeyCount
   move a0,a2
  move t2,v0
  lw a2,0x18(sp)
  lw a0,0x14(sp)
  lw ra,0x1c(sp)
  jr ra
   addiu sp,sp,0x20

PATCH_GROUP PG_ER_DOORS_MIX_ROOMS
PATCH_START 0x808a2140
  jal DoorShutter_DrawLock
PATCH_END

PATCH_START 0x808a11f0
  sw a0,0x10(sp)
  sw a2,0x18(sp)
  jal Door_HomeBossKey
   nop
  lw a0,0x10(sp)
  lw a2,0x18(sp)
  move t7,v0
  li t8,-1
  li t6,0x1803
  nop
PATCH_END

PATCH_START 0x808a1238
  jal DoorShutter_HomeKeyCount
   nop
  li t4,-1
  li t3,0x1802
  nop
  nop
PATCH_END

PATCH_START 0x808a1114
  jal Door_ShutterSpendKey
   move a0,a2
  .rept 6
    nop
  .endr
PATCH_END
PATCH_GROUP_END
