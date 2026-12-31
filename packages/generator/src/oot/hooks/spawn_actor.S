#include <combo.h>

PATCH_START Actor_Spawn
  j Actor_SpawnWrapper
   nop
PATCH_END

.globl _Actor_Spawn
_Actor_Spawn:
  addiu   sp,-0x58
  j       Actor_Spawn+0x8
    sw    a2,0x60(sp)

/* Skip En_G_Switch effects for types 0 through 2. */
PATCH_START 0x800252a8
  jal Actor_AllocInstance
PATCH_END

PATCH_START 0x800252e4
  lw a1,0x40(sp)
PATCH_END

Actor_AllocInstance:
  lhu t8,0(v1)
  li t9,0x117
  bne t8,t9,1f
   nop
  lhu t8,0x7e(sp)
  sltiu t8,t8,0x3000
  beqz t8,1f
   nop
  li a0,0x1b8  /* NTSC 1.0 effects offset (0x12e8 - 100*44) */
1:
  j ActorAlloc
   sw a0,0x40(sp)
