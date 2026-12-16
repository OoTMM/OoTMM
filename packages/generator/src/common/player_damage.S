#include <combo.h>

#if defined(GAME_OOT)
PATCH_START 0x80835d5c
#else
PATCH_START 0x80833b6c
#endif
  jal Player_ApplyHitDamage
   addiu a3,sp,0x38
PATCH_END

#if defined(GAME_OOT)
PATCH_START 0x80853a78
#else
PATCH_START 0x8085ed74
#endif
  .int 0
PATCH_END
