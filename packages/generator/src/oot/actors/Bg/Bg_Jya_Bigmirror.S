#include <combo.h>

PATCH_GROUP PG_OOT_PERSISTENT_SPIRIT_MIRRORS

PATCH_START 0x80ac5a3c
  sw  a0, 0x0018 (sp)
PATCH_END

BgJyaBigmirror_AfterInit_Hook:
  lw  a0, 0x0000 (sp)
  j   BgJyaBigmirror_AfterInit
  lw  a1, 0x0004 (sp)

PATCH_START 0x80ac5a90
  j   BgJyaBigmirror_AfterInit_Hook
PATCH_END

BgJyaBigmirror_AfterUpdate_Hook:
  lw  a0, 0x0000 (sp)
  j   BgJyaBigmirror_AfterUpdate
  lw  a1, 0x0004 (sp)

PATCH_START 0x80ac5b00
  j   BgJyaBigmirror_AfterUpdate_Hook
PATCH_END

PATCH_GROUP_END
