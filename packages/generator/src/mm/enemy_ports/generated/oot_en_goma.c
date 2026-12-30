#include "oot_compat.h"

#include <combo.h>

typedef enum GomaType
{
    ENGOMA_NORMAL,
    ENGOMA_EGG,
    ENGOMA_HATCH_DEBRIS,
    ENGOMA_BOSSLIMB
} GomaType;

struct EnGoma;

typedef void (*EnGomaActionFunc)(struct EnGoma*, struct PlayState*);

typedef enum EnGomaLimb
{
    GOMA_LIMB_NONE,
    GOMA_LIMB_ROOT1,
    GOMA_LIMB_ROOT2,
    GOMA_LIMB_BODY,
    GOMA_LIMB_ANTENNA_ROOT1,
    GOMA_LIMB_ANTENNA_ROOT2,
    GOMA_LIMB_ANTENNA,
    GOMA_LIMB_EYE_IRIS_ROOT1,
    GOMA_LIMB_EYE_IRIS_ROOT2,
    GOMA_LIMB_EYE_IRIS,
    GOMA_LIMB_L_LEG_ROOT1,
    GOMA_LIMB_L_LEG_ROOT2,
    GOMA_LIMB_L_SHIN_ROOT,
    GOMA_LIMB_L_FOOT_ROOT,
    GOMA_LIMB_L_FOOT,
    GOMA_LIMB_L_SHIN,
    GOMA_LIMB_L_THIGH,
    GOMA_LIMB_R_LEG_ROOT1,
    GOMA_LIMB_R_LEG_ROOT2,
    GOMA_LIMB_R_SHIN_ROOT,
    GOMA_LIMB_R_FOOT_ROOT,
    GOMA_LIMB_R_FOOT,
    GOMA_LIMB_R_SHIN,
    GOMA_LIMB_R_THIGH,
    GOMA_LIMB_MAX
} EnGomaLimb;

typedef struct EnGoma
{
    Actor actor;
    SkelAnime skelanime;
    Vec3s jointTable[24];
    Vec3s morphTable[24];
    EnGomaActionFunc actionFunc;
    s16 slopePitch;
    s16 slopeRoll;
    s16 gomaType;
    s16 eyePitch;
    s16 eyeYaw;
    s16 hatchState;
    s16 eggTimer;
    s16 hurtTimer;
    s16 visualState;
    s16 playerDetectionTimer;
    s16 spawnNum;
    s16 invincibilityTimer;
    s16 actionTimer;
    f32 eggScale;
    f32 eggPitch;
    f32 eggSquishAngle;
    f32 eggSquishAccel;
    f32 eyeEnvColor[3];
    f32 eggSquishAmount;
    f32 eggYOffset;
    s32 unk_2F4;
    s16 stunTimer;
    Vec3f shieldKnockbackVel;
    Gfx* bossLimbDL;
    ColliderCylinder colliderCylinder1;
    ColliderCylinder colliderCylinder2;
} EnGoma;

#undef ACTOR_EN_GOMA
#define ACTOR_EN_GOMA 0x002b
#undef OBJECT_GOL
#define OBJECT_GOL 0x101e
#undef NA_SE_EN_GOMA_BJR_EGG1
#define NA_SE_EN_GOMA_BJR_EGG1 0x3814
#undef NA_SE_EN_GOMA_BJR_EGG2
#define NA_SE_EN_GOMA_BJR_EGG2 0x3815
#undef NA_SE_EN_GOMA_BJR_WALK
#define NA_SE_EN_GOMA_BJR_WALK 0x3816
#undef NA_SE_EN_GOMA_BJR_CRY
#define NA_SE_EN_GOMA_BJR_CRY 0x3817
#undef NA_SE_EN_GOMA_BJR_DAM1
#define NA_SE_EN_GOMA_BJR_DAM1 0x3818
#undef NA_SE_EN_GOMA_BJR_DAM2
#define NA_SE_EN_GOMA_BJR_DAM2 0x3819
#undef NA_SE_EN_GOMA_BJR_DEAD
#define NA_SE_EN_GOMA_BJR_DEAD 0x381a
#undef NA_SE_EN_GOMA_BJR_FREEZE
#define NA_SE_EN_GOMA_BJR_FREEZE 0x381f
#undef NA_SE_EN_EXTINCT
#define NA_SE_EN_EXTINCT 0x3878
#undef NA_SE_EN_GOMA_JR_FREEZE
#define NA_SE_EN_GOMA_JR_FREEZE 0x389e
#undef NA_SE_EN_GOMA_JR_WALK
#define NA_SE_EN_GOMA_JR_WALK 0x395c
#undef NA_SE_EN_GOMA_JR_CRY
#define NA_SE_EN_GOMA_JR_CRY 0x395d
#undef NA_SE_EN_GOMA_JR_DAM1
#define NA_SE_EN_GOMA_JR_DAM1 0x395e
#undef NA_SE_EN_GOMA_JR_DAM2
#define NA_SE_EN_GOMA_JR_DAM2 0x395f
#undef NA_SE_EN_GOMA_JR_DEAD
#define NA_SE_EN_GOMA_JR_DEAD 0x3960
#undef NA_SE_EN_GOMA_EGG1
#define NA_SE_EN_GOMA_EGG1 0x3961
#undef NA_SE_EN_GOMA_EGG2
#define NA_SE_EN_GOMA_EGG2 0x3962
#undef NA_SE_EN_GOMA_BJR_LAND
#define NA_SE_EN_GOMA_BJR_LAND 0x39e3
#undef NA_SE_EN_GOMA_BJR_LAND2
#define NA_SE_EN_GOMA_BJR_LAND2 0x39e4
#undef NA_SE_EN_GOMA_JR_LAND
#define NA_SE_EN_GOMA_JR_LAND 0x39e5
#undef NA_SE_EN_GOMA_JR_LAND2
#define NA_SE_EN_GOMA_JR_LAND2 0x39e6
#undef DMG_DEKU_NUT
#define DMG_DEKU_NUT (1 << 0)
#undef DMG_SHIELD
#define DMG_SHIELD (1 << 20)
#define gBrownFragmentDL (*((Gfx (*)[1])0x05000530))
#define gObjectGolSkel (*(SkeletonHeader*)0x06003b40)
#define gObjectGolLandFromJumpAnim (*(AnimationHeader*)0x0600017c)
#define gObjectGolDeadTwitchingAnim (*(AnimationHeader*)0x06000334)
#define gObjectGolJumpHeadbuttAnim (*(AnimationHeader*)0x06000544)
#define gObjectGolDamagedAnim (*(AnimationHeader*)0x06000838)
#define gObjectGolDeathAnim (*(AnimationHeader*)0x06000b78)
#define gObjectGolPrepareJumpAnim (*(AnimationHeader*)0x06000e4c)
#define gObjectGolStandAnim (*(AnimationHeader*)0x06001548)
#define gObjectGolRunningAnim (*(AnimationHeader*)0x06003d78)
#define gObjectGolEggDL (*((Gfx (*)[1])0x06002a70))

#undef ActorShape_Init
#define ActorShape_Init ((void (*)(ActorShape* shape, f32 yOffset, ActorShadowFunc shadowDraw, f32 shadowScale))0x800b3ba4)
#undef Actor_ChangeCategory
#define Actor_ChangeCategory FOREIGN_ENEMY_API_CATEGORY
#undef Actor_Kill
#define Actor_Kill FOREIGN_ENEMY_API_KILL
#undef Actor_MoveXZGravity
#define Actor_MoveXZGravity ((void (*)(Actor* actor))0x800b6a88)
#undef Actor_PlaySfx
#define Actor_PlaySfx FOREIGN_ENEMY_API_SFX_ACTOR
#undef Actor_ProcessInitChain
#define Actor_ProcessInitChain ((void (*)(Actor* actor, InitChainEntry* ichain))0x800ffadc)
#undef Actor_SetColorFilter
#define Actor_SetColorFilter FOREIGN_ENEMY_API_COLOR_FILTER
#undef Actor_SetFocus
#define Actor_SetFocus ((void (*)(Actor* actor, f32 yOffset))0x800b675c)
#undef Actor_SetScale
#define Actor_SetScale ((void (*)(Actor* actor, f32 scale))0x800b67e0)
#undef Actor_SpawnAsChild
extern Actor* FOREIGN_ENEMY_API_EGG_DEBRIS(ActorContext* actorCtx, Actor* parent, PlayState* play, s16 actorId,
                                           f32 posX, f32 posY, f32 posZ, s16 rotX, s16 rotY, s16 rotZ, s16 params);
#define Actor_SpawnAsChild FOREIGN_ENEMY_API_EGG_DEBRIS
#undef Actor_UpdateBgCheckInfo
#define Actor_UpdateBgCheckInfo ((void (*)(PlayState* play, Actor* actor, f32 wallCheckHeight, f32 wallCheckRadius, f32 ceilingCheckHeight, s32 flags))0x800b78b8)
#undef Actor_WorldPitchTowardActor
#define Actor_WorldPitchTowardActor ((s16 (*)(Actor* actorA, Actor* actorB))0x800b6d50)
#undef Actor_WorldYawTowardActor
#define Actor_WorldYawTowardActor ((s16 (*)(Actor* origin, Actor* target))0x800b6cd4)
#undef Animation_Change
#define Animation_Change ((void (*)(SkelAnime* skelAnime, AnimationHeader* animation, f32 playSpeed, f32 startFrame, f32 endFrame, u8 mode, f32 morphFrames))0x801373e8)
#undef Animation_GetLastFrame
#define Animation_GetLastFrame ((s16 (*)(void* animation))0x80134748)
#undef Animation_MorphToLoop
#define Animation_MorphToLoop ((void (*)(SkelAnime* skelAnime, AnimationHeader* animation, f32 morphFrames))0x80137594)
#undef Animation_OnFrame
#define Animation_OnFrame ((s32 (*)(SkelAnime* skelAnime, f32 frame))0x801378b8)
#undef Animation_PlayLoop
#define Animation_PlayLoop ((void (*)(SkelAnime* skelAnime, AnimationHeader* animation))0x80137540)
#undef Collider_DestroyCylinder
#define Collider_DestroyCylinder FOREIGN_ENEMY_API_CYLINDER_DESTROY
#undef Collider_InitCylinder
#define Collider_InitCylinder ((s32 (*)(PlayState* play, ColliderCylinder* cyl))0x800e119c)
#undef Collider_SetCylinder
#define Collider_SetCylinder ((s32 (*)(PlayState* play, ColliderCylinder* dest, Actor* actor, ColliderCylinderInit* src))0x800e130c)
#undef Collider_UpdateCylinder
#define Collider_UpdateCylinder ((void (*)(Actor* actor, ColliderCylinder* cyl))0x800e7df8)
#undef CollisionCheck_GetSwordDamage
extern u8 FOREIGN_ENEMY_API_OOT_SWORD_DAMAGE(s32 dmgFlags);
#define CollisionCheck_GetSwordDamage FOREIGN_ENEMY_API_OOT_SWORD_DAMAGE
#undef CollisionCheck_SetAC
#define CollisionCheck_SetAC FOREIGN_ENEMY_API_COLLISION_AC
#undef CollisionCheck_SetAT
#define CollisionCheck_SetAT FOREIGN_ENEMY_API_COLLISION_AT
#undef CollisionCheck_SetOC
#define CollisionCheck_SetOC FOREIGN_ENEMY_API_COLLISION_OC
#undef EffectSsHahen_Spawn
#define EffectSsHahen_Spawn FOREIGN_ENEMY_API_DEFAULT_FRAGMENT
#undef EffectSsKFire_Spawn
#define EffectSsKFire_Spawn ((void (*)(PlayState* play, Vec3f* pos, Vec3f* velocity, Vec3f* accel, s16 scaleMax, u8 type))0x800b2738)
#undef EffectSsSibuki_SpawnBurst
#define EffectSsSibuki_SpawnBurst ((void (*)(PlayState* play, Vec3f* pos))0x800b249c)
#undef Enemy_StartFinishingBlow
#define Enemy_StartFinishingBlow ((void (*)(PlayState* play, Actor* actor))0x800bba88)
#undef Gfx_SetupDL_25Opa
#define Gfx_SetupDL_25Opa ((void (*)(GraphicsContext* gfxCtx))0x8012c28c)
#undef Item_DropCollectibleRandom
#define Item_DropCollectibleRandom FOREIGN_ENEMY_API_RANDOM_DROP
#undef Math_ApproachF
#define Math_ApproachF ((void (*)(f32* pValue, f32 target, f32 fraction, f32 step))0x800ffdf8)
#undef Math_ApproachS
#define Math_ApproachS ((void (*)(s16* pValue, s16 target, s16 scale, s16 step))0x800fffd8)
#undef Math_ApproachZeroF
#define Math_ApproachZeroF ((void (*)(f32* pValue, f32 fraction, f32 step))0x800ffe68)
#undef Math_FAtan2F
#define Math_FAtan2F ((f32 (*)(f32 y, f32 x))0x80086b30)
#undef Math_SmoothStepToF
#define Math_SmoothStepToF ((f32 (*)(f32* pValue, f32 target, f32 fraction, f32 step, f32 minStep))0x800ffcd8)
#undef Matrix_Finalize
#define Matrix_Finalize(gfx,...) (((Mtx* (*)(GraphicsContext*))0x80181a40)(gfx))
#undef Matrix_MultVec3f
#define Matrix_MultVec3f ((void (*)(Vec3f* src, Vec3f* dest))0x80181a98)
#undef Matrix_Pop
#define Matrix_Pop ((void (*)(void))0x801801cc)
#undef Matrix_Push
#define Matrix_Push ((void (*)(void))0x8018019c)
#undef Matrix_RotateX
#define Matrix_RotateX FOREIGN_ENEMY_API_MATRIX_ROTATE_XF
#undef Matrix_RotateY
#define Matrix_RotateY FOREIGN_ENEMY_API_MATRIX_ROTATE_YF
#undef Matrix_RotateZ
#define Matrix_RotateZ FOREIGN_ENEMY_API_MATRIX_ROTATE_ZF
#undef Matrix_Scale
#define Matrix_Scale FOREIGN_ENEMY_API_MATRIX_SCALE
#undef Matrix_Translate
#define Matrix_Translate FOREIGN_ENEMY_API_MATRIX_TRANSLATE
#undef Rand_CenteredFloat
#define Rand_CenteredFloat ((f32 (*)(f32 f))0x801795c0)
#undef Rand_S16Offset
#define Rand_S16Offset ((s16 (*)(s16 base, s16 range))0x800ff450)
#undef Rand_ZeroFloat
#define Rand_ZeroFloat ((f32 (*)(f32 f))0x80179594)
#undef Rand_ZeroOne
#define Rand_ZeroOne ((f32 (*)(void))0x80086fdc)
#undef SfxSource_PlaySfxAtFixedWorldPos
#define SfxSource_PlaySfxAtFixedWorldPos FOREIGN_ENEMY_API_SFX_WORLD
#undef SkelAnime_DrawOpa
#define SkelAnime_DrawOpa ((void (*)(PlayState* play, void** skeleton, Vec3s* jointTable, void* overrideLimbDraw, void* postLimbDraw, void* arg))0x80133b3c)
#undef SkelAnime_Init
#define SkelAnime_Init ((void (*)(PlayState* play, SkelAnime* skelAnime, SkeletonHeader* skeletonHeaderSeg, AnimationHeader* animation, Vec3s* jointTable, Vec3s* morphTable, s32 limbCount))0x80136a7c)
#undef SkelAnime_Update
#define SkelAnime_Update ((s32 (*)(SkelAnime* skelAnime))0x80136cd0)
#undef func_8002836C
#define func_8002836C ((void (*)(PlayState* play, Vec3f* pos, Vec3f* velocity, Vec3f* accel, Color_RGBA8* primColor, Color_RGBA8* envColor, s16 scale, s16 scaleStep, s16 life))0x800b0eb0)
#undef func_80094E78
#define func_80094E78 ((Gfx* (*)(GraphicsContext* gfxCtx, u32 x, u32 y))0x8012cb28)
#undef sinf
#define sinf ((f32 (*)(f32 x))0x80088350)

#define FLAGS                                                                                 \
    (ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_HOSTILE | ACTOR_FLAG_UPDATE_CULLING_DISABLED | \
     ACTOR_FLAG_DRAW_CULLING_DISABLED)

void EnGoma_Init(Actor* thisx, PlayState* play);
void EnGoma_Destroy(Actor* thisx, PlayState* play);
void EnGoma_Update(Actor* thisx, PlayState* play);
void EnGoma_Draw(Actor* thisx, PlayState* play);

void EnGoma_Flee(EnGoma* this, PlayState* play);
void EnGoma_EggFallToGround(EnGoma* this, PlayState* play);
void EnGoma_Egg(EnGoma* this, PlayState* play);
void EnGoma_Hatch(EnGoma* this, PlayState* play);
void EnGoma_Hurt(EnGoma* this, PlayState* play);
void EnGoma_Die(EnGoma* this, PlayState* play);
void EnGoma_Dead(EnGoma* this, PlayState* play);
void EnGoma_PrepareJump(EnGoma* this, PlayState* play);
void EnGoma_Land(EnGoma* this, PlayState* play);
void EnGoma_Jump(EnGoma* this, PlayState* play);
void EnGoma_Stand(EnGoma* this, PlayState* play);
void EnGoma_ChasePlayer(EnGoma* this, PlayState* play);
void EnGoma_Stunned(EnGoma* this, PlayState* play);
void EnGoma_LookAtPlayer(EnGoma* this, PlayState* play);
void EnGoma_UpdateHit(EnGoma* this, PlayState* play);
void EnGoma_Debris(EnGoma* this, PlayState* play);
void EnGoma_SpawnHatchDebris(EnGoma* this, PlayState* play2);
void EnGoma_BossLimb(EnGoma* this, PlayState* play);

void EnGoma_SetupFlee(EnGoma* this);
void EnGoma_SetupHatch(EnGoma* this, PlayState* play);
void EnGoma_SetupHurt(EnGoma* this, PlayState* play);
void EnGoma_SetupDie(EnGoma* this);
void EnGoma_SetupDead(EnGoma* this);
void EnGoma_SetupStand(EnGoma* this);
void EnGoma_SetupChasePlayer(EnGoma* this);
void EnGoma_SetupPrepareJump(EnGoma* this);
void EnGoma_SetupLand(EnGoma* this);
void EnGoma_SetupJump(EnGoma* this);
void EnGoma_SetupStunned(EnGoma* this, PlayState* play);

ActorProfile En_Goma_Profile = {
    0xc2b, ACTORCAT_ENEMY, FLAGS, OBJECT_GOL, sizeof(EnGoma), EnGoma_Init, EnGoma_Destroy, EnGoma_Update, EnGoma_Draw,
};

static ColliderCylinderInit D_80A4B7A0 = {
    {
        COL_MATERIAL_HIT3,
        AT_ON | AT_TYPE_ENEMY,
        AC_NONE,
        OC1_ON | OC1_TYPE_ALL,
        OC2_TYPE_1,
        COLSHAPE_CYLINDER,
    },
    {
        ELEM_MATERIAL_UNK0,
        { 0xFFCFFFFF, HIT_SPECIAL_EFFECT_NONE, 0x08 },
        { 0xFFDFFFFF, HIT_BACKLASH_NONE, 0x00 },
        ATELEM_ON | ATELEM_SFX_NORMAL,
        ACELEM_NONE,
        OCELEM_ON,
    },
    { 15, 30, 10, { 0, 0, 0 } },
};

static ColliderCylinderInit D_80A4B7CC = {
    {
        COL_MATERIAL_HIT3,
        AT_NONE,
        AC_ON | AC_TYPE_PLAYER,
        OC1_NONE,
        OC2_TYPE_1,
        COLSHAPE_CYLINDER,
    },
    {
        ELEM_MATERIAL_UNK0,
        { 0xFFCFFFFF, HIT_SPECIAL_EFFECT_NONE, 0x08 },
        { 0xFFDFFFFF, HIT_BACKLASH_NONE, 0x00 },
        ATELEM_NONE,
        ACELEM_ON,
        OCELEM_NONE,
    },
    { 15, 30, 10, { 0, 0, 0 } },
};

static u8 sSpawnNum = 0;
static Vec3f sDeadEffectVel = { 0.0f, 0.0f, 0.0f };

static InitChainEntry sInitChain[] = {
    ICHAIN_U8(attentionRangeType, ATTENTION_RANGE_3, ICHAIN_CONTINUE),
    ICHAIN_S8(naviEnemyId, NAVI_ENEMY_GOHMA_LARVA, ICHAIN_CONTINUE),
    ICHAIN_F32_DIV1000(gravity, 0, ICHAIN_CONTINUE),
    ICHAIN_F32(lockOnArrowOffset, 20, ICHAIN_STOP),
};

void EnGoma_Init(Actor* thisx, PlayState* play)
{
    comboRegisterEnemyHint(NAVI_ENEMY_GOHMA_EGG, 0x939a68, 68);
    comboRegisterEnemyHint(NAVI_ENEMY_GOHMA_LARVA, 0x939aac, 60);
    EnGoma* this = (EnGoma*)thisx;
    s16 params;
    int hatched = this->actor.params == 0x4006;
    if (hatched)
        this->actor.params = 6;

    this->eggTimer = Rand_ZeroOne() * 200.0f;
    Actor_ProcessInitChain(&this->actor, sInitChain);
    Actor_SetScale(&this->actor, 0.01f);
    params = this->actor.params;

    if (params >= 100)
    {
        Actor_ChangeCategory(play, &play->actorCtx, &this->actor, ACTORCAT_BOSS);
        this->actionFunc = EnGoma_BossLimb;
        this->gomaType = ENGOMA_BOSSLIMB;
        ActorShape_Init(&this->actor.shape, 0.0f, ActorShadow_DrawCircle, 0.0f);
        this->actionTimer = this->actor.params + 150;
        this->actor.flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
    }
    else if (params >= 10)
    {
        this->actor.gravity = -1.3f;
        this->actor.flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
        this->actionTimer = 50;
        this->gomaType = ENGOMA_HATCH_DEBRIS;
        this->eggScale = 1.0f;
        this->actor.velocity.y = Rand_ZeroOne() * 5.0f + 5.0f;
        this->actionFunc = EnGoma_Debris;
        this->actor.speed = Rand_ZeroOne() * 2.3f + 1.5f;
        this->actionTimer = 30;
        this->actor.scale.x = Rand_ZeroOne() * 0.005f + 0.01f;
        this->actor.scale.y = Rand_ZeroOne() * 0.005f + 0.01f;
        this->actor.scale.z = Rand_ZeroOne() * 0.005f + 0.01f;
        ActorShape_Init(&this->actor.shape, 0.0f, ActorShadow_DrawCircle, 0.0f);
    }
    else
    {
        ActorShape_Init(&this->actor.shape, 0.0f, ActorShadow_DrawCircle, 40.0f);
        SkelAnime_Init(play, &this->skelanime, &gObjectGolSkel, &gObjectGolStandAnim, this->jointTable,
                       this->morphTable, GOMA_LIMB_MAX);
        Animation_PlayLoop(&this->skelanime, &gObjectGolStandAnim);
        this->actor.colChkInfo.health = 2;

        if (this->actor.params < 3)
        {
            this->actionFunc = EnGoma_EggFallToGround;
            this->invincibilityTimer = 10;
            this->actor.speed = 1.5f;
        }
        else if (this->actor.params == 8 || this->actor.params == 6)
        {
            this->actionFunc = EnGoma_Egg;
            this->spawnNum = sSpawnNum++;
        }
        else if (this->actor.params == 9 || this->actor.params == 7)
        {
            this->actionFunc = EnGoma_Egg;
        }

        if (this->actor.params >= 8)
        {
            this->eggYOffset = -1500.0f;
        }
        else
        {
            this->eggYOffset = 1500.0f;
        }

        this->gomaType = ENGOMA_EGG;
        this->eggScale = 1.0f;
        this->eggSquishAngle = Rand_ZeroOne() * 1000.0f;
        this->actionTimer = 50;
        Collider_InitCylinder(play, &this->colliderCylinder1);
        Collider_SetCylinder(play, &this->colliderCylinder1, &this->actor, &D_80A4B7A0);
        Collider_InitCylinder(play, &this->colliderCylinder2);
        Collider_SetCylinder(play, &this->colliderCylinder2, &this->actor, &D_80A4B7CC);
        if (hatched)
        {
            this->gomaType = ENGOMA_NORMAL;
            this->actor.gravity = -1.3f;
            this->invincibilityTimer = 10;
            EnGoma_SetupStand(this);
        }
    }
}

void EnGoma_Destroy(Actor* thisx, PlayState* play)
{
    EnGoma* this = (EnGoma*)thisx;

    if (this->actor.params < 10)
    {
        Collider_DestroyCylinder(play, &this->colliderCylinder1);
        Collider_DestroyCylinder(play, &this->colliderCylinder2);
    }
}

void EnGoma_SetupFlee(EnGoma* this)
{
    Animation_Change(&this->skelanime, &gObjectGolRunningAnim, 2.0f, 0.0f,
                     Animation_GetLastFrame(&gObjectGolRunningAnim), ANIMMODE_LOOP, -2.0f);
    this->actionFunc = EnGoma_Flee;
    this->actionTimer = 20;

    if (this->actor.params < 6)
    {
        Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_BJR_DAM2);
    }
    else
    {
        Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_JR_DAM2);
    }
}

void EnGoma_Flee(EnGoma* this, PlayState* play)
{
    SkelAnime_Update(&this->skelanime);
    Math_ApproachF(&this->actor.speed, 20.0f / 3.0f, 0.5f, 2.0f);
    Math_ApproachS(&this->actor.world.rot.y, Actor_WorldYawTowardActor(&this->actor, &GET_PLAYER(play)->actor) + 0x8000,
                   3, 2000);
    Math_ApproachS(&this->actor.shape.rot.y, this->actor.world.rot.y, 2, 3000);

    if (this->actionTimer == 0)
    {
        EnGoma_SetupStand(this);
    }
}

void EnGoma_EggFallToGround(EnGoma* this, PlayState* play)
{
    this->actor.gravity = -1.3f;
    this->eggSquishAccel += 0.03f;
    this->eggSquishAngle += 1.0f + this->eggSquishAccel;
    Math_ApproachZeroF(&this->eggSquishAmount, 1.0f, 0.005f);
    Math_ApproachF(&this->eggYOffset, 1500.0f, 1.0f, 150.0f);

    switch (this->hatchState)
    {
        case 0:
            if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
            {
                if (this->actor.params < 6)
                {
                    Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_BJR_EGG1);
                }
                else
                {
                    Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_EGG1);
                }

                if (this->actor.params > 5)
                {
                    EnGoma_SetupHatch(this, play);
                }
                else
                {
                    this->hatchState = 1;
                    this->actionTimer = 3;
                    Math_ApproachF(&this->eggScale, 1.5f, 0.5f, 1.0f);
                }
            }
            break;

        case 1:
            if (this->actionTimer == 0)
            {
                this->hatchState = 2;
                this->actionTimer = 3;
                Math_ApproachF(&this->eggScale, 0.75f, 0.5f, 1.0f);
                this->actor.velocity.y = 5.0f;
                this->actor.speed = 2.0f;
            }
            else
            {
                Math_ApproachF(&this->eggScale, 1.5f, 0.5f, 1.0f);
            }
            break;

        case 2:
            if (this->actionTimer == 0)
            {
                this->hatchState = 3;
                this->actionTimer = 80;
            }
            else
            {
                Math_ApproachF(&this->eggScale, 0.75f, 0.5f, 1.0f);
            }
            break;

        case 3:
            Math_ApproachF(&this->eggScale, 1.0f, 0.1f, 0.1f);
            if (this->actionTimer == 0)
            {
                EnGoma_SetupHatch(this, play);
            }
            break;
    }

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        Math_ApproachZeroF(&this->actor.speed, 0.2f, 0.05f);
    }
    this->eggPitch += (this->actor.speed * 0.1f);
    this->actor.shape.rot.y = this->actor.world.rot.y;
}

void EnGoma_Egg(EnGoma* this, PlayState* play)
{
    Player* player = GET_PLAYER(play);
    s32 i;

    this->eggSquishAngle += 1.0f;
    Math_ApproachF(&this->eggSquishAmount, 0.1f, 1.0f, 0.005f);
    if (fabsf(this->actor.world.pos.x - player->actor.world.pos.x) < 100.0f &&
        fabsf(this->actor.world.pos.z - player->actor.world.pos.z) < 100.0f)
    {
        if (++this->playerDetectionTimer > 9)
        {
            this->actionFunc = EnGoma_EggFallToGround;
        }
    }
    else
    {
        this->playerDetectionTimer = 0;
    }

    if (!(this->eggTimer & 0xF) && Rand_ZeroOne() < 0.5f)
    {
        for (i = 0; i < 2; i++)
        {
            Vec3f vel = { 0.0f, 0.0f, 0.0f };
            Vec3f acc = { 0.0f, -0.5f, 0.0f };
            Vec3f pos;

            pos.x = Rand_CenteredFloat(30.0f) + this->actor.world.pos.x;
            pos.y = Rand_ZeroFloat(30.0f) + this->actor.world.pos.y;
            pos.z = Rand_CenteredFloat(30.0f) + this->actor.world.pos.z;
            EffectSsHahen_Spawn(play, &pos, &vel, &acc, 0, (s16)(Rand_ZeroOne() * 5.0f) + 10, HAHEN_OBJECT_DEFAULT, 10,
                                NULL);
        }
    }
}

void EnGoma_SetupHatch(EnGoma* this, PlayState* play)
{
    Animation_Change(&this->skelanime, &gObjectGolJumpHeadbuttAnim, 1.0f, 0.0f,
                     Animation_GetLastFrame(&gObjectGolJumpHeadbuttAnim), ANIMMODE_ONCE, 0.0f);
    this->actionFunc = EnGoma_Hatch;
    Actor_SetScale(&this->actor, 0.005f);
    this->gomaType = ENGOMA_NORMAL;
    this->actionTimer = 5;
    this->actor.shape.rot.y = Actor_WorldYawTowardActor(&this->actor, &GET_PLAYER(play)->actor);
    this->actor.world.rot.y = this->actor.shape.rot.y;
    EnGoma_SpawnHatchDebris(this, play);
    this->eggScale = 1.0f;
    this->actor.speed = 0.0f;
}

void EnGoma_Hatch(EnGoma* this, PlayState* play)
{
    SkelAnime_Update(&this->skelanime);
    if (this->actionTimer == 0)
    {
        EnGoma_SetupStand(this);
    }
}

void EnGoma_SetupHurt(EnGoma* this, PlayState* play)
{
    Animation_Change(&this->skelanime, &gObjectGolDamagedAnim, 1.0f, 0.0f,
                     Animation_GetLastFrame(&gObjectGolDamagedAnim), ANIMMODE_ONCE, -2.0f);
    this->actionFunc = EnGoma_Hurt;

    if ((s8)this->actor.colChkInfo.health <= 0)
    {
        this->actionTimer = 5;
        Enemy_StartFinishingBlow(play, &this->actor);
    }
    else
    {
        this->actionTimer = 10;
    }

    this->actor.speed = 20.0f;
    this->actor.world.rot.y = this->actor.yawTowardsPlayer + 0x8000;
    if (this->actor.params < 6)
    {
        Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_BJR_DAM1);
    }
    else
    {
        Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_JR_DAM1);
    }
}

void EnGoma_Hurt(EnGoma* this, PlayState* play)
{
    SkelAnime_Update(&this->skelanime);

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        Math_ApproachZeroF(&this->actor.speed, 1.0f, 2.0f);
    }

    if (this->actionTimer == 0)
    {
        if ((s8)this->actor.colChkInfo.health <= 0)
        {
            EnGoma_SetupDie(this);
        }
        else
        {
            EnGoma_SetupFlee(this);
        }
    }
}

void EnGoma_SetupDie(EnGoma* this)
{
    Animation_Change(&this->skelanime, &gObjectGolDeathAnim, 1.0f, 0.0f, Animation_GetLastFrame(&gObjectGolDeathAnim),
                     ANIMMODE_ONCE, -2.0f);
    this->actionFunc = EnGoma_Die;
    this->actionTimer = 30;

    if (this->actor.params < 6)
    {
        Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_BJR_DEAD);
    }
    else
    {
        Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_JR_DEAD);
    }

    this->invincibilityTimer = 100;
    this->actor.flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
}

void EnGoma_Die(EnGoma* this, PlayState* play)
{
    SkelAnime_Update(&this->skelanime);

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        Math_ApproachZeroF(&this->actor.speed, 1.0f, 2.0f);
    }

    if (this->actionTimer == 17)
    {
        if (this->actor.params < 6)
        {
            Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_BJR_LAND);
        }
        else
        {
            Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_JR_LAND);
        }
    }

    if (this->actionTimer == 0)
    {
        EnGoma_SetupDead(this);
    }
}

void EnGoma_SetupDead(EnGoma* this)
{
    Animation_Change(&this->skelanime, &gObjectGolDeadTwitchingAnim, 1.0f, 0.0f,
                     Animation_GetLastFrame(&gObjectGolDeadTwitchingAnim), ANIMMODE_LOOP, -2.0f);
    this->actionFunc = EnGoma_Dead;
    this->actionTimer = 3;
}

void EnGoma_Dead(EnGoma* this, PlayState* play)
{
    SkelAnime_Update(&this->skelanime);
    Math_ApproachZeroF(&this->actor.speed, 1.0f, 2.0f);

    if (this->actionTimer == 2)
    {
        Vec3f accel;
        Vec3f pos;

        pos.x = this->actor.world.pos.x;
        pos.y = (this->actor.world.pos.y + 5.0f) - 10.0f;
        pos.z = this->actor.world.pos.z;
        accel = sDeadEffectVel;
        accel.y = 0.03f;
        EffectSsKFire_Spawn(play, &pos, &sDeadEffectVel, &accel, 40, 0);
    }

    if (this->actionTimer == 0 && Math_SmoothStepToF(&this->actor.scale.y, 0.0f, 0.5f, 0.00225f, 0.00001f) <= 0.001f)
    {
        SFX_PLAY_AT_POS(&this->actor.projectedPos, NA_SE_EN_EXTINCT);
        Actor_Kill(&this->actor);
        Item_DropCollectibleRandom(play, NULL, &this->actor.world.pos,
                                   COLLECTIBLE_DROP_RANDOM_PARAMS(COLLECTIBLE_DROP_TABLE_3, false));
    }
    this->visualState = 2;
}

void EnGoma_SetupStand(EnGoma* this)
{
    f32 lastFrame;

    lastFrame = Animation_GetLastFrame(&gObjectGolStandAnim);
    this->actionTimer = Rand_S16Offset(10, 30);
    Animation_Change(&this->skelanime, &gObjectGolStandAnim, 1.0f, 0.0f, lastFrame, ANIMMODE_LOOP, -5.0f);
    this->actionFunc = EnGoma_Stand;
    this->gomaType = ENGOMA_NORMAL;
}

void EnGoma_SetupChasePlayer(EnGoma* this)
{
    Animation_Change(&this->skelanime, &gObjectGolRunningAnim, 1.0f, 0.0f,
                     Animation_GetLastFrame(&gObjectGolRunningAnim), ANIMMODE_LOOP, -5.0f);
    this->actionFunc = EnGoma_ChasePlayer;
    this->actionTimer = Rand_S16Offset(70, 110);
}

void EnGoma_SetupPrepareJump(EnGoma* this)
{
    Animation_Change(&this->skelanime, &gObjectGolPrepareJumpAnim, 1.0f, 0.0f,
                     Animation_GetLastFrame(&gObjectGolPrepareJumpAnim), ANIMMODE_ONCE, -5.0f);
    this->actionFunc = EnGoma_PrepareJump;
    this->actionTimer = 30;
}

void EnGoma_PrepareJump(EnGoma* this, PlayState* play)
{
    s16 targetAngle;

    SkelAnime_Update(&this->skelanime);
    Math_ApproachZeroF(&this->actor.speed, 0.5f, 2.0f);

    targetAngle = Actor_WorldYawTowardActor(&this->actor, &GET_PLAYER(play)->actor);
    Math_ApproachS(&this->actor.world.rot.y, targetAngle, 2, 4000);
    Math_ApproachS(&this->actor.shape.rot.y, targetAngle, 2, 3000);

    if (this->actionTimer == 0)
    {
        EnGoma_SetupJump(this);
    }
    this->visualState = 0;
}

void EnGoma_SetupLand(EnGoma* this)
{
    Animation_Change(&this->skelanime, &gObjectGolLandFromJumpAnim, 1.0f, 0.0f,
                     Animation_GetLastFrame(&gObjectGolLandFromJumpAnim), ANIMMODE_ONCE, 0.0f);
    this->actionFunc = EnGoma_Land;
    this->actionTimer = 10;
}

void EnGoma_Land(EnGoma* this, PlayState* play)
{
    SkelAnime_Update(&this->skelanime);

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        Math_ApproachZeroF(&this->actor.speed, 1.0f, 2.0f);
    }
    if (this->actionTimer == 0)
    {
        EnGoma_SetupStand(this);
    }
}

void EnGoma_SetupJump(EnGoma* this)
{
    Animation_Change(&this->skelanime, &gObjectGolJumpHeadbuttAnim, 1.0f, 0.0f,
                     Animation_GetLastFrame(&gObjectGolJumpHeadbuttAnim), ANIMMODE_ONCE, 0.0f);
    this->actionFunc = EnGoma_Jump;
    this->actor.velocity.y = 8.0f;

    if (this->actor.params < 6)
    {
        Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_BJR_CRY);
    }
    else
    {
        Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_JR_CRY);
    }
}

void EnGoma_Jump(EnGoma* this, PlayState* play)
{
    this->actor.flags |= ACTOR_FLAG_SFX_FOR_PLAYER_BODY_HIT;
    SkelAnime_Update(&this->skelanime);
    Math_ApproachF(&this->actor.speed, 10.0f, 0.5f, 5.0f);

    if (this->actor.velocity.y <= 0.0f && (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND))
    {
        EnGoma_SetupLand(this);
        if (this->actor.params < 6)
        {
            Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_BJR_LAND2);
        }
        else
        {
            Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_JR_LAND2);
        }
    }
    this->visualState = 0;
}

void EnGoma_Stand(EnGoma* this, PlayState* play)
{
    SkelAnime_Update(&this->skelanime);
    Math_ApproachZeroF(&this->actor.speed, 0.5f, 2.0f);
    Math_ApproachS(&this->actor.shape.rot.y, Actor_WorldYawTowardActor(&this->actor, &GET_PLAYER(play)->actor), 2,
                   3000);

    if (this->actionTimer == 0)
    {
        EnGoma_SetupChasePlayer(this);
    }
}

void EnGoma_ChasePlayer(EnGoma* this, PlayState* play)
{
    SkelAnime_Update(&this->skelanime);

    if (Animation_OnFrame(&this->skelanime, 1.0f) || Animation_OnFrame(&this->skelanime, 5.0f))
    {
        if (this->actor.params < 6)
        {
            Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_BJR_WALK);
        }
        else
        {
            Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_JR_WALK);
        }
    }

    Math_ApproachF(&this->actor.speed, 10.0f / 3.0f, 0.5f, 2.0f);
    Math_ApproachS(&this->actor.world.rot.y, this->actor.yawTowardsPlayer, 3, 2000);
    Math_ApproachS(&this->actor.shape.rot.y, this->actor.world.rot.y, 2, 3000);

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        this->actor.velocity.y = 0.0f;
    }
    if (this->actor.xzDistToPlayer <= 150.0f)
    {
        EnGoma_SetupPrepareJump(this);
    }
}

void EnGoma_SetupStunned(EnGoma* this, PlayState* play)
{
    this->actionFunc = EnGoma_Stunned;
    this->stunTimer = 100;
    Animation_MorphToLoop(&this->skelanime, &gObjectGolStandAnim, -5.0f);
    this->actionTimer = (s16)Rand_ZeroFloat(15.0f) + 3;

    if (this->actor.params < 6)
    {
        Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_BJR_FREEZE);
    }
    else
    {
        Actor_PlaySfx(&this->actor, NA_SE_EN_GOMA_JR_FREEZE);
    }
}

void EnGoma_Stunned(EnGoma* this, PlayState* play)
{
    Actor_SetColorFilter(&this->actor, COLORFILTER_COLORFLAG_BLUE, 180, COLORFILTER_BUFFLAG_OPA, 2);
    this->visualState = 2;

    if (this->actionTimer != 0)
    {
        SkelAnime_Update(&this->skelanime);
    }

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        this->actor.velocity.y = 0.0f;
        Math_ApproachZeroF(&this->actor.speed, 0.5f, 2.0f);
    }

    if (this->stunTimer == 0)
    {
        EnGoma_SetupStand(this);
    }
    else if (--this->stunTimer < 30)
    {
        if (this->stunTimer & 1)
        {
            this->actor.world.pos.x += 1.5f;
            this->actor.world.pos.z += 1.5f;
        }
        else
        {
            this->actor.world.pos.x -= 1.5f;
            this->actor.world.pos.z -= 1.5f;
        }
    }
}

void EnGoma_LookAtPlayer(EnGoma* this, PlayState* play)
{
    s16 eyePitch;
    s16 eyeYaw;

    eyeYaw = Actor_WorldYawTowardActor(&this->actor, &GET_PLAYER(play)->actor) - this->actor.shape.rot.y;
    eyePitch = Actor_WorldPitchTowardActor(&this->actor, &GET_PLAYER(play)->actor) - this->actor.shape.rot.x;

    if (eyeYaw > 6000)
    {
        eyeYaw = 6000;
    }
    if (eyeYaw < -6000)
    {
        eyeYaw = -6000;
    }
    Math_ApproachS(&this->eyeYaw, eyeYaw, 3, 2000);
    Math_ApproachS(&this->eyePitch, eyePitch, 3, 2000);
}

void EnGoma_UpdateHit(EnGoma* this, PlayState* play)
{
    Player* player = GET_PLAYER(play);

    if (this->hurtTimer != 0)
    {
        this->hurtTimer--;
    }
    else
    {
        ColliderElement* acHitElem;
        u8 swordDamage;

        if ((this->colliderCylinder1.base.atFlags & AT_HIT) && this->actionFunc == EnGoma_Jump)
        {
            EnGoma_SetupLand(this);
            this->actor.speed = 0.0f;
            this->actor.velocity.y = 0.0f;
        }

        if ((this->colliderCylinder2.base.acFlags & AC_HIT) && (s8)this->actor.colChkInfo.health > 0)
        {
            acHitElem = this->colliderCylinder2.elem.acHitElem;
            this->colliderCylinder2.base.acFlags &= ~AC_HIT;

            if (this->gomaType == ENGOMA_NORMAL)
            {
                u32 dmgFlags = acHitElem->atDmgInfo.dmgFlags;

                if (dmgFlags & DMG_SHIELD)
                {
                    if (this->actionFunc == EnGoma_Jump)
                    {
                        EnGoma_SetupLand(this);
                        this->actor.velocity.y = 0.0f;
                        this->actor.speed = -5.0f;
                    }
                    else
                    {
                        static Vec3f sShieldKnockbackVel = { 0.0f, 0.0f, 20.0f };

                        Matrix_RotateY(BINANG_TO_RAD_ALT(player->actor.shape.rot.y), MTXMODE_NEW);
                        Matrix_MultVec3f(&sShieldKnockbackVel, &this->shieldKnockbackVel);
                        this->invincibilityTimer = 5;
                    }
                }
                else if (dmgFlags & DMG_DEKU_NUT)
                {
                    if (this->actionFunc != EnGoma_Stunned)
                    {
                        EnGoma_SetupStunned(this, play);
                        this->hurtTimer = 8;
                    }
                }
                else
                {
                    swordDamage = CollisionCheck_GetSwordDamage(dmgFlags);

                    if (swordDamage != 0)
                    {
                        EffectSsSibuki_SpawnBurst(play, &this->actor.focus.pos);
                    }
                    else
                    {
                        swordDamage = 1;
                    }

                    this->actor.colChkInfo.health -= swordDamage;
                    EnGoma_SetupHurt(this, play);
                    Actor_SetColorFilter(&this->actor, COLORFILTER_COLORFLAG_RED, 255, COLORFILTER_BUFFLAG_OPA, 5);
                    this->hurtTimer = 13;
                }
            }
            else
            {

                EnGoma_SpawnHatchDebris(this, play);
                Actor_Kill(&this->actor);
            }
        }
    }
}

void EnGoma_UpdateEyeEnvColor(EnGoma* this)
{
    static f32 sTargetEyeEnvColors[][3] = {
        { 255.0f, 0.0f, 50.0f },
        { 17.0f, 255.0f, 50.0f },
        { 0.0f, 170.0f, 50.0f },
    };

    Math_ApproachF(&this->eyeEnvColor[0], sTargetEyeEnvColors[0][this->visualState], 0.5f, 20.0f);
    Math_ApproachF(&this->eyeEnvColor[1], sTargetEyeEnvColors[1][this->visualState], 0.5f, 20.0f);
    Math_ApproachF(&this->eyeEnvColor[2], sTargetEyeEnvColors[2][this->visualState], 0.5f, 20.0f);
}

void EnGoma_SetFloorRot(EnGoma* this)
{
    f32 nx;
    f32 ny;
    f32 nz;

    if (this->actor.floorPoly != NULL)
    {
        nx = COLPOLY_GET_NORMAL(this->actor.floorPoly->normal.x);
        ny = COLPOLY_GET_NORMAL(this->actor.floorPoly->normal.y);
        nz = COLPOLY_GET_NORMAL(this->actor.floorPoly->normal.z);
        Math_ApproachS(&this->slopePitch, RAD_TO_BINANG(-Math_FAtan2F(-nz * ny, 1.0f)), 1, 1000);
        Math_ApproachS(&this->slopeRoll, RAD_TO_BINANG(Math_FAtan2F(-nx * ny, 1.0f)), 1, 1000);
    }
}

void EnGoma_Update(Actor* thisx, PlayState* play)
{
    EnGoma* this = (EnGoma*)thisx;
    Player* player = GET_PLAYER(play);

    if (this->actionTimer != 0)
    {
        this->actionTimer--;
    }
    if (this->invincibilityTimer != 0)
    {
        this->invincibilityTimer--;
    }

    this->actionFunc(this, play);
    Actor_MoveXZGravity(&this->actor);
    this->actor.world.pos.x += this->shieldKnockbackVel.x;
    this->actor.world.pos.z += this->shieldKnockbackVel.z;
    Math_ApproachZeroF(&this->shieldKnockbackVel.x, 1.0f, 3.0f);
    Math_ApproachZeroF(&this->shieldKnockbackVel.z, 1.0f, 3.0f);

    if (this->actor.params < 10)
    {
        this->eggTimer++;
        Math_SmoothStepToF(&this->actor.scale.x, 0.01f, 0.5f, 0.00075f, 0.000001f);
        Math_SmoothStepToF(&this->actor.scale.y, 0.01f, 0.5f, 0.00075f, 0.000001f);
        Math_SmoothStepToF(&this->actor.scale.z, 0.01f, 0.5f, 0.00075f, 0.000001f);
        EnGoma_UpdateHit(this, play);
        Actor_UpdateBgCheckInfo(play, &this->actor, 50.0f, 50.0f, 100.0f,
                                UPDBGCHECKINFO_FLAG_0 | UPDBGCHECKINFO_FLAG_2);
        EnGoma_SetFloorRot(this);
        Actor_SetFocus(&this->actor, 20.0f);
        EnGoma_LookAtPlayer(this, play);
        EnGoma_UpdateEyeEnvColor(this);
        this->visualState = 1;
        if (player->meleeWeaponState != 0)
        {
            this->colliderCylinder2.dim.radius = 35;
            this->colliderCylinder2.dim.height = 35;
            this->colliderCylinder2.dim.yShift = 0;
        }
        else
        {
            this->colliderCylinder2.dim.radius = 15;
            this->colliderCylinder2.dim.height = 30;
            this->colliderCylinder2.dim.yShift = 10;
        }
        if (this->invincibilityTimer == 0)
        {
            Collider_UpdateCylinder(&this->actor, &this->colliderCylinder1);
            Collider_UpdateCylinder(&this->actor, &this->colliderCylinder2);
            CollisionCheck_SetOC(play, &play->colChkCtx, &this->colliderCylinder1.base);
            CollisionCheck_SetAC(play, &play->colChkCtx, &this->colliderCylinder2.base);
            CollisionCheck_SetAT(play, &play->colChkCtx, &this->colliderCylinder1.base);
        }
    }
}

s32 EnGoma_OverrideLimbDraw(PlayState* play, s32 limbIndex, Gfx** dList, Vec3f* pos, Vec3s* rot, void* thisx)
{
    EnGoma* this = (EnGoma*)thisx;

    OPEN_DISPS(play->state.gfxCtx);
    gDPSetEnvColor(POLY_OPA_DISP++, (s16)this->eyeEnvColor[0], (s16)this->eyeEnvColor[1], (s16)this->eyeEnvColor[2],
                   255);

    if (limbIndex == GOMA_LIMB_EYE_IRIS_ROOT1)
    {
        if (1)
        {
        }
        rot->x += this->eyePitch;
        rot->y += this->eyeYaw;
    }
    else if (limbIndex == GOMA_LIMB_BODY && this->hurtTimer != 0)
    {
        gDPSetEnvColor(POLY_OPA_DISP++, (s16)(Rand_ZeroOne() * 255.0f), (s16)(Rand_ZeroOne() * 255.0f),
                       (s16)(Rand_ZeroOne() * 255.0f), 255);
    }

    CLOSE_DISPS();
    return 0;
}

Gfx* EnGoma_NoBackfaceCullingDlist(GraphicsContext* gfxCtx)
{
    Gfx* dListHead;
    Gfx* dList;

    dListHead = dList = GRAPH_ALLOC(gfxCtx, sizeof(Gfx) * 4);
    gDPPipeSync(dListHead++);
    gDPSetRenderMode(dListHead++, G_RM_PASS, G_RM_AA_ZB_TEX_EDGE2);
    gSPClearGeometryMode(dListHead++, G_CULL_BACK);
    gSPEndDisplayList(dListHead++);
    return dList;
}

void EnGoma_Draw(Actor* thisx, PlayState* play)
{
    EnGoma* this = (EnGoma*)thisx;
    s32 y;

    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_25Opa(play->state.gfxCtx);

    switch (this->gomaType)
    {
        case ENGOMA_NORMAL:
            this->actor.hintId = NAVI_ENEMY_GOHMA_LARVA;
            if (!this->hurtTimer && !(thisx->flags & ACTOR_FLAG_INSIDE_CULLING_VOLUME) &&
                thisx->projectedW < -1000.f)
                break;
            Matrix_Translate(this->actor.world.pos.x,
                             this->actor.world.pos.y +
                                 ((this->actor.shape.yOffset * this->actor.scale.y) + play->mainCamera.quakeOffset.y),
                             this->actor.world.pos.z, MTXMODE_NEW);
            Matrix_RotateX(BINANG_TO_RAD_ALT(this->slopePitch), MTXMODE_APPLY);
            Matrix_RotateZ(BINANG_TO_RAD_ALT(this->slopeRoll), MTXMODE_APPLY);
            Matrix_RotateY(BINANG_TO_RAD_ALT(this->actor.shape.rot.y), MTXMODE_APPLY);
            Matrix_RotateX(BINANG_TO_RAD_ALT(this->actor.shape.rot.x), MTXMODE_APPLY);
            Matrix_RotateZ(BINANG_TO_RAD_ALT(this->actor.shape.rot.z), MTXMODE_APPLY);
            Matrix_Scale(this->actor.scale.x, this->actor.scale.y, this->actor.scale.z, MTXMODE_APPLY);
            SkelAnime_DrawOpa(play, this->skelanime.skeleton, this->skelanime.jointTable, EnGoma_OverrideLimbDraw, NULL,
                              this);
            break;

        case ENGOMA_EGG:
            this->actor.hintId = NAVI_ENEMY_GOHMA_EGG;
            y = (s16)(sinf((this->eggTimer * 5.0f * 3.1415f) / 180.0f) * 31.9f);
            y = (s16)(y + 31);
            gSPSegment(POLY_OPA_DISP++, 0x08, func_80094E78(play->state.gfxCtx, 0, y));
            Matrix_Push();
            Matrix_Scale(this->eggScale, 1.0f / this->eggScale, this->eggScale, MTXMODE_APPLY);
            Matrix_RotateY(this->eggSquishAngle * 0.15f, MTXMODE_APPLY);
            Matrix_RotateZ(this->eggSquishAngle * 0.1f, MTXMODE_APPLY);
            Matrix_Scale(0.95f - this->eggSquishAmount, this->eggSquishAmount + 1.05f, 0.95f - this->eggSquishAmount,
                         MTXMODE_APPLY);
            Matrix_RotateZ(-(this->eggSquishAngle * 0.1f), MTXMODE_APPLY);
            Matrix_RotateY(-(this->eggSquishAngle * 0.15f), MTXMODE_APPLY);
            Matrix_Translate(0.0f, this->eggYOffset, 0.0f, MTXMODE_APPLY);
            Matrix_RotateX(this->eggPitch, MTXMODE_APPLY);
            MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_OPA_DISP++, gObjectGolEggDL);
            Matrix_Pop();
            break;

        case ENGOMA_HATCH_DEBRIS:
            MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_OPA_DISP++, gBrownFragmentDL);
            break;

        case ENGOMA_BOSSLIMB:
            if (this->bossLimbDL != NULL)
            {
                gSPSegment(POLY_OPA_DISP++, 0x08, EnGoma_NoBackfaceCullingDlist(play->state.gfxCtx));
                MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
                gSPDisplayList(POLY_OPA_DISP++, this->bossLimbDL);
            }
            break;
    }
    CLOSE_DISPS();
}

void EnGoma_Debris(EnGoma* this, PlayState* play)
{
    this->actor.shape.rot.y += 2500;
    this->actor.shape.rot.x += 3500;
    if (this->actionTimer == 0)
    {
        Actor_Kill(&this->actor);
    }
}

void EnGoma_SpawnHatchDebris(EnGoma* this, PlayState* play2)
{
    PlayState* play = play2;
    s16 i;

    if (this->actor.params < 6)
    {
        SfxSource_PlaySfxAtFixedWorldPos(play, &this->actor.world.pos, 40, NA_SE_EN_GOMA_BJR_EGG2);
    }
    else
    {
        SfxSource_PlaySfxAtFixedWorldPos(play, &this->actor.world.pos, 40, NA_SE_EN_GOMA_EGG2);
    }

    for (i = 0; i < 15; i++)
    {
        Actor_SpawnAsChild(
            &play->actorCtx, &this->actor, play, ACTOR_EN_GOMA, Rand_CenteredFloat(10.0f) + this->actor.world.pos.x,
            Rand_CenteredFloat(10.0f) + this->actor.world.pos.y + 15.0f,
            Rand_CenteredFloat(10.0f) + this->actor.world.pos.z, 0, Rand_CenteredFloat(0x10000 - 0.01f), 0, i + 10);
    }
}

void EnGoma_BossLimb(EnGoma* this, PlayState* play)
{
    Vec3f vel = { 0.0f, 0.0f, 0.0f };
    Vec3f accel = { 0.0f, 1.0f, 0.0f };
    Color_RGBA8 primColor = { 255, 255, 255, 255 };
    Color_RGBA8 envColor = { 0, 100, 255, 255 };
    Vec3f pos;

    this->actor.world.pos.y -= 5.0f;
    Actor_UpdateBgCheckInfo(play, &this->actor, 50.0f, 50.0f, 100.0f, UPDBGCHECKINFO_FLAG_2);
    this->actor.world.pos.y += 5.0f;

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        this->actor.velocity.y = 0.0f;
    }
    else if (this->actionTimer < 250)
    {
        this->actor.shape.rot.y += 2000;
    }

    if (this->actionTimer == 250)
    {
        this->actor.gravity = -1.0f;
    }

    if (this->actionTimer < 121)
    {
        if (Math_SmoothStepToF(&this->actor.scale.y, 0.0f, 1.0f, 0.00075f, 0) <= 0.001f)
        {
            Actor_Kill(&this->actor);
        }
        this->actor.scale.x = this->actor.scale.z = this->actor.scale.y;
    }

    if (this->actionTimer % 8 == 0 && this->actionTimer != 0)
    {
        pos.x = Rand_CenteredFloat(20.0f) + this->actor.world.pos.x;
        pos.y = Rand_CenteredFloat(10.0f) + this->actor.world.pos.y;
        pos.z = Rand_CenteredFloat(20.0f) + this->actor.world.pos.z;
        func_8002836C(play, &pos, &vel, &accel, &primColor, &envColor, 500, 10, 10);
    }
}

OVL_INFO_NATIVE_ENEMY(0x2b, En_Goma_Profile);
EXPORT_SYMBOL(FOREIGN_ENEMY_PORT_OOT_EN_GOMA_INIT, EnGoma_Init);
EXPORT_SYMBOL(FOREIGN_ENEMY_PORT_OOT_EN_GOMA_DESTROY, EnGoma_Destroy);
EXPORT_SYMBOL(FOREIGN_ENEMY_PORT_OOT_EN_GOMA_UPDATE, EnGoma_Update);
EXPORT_SYMBOL(FOREIGN_ENEMY_PORT_OOT_EN_GOMA_DRAW, EnGoma_Draw);
EXPORT_SYMBOL(FOREIGN_ENEMY_PORT_OOT_EN_GOMA_PROFILE, En_Goma_Profile);
static const u32 kNativePortOrigin[] = { 0x4e505431, 0, 0x2b, 0x1e, 0x811cbb0f };
EXPORT_SYMBOL(FOREIGN_ENEMY_PORT_OOT_EN_GOMA_ORIGIN, kNativePortOrigin);
