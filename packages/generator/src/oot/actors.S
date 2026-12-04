#include <combo.h>

/* Actor_RemoveFromCategory has already unlinked an enemy from the current room. */
PATCH_START 0x80025084
  nop
  nop
  jal SetRoomClearHook
PATCH_END

/* Navi color for CSMC */
PATCH_START 0x8001fa60
  j   Actor_AfterSetNaviToActor
PATCH_END

/* Hook actor run update */
PATCH_START 0x800240d8
  jal Actor_RunUpdate
   move a2,t9
PATCH_END

/* Hook after actors draw */
PATCH_START 0x80024cc4
  j Actor_AfterDrawAll
PATCH_END

PATCH_START 0x808617e0
  addiu at, zero, -129
PATCH_END
