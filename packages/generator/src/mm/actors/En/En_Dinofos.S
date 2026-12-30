#include <combo.h>

/* EnDinofos_PostLimbDraw, replacing Collider_UpdateSpheres. */
PATCH_GROUP PG_MM_ENEMY_SHUFFLE
.set push
.set noreorder
PATCH_START 0x8089dca8
  jal EnemyDinofos_UpdateSphere
PATCH_END
.set pop
PATCH_GROUP_END
