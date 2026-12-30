#include <combo.h>

/* Reuse both foot transforms for the shadow. */
PATCH_GROUP PG_OOT_ENEMY_SHUFFLE
.set push
.set noreorder
PATCH_START 0x8089bec0
  bne t6,at,. + (0x8089bffc - 0x8089bec0)
PATCH_END
PATCH_START 0x8089c020
  jal EnZf_SetLeftFoot
   move a1,s0
PATCH_END
PATCH_START 0x8089c030
  jal EnZf_SetRightFoot
   move a1,s0
PATCH_END
.set pop
PATCH_GROUP_END
