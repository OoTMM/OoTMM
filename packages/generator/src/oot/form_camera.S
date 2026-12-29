#include <combo.h>

/* NTSC 1.0 Camera_Subj3, after the eye and at-offset parameters are read.
 * Keep its room transition/collision logic. MM ZORAFIN uses 100/100;
 * DEKUSHOOT uses a five-unit eye distance and a mouth-height look offset.
 * The scoped camera pointer keeps human and unrelated cameras untouched. */
OotForm_AimCameraParameters:
  addiu sp,sp,-0x10
  sw    t9,0x00(sp)
  sw    at,0x04(sp)
  /* Preserve the replaced store before applying the form's at-offset. */
  swc1  $f10,0x18(s0)
  lui   t9,%hi(gOotFormAimCamera)
  lw    t9,%lo(gOotFormAimCamera)(t9)
  bne   t9,s0,.LaimCameraParameters_End
   nop
  lh    t9,0x144(s0)
  li    at,11
  beq   t9,at,.LaimCameraParameters_Deku
   nop
  li    at,10
  beq   t9,at,.LaimCameraParameters_Fins
   li   at,7
  bne   t9,at,.LaimCameraParameters_End
   nop
  /* Underwater AIM_ADULT uses bow offsets. Match land fin aim instead. */
  lui   at,0x4059
  ori   at,at,0x999a /* 5% of Zora's 68-unit height */
  sw    at,0x00(s0)
  sw    zero,0x14(s0)
  sw    zero,0x18(s0)
.LaimCameraParameters_Fins:
  lui   at,0x42c8 /* 100.0f */
  sw    at,0x04(s0)
  sw    at,0x08(s0)
  b     .LaimCameraParameters_End
   nop
.LaimCameraParameters_Deku:
  sw    zero,0x00(s0)
  sw    zero,0x10(s0)
  lui   at,0x40a0 /* 5.0f: eyeDist and 50 * 0.1 atOffset.y */
  sw    at,0x04(s0)
  sw    at,0x14(s0)
  lui   at,0x4248 /* 50.0f: eyeNextDist */
  sw    at,0x08(s0)
  lui   at,0x40d0 /* 6.5f: 65 * 0.1 atOffset.z */
  sw    at,0x18(s0)
.LaimCameraParameters_End:
  lw    t9,0x00(sp)
  lw    at,0x04(sp)
  addiu sp,sp,0x10
  /* Replaced load; f10 remains live and unchanged. */
  lwc1  $f8,0x08(s0)
  jr    ra
   nop

PATCH_START 0x80040a4c
  jal OotForm_AimCameraParameters
   nop
PATCH_END

.macro CHECK_MOVEMENT_SETTING fallback
  lui   t0,%hi(gOotMovementCameraSetting)
  lh    t1,0x142(s0)
  lh    t0,%lo(gOotMovementCameraSetting)(t0)
  bne   t0,t1,\fallback
   nop
.endm

OotForm_CameraSpeed:
  lui   t0,%hi(gOotMovementCamera)
  lw    t0,%lo(gOotMovementCamera)(t0)
  bne   t0,s0,.LnativeCameraSpeed
   nop
  CHECK_MOVEMENT_SETTING .LnativeCameraSpeed
  or    a0,s0,zero
  addiu a1,sp,0x60 /* curPlayerPosRot.pos */
  j     OotForm_MovementCameraSpeed
   mfc1 a2,$f8 /* run speed limit times 1.5 */
.LnativeCameraSpeed:
  j     0x800676a4 /* OLib_ClampMaxDist */
   nop

PATCH_START 0x800486b4
  jal OotForm_CameraSpeed
PATCH_END

OotForm_RunMovementCamera:
  lui   t0,%hi(gOotMovementCamera)
  lw    t0,%lo(gOotMovementCamera)(t0)
  bne   t0,s0,.LordinaryCamera
   nop
  CHECK_MOVEMENT_SETTING .LordinaryCamera
  lui   t0,%hi(gOotMovementCameraMode)
  lh    t1,0x144(s0)
  lh    t0,%lo(gOotMovementCameraMode)(t0)
  bne   t0,t1,.LordinaryCamera
   lui  t0,%hi(gOotMovementCameraUpdate)
  lw    t0,%lo(gOotMovementCameraUpdate)(t0)
  beqz  t0,.LordinaryCamera
   lui  t1,%hi(gOotMovementView)
  lh    a1,%lo(gOotMovementView)(t1)
  jr    t0
   or   a2,t9,zero
.LordinaryCamera:
  jr    t9
   nop

PATCH_START 0x80048a30
  jal OotForm_RunMovementCamera
PATCH_END

OotForm_FlowerNormalData:
  b     .LflowerCameraRead
   or   t2,zero,zero
OotForm_FlowerParallelData:
  addiu t2,zero,1
.LflowerCameraRead:
  lui   t0,%hi(gOotMovementCamera)
  lw    t0,%lo(gOotMovementCamera)(t0)
  bne   t0,s0,.LflowerCameraReturn
   lw   v0,4(t1)
  CHECK_MOVEMENT_SETTING .LflowerCameraReturn
  lh    t0,0x144(s0)
  bne   t0,t2,.LflowerCameraReturn
   lui  t0,%hi(gOotMovementCameraMode)
  lh    t0,%lo(gOotMovementCameraMode)(t0)
  bne   t0,t2,.LflowerCameraReturn
   lui  t0,%hi(gOotMovementCameraData)
  lw    t0,%lo(gOotMovementCameraData)(t0)
  beqz  t0,.LflowerCameraReturn
   nop
  or    v0,t0,zero
.LflowerCameraReturn:
  jr ra
   nop

PATCH_START 0x80038a70
  jal OotForm_FlowerNormalData
PATCH_END
PATCH_START 0x8003a344
  jal OotForm_FlowerParallelData
PATCH_END

OotForm_TravelBank:
  CHECK_MOVEMENT_SETTING .LtravelBankNative
  lh    t0,0x144(s0)
  bnez  t0,.LtravelBankNative
   nop
  lui   t0,%hi(gOotMovementCamera)
  lw    t0,%lo(gOotMovementCamera)(t0)
  bne   t0,s0,.LtravelBankNative
   lui  t0,%hi(gOotTravelAngle)
  lw    t0,%lo(gOotTravelAngle)(t0)
  beqz  t0,.LtravelBankNative
   nop
  jr    t0
   or   a0,s0,zero
.LtravelBankNative:
  j     0x80035724 /* Camera_LERPCeilS */
   nop

PATCH_START 0x80039438
  jal OotForm_TravelBank
PATCH_END

/* Camera_Parallel1 has computed both previous spherical directions
 * before shifting its focal point. Keep the room's native eye collision. */
OotForm_FlowerNormalEye:
  or    t2,zero,zero
  b     .LflowerEye
   addiu a3,sp,0x6c
OotForm_FlowerParallelEye:
  addiu t2,zero,1
  addiu a3,sp,0x90
.LflowerEye:
  lui   t0,%hi(gOotMovementCamera)
  lw    t0,%lo(gOotMovementCamera)(t0)
  bne   t0,s0,.LflowerNativeEye
   lh   t0,0x144(s0)
  bne   t0,t2,.LflowerNativeEye
   nop
  CHECK_MOVEMENT_SETTING .LflowerNativeEye
  lui   t0,%hi(gOotMovementCameraMode)
  lh    t0,%lo(gOotMovementCameraMode)(t0)
  bne   t0,t2,.LflowerNativeEye
   lui  t0,%hi(gOotMovementEye)
  lw    t0,%lo(gOotMovementEye)(t0)
  beqz  t0,.LflowerNativeEye
   nop
  jr    t0
   nop
.LflowerNativeEye:
  j     0x800359a8
   nop

PATCH_START 0x800391d0
  jal OotForm_FlowerNormalEye
PATCH_END
PATCH_START 0x8003aa28
  jal OotForm_FlowerParallelEye
PATCH_END

/* Camera_KeepOn4 has resolved its item type and saved the focal height on
 * the stack. Select the form presentation before it computes the shot. */
OotForm_GetItemCamera:
  lui   t0,%hi(gFormGetItemCamera)
  lw    t0,%lo(gFormGetItemCamera)(t0)
  beqz  t0,.LgetItemCameraDone
   move a0,s1
  jalr  t0
   addiu a1,sp,0x90
.LgetItemCameraDone:
  addiu t7,zero,1
  j     0x8003f19c
   lui  at,0x800f

PATCH_START 0x8003f194
  j OotForm_GetItemCamera
   nop
PATCH_END
