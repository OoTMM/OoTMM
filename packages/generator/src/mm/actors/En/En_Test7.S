#include <combo.h>

/* Use our warp hander */
PATCH_START 0x80af1af0
  la a1,EnTest7_TriggerWarpWrapper
PATCH_END

/* The shortened warp skips Part5's blur cleanup. Avoid blending the
 * saved framebuffer into the fade when the wings would have opened. */
PATCH_START 0x80af1b4c
  nop
  nop
PATCH_END

/* Relocs */
PATCH_START 0x80af3698
.int 0
.int 0
PATCH_END
