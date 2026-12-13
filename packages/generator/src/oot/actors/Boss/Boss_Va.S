#include <combo.h>

/* Don't spawn Ruto in blue warp */
PATCH_START 0x80985ac4
  nop
  nop
PATCH_END

PATCH_START 0x809896d8
  li a2,0x5d
PATCH_END

/* Fast boss intro */
PATCH_START 0x80985b74
  li t8,1
PATCH_END

/* Body phase 2 uses the same stun effect as phase 4 for boomerang and fin hits. */
PATCH_START 0x809876dc
  lbu t2,0xb1(s0) /* actor.colChkInfo.damageEffect */
  li  at,1
PATCH_END
