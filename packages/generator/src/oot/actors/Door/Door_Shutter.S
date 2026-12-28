#include <combo.h>

/* Use our own "door locked" handler */
PATCH_START 0x808b86ec
  move a1,s0
PATCH_END

PATCH_START 0x808b86f4
  jal comboDoorIsUnlocked
   nop
PATCH_END

PATCH_GROUP PG_ER_DOORS
PATCH_START 0x808b9620
  jal Door_FinishShutterClose
PATCH_END
PATCH_START 0x808b9668
  jal Door_FinishShutterClose
PATCH_END
PATCH_START 0x808ba544
  .int 0, 0
PATCH_END

/* DoorShutter_SetupDoor: resolve the back side after the room and key */
PATCH_START 0x808b8424
  sw a2,0x18(sp)
  sw t0,0x10(sp)
  jal DoorShutter_BackType
   move a0,a2
  lw t0,0x10(sp)
  lw a2,0x18(sp)
  .rept 4
    nop
  .endr
PATCH_END

/* DoorShutter_Unbar: select Idle or UnbarredCheckSwitchFlag for this side.
 * Keep the relocated action addresses and the original beqz to Idle. */
PATCH_START 0x808b92dc
  jal DoorShutter_ShouldCheckSwitch
   nop
PATCH_END

PATCH_START 0x808b92ec
  lw a0,0x18(sp)
  nop
PATCH_END
PATCH_GROUP_END

DoorShutter_HomeKeyCount:
  addiu sp,sp,-0x20
  sw ra,0x1c(sp)
  sw v0,0x18(sp)
  sw v1,0x14(sp)
  jal Door_KeyCount
   move a0,s0
  move t3,v0
  lw v1,0x14(sp)
  lw v0,0x18(sp)
  lw ra,0x1c(sp)
  jr ra
   addiu sp,sp,0x20

PATCH_GROUP PG_ER_DOORS_MIX_ROOMS
/* Refresh same-room locks when the shutter checks the player's side. */
PATCH_START 0x808b8970
  jal DoorShutter_GetPlayerPos
PATCH_END

PATCH_START 0x808b870c
  lw t0,0x24(sp)
  nop
  nop
  nop
PATCH_END

PATCH_START 0x808ba0cc
  jal DoorShutter_DrawLock
   move a1,s1
PATCH_END

PATCH_START 0x808b8cdc
  sw v1,0x10(sp)
  jal Door_HomeBossKey
   nop
  lw v1,0x10(sp)
  move t9,v0
  li t0,-0x204
  nop
PATCH_END

PATCH_START 0x808b8d08
  jal DoorShutter_HomeKeyCount
   nop
  li t4,-0x203
  nop
PATCH_END

PATCH_START 0x808b8c64
  jal Door_ShutterSpendKey
   move a0,s0
  .rept 7
    nop
  .endr
PATCH_END
PATCH_GROUP_END
