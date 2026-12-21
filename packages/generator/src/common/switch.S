#include <combo.h>

PATCH_GROUP PG_ER_DOORS_MIX_ROOMS
#if defined(GAME_OOT)
#define ROOM_AI_EVENT 0x800027a4
#define ROOM_AI_REFILL 0x80006660
#define SEND_MESG 0x80002964
#define AI_INIT 0x800032ec
#else
#define ROOM_AI_EVENT 0x80088e74
#define ROOM_AI_REFILL 0x80098210
#define SEND_MESG 0x8008905c
#define AI_INIT 0x8008a97c
#endif

PATCH_START ROOM_PCM_QUEUE_READ
  .word 0, 0, 0, 0
PATCH_END

PATCH_START ROOM_AI_EVENT
  jal ROOM_AI_REFILL
PATCH_END

PATCH_START ROOM_AI_REFILL
.Lrefill:
  li    t0,ROOM_PCM_QUEUE_READ
  lw    t1,0(t0)
  beqz  t1,3f
   lw   t2,4(t0)
  subu  t3,t2,t1
  sltiu t4,t3,(ROOM_PCM_CHUNK + 1)
  addiu t5,t1,ROOM_PCM_CHUNK
  beqzl t4,2f
   li   t3,ROOM_PCM_CHUNK
  lw    t5,8(t0)
  lw    t4,12(t0)
  sw    zero,8(t0)
  sw    t4,4(t0)
2:
  sw    t5,0(t0)
  lui   t4,0xa450
  sw    t1,0(t4)
  sw    t3,4(t4)
3:
  j     SEND_MESG
   nop
  .if (. - .Lrefill) > 0x50
    .error "AI refill exceeds boot space"
  .endif
PATCH_END

PATCH_START (AI_INIT - 0x18)
  lui t8,%hi(ROOM_PCM_QUEUE_READ)
PATCH_END
PATCH_START AI_INIT
  lw t8,%lo(ROOM_PCM_QUEUE_READ)(t8)
  bnez t8,2f
   li t8,0x3fff
  sw t8,0x10(t6)
  li t9,0xf
  sw t9,0x14(t6)
2:
PATCH_END

#if defined(GAME_OOT)
PATCH_START 0x800a0568
  jal Audio_RoomRetrace
PATCH_END
PATCH_START 0x800ba764
  jal Audio_RoomSubmit
PATCH_END
PATCH_START 0x800c1b8c
  jal Audio_RoomProcessSequence
   move a0,s0
  nop /* Audio_RoomProcessSequence also processes the player's sound. */
PATCH_END
#else
PATCH_START 0x80172f8c
  jal Audio_RoomRetrace
PATCH_END
PATCH_START 0x80192da4
  jal Audio_RoomSubmit
PATCH_END
PATCH_START 0x8019aaa4
  jal Audio_RoomProcessSequence
   move a0,s0
  nop
PATCH_END
#endif
PATCH_GROUP_END

.globl comboGameSwitch2
comboGameSwitch2:
  la sp,0xa0800000
  la t0,(comboGameSwitch3 + 0x20000000)
  jr t0
   nop

.globl comboGameSwitch4
comboGameSwitch4:
  /* Reset the icache */
  la t0,0x80000000
  la t1,0x80004000
.LicacheLoop:
  cache 0,(t0)
  addiu t0,0x20
  bne t0,t1,.LicacheLoop
   nop

  /* Reset the dcache */
  la t0,0x80000000
  la t1,0x80002000
.LdcacheLoop:
  cache 1,(t0)
  addiu t0,0x10
  bne t0,t1,.LdcacheLoop
   nop

  /* Execute the game */
  jr a0
   nop
