#include <combo.h>

/* Fix keese eyes drawing on held items */
PATCH_START 0x80877a04
  lw    t0, 0(a2)
  beqz  t0, .+(0x80877a4c-0x80877a08)
PATCH_END
