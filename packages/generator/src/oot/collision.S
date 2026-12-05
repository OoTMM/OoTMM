#include <combo.h>

/* Pass the receiving collider element so the sword damage lookup can identify the attacker. */
Boss_GetSwordHitDamage:
  j     CollisionCheck_GetSwordHitDamage
   li   a1, 1

/* King Dodongo, head sphere */
PATCH_START 0x808a1b28
  jal   Boss_GetSwordHitDamage
   move a0, t1
PATCH_END

/* Gohma, eye sphere */
PATCH_START 0x808ab9b0
  lw    a0, 0x7c8(s0)
  jal   Boss_GetSwordHitDamage
PATCH_END

/* Gohma Larva, body cylinder */
PATCH_START 0x808b5914
  jal   EnGoma_GetSwordHitDamage
PATCH_END
EnGoma_GetSwordHitDamage:
  move  a1, zero
  j     CollisionCheck_GetSwordHitDamage
   addiu a0, s0, 0x360

/* Phantom Ganon, body cylinder */
PATCH_START 0x808f7910
  jal   BossGanondrof_GetSwordHitDamage
PATCH_END
BossGanondrof_GetSwordHitDamage:
  li    a1, 1
  j     CollisionCheck_GetSwordHitDamage
   addiu a0, s0, 0x4e8

/* Volvagia, head sphere */
PATCH_START 0x809693f4
  jal   Boss_GetSwordHitDamage
   move a0, t9
PATCH_END

/* Morpha, core cylinder */
PATCH_START 0x809ab994
  addiu a0, s1, 0x1504
  jal   Boss_GetSwordHitDamage
PATCH_END

/* Twinrova, body cylinder */
PATCH_START 0x809d988c
  jal   Boss_GetSwordHitDamage
   addiu a0, s2, 0x5b4
PATCH_END

/* Ganondorf, body cylinder */
PATCH_START 0x809f882c
  jal   Boss_GetSwordHitDamage
   addiu a0, s5, 0x618
PATCH_END
