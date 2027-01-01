#include <combo.h>

#if defined(GAME_OOT)
PATCH_START 0x80938214
#else
PATCH_START 0x808d3a34
#endif
  .int 0
PATCH_END
