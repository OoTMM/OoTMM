#include <combo.h>

PATCH_START 0x80167f60
  jal DrawHUDWrapper
PATCH_END

PATCH_START 0x80100c04
  addiu at,a3,0xf
PATCH_END

PATCH_START 0x8011ff54
  li t0,0
PATCH_END

RupeeCountLoopHook:
  la    t9,gHudRupeesBuffer
  jr ra
    addu  t9,t0

PATCH_START 0x8011ff94
  jal RupeeCountLoopHook
PATCH_END

PATCH_START 0x8011ffac
  lbu t6,0(t9)
PATCH_END

PATCH_GROUP PG_ER_DOORS_MIX_ROOMS
PATCH_START 0x8011f560
  j 0x8011f5a4
   nop
PATCH_END
PATCH_START 0x8011f5b4
  lui t8,%hi(gHudKeyCount)
  lb t8,%lo(gHudKeyCount)(t8)
PATCH_END
PATCH_START 0x8011f6b4
  lui v1,%hi(gHudKeyCount)
  lb v1,%lo(gHudKeyCount)(v1)
PATCH_END
PATCH_GROUP_END
