#include <combo.h>

PATCH_GROUP PG_ER_DOORS_MIX_ROOMS
#if defined(GAME_OOT)
PATCH_START 0x800032ec
#else
PATCH_START 0x8008a97c
#endif
  lw t8,4(t6)
  bnez t8,2f
   li t8,0x3fff
  sw t8,0x10(t6)
  li t9,0xf
  sw t9,0x14(t6)
2:
PATCH_END

#if defined(GAME_OOT)
PATCH_START 0x800a0568
  jal Audio_RoomRetrace
PATCH_END
PATCH_START 0x800ba764
  jal Audio_RoomSubmit
PATCH_END
PATCH_START 0x800c1b8c
  jal Audio_RoomProcessSequence
PATCH_END
#else
PATCH_START 0x80172f8c
  jal Audio_RoomRetrace
PATCH_END
PATCH_START 0x80192da4
  jal Audio_RoomSubmit
PATCH_END
PATCH_START 0x8019aaa4
  jal Audio_RoomProcessSequence
PATCH_END
#endif
PATCH_GROUP_END

.globl comboGameSwitch2
comboGameSwitch2:
  la sp,0xa0800000
  la t0,(comboGameSwitch3 + 0x20000000)
  jr t0
   nop

.globl comboGameSwitch4
comboGameSwitch4:
  /* Reset the icache */
  la t0,0x80000000
  la t1,0x80004000
.LicacheLoop:
  cache 0,(t0)
  addiu t0,0x20
  bne t0,t1,.LicacheLoop
   nop

  /* Reset the dcache */
  la t0,0x80000000
  la t1,0x80002000
.LdcacheLoop:
  cache 1,(t0)
  addiu t0,0x10
  bne t0,t1,.LdcacheLoop
   nop

  /* Execute the game */
  jr a0
   nop
