#include <combo.h>

/* Cursed Ikana post-dungeon-clear link spawn flags */
PATCH_VROM 0x02036000 + 0x12E
.byte 0x02
PATCH_END

/* Cleared Ikana post-dungeon-clear link spawn flags */
PATCH_VROM 0x02036000 + 0x145C6
.byte 0x02
PATCH_END

/* Start idle to stay on the Secret Shrine ledge. */
.macro SECRET_SHRINE_EXIT spawnList
PATCH_VROM 0x02036000 + \spawnList + 12 * 0x10 + 0x0e
.byte 0x0b
PATCH_END
.endm

SECRET_SHRINE_EXIT 0x000b0
SECRET_SHRINE_EXIT 0x0dac0
SECRET_SHRINE_EXIT 0x14548
