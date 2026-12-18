#include <combo.h>

/* Replace the final gSPDisplayList in EnBoom_Draw after its spin matrix is loaded. */
PATCH_START 0x808bd768
  jal EnBoom_DrawFlightMesh
   move a0,s1
  .space 24
PATCH_END
