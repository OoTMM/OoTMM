#include <combo.h>

/* Match randomized Big Octo's Biggoron Sword and Giant's Knife damage. */
.equ Bigokuta_DamageTable, 0x809b9dd8

PATCH_START Bigokuta_DamageTable + 10 /* Slash */
.byte 4
PATCH_END

PATCH_START Bigokuta_DamageTable + 23 /* Spin */
.byte 4
PATCH_END

PATCH_START Bigokuta_DamageTable + 26 /* Jump attack */
.byte 8
PATCH_END
