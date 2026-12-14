#include <combo.h>

PATCH_START 0x8009c064
  jal DrawHUDWrapper
PATCH_END

PATCH_START 0x80064e10
  addiu at,a3,0xf
PATCH_END

RupeeCountLoopHook:
  la    t6,gHudRupeesBuffer
  addu  t6,s0
  jr ra
   lbu   t8,0(t6)

PATCH_START 0x80075cac
  li s0,0
PATCH_END

PATCH_START 0x80075cb8
  jal RupeeCountLoopHook
   nop
  nop
PATCH_END

/* Native Interface_Draw has already installed the B icon combiner and alpha.
 * Resume at its register setup for C-left when the form supplies B. */
PATCH_START 0x80075dec
  j FormHudB
   move a0,s6
  nop
PATCH_END

FormHudB:
  lui   t9,%hi(gFormHudALabel)
  sw    zero,%lo(gFormHudALabel)(t9)
  lh    t9,0x1fa(s7)
  bnez  t9,FormHudInterfaceB
   nop
  lw    t9,gFormDrawHud
  beqz  t9,FormHudNormalB
   nop
  jalr  t9
   nop
  bnez  v0,FormHudCompletedB
   nop
FormHudNormalB:
  j     0x80075df8
   nop
FormHudInterfaceB:
  j     0x80075ec0
   lui  s0,0xfc30
FormHudCompletedB:
  j     0x80075ea8
   nop

PATCH_START 0x800765a0
  jal FormHudA
PATCH_END

PATCH_START 0x800765b8
  jal FormHudA
PATCH_END

FormHudA:
  lw    t0,gFormHudALabel
  beqz  t0,FormHudOriginalA
   nop
  move  a1,t0
FormHudOriginalA:
  j     0x800739cc
   nop

PATCH_GROUP PG_ER_DOORS_MIX_ROOMS
PATCH_START 0x80075894
  j 0x800758bc
   nop
PATCH_END
PATCH_START 0x800758d0
  lui t8,%hi(gHudKeyCount)
  lb t8,%lo(gHudKeyCount)(t8)
PATCH_END
PATCH_START 0x800759f0
  lui t7,%hi(gHudKeyCount)
  lb t7,%lo(gHudKeyCount)(t7)
PATCH_END
PATCH_GROUP_END
