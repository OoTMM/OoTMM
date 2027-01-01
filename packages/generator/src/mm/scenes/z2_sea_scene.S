#include <combo.h>

/* Skip hand waving cutscene */
PATCH_VROM 0x028d9000 + 0x1a0f
.byte 0xff
PATCH_END

/* Start idle at both entrances to avoid the boss warp. */
PATCH_VROM 0x028d9000 + 0xa6
.byte 0x0b
PATCH_END

PATCH_VROM 0x028d9000 + 0xb6
.byte 0x0b
PATCH_END
