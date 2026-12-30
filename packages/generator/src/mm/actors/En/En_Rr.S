#include <combo.h>

/* 0x808fb938 calls EnRr_CheckGrab outside the overlay. */
PATCH_START 0x808fc4c4
  .int 0
PATCH_END
