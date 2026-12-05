#ifndef OOT_FORM_COMBAT_INTERNAL_H
#define OOT_FORM_COMBAT_INTERNAL_H

#include <combo/oot/form_combat.h>
#include <combo/camera.h>
#include <combo/enemy.h>
#include <combo/oot/player_action.h>
#include <combo/oot/regs.h>
#include <combo/common/z_anim_mat.h>
#include <combo/magic.h>
#include <combo/effect.h>
#include <combo/player.h>

#include <combo/custom.h>
#include <combo/global.h>

void comboEnemySfxPosition(Vec3f*, u16);
void Scene_SetRenderModeXlu(PlayState* play, s32 index, u32 flags);

typedef struct
{
    FormCombatActor base;
    ColliderCylinder attack;
    union {
        ColliderCylinder barrier;
        ColliderCylinder pound;
    };
    ColliderQuad blade[2];
    WeaponInfo sweep[3];
    Vec3f punchBase;
    f32 punchRecoveryFrame;
    s16 punchYaw;
    u8 punchHitFrame;
    u8 punchSound;
    u8 swordMove;
    u8 slashCount;
    struct
    {
        MtxF matrix;
        u32 frame;
        u8 active;
    } poundEcho[4];
    u8 poundEchoIndex;
    s8 swordActive;
    s8 swordComboTimer;
    u8 swordCharging;
    u8 swordChargeTime;
    u8 swordSound;
    u8 swordLunge;
    u8 swordSpinIndex;
    s8 swordSpinAngles[4];
    u32 swordInputFrame;
    f32 swordFrame;
    f32 swordSpeed;
    s16 swordYaw;
    Input flowerInput;
    u32 flowerInputFrame;
    u32 entryFrame;
    Vec3f launchOrigin;
    f32 burrowDepth;
    f32 burrowVelocity;
    f32 glideSpeed;
    s16 glideYaw;
    s16 tilt;
    s16 petalSpeed;
    u8 rotorSoundTimer;
    u8 flowerSparkleTimer;
    u8 flowerFragmentAge;
    Vec3f flowerTips[2];
    struct
    {
        Vec3f pos, velocity;
        s16 pitch, yaw;
    } flowerFragments[8];
    s16 bank;
    s16 bodyPitch[2];
    f32 pitchVelocity[2];
    ActorShadowFunc flowerShadow;
    f32 flowerShadowScale;
    u8 flowerShadowOwned;
    u8 budFrames;
    u16 timer;
    s16 spinModelYaw;
    s16 spinSpeed;
    s32 spinRemaining;
    u8 combo;
    u8 queuedPunch;
    u8 recovering;
    u8 poseTime;
    u8 holdB;
    u8 finsInFlight;
    f32 finChangeFrame;
    f32 zoraKickSpeed;
    s16 zoraKickYaw;
    f32 zoraKickFrame;
    u8 zoraKickHitFrame;
    u8 charge;
    u8 gold;
    u8 waterLanding;
    u8 magicFlash;
    void* spinNativeAction;
    u8 barrierMagicTimer;
    u8 waterFadeOwned;
    u8 waterFadeAlpha;
    u16 waterFailFrames;
    u8 waterReturnFrames;
} FormStrike;

static inline DynaPolyActor* dekuFlowerForEntry(PlayState* play, Player* p)
{
    if (!p->actor.floorPoly || !(p->actor.floorPoly->flags_vIB & 0x4000))
        return NULL;
    DynaPolyActor* floor = DynaPoly_GetActor(&play->colCtx, p->actor.floorBgId);
    return floor && floor->actor.id == ACTOR_OOT_DEKU_FLOWER ? floor : NULL;
}

s32 Magic_Decrement(void);

void Magic_FlashMeterBorder(void);
s32 SurfaceType_GetMaterial(CollisionContext*, CollisionPoly*, s32);

#endif
