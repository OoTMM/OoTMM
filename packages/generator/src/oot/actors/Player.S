#include <combo.h>
#include <combo/actor_id.h>

/* Keep native floor/material and form sound lookup for zora */
FormSoundBoots:
  addiu sp,sp,-0x20
  sw    ra,0x1c(sp)
  sw    a0,0x18(sp)
  sw    a3,0x14(sp)
  jal   OotPlayerForm
   nop
  lw    ra,0x1c(sp)
  lw    a0,0x18(sp)
  lw    a3,0x14(sp)
  addiu sp,sp,0x20
  li    t6,ITEM_OOT_FORM_ZORA
  bne   v0,t6,FormSoundNativeBoots
   lh   t6,0(a0)
  beqz  t6,FormSoundBootsDone
   move t6,zero
FormSoundNativeBoots:
  lb    t6,0x13f(a0)
FormSoundBootsDone:
  jr    ra
   li   at,1

PATCH_START 0x80830800
  jal FormSoundBoots
   nop
PATCH_END

PATCH_START 0x80830854
  jal FormSoundBoots
   nop
PATCH_END

PATCH_START 0x808308a0
  jal FormSoundBoots
   nop
PATCH_END

/* Let Player_CapSpeedXZ handle directional jumps, including Deku side hops. */
PATCH_START 0x808422e4
  nop
PATCH_END

PATCH_START 0x80842484
  jal   Player_BlockJumpLedgeGrab
   move a0,s0
  bnez  v0,.+(0x808427a8-0x8084248c)
   mtc1 zero,$f0
PATCH_END

/* Player_SetupRoll */
.globl Player_NativeSetupRoll
.globl Player_NativeWaterUpdate
Player_NativeWaterUpdate:
Player_NativeSetupRoll:
  addiu sp,sp,-0x18
  jr a2
   sw ra,0x14(sp)

/* Player_GetEnvironmentalHazard */
.globl Player_NativeEnvironmentalHazard
Player_NativeEnvironmentalHazard:
  addiu sp,sp,-0x28
  j 0x80079dd8
   sw ra,0x14(sp)

/* Guard entry points with unrelocated prologue. */
.globl Player_NativeGuardEntry
Player_NativeGuardEntry:
  addiu sp,sp,-0x38
  jr a2
   sw s0,0x28(sp)

/* Expand the GI buffer size to 0x8000 */
PATCH_START 0x80844f7c
  li a0,0x8008
PATCH_END

PATCH_START 0x80844f78
  jal Player_AllocObjectBuffer
PATCH_END

/* Resolve form B items while preserving swordless fishing and button status. */
playerHookCastRod:
  la    a0,gSaveContext
playerHookKeepRod:
  HOOK_CALL_RET Player_GetBButtonItem
  la    at,gSaveContext
  lbu   t6,0x13e2(at)
  li    at,0x59
  beq   v0,at,.LplayerHookRod_End
   li   at,0xfff
  li    at,0xff
.LplayerHookRod_End:
  jr  ra
   nop

PATCH_START 0x80831f64
  jal playerHookKeepRod
   nop
PATCH_END

PATCH_START 0x80831d8c
  sw    ra,0x00(sp)
  jal   playerHookCastRod
   nop
  lw    ra,0x00(sp)
PATCH_END

/* Disable calls to Item_CheckObtainability */
PATCH_START 0x8083c6f0
  li v0,0xff
PATCH_END

PATCH_START 0x8083c830
  li v0,0xff
PATCH_END

PATCH_START 0x8083c858
  li v0,0xff
PATCH_END

PATCH_START 0x8083c944
  li v0,0xff
PATCH_END

/* Use our wrapper */
PATCH_START 0x800fc548
  .int Player_UpdateWrapper
PATCH_END

/* Use our dpad hook */
Player_DpadHook_Trampoline:
  j   Player_DpadHook
   lw a1,0x2c(sp)

PATCH_START 0x80831f3c
  jal Player_DpadHook_Trampoline
PATCH_END

Player_WriteTransitionFlagHook:
  /* Replaced code */
  sh t6,0x1e1a(at)

  /* Set the transition flag */
  li  v0,1
  lui t6,%HI(gIsEntranceOverride)
  sb  v0,%LO(gIsEntranceOverride)(t6)

  /* Replaced code */
  jr ra
   lh v0,0x1e1a(v1)

PATCH_START 0x808372ac
  jal Player_WriteTransitionFlagHook
   nop
PATCH_END

/* Remove reloc for some UseItem call */
PATCH_START 0x80853520
.int 0
PATCH_END

ChildHookHand:
  lw   a0,(gSaveContext+0x04)
  beqz a0,ChildHookHand_End
   nop
  lw t7,gDlistHookshotBodyFP
  sw t7,0(a2)

ChildHookHand_End:
  li         v0,0
  lw         ra,0x1c(sp)
  addiu      sp,0x20
  jr         ra
   nop

/* Player_DrawImpl appends Link's bracelet, gauntlets and boots after
 * drawing the skeleton. A successfully drawn MM body supplies its own
 * geometry. For human draws, resume both native override checks. */
PATCH_START 0x8007a0d8
  j Player_FormEquipmentTail
   nop
PATCH_END

Player_FormEquipmentTail:
  bnez v0,.LformEquipmentDone
   lw v0,0x58(sp)
  j 0x8007a0e0
   lui t8,0x8008
.LformEquipmentDone:
  j 0x8007a2e4
   nop

/* Use a dummy dlist as child for hook hand */
PATCH_START 0x8007ae90
  j ChildHookHand
PATCH_END

ChildHookAim:
  /* Replaced code */
  lw   a0,(gSaveContext+0x04)
  beqz a0,ChildHookAim_End
   nop
  lw t3,gDlistHookshotReticle

ChildHookAim_End:
  sw  t3,0x4(v1)
  sw  t2,0x0(v1)
  jr  ra
   nop

/* Use a dummy dlist as child for hook aim */
PATCH_START 0x8007b714
  jal ChildHookAim
   nop
PATCH_END

/* Use our handler to draw GI */
PATCH_START 0x8007b3fc
  jal comboPlayerDrawGI
PATCH_END

/* Use our handler to set the draw GI ID */
PATCH_START 0x808312e4
  j comboPlayerSetDrawGi
   nop
PATCH_END

/* Disable a check for heart container */
PATCH_START 0x80838590
  li at,0x7fff
PATCH_END

/* Disable a check for masks */
PATCH_START 0x80831e80
  li v0,0
PATCH_END

/* Use our wrapper */
PATCH_START 0x808323a4
  jal Player_ProcessItemButtonsWrapper
PATCH_END

PATCH_START 0x80853554
.int 0
PATCH_END

DrawMaskTrampoline:
  HOOK_CALL comboDrawExtendedMask
  jr ra
   nop

/* Use our mask drawing hook */
PATCH_START 0x808483c4
  jal DrawMaskTrampoline
   nop
  nop
  nop
  nop
  nop
  nop
PATCH_END

PATCH_START 0x80855668
.int 0
PATCH_END

/* Use our handler to draw the deku stick */
DrawDekuStickTrampoline:
  HOOK_CALL Player_DrawDekuStick
  jr ra
   nop

PATCH_START 0x8007b8b8
  jal DrawDekuStickTrampoline
   nop
  nop
PATCH_END

PATCH_START 0x80079848
  lw      a0,0x18(sp)
  j       Player_AfterSetEquipmentData
   addiu  sp,0x18
PATCH_END

/* Use our override handlers */
.globl Player_OverrideLimbDrawGameplayDefault
Player_OverrideLimbDrawGameplayDefault:
  addiu sp,-0x28
  j     _Player_OverrideLimbDrawGameplayDefault+8
   sw   s0,0x20(sp)

PATCH_START _Player_OverrideLimbDrawGameplayDefault
 j Player_OverrideLimbDrawGameplayDefaultWrapper
  nop
PATCH_END

.globl Player_OverrideLimbDrawPause
Player_OverrideLimbDrawPause:
  sw  a0,0x0(sp)
  j   _Player_OverrideLimbDrawPause+8
   sw a3,0xc(sp)

PATCH_START _Player_OverrideLimbDrawPause
 j Player_OverrideLimbDrawPauseWrapper
  nop
PATCH_END

.globl Player_OverrideLimbDrawGameplayFirstPerson
Player_OverrideLimbDrawGameplayFirstPerson:
  addiu sp,-0x20
  j   _Player_OverrideLimbDrawGameplayFirstPerson+8
   sw ra,0x1c(sp)

PATCH_START _Player_OverrideLimbDrawGameplayFirstPerson
 j Player_OverrideLimbDrawGameplayFirstPersonWrapper
  nop
PATCH_END

/* Use our hook to get the bow/sling string data */
GetBowSlingshotStringData:
  HOOK_CALL_RET Player_GetBowSlingshotStringData
  jr ra
   nop

PATCH_START 0x8007bbdc
  jal GetBowSlingshotStringData
   nop
  move t8,v0
  nop
  nop
PATCH_END

/* Use our Agony handler */
PATCH_START 0x808470a4
  jal Player_RumbleAgony
PATCH_END

/* Reloc */
PATCH_START 0x808554c4
.int 0
PATCH_END

/* Show the "Open" action in front of underwater chests */
PATCH_START 0x8084564c
  nop
PATCH_END

/* Allow opening underwater chests */
CheckUnderwaterChestPreventOpen:
  /* Check for underwater */
  lw t1,0x670(s0)
  andi t1,0x400
  beqz t1,CheckUnderwaterChestPreventOpenGood
   nop

  /* Check for iron boots */
  lb t1,0x13f(s0)
  addiu t1,-1
  beqz t1,CheckUnderwaterChestPreventOpenGood
   nop
  jr ra
   li t2,1

CheckUnderwaterChestPreventOpenGood:
  jr ra
   li t2,0

PATCH_START 0x8083c7e8
  jal CheckUnderwaterChestPreventOpen
   nop
PATCH_END

PATCH_START 0x8083179c
  j     Player_CustomItemToItemAction
   or   a1, v0, zero
PATCH_END

Player_ActionToCutsceneItem_Hook:
  addiu   t5, a1, -0x2b
  slti    at, a1, PLAYER_CUSTOM_IA_MIN
  beqzl   at, .+0x8
   li     t5, -1
  jr      ra
   nop

PATCH_START 0x8083920c
  jal   Player_ActionToCutsceneItem_Hook
   lb   a1, 0x0144 (s0)
PATCH_END

PATCH_START 0x80839224
  addiu   v1, v0, 0
PATCH_END

PATCH_START 0x80839230
  slti    at, v1, 0xe
PATCH_END

Player_ShouldAlwaysExchangeBottle_Hook:
  addiu   sp, sp, -0x18
  sw      ra, 0x0014 (sp)
  jal     Player_ShouldAlwaysExchangeBottle
   lb     a0, 0x0144 (s0)
  or      at, v0, zero
  lb      a1, 0x0144 (sp)
  or      a0, s0, zero
  lw      ra, 0x0014 (sp)
  jr      ra
   addiu  sp, sp, 0x18

PATCH_START 0x8083923c
  jal   Player_ShouldAlwaysExchangeBottle_Hook
   nop
  bnez  at, .+0x44
PATCH_END

Player_ShouldInitiateItemExchangeHook:
  HOOK_CALL_RET Player_ShouldInitiateItemExchange
  jr ra
    nop

PATCH_START 0x80839320
  lw      a1, 0x002c (sp)
  jal     Player_ShouldInitiateItemExchangeHook
   or     a0, s0, zero
  beqzl   v0, .+0xd0
   lw     t4, 0x002c (sp)
  lb      v0, 0x0683 (s0)
  addiu   a0, zero, 0x0004
  lw      v1, 0x0684 (s0)
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
  nop
PATCH_END

PATCH_START 0x8007B974
  or      a0, s0, zero
  lui     a2, 0x800f
  jal     Player_ActionToBottleColor
   addiu   a2, 0x7bd0
  or      a3, v0, zero
  nop
  nop
PATCH_END

Player_ActionToDrinkType_Hook:
  addiu   sp, sp, -0x18
  sw      ra, 0x0014 (sp)
  or      a0, s0, zero
  jal     Player_ActionToDrinkType
   or     a1, v1, zero
  or      v1, v0, zero
  lw      ra, 0x0014 (sp)
  li      t0, 0x140
  lui     at, 0x8012
  jr      ra
   addiu  sp, sp, 0x18

PATCH_START 0x8084cc64
  jal     Player_ActionToDrinkType_Hook
   nop
PATCH_END

Player_IsActionMask:
  slti    at, a2, 0x3a
  bnezl   at, return
   li     v0, 0
  slti    at, a2, PLAYER_CUSTOM_IA_MIN
  beqzl   at, return
   li     v0, 0
  li      v0, 1
return:
  jr      ra
   or     a0, a3, zero

PATCH_START 0x80834300
  jal     Player_IsActionMask
   nop
  beqz    v0, .+0x30
PATCH_END

Player_IsActionNotGetItem:
  slti    at, t5, PLAYER_CUSTOM_IA_MIN
  beqz    at, return2
   li     at, 1
  slti    at, t5, 0x2b
return2:
  jr      ra
   addiu  t3, t2, -0x6

PATCH_START 0x8084d2b4
  jal     Player_IsActionNotGetItem
   nop
PATCH_END

PATCH_START 0x808464dc
  lw      a0, 0x00c8(sp)
  jal     Player_FormLedgeClimbType
   move   a1, s0
  b       .+(0x80846564-0x808464e8)
   sb     v0, 0x00c7(sp)
PATCH_END

PATCH_START 0x808465fc
  lw      a2, 0x00c0 (sp)
  lw      a0, 0x00c8 (sp)
  jal     Player_UpdateBgId
   or     a1, s0, zero
PATCH_END

PATCH_START 0x80844f90
  or      a0, s1, zero
  jal     Player_HandleRespawnFlag
   or     a1, s0, zero
  b       .+0xf4
   or     t0, v0, zero
PATCH_END

PATCH_START 0x8083413c
  jal     Player_ShouldExplosiveError
   sw     a3, 0x002c (sp)
  beqz    v0, .+0x64
   lw     a3, 0x002c (sp)
  b       .+0x4c
   nop
PATCH_END

PATCH_START 0x80831928
  or      a0, s0, zero
  jal     Player_DeductExplosiveAmmo
   sw     a3, 0x0044 (sp)
  nop
PATCH_END

Player_IsActionCutsceneItem_Hook:
  sb      a2, 0x0027 (sp)
  j       Player_IsActionCutsceneItem
   sw     a3, 0x002c (sp)

PATCH_START 0x80834338
  jal     Player_IsActionCutsceneItem_Hook
   or     a0, a2, zero
  lb      a2, 0x0027 (sp)
  lw      a3, 0x002c (sp)
  beqz    v0, .+0x64
   nop
PATCH_END

PATCH_START 0x80831a58
  jal     Player_InvokeItemActionInitFunc
   or     a2, t9, zero
PATCH_END

PATCH_START 0x808535a4
.int 0
PATCH_END

PATCH_START 0x8085361c
.int 0
PATCH_END

PATCH_START 0x8085366c
.int 0
PATCH_END

Player_ShouldDamageRecoil_Hook:
  addiu   sp, sp, -0x18
  sw      ra, 0x0014 (sp)
  sw      a0, 0x0018 (sp)
  sw      a1, 0x001c (sp)
  or      a0, s0, zero
  jal     Player_ShouldDamageRecoil
   addiu  a1, sp, 0x0064 + 0x18
  lw      a0, 0x0018 (sp)
  lw      a1, 0x001c (sp)
  lw      ra, 0x0014 (sp)
  jr      ra
  addiu   sp, sp, 0x18

PATCH_START 0x80836634
  li      t0, 20               /* native body-hit invincibility duration */
  jal     Player_ShouldDamageRecoil_Hook
   sw     t0, 0x18(sp)
  lb      v1, 0x0a68 (s0)
  beqzl   v0, .+(0x808367fc-0x80836644)
   lbu    t4, 0x0a77 (s0)
  or      a0, s0, zero
  addiu   a1, zero, 0x00b4
  addiu   a2, zero, 0x0014
  addiu   a3, zero, 0x0064
  b       .+(0x80836688-0x8083665c)
   lw     t0, 0x0064(sp)

  /* 0x80836664: entered only for a body hit from the active Goron bank. */
  lui     t9, %hi(gFormGoronBodyHit)
  lw      t9, %lo(gFormGoronBodyHit)(t9)
  sw      a3, 0x50(sp)       /* attacking actor */
  addiu   a1, sp, 0x18       /* seventh argument to the native damage handler */
  jalr    t9
   move   a0, s0
  lw      a3, 0x50(sp)
  b       .+(0x808368ec-0x80836680)
   move   a2, v0             /* native hit response */
PATCH_END

PATCH_START 0x80853c70
.int 0
PATCH_END

/* MM checks the Deku and Goron attack cylinders alongside the two melee quads.
 * Forced knockback and shield bounces have already been handled here. */
PATCH_START 0x80836828
  lb      t9, 0x0853(s0)       /* Player.formBodyCollision */
  bltz    t9, .+0x1c          /* skip damage */
   lbu    t7, 0x04e4(s0)       /* meleeWeaponQuads[0].base.atFlags */
  lbu     t9, 0x0564(s0)       /* meleeWeaponQuads[1].base.atFlags */
  or      t7, t7, t9
  andi    t7, t7, 2           /* AT_HIT */
  beqzl   t7, .+0x14          /* check the body cylinder */
   lbu    t2, 0x0499(s0)
PATCH_END

/* Keep the native swimming response. Otherwise use the collision-frame shell
 * state before selecting the standing player's hit effect at 0x808368a4. */
PATCH_START 0x80836890
  bltz    t6, .+(0x808368ec-0x80836890)
   move   a2, zero
  lb      t0, 0x0853(s0)
  bgtz    t0, .+(0x80836664-0x8083689c)
   lbu    v0, 0x00b3(s0)
PATCH_END

/* The body-hit duration is already in its argument slot. */
PATCH_START 0x80836904
  nop
  nop
PATCH_END

PATCH_START 0x80853cc8
.int 0
PATCH_END

PATCH_START 0x8085558c
.int 0
PATCH_END

/* goron lava protection */
Player_FormFloorDamageType:
  move a1,s0
  j OotForm_FloorDamageType
   lw a2,0x74(sp)

PATCH_START 0x80836940
  jal Player_FormFloorDamageType
PATCH_END

PATCH_START 0x80853bbc
  .int 0
PATCH_END

/* Keep Dark Link's environmental damage separate from the real player. */
Player_EnvironmentalDamageS0:
  j Player_InflictEnvironmentalDamage
   move a2,s0

Player_EnvironmentalBurnDamage:
  j Player_InflictStatusDamage
   lw a2,0x7c(sp)

Player_EnvironmentalIceDamage:
  j Player_InflictStatusDamage
   move a2,s0

PATCH_START 0x80836410
  jal Player_EnvironmentalDamageS0
PATCH_END

PATCH_START 0x80841fbc
  jal Player_EnvironmentalDamageS0
PATCH_END

PATCH_START 0x80846fd4
  jal Player_EnvironmentalBurnDamage
PATCH_END

PATCH_START 0x8084dcac
  jal Player_EnvironmentalIceDamage
PATCH_END

/* The environmental damage hooks */
PATCH_START 0x80853b38
  .int 0
PATCH_END

PATCH_START 0x80854d68
  .int 0
PATCH_END

PATCH_START 0x808554b0
  .int 0
PATCH_END

PATCH_START 0x80855e44
  .int 0
PATCH_END

/* The knob-door left/right pose branches share one call to the player animation helper. */
PATCH_START 0x80853d40
  .int 0
PATCH_END

/* Preserve the original fidget/health path for human Link and Fierce Deity.
 * PLAYER_FORM_DEKU/GORON/ZORA and focused actors always use the default idle. */
PATCH_START 0x8083ea64
  jal OotForm_IdleChoice
   move a0,s0
  bltz v0, .+0x34
   lw t7,0x0670(s0)
  nop
PATCH_END

/* Relocation records for replaced player-overlay instructions. */
PATCH_START 0x80853400
  .int 0
  .int 0
PATCH_END

/* Player_CalcSpeedAndYawFromControlStick: retain the original cap and use
 * MM's selected form response in the existing f14 slope/terrain drag inputs. */
PATCH_START 0x808351bc
  lh a0,0x888(a1)
  sw a2,0x20(sp)
  sw a1,0x1c(sp)
  jal OotForm_MovementSlope
   addiu a3,sp,0x10
  mtc1 zero,$f16
  lw a1,0x1c(sp)
  lw a2,0x20(sp)
  mov.s $f14,$f0
  li v0,1
  b .+0x38
   lwc1 $f12,0x870(a1)
PATCH_END

PATCH_START 0x8083521c
  lwc1 $f0,0x10(sp)
PATCH_END

PATCH_START 0x80853968
  .int 0
  .int 0
PATCH_END

PATCH_START 0x80854aa0
  .int 0
PATCH_END

PATCH_START 0x808540b8
  .int 0
PATCH_END

PATCH_START 0x808540f4
  .int 0
PATCH_END

PATCH_START 0x808554d4
  .int 0
PATCH_END

/* Player_HandleSlopes at 0x80846760 now calls Player_FormHandleSlopes. */
PATCH_START 0x80855428
  .int 0
PATCH_END

/* Replaced JAL to the floor/gravity/particle update at 0x80847bc8. */
PATCH_START 0x808555b4
  .int 0
PATCH_END

/* Replaced internal JALs for leaving the ground and catching a ledge. */
PATCH_START 0x80855590
  .int 0
PATCH_END

PATCH_START 0x80853f0c
  .int 0
PATCH_END

/* Replace the native age check. The remaining wall and player-state checks use a2. */
PATCH_START 0x8083d158
  jal Player_GetCrawlspaceWallFlags
   move a0,a2
  move a2,v0
PATCH_END

/* Player_UpdateBodyBurn at 0x80847200 now dispatches through formBodyBurn. */
PATCH_START 0x808554e0
  .int 0
PATCH_END

/* The form ledge takeoff redirects the internal JAL at 0x808386c0. */
PATCH_START 0x80853e58
  .int 0
PATCH_END

.macro RutoDoorCheck name, reg, doorType
\name:
  li   at, 2
  bne  \doorType, at, 1f
   li  at, -1
  li   at, ACTOR_DOOR_CARGO
  beq  \reg, at, 1f
   nop
  li   at, ACTOR_EN_RU1
1:
  jr   ra
   nop
.endm

RutoDoorCheck Door_CheckHeldRuto, t8, v1
RutoDoorCheck Door_CheckRutoPrompt, t7, t4

PATCH_GROUP PG_ER_DOORS
PATCH_START 0x80837954
  jal Door_CheckHeldRuto
   lh t8, 0(v0)
PATCH_END
PATCH_START 0x808455f4
  jal Door_CheckRutoPrompt
   lh t7, 0(t6)
PATCH_END
PATCH_START 0x80837f08
  move    a2, t6
  move    a1, s1
  jal     Player_StartRoomTransition
   sw     a3, 0x003c (sp)
  .rept 17
    nop
  .endr
PATCH_END
PATCH_GROUP_END

PATCH_GROUP PG_ER_DOORS
PATCH_START 0x8009d010
  jal Door_SetupFirstRoom
PATCH_END
PATCH_GROUP_END
