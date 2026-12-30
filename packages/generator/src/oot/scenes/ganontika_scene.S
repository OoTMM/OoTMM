#include <combo.h>

/* End after the last flash clears, before the lobby fade and warp.
 * The script interpreter then releases the camera and player normally. */
PATCH_GROUP PG_ER_DOORS

PATCH_VROM 0x31a7ed4 /* Forest */
.word 310
PATCH_END
PATCH_VROM 0x31a88d4 /* Water */
.word 310
PATCH_END
PATCH_VROM 0x31a92a4 /* Shadow */
.word 310
PATCH_END
PATCH_VROM 0x31a9c74 /* Fire */
.word 310
PATCH_END
PATCH_VROM 0x31aa6a4 /* Light */
.word 310
PATCH_END
PATCH_VROM 0x31ab074 /* Spirit */
.word 310
PATCH_END

PATCH_GROUP_END

/* Keep the existing fast lobby warp outside Door Rando. */
PATCH_GROUP PG_OOT_TRIAL_LOBBY_WARP

/* Forest */
PATCH_VROM 0x31a8090
.half 0x006b
.half 0x0001
.half 0x0002
.half 0x0002
PATCH_END

/* Water */
PATCH_VROM 0x31a8b18
.half 0x006c
.half 0x0001
.half 0x0002
.half 0x0002
PATCH_END

/* Shadow */
PATCH_VROM 0x31a9430
.half 0x006d
.half 0x0001
.half 0x0002
.half 0x0002
PATCH_END

/* Fire */
PATCH_VROM 0x31a9e00
.half 0x006e
.half 0x0001
.half 0x0002
.half 0x0002
PATCH_END

/* Light */
PATCH_VROM 0x31aa830
.half 0x006f
.half 0x0001
.half 0x0002
.half 0x0002
PATCH_END

/* Spirit */
PATCH_VROM 0x31ab200
.half 0x0070
.half 0x0001
.half 0x0002
.half 0x0002
PATCH_END

PATCH_GROUP_END
