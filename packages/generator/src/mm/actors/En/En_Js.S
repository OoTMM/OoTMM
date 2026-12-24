#include <combo.h>

PATCH_GROUP PG_ER_DOORS

/* Keep the field child and its existing free replay prompt after completion. */
PATCH_START 0x8096898c
  nop
PATCH_END

/* Keep partial payments when the trial child unloads. Remove the call's relocation. */
PATCH_START 0x80968a44
  nop
PATCH_END
PATCH_START 0x8096adcc
  .int 0
PATCH_END

PATCH_START 0x80969838
  jal EnJs_FinishFieldPayment
  move a0,s0
PATCH_END
PATCH_START 0x80969844
  lw a2,0x2c(sp)
PATCH_END

PATCH_START 0x80969b40
  jal EnJs_StartFieldDialogue
PATCH_END

/* Select the room child's opening dialogue, including the return-only option. */
PATCH_START 0x8096a0ec
  jal EnJs_StartTrialDialogue
PATCH_END

PATCH_START 0x8096a1b0
  jal EnJs_FierceDeityMaskCount
PATCH_END
PATCH_START 0x8096aed0
  .int 0
PATCH_END

PATCH_GROUP_END

/* Do not remove fierce deity */
PATCH_START 0x80968938
  nop
PATCH_END

/* Remove check for fierce deity */
PATCH_START 0x8096a654
  li t7,0xfff
PATCH_END

/* Disable camera zooms */
PATCH_START 0x8096a27c
  nop
PATCH_END

/* Reroute majora dialogue before fight */
PATCH_START 0x8096a528
  nop
PATCH_END

/* Relocs */
PATCH_START 0x8096aedc
.int 0
PATCH_END

PATCH_START 0x8096aee8
.int 0
PATCH_END

/* GI renumbering */
PATCH_START 0x8096a36c
  li a2,GI_MM_MASK_FIERCE_DEITY
PATCH_END
