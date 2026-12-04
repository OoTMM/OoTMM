#include <combo.h>

PATCH_START 0x809adb08
  jal comboEnemyNativeGaroIntro
PATCH_END

/* EnJso_CirclePlayer: check for a fall before calling EnJso_SetupReappear. */
PATCH_START 0x809aea58
  move  a0,s0
  jal   comboEnemyNativeGaroShouldReappear
   move a1,t8
  lwc1  $f16,0x44(sp)
  beqz  v0,.+0x2c
   move a0,s0
  b     .+0x14       
   nop
PATCH_END
