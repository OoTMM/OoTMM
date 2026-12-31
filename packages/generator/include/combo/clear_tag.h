#ifndef COMBO_CLEAR_TAG_H
#define COMBO_CLEAR_TAG_H

#define CLEAR_TAG_FLASH_END     1
#define CLEAR_TAG_SMOKE_END     (CLEAR_TAG_FLASH_END + 1)
#define CLEAR_TAG_SHOCKWAVE_END (CLEAR_TAG_SMOKE_END + 3)
#define CLEAR_TAG_DEBRIS_END    (CLEAR_TAG_SHOCKWAVE_END + 18)
#define CLEAR_TAG_RAYS_END      (CLEAR_TAG_DEBRIS_END + 44)
#define CLEAR_TAG_SPLASH_END    2

#ifndef __ASSEMBLER__
typedef struct EnClearTagEffect {
    u8 type;
    u8 actionTimer;
    u8 bombBurst;
    Vec3f pos;
    Vec3f velocity;
    Vec3f accel;
    Color_RGBAf primColor;
    Color_RGBAf envColor;
    s16 bounces;
    s16 effectsTimer;
    s16 lightRayAlpha;
    s16 lightRayAlphaDecrementSpeed;
    f32 scale;
    f32 maxScale;
    f32 rotationY;
    f32 rotationX;
    f32 rotationZ;
    f32 maxScaleTarget;
    f32 smokeScaleY;
    f32 smokeScaleX;
} EnClearTagEffect;

#define EN_CLEAR_TAG_EFFECT_COUNT 70

typedef struct EnClearTag {
    Actor actor;
    EnClearTagEffect effect[EN_CLEAR_TAG_EFFECT_COUNT];
    u8 cameraState;
    s16 activeTimer;
    u8 pad[0xC];
    s16 subCamId;
    Color_RGBA8 flashEnvColor;
    Vec3f subCamEye;
    Vec3f subCamAt;
} EnClearTag;

ASSERT_SIZE(EnClearTagEffect, 0x70);
#ifdef GAME_MM
ASSERT_OFFSET(EnClearTag, activeTimer, 0x1fe6);
#endif

Actor* ClearTag_SpawnBomb(ActorContext* ctx, PlayState* play, s16 id, f32 x, f32 y, f32 z,
                          s16 rx, s16 ry, s16 rz, u16 params);
void ClearTag_DebrisMatrix(EnClearTagEffect* effect);
void ClearTag_RayMatrix(EnClearTagEffect* effect);
void ClearTag_ResetCollision(void);
s32 ClearTag_DebrisCollision(CollisionContext*, Vec3f*, f32);
#endif

#endif
