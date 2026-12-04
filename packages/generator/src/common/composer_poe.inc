#include <combo.h>
#include <combo/effect.h>
#include <combo/inventory.h>
#include <combo/item.h>
#include <combo/actor_ovl.h>

#if defined(GAME_OOT)
#include <combo/enemy_oot_enemizer.h>
#else
#include <combo/enemy_port.h>
#define NA_SE_EN_PO_APPEAR 0x3873
#define NA_SE_EN_PO_DEAD2 0x3877
#endif

static void composerSetLanternLight(LightInfo* light, s16 x, s16 y, s16 z, u8 r, u8 g, u8 b, s16 radius)
{
    Lights_PointNoGlowSetInfo(light, x, y, z, r, g, b, radius);
    light->type = LIGHT_POINT_GLOW;
}

#define gPoeComposerAttackAnim (*(AnimationHeader*)0x0600020c)
#define gPoeComposerDamagedAnim (*(AnimationHeader*)0x06000570)
#define gPoeComposerFleeAnim (*(AnimationHeader*)0x06000708)
#define gPoeComposerFloatAnim (*(AnimationHeader*)0x060009dc)
#define gPoeComposerAppearAnim (*(AnimationHeader*)0x06000fe4)
#define gPoeComposerDisappearAnim (*(AnimationHeader*)0x06001440)
#define gPoeComposerSoulDL ((Gfx*)0x06001c90)
#define gPoeComposerLanternBottomDL ((Gfx*)0x06004498)
#define gPoeComposerLanternTopDL ((Gfx*)0x06004530)
#define gPoeComposerLanternDL ((Gfx*)0x060045a0)
#define gPoeComposerFlatHeadDL ((Gfx*)0x06004638)
#define gPoeComposerBurnDL ((Gfx*)0x06005220)
#define gPoeComposerSkel (*(FlexSkeletonHeader*)0x06006f90)

struct EnPoh;

typedef void (*EnPohActionFunc)(struct EnPoh*, struct PlayState*);

typedef enum EnPohType {
    EN_POH_NORMAL,
    EN_POH_RUPEE,
    EN_POH_SHARP,
    EN_POH_FLAT
} EnPohType;

typedef enum EnPohInfoType {
    EN_POH_INFO_NORMAL,
    EN_POH_INFO_COMPOSER
} EnPohInfoType;

typedef struct EnPohInfo {
    Color_RGB8 primColor;
    Color_RGB8 lightColor;
    u8 unk_6; // limb index
    u8 unk_7; // limb index
    s8 unk_8; // rate of some kind
    AnimationHeader* idleAnim;
    AnimationHeader* idleAnim2;
    AnimationHeader* damageAnim;
    AnimationHeader* fleeAnim;
    Gfx* lanternDisplayList;
    Gfx* burnDisplayList;
    Gfx* soulDisplayList;
} EnPohInfo;

typedef struct EnPoh {
    Actor actor;
    SkelAnime skelAnime;
    EnPohActionFunc actionFunc;
    u8 unk_194;
    u8 unk_195;
    s8 requiredObjectSlot;
    u8 infoIdx;
    s16 unk_198;
    s16 visibilityTimer;
    s16 unk_19C;
    Vec3s jointTable[21];
    Vec3s morphTable[21];
    Color_RGBA8 lightColor;
    Color_RGBA8 envColor;
    EnPohInfo* info;
    LightNode* lightNode;
    LightInfo lightInfo;
    ColliderCylinder colliderCylinder;
    ColliderJntSph colliderJntSph;
    ColliderJntSphElement colliderJntSphElements[1];
    MtxF unk_368;
} EnPoh;

/*
 * File: z_en_poh.c
 * Overlay: ovl_En_Poh
 * Description: Graveyard Poe
 */

#define FLAGS \
    (ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_HOSTILE | ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_IGNORE_QUAKE)

void EnPoh_Init(Actor* thisx, PlayState* play);
void EnPoh_Destroy(Actor* thisx, PlayState* play);
void EnPoh_Update(Actor* thisx, PlayState* play);

void EnPoh_UpdateLiving(Actor* thisx, PlayState* play);
void EnPoh_DrawComposer(Actor* thisx, PlayState* play);

void func_80ADEAC4(EnPoh* this, PlayState* play);
void EnPoh_Idle(EnPoh* this, PlayState* play);
void func_80ADEC9C(EnPoh* this, PlayState* play);
void EnPoh_Attack(EnPoh* this, PlayState* play);
void func_80ADEECC(EnPoh* this, PlayState* play);
void func_80ADF894(EnPoh* this, PlayState* play);
void EnPoh_ComposerAppear(EnPoh* this, PlayState* play);
void func_80ADF15C(EnPoh* this, PlayState* play);
void func_80ADF574(EnPoh* this, PlayState* play);
void func_80ADF5E0(EnPoh* this, PlayState* play);
void EnPoh_Disappear(EnPoh* this, PlayState* play);
void EnPoh_Appear(EnPoh* this, PlayState* play);

ActorProfile En_Poh_Profile = {
    /**/ COMPOSER_POE_ACTOR,
    /**/ ACTORCAT_ENEMY,
    /**/ FLAGS,
    /**/ COMPOSER_POE_OBJECT,
    /**/ sizeof(EnPoh),
    /**/ EnPoh_Init,
    /**/ EnPoh_Destroy,
    /**/ EnPoh_Update,
    /**/ NULL,
};

static ColliderCylinderInit sCylinderInit = {
    {
        COL_MATERIAL_HIT3,
        AT_NONE,
        AC_ON | AC_TYPE_PLAYER,
        OC1_ON | OC1_TYPE_ALL,
        OC2_TYPE_1,
        COLSHAPE_CYLINDER,
    },
    {
        ELEM_MATERIAL_UNK0,
        { 0x00000000, HIT_SPECIAL_EFFECT_NONE, 0x00 },
        { 0xFFCFFFFF, HIT_BACKLASH_NONE, 0x00 },
        ATELEM_NONE,
        ACELEM_ON,
        OCELEM_ON,
    },
    { 20, 40, 20, { 0, 0, 0 } },
};

static ColliderJntSphElementInit sJntSphElementsInit[] = {
    {
        {
            ELEM_MATERIAL_UNK0,
            { 0xFFCFFFFF, HIT_SPECIAL_EFFECT_NONE, 0x08 },
            { 0x00000000, HIT_BACKLASH_NONE, 0x00 },
            ATELEM_ON | ATELEM_SFX_NORMAL,
            ACELEM_NONE,
            OCELEM_ON,
        },
        { 18, { { 0, 1400, 0 }, 10 }, 100 },
    },
};

static ColliderJntSphInit sJntSphInit = {
    {
        COL_MATERIAL_HIT3,
        AT_ON | AT_TYPE_ENEMY,
        AC_ON | AC_TYPE_PLAYER,
        OC1_ON | OC1_TYPE_ALL,
        OC2_TYPE_1,
        COLSHAPE_JNTSPH,
    },
    ARRAY_COUNT(sJntSphElementsInit),
    sJntSphElementsInit,
};

static CollisionCheckInfoInit sColChkInfoInit = { 4, 25, 50, 40 };

static DamageTable sDamageTable = {
    /* Deku nut      */ DMG_ENTRY(0, 0x0),
    /* Deku stick    */ DMG_ENTRY(2, 0x0),
    /* Slingshot     */ DMG_ENTRY(1, 0x0),
    /* Explosive     */ DMG_ENTRY(2, 0x0),
    /* Boomerang     */ DMG_ENTRY(1, 0x1),
    /* Normal arrow  */ DMG_ENTRY(2, 0x0),
    /* Hammer swing  */ DMG_ENTRY(2, 0x0),
    /* Hookshot      */ DMG_ENTRY(2, 0x1),
    /* Kokiri sword  */ DMG_ENTRY(1, 0x0),
    /* Master sword  */ DMG_ENTRY(2, 0x0),
    /* Giant's Knife */ DMG_ENTRY(4, 0x0),
    /* Fire arrow    */ DMG_ENTRY(2, 0x0),
    /* Ice arrow     */ DMG_ENTRY(2, 0x0),
    /* Light arrow   */ DMG_ENTRY(2, 0x0),
    /* Unk arrow 1   */ DMG_ENTRY(2, 0x0),
    /* Unk arrow 2   */ DMG_ENTRY(2, 0x0),
    /* Unk arrow 3   */ DMG_ENTRY(2, 0x0),
    /* Fire magic    */ DMG_ENTRY(0, 0x0),
    /* Ice magic     */ DMG_ENTRY(0, 0x0),
    /* Light magic   */ DMG_ENTRY(0, 0x0),
    /* Shield        */ DMG_ENTRY(0, 0x0),
    /* Mirror Ray    */ DMG_ENTRY(0, 0x0),
    /* Kokiri spin   */ DMG_ENTRY(1, 0x0),
    /* Giant spin    */ DMG_ENTRY(4, 0x0),
    /* Master spin   */ DMG_ENTRY(2, 0x0),
    /* Kokiri jump   */ DMG_ENTRY(2, 0x0),
    /* Giant jump    */ DMG_ENTRY(8, 0x0),
    /* Master jump   */ DMG_ENTRY(4, 0x0),
    /* Unknown 1     */ DMG_ENTRY(0, 0x0),
    /* Unblockable   */ DMG_ENTRY(0, 0x0),
    /* Hammer jump   */ DMG_ENTRY(4, 0x0),
    /* Unknown 2     */ DMG_ENTRY(0, 0x0),
};

static EnPohInfo sPoeInfo = {
    { 255, 255, 170 },
    { 0, 150, 0 },
    9,
    1,
    244,
    &gPoeComposerDisappearAnim,
    &gPoeComposerFloatAnim,
    &gPoeComposerDamagedAnim,
    &gPoeComposerFleeAnim,
    gPoeComposerLanternDL,
    gPoeComposerBurnDL,
    gPoeComposerSoulDL,
};

static Gfx* Gfx_EnvColor(GraphicsContext* gfx, u8 r, u8 g, u8 b, u8 a)
{
    Gfx* list = GRAPH_ALLOC(gfx, 2 * sizeof(Gfx));
    gDPSetEnvColor(list, r, g, b, a);
    gSPEndDisplayList(list + 1);
    return list;
}

static Gfx sComposerRenderMode[] = {
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2 | Z_UPD),
    gsDPSetAlphaCompare(G_AC_THRESHOLD),
    gsSPEndDisplayList(),
};

static Color_RGBA8 D_80AE1B4C = { 75, 20, 25, 255 };
static Color_RGBA8 D_80AE1B50 = { 80, 110, 90, 255 };
static Color_RGBA8 D_80AE1B54 = { 90, 85, 50, 255 };
static Color_RGBA8 D_80AE1B58 = { 100, 90, 100, 255 };

static InitChainEntry sInitChain[] = {
    ICHAIN_F32(targetArrowOffset, 3200, ICHAIN_STOP),
};

static Vec3f D_80AE1B60 = { 0.0f, 3.0f, 0.0f };
static Vec3f D_80AE1B6C = { 0.0f, 0.0f, 0.0f };

void EnPoh_Init(Actor* thisx, PlayState* play) {
#if defined(GAME_MM)
    comboRegisterEnemyHint(NAVI_ENEMY_POE_COMPOSER, 0x93af34, 92);
#endif
    s32 pad;
    EnPoh* this = (EnPoh*)thisx;

    Actor_ProcessInitChain(&this->actor, sInitChain);
    thisx->hintId = NAVI_ENEMY_POE_COMPOSER;
    ActorShape_Init(&this->actor.shape, 0.0f, ActorShadow_DrawCircle, 30.0f);
    Collider_InitJntSph(play, &this->colliderJntSph);
    Collider_SetJntSph(play, &this->colliderJntSph, &this->actor, &sJntSphInit, this->colliderJntSphElements);
    this->colliderJntSph.elements[0].dim.worldSphere.radius = 0;
    this->colliderJntSph.elements[0].dim.worldSphere.center.x = this->actor.world.pos.x;
    this->colliderJntSph.elements[0].dim.worldSphere.center.y = this->actor.world.pos.y;
    this->colliderJntSph.elements[0].dim.worldSphere.center.z = this->actor.world.pos.z;
    Collider_InitCylinder(play, &this->colliderCylinder);
    Collider_SetCylinder(play, &this->colliderCylinder, &this->actor, &sCylinderInit);
    CollisionCheck_SetInfo(&this->actor.colChkInfo, &sDamageTable, &sColChkInfoInit);
    this->unk_194 = 0;
    this->unk_195 = 32;
    this->visibilityTimer = Rand_S16Offset(700, 300);
    this->lightNode = LightContext_InsertLight(play, &play->lightCtx, &this->lightInfo);
    composerSetLanternLight(&this->lightInfo, this->actor.home.pos.x, this->actor.home.pos.y, this->actor.home.pos.z,
                            255, 255, 255, 0);
    this->requiredObjectSlot = this->actor.objectSlot;
    this->infoIdx = EN_POH_INFO_COMPOSER;
    this->info = &sPoeInfo;
    if (this->requiredObjectSlot < 0) {
        Actor_Kill(&this->actor);
    }
}

void EnPoh_Destroy(Actor* thisx, PlayState* play) {
    EnPoh* this = (EnPoh*)thisx;

    LightContext_RemoveLight(play, &play->lightCtx, this->lightNode);
    Collider_DestroyJntSph(play, &this->colliderJntSph);
    Collider_DestroyCylinder(play, &this->colliderCylinder);
}

void func_80ADE114(EnPoh* this) {
    Animation_PlayLoop(&this->skelAnime, this->info->idleAnim);
    this->unk_198 = Rand_S16Offset(2, 3);
    this->actionFunc = func_80ADEAC4;
    this->actor.speed = 0.0f;
}

void EnPoh_SetupIdle(EnPoh* this) {
    Animation_PlayLoop(&this->skelAnime, this->info->idleAnim2);
    this->unk_198 = Rand_S16Offset(15, 3);
    this->actionFunc = EnPoh_Idle;
}

void func_80ADE1BC(EnPoh* this) {
    Animation_PlayLoop(&this->skelAnime, this->info->idleAnim2);
    this->actionFunc = func_80ADEC9C;
    this->unk_198 = 0;
    this->actor.speed = 2.0f;
}

void EnPoh_SetupAttack(EnPoh* this) {
    Animation_PlayLoop(&this->skelAnime, &gPoeComposerAttackAnim);
    this->unk_198 = 12;
    this->actor.speed = 0.0f;
    Actor_PlaySfx(&this->actor, NA_SE_EN_PO_LAUGH);
    this->actionFunc = EnPoh_Attack;
}

void func_80ADE28C(EnPoh* this) {
    Animation_PlayOnce(&this->skelAnime, &gPoeComposerDamagedAnim);
    if (this->colliderCylinder.elem.acHitElem->atDmgInfo.dmgFlags & ((1u << 5) | (1u << 2))) {
        this->actor.world.rot.y = this->colliderCylinder.base.ac->world.rot.y;
    } else {
        this->actor.world.rot.y =
            Math_Vec3f_Yaw(&this->actor.world.pos, &this->colliderCylinder.base.ac->world.pos) + 0x8000;
    }
    this->colliderCylinder.base.acFlags &= ~AC_ON;
    this->actor.speed = 5.0f;
    Actor_SetColorFilter(&this->actor, COLORFILTER_COLORFLAG_RED, 255, COLORFILTER_BUFFLAG_OPA, 16);
    this->actionFunc = func_80ADEECC;
}

void func_80ADE368(EnPoh* this) {
    Animation_MorphToLoop(&this->skelAnime, this->info->fleeAnim, -5.0f);
    this->actor.speed = 5.0f;
    this->actor.world.rot.y = this->actor.shape.rot.y + 0x8000;
    this->colliderCylinder.base.acFlags |= AC_ON;
    this->unk_198 = 200;
    this->actionFunc = func_80ADF894;
}

void EnPoh_SetupInitialAction(EnPoh* this) {
    this->lightColor.a = 0;
    this->actor.flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
    Animation_PlayOnceSetSpeed(&this->skelAnime, &gPoeComposerAppearAnim, 1.0f);
    this->actor.world.pos.y = this->actor.home.pos.y + 20.0f;
    Actor_PlaySfx(&this->actor, NA_SE_EN_PO_LAUGH);
    Actor_PlaySfx(&this->actor, NA_SE_EN_PO_APPEAR);
    this->actionFunc = EnPoh_ComposerAppear;
}

void func_80ADE48C(EnPoh* this) {
    this->actor.speed = 0.0f;
    this->actor.world.rot.y = this->actor.shape.rot.y;
    this->unk_198 = 0;
    this->actor.hintId = 0xff;
    this->actor.flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
    this->actor.flags |= ACTOR_FLAG_UPDATE_CULLING_DISABLED;
    this->actionFunc = func_80ADF15C;
}

void func_80ADE4C8(EnPoh* this) {
    Animation_PlayOnce(&this->skelAnime, this->info->idleAnim2);
    this->actionFunc = func_80ADF574;
    this->actor.speed = -5.0f;
}

void func_80ADE514(EnPoh* this) {
    Animation_PlayLoop(&this->skelAnime, this->info->idleAnim);
    this->unk_19C = this->actor.world.rot.y + 0x8000;
    this->actionFunc = func_80ADF5E0;
    this->actor.speed = 0.0f;
}

void EnPoh_SetupDisappear(EnPoh* this) {
    this->unk_194 = 32;
    this->actor.speed = 0.0f;
    this->actor.world.rot.y = this->actor.shape.rot.y;
    Actor_PlaySfx(&this->actor, NA_SE_EN_PO_DISAPPEAR);
    Actor_PlaySfx(&this->actor, NA_SE_EN_PO_LAUGH);
    this->actionFunc = EnPoh_Disappear;
}

void EnPoh_SetupAppear(EnPoh* this) {
    this->unk_194 = 0;
    this->actor.speed = 0.0f;
    Actor_PlaySfx(&this->actor, NA_SE_EN_PO_APPEAR);
    Actor_PlaySfx(&this->actor, NA_SE_EN_PO_LAUGH);
    this->actionFunc = EnPoh_Appear;
}

void EnPoh_MoveTowardsPlayerHeight(EnPoh* this, PlayState* play) {
    Player* player = GET_PLAYER(play);

    Math_StepToF(&this->actor.world.pos.y, player->actor.world.pos.y, 1.0f);
    this->actor.world.pos.y += 2.5f * Math_SinS(this->unk_195 * 0x800);
    if (this->unk_195 != 0) {
        this->unk_195 -= 1;
    }
    if (this->unk_195 == 0) {
        this->unk_195 = 32;
    }
}

void func_80ADEA5C(EnPoh* this) {
    if (Math_Vec3f_DistXZ(&this->actor.world.pos, &this->actor.home.pos) > 400.0f) {
        this->unk_19C = Math_Vec3f_Yaw(&this->actor.world.pos, &this->actor.home.pos);
    }
    Math_ScaledStepToS(&this->actor.world.rot.y, this->unk_19C, 0x71C);
}

void func_80ADEAC4(EnPoh* this, PlayState* play) {
    SkelAnime_Update(&this->skelAnime);
    if (Animation_OnFrame(&this->skelAnime, 0.0f) && this->unk_198 != 0) {
        this->unk_198--;
    }
    EnPoh_MoveTowardsPlayerHeight(this, play);
    if (this->actor.xzDistToPlayer < 200.0f) {
        func_80ADE1BC(this);
    } else if (this->unk_198 == 0) {
        EnPoh_SetupIdle(this);
    }
    if (this->lightColor.a == 255) {
        Actor_PlaySfx_Flagged(&this->actor, NA_SE_EN_PO_FLY - SFX_FLAG);
    }
}

void EnPoh_Idle(EnPoh* this, PlayState* play) {
    SkelAnime_Update(&this->skelAnime);
    Math_StepToF(&this->actor.speed, 1.0f, 0.2f);
    if (Animation_OnFrame(&this->skelAnime, 0.0f) && this->unk_198 != 0) {
        this->unk_198--;
    }
    func_80ADEA5C(this);
    EnPoh_MoveTowardsPlayerHeight(this, play);
    if (this->actor.xzDistToPlayer < 200.0f && this->unk_198 < 19) {
        func_80ADE1BC(this);
    } else if (this->unk_198 == 0) {
        if (Rand_ZeroOne() < 0.1f) {
            func_80ADE514(this);
        } else {
            func_80ADE114(this);
        }
    }
    if (this->lightColor.a == 255) {
        Actor_PlaySfx_Flagged(&this->actor, NA_SE_EN_PO_FLY - SFX_FLAG);
    }
}

void func_80ADEC9C(EnPoh* this, PlayState* play) {
    Player* player;
    s16 facingDiff;

    player = GET_PLAYER(play);
    SkelAnime_Update(&this->skelAnime);
    if (this->unk_198 != 0) {
        this->unk_198--;
    }
    facingDiff = this->actor.yawTowardsPlayer - player->actor.shape.rot.y;
    if (facingDiff >= 0x3001) {
        Math_ScaledStepToS(&this->actor.world.rot.y, this->actor.yawTowardsPlayer + 0x3000, 0x71C);
    } else if (facingDiff < -0x3000) {
        Math_ScaledStepToS(&this->actor.world.rot.y, this->actor.yawTowardsPlayer - 0x3000, 0x71C);
    } else {
        Math_ScaledStepToS(&this->actor.world.rot.y, this->actor.yawTowardsPlayer, 0x71C);
    }
    EnPoh_MoveTowardsPlayerHeight(this, play);
    if (this->actor.xzDistToPlayer > 280.0f) {
        EnPoh_SetupIdle(this);
    } else if (this->unk_198 == 0 && this->actor.xzDistToPlayer < 140.0f &&
               ABS((s16)(this->actor.yawTowardsPlayer + 0x8000 - GET_PLAYER(play)->actor.shape.rot.y)) > 0x2AAA) {
        EnPoh_SetupAttack(this);
    }
    if (this->lightColor.a == 255) {
        Actor_PlaySfx_Flagged(&this->actor, NA_SE_EN_PO_FLY - SFX_FLAG);
    }
}

void EnPoh_Attack(EnPoh* this, PlayState* play) {
    SkelAnime_Update(&this->skelAnime);
    if (Animation_OnFrame(&this->skelAnime, 0.0f)) {
        Actor_PlaySfx(&this->actor, NA_SE_EN_PO_KANTERA);
        if (this->unk_198 != 0) {
            this->unk_198--;
        }
    }
    EnPoh_MoveTowardsPlayerHeight(this, play);
    if (this->unk_198 >= 10) {
        Math_ScaledStepToS(&this->actor.world.rot.y, this->actor.yawTowardsPlayer, 0xE38);
    } else if (this->unk_198 == 9) {
        this->actor.speed = 5.0f;
        this->skelAnime.playSpeed = 2.0f;
    } else if (this->unk_198 == 0) {
        EnPoh_SetupIdle(this);
        this->unk_198 = 23;
    }
}

void func_80ADEECC(EnPoh* this, PlayState* play) {
    Math_StepToF(&this->actor.speed, 0.0f, 0.5f);
    if (SkelAnime_Update(&this->skelAnime)) {
        if (this->actor.colChkInfo.health != 0) {
            func_80ADE368(this);
        } else {
            func_80ADE48C(this);
        }
    }
}

void EnPoh_ComposerAppear(EnPoh* this, PlayState* play) {
    if (SkelAnime_Update(&this->skelAnime)) {
        this->lightColor.a = 255;
        this->visibilityTimer = Rand_S16Offset(700, 300);
        this->actor.flags |= ACTOR_FLAG_ATTENTION_ENABLED;
        EnPoh_SetupIdle(this);
    } else {
        this->lightColor.a = CLAMP_MAX((s32)(this->skelAnime.curFrame * 25.5f), 255);
    }
}

static void EnPoh_DrawLantern(Actor* actor, PlayState* play);
static void EnPoh_DrawSoul(Actor* actor, PlayState* play);

#if defined(GAME_OOT)
static void EnPoh_FadeSoul(Actor* actor)
{
    EnPoh* this = (EnPoh*)actor;
    this->visibilityTimer++;
    this->lightColor.a = MAX(0, this->lightColor.a - 13);
    f32 opacity = this->lightColor.a / 255.f;
    actor->scale.x = actor->scale.z = 0.0014f + 0.0056f * opacity;
    actor->scale.y = 0.007f + 0.007f * (1.f - opacity);
    Lights_PointNoGlowSetInfo(&this->lightInfo, actor->world.pos.x, actor->world.pos.y, actor->world.pos.z,
                              100 * opacity, 0, 150 * opacity, this->lightColor.a / 2);
}

static void EnPoh_FinishSoulFade(Actor* actor, PlayState* play)
{
    EnPoh_FadeSoul(actor);
    if (!((EnPoh*)actor)->lightColor.a)
        Actor_Kill(actor);
}

static void EnPoh_CollectSoul(Actor* actor, PlayState* play)
{
    if (actor->messageId != 0x5005)
        EnPoh_FadeSoul(actor);
    if (actor->messageId == 0x5005 && Message_GetState(&play->msgCtx) == TEXT_STATE_CHOICE && Message_ShouldAdvance(play)) {
        if (play->msgCtx.choiceIndex != 0) {
            actor->messageId = 0x5007;
        } else if (comboHasFreeBottleOot()) {
            comboAddItemRaw(play, GI_OOT_POE);
            actor->messageId = 0x5008;
        } else {
            actor->messageId = 0x5006;
        }
        Actor_PlaySfx(actor, actor->messageId == 0x5008 ? NA_SE_EN_PO_BIG_GET : NA_SE_EN_PO_LAUGH);
        Message_ContinueTextbox(play, actor->messageId);
    } else if (Actor_TextboxIsClosing(actor, play)) {
        actor->update = EnPoh_FinishSoulFade;
    }
}
#endif

static void EnPoh_UpdateSoul(Actor* actor, PlayState* play)
{
    EnPoh* this = (EnPoh*)actor;
    if (--this->unk_198 == 0) {
        Actor_Kill(actor);
        return;
    }
    this->visibilityTimer++;
    actor->world.pos.y = actor->home.pos.y + 5.f * Math_SinS(this->visibilityTimer * 0x800);
    this->lightColor.a = MIN(255, MIN(this->visibilityTimer, this->unk_198) * 20);
    Actor_SetScale(actor, this->lightColor.a * (0.007f / 255.f));
    Actor_SetFocus(actor, 0.f);
    Lights_PointNoGlowSetInfo(&this->lightInfo, actor->world.pos.x, actor->world.pos.y, actor->world.pos.z,
                              100, 0, 150, this->lightColor.a / 2);
#if defined(GAME_MM)
    if (Actor_HasParent(actor, play))
        Actor_Kill(actor);
    else
        Actor_OfferGetItem(actor, play, GI_MM_SCOOP, 35.f, 60.f);
#else
    if (Actor_TalkOfferAccepted(actor, play)) {
        actor->flags &= ~ACTOR_FLAG_TALK_OFFER_AUTO_ACCEPTED;
        actor->update = EnPoh_CollectSoul;
    } else if (this->lightColor.a == 255) {
        if (actor->xzDistToPlayer < 26.f && fabsf(actor->yDistanceFromLink) < 30.f)
            actor->flags |= ACTOR_FLAG_TALK_OFFER_AUTO_ACCEPTED;
        else
            actor->flags &= ~ACTOR_FLAG_TALK_OFFER_AUTO_ACCEPTED;
        Actor_OfferTalk(actor, play, 35.f);
    }
#endif
}

static void EnPoh_DropLantern(Actor* actor, PlayState* play)
{
    EnPoh* this = (EnPoh*)actor;
    Actor_MoveXZGravity(actor);
    Actor_UpdateBgCheckInfo(play, actor, 10.f, 10.f, 10.f, (1 << 2)); /* floor */
    composerSetLanternLight(&this->lightInfo, actor->world.pos.x, actor->world.pos.y, actor->world.pos.z,
                            this->envColor.r, this->envColor.g, this->envColor.b, 200);
    if (actor->bgCheckFlags & BGCHECKFLAG_GROUND) {
        Gfx* shards = this->info->lanternDisplayList;
#if defined(GAME_OOT)
        /* OoT's fragment renderer reads only the scene's native object slots. */
        if (_Object_GetSlot(&play->objectCtx, COMPOSER_POE_OBJECT) < 0)
            shards = NULL;
#endif
        EffectSsHahen_SpawnBurst(play, &actor->world.pos, 6.f, 0, shards ? 1 : 8, 1, 15, COMPOSER_POE_OBJECT, 10, shards);
        Actor_PlaySfx(actor, NA_SE_EV_METAL_BOX_BOUND);
        actor->update = EnPoh_UpdateSoul;
        actor->draw = EnPoh_DrawSoul;
        actor->shape.yOffset = 0.f;
        actor->shape.rot.y = 0;
        actor->home.pos.y = actor->world.pos.y + 20.f;
        actor->flags |= ACTOR_FLAG_ATTENTION_ENABLED;
#if defined(GAME_OOT)
        actor->messageId = 0x5005;
#endif
        this->visibilityTimer = 0;
        this->unk_198 = 200;
        this->lightColor.a = 0;
    } else if (--this->unk_198 == 0) {
        Actor_Kill(actor);
    }
}

void func_80ADF15C(EnPoh* this, PlayState* play) {
    Vec3f vec;
    f32 multiplier;
    f32 newScale;
    s32 pad;
    s32 pad1;

    this->unk_198++;
    if (this->unk_198 < 8) {
        if (this->unk_198 < 5) {
            vec.y = Math_SinS((this->unk_198 * 0x1000) - 0x4000) * 23.0f + (this->actor.world.pos.y + 40.0f);
            multiplier = Math_CosS((this->unk_198 * 0x1000) - 0x4000) * 23.0f;
            vec.x =
                Math_SinS(Camera_GetCamDirYaw(GET_ACTIVE_CAM(play)) + 0x4800) * multiplier + this->actor.world.pos.x;
            vec.z =
                Math_CosS(Camera_GetCamDirYaw(GET_ACTIVE_CAM(play)) + 0x4800) * multiplier + this->actor.world.pos.z;
        } else {
            vec.y = (this->actor.world.pos.y + 40.0f) + (15.0f * (this->unk_198 - 5));
            vec.x = Math_SinS(Camera_GetCamDirYaw(GET_ACTIVE_CAM(play)) + 0x4800) * 23.0f + this->actor.world.pos.x;
            vec.z = Math_CosS(Camera_GetCamDirYaw(GET_ACTIVE_CAM(play)) + 0x4800) * 23.0f + this->actor.world.pos.z;
        }
        EffectSsDeadDb_Spawn(play, &vec, &D_80AE1B60, &D_80AE1B6C, this->unk_198 * 10 + 80, 0, 255, 255, 255, 255, 0, 0,
                             255, 1, 9, 1);
        vec.x = (this->actor.world.pos.x + this->actor.world.pos.x) - vec.x;
        vec.z = (this->actor.world.pos.z + this->actor.world.pos.z) - vec.z;
        EffectSsDeadDb_Spawn(play, &vec, &D_80AE1B60, &D_80AE1B6C, this->unk_198 * 10 + 80, 0, 255, 255, 255, 255, 0, 0,
                             255, 1, 9, 1);
        vec.x = this->actor.world.pos.x;
        vec.z = this->actor.world.pos.z;
        EffectSsDeadDb_Spawn(play, &vec, &D_80AE1B60, &D_80AE1B6C, this->unk_198 * 10 + 80, 0, 255, 255, 255, 255, 0, 0,
                             255, 1, 9, 1);
        if (this->unk_198 == 1) {
            Actor_PlaySfx(&this->actor, NA_SE_EN_EXTINCT);
        }
    } else if (this->unk_198 == 28) {
        Actor* actor = &this->actor;
        actor->update = EnPoh_DropLantern;
        actor->draw = EnPoh_DrawLantern;
        actor->flags |= ACTOR_FLAG_UPDATE_CULLING_DISABLED;
        actor->shape.shadowDraw = NULL;
        actor->shape.yOffset = 1500.f;
        actor->world.pos.y -= 15.f;
        actor->gravity = -1.f;
        actor->velocity.y = 0.f;
        Actor_SetScale(actor, 0.01f);
#if defined(GAME_OOT)
        /* Credit the combat switch even if Link leaves the soul behind. */
        u32 key;
        if (comboEnemyActorPlacementKey(actor, play, &key))
            comboOotEnemizerDefeated(play, key);
#endif
        Actor_ChangeCategory(play, &play->actorCtx, actor, ACTORCAT_MISC);
        this->unk_198 = 60;
    } else if (this->unk_198 >= 19) {
        newScale = (28 - this->unk_198) * 0.001f;
        this->actor.world.pos.y += 5.0f;
        this->actor.scale.z = newScale;
        this->actor.scale.y = newScale;
        this->actor.scale.x = newScale;
    }
    if (this->unk_198 == 18) {
        Actor_PlaySfx(&this->actor, NA_SE_EN_PO_DEAD2);
    }
}

void func_80ADF574(EnPoh* this, PlayState* play) {
    if (SkelAnime_Update(&this->skelAnime)) {
        this->actor.world.rot.y = this->actor.shape.rot.y;
        EnPoh_SetupIdle(this);
        this->unk_198 = 23;
    } else {
        Math_StepToF(&this->actor.speed, 0.0f, 0.5f);
        this->actor.shape.rot.y += 0x1000;
    }
}

void func_80ADF5E0(EnPoh* this, PlayState* play) {
    SkelAnime_Update(&this->skelAnime);
    if (Math_ScaledStepToS(&this->actor.world.rot.y, this->unk_19C, 1820) != 0) {
        EnPoh_SetupIdle(this);
    }
    if (this->actor.xzDistToPlayer < 200.0f) {
        func_80ADE1BC(this);
    }
    EnPoh_MoveTowardsPlayerHeight(this, play);
}

void EnPoh_Disappear(EnPoh* this, PlayState* play) {
    if (this->unk_194 != 0) {
        this->unk_194--;
    }
    this->actor.world.rot.y += 0x1000;
    EnPoh_MoveTowardsPlayerHeight(this, play);
    this->lightColor.a = this->unk_194 * 7.96875f;
    if (this->unk_194 == 0) {
        this->visibilityTimer = Rand_S16Offset(100, 50);
        EnPoh_SetupIdle(this);
    }
}

void EnPoh_Appear(EnPoh* this, PlayState* play) {
    this->unk_194++;
    this->actor.world.rot.y -= 0x1000;
    EnPoh_MoveTowardsPlayerHeight(this, play);
    this->lightColor.a = this->unk_194 * 7.96875f;
    if (this->unk_194 == 32) {
        this->visibilityTimer = Rand_S16Offset(700, 300);
        this->unk_194 = 0;
        EnPoh_SetupIdle(this);
    }
}

void func_80ADF894(EnPoh* this, PlayState* play) {
    f32 multiplier;

    SkelAnime_Update(&this->skelAnime);
    multiplier = Math_SinS(this->unk_195 * 0x800) * 3.0f;
    this->actor.world.pos.x -= multiplier * Math_CosS(this->actor.shape.rot.y);
    this->actor.world.pos.z += multiplier * Math_SinS(this->actor.shape.rot.y);
    Math_ScaledStepToS(&this->actor.world.rot.y, this->actor.yawTowardsPlayer + 0x8000, 0x71C);
    EnPoh_MoveTowardsPlayerHeight(this, play);
    if (this->unk_198 == 0 || this->actor.xzDistToPlayer > 250.0f) {
        this->actor.world.rot.y = this->actor.shape.rot.y;
        EnPoh_SetupIdle(this);
    }
    Actor_PlaySfx_Flagged(&this->actor, NA_SE_EN_PO_AWAY - SFX_FLAG);
}

void func_80AE032C(EnPoh* this, PlayState* play) {
    if (this->colliderCylinder.base.acFlags & AC_HIT) {
        this->colliderCylinder.base.acFlags &= ~AC_HIT;
        if (this->actor.colChkInfo.damageEffect != 0 || this->actor.colChkInfo.damage != 0) {
            if (Actor_ApplyDamage(&this->actor) == 0) {
                Enemy_StartFinishingBlow(play, &this->actor);
                Actor_PlaySfx(&this->actor, NA_SE_EN_PO_DEAD);
            } else {
                Actor_PlaySfx(&this->actor, NA_SE_EN_PO_DAMAGE);
            }
            func_80ADE28C(this);
        }
    }
}

void EnPoh_UpdateVisibility(EnPoh* this) {
    if (this->actionFunc != EnPoh_Appear && this->actionFunc != EnPoh_Disappear && this->actionFunc != EnPoh_ComposerAppear) {
        if (this->visibilityTimer != 0) {
            this->visibilityTimer--;
        }
        if (this->lightColor.a == 255) {
            if (this->actor.isTargeted) {
                this->unk_194++;
                this->unk_194 = CLAMP_MAX(this->unk_194, 20);
            } else {
                this->unk_194 = 0;
            }
            if ((this->unk_194 == 20 || this->visibilityTimer == 0) &&
                (this->actionFunc == func_80ADEAC4 || this->actionFunc == EnPoh_Idle ||
                 this->actionFunc == func_80ADEC9C || this->actionFunc == func_80ADF894 ||
                 this->actionFunc == func_80ADF5E0)) {
                EnPoh_SetupDisappear(this);
            }
        } else if (this->lightColor.a == 0 && this->visibilityTimer == 0 &&
                   (this->actionFunc == func_80ADEAC4 || this->actionFunc == EnPoh_Idle ||
                    this->actionFunc == func_80ADEC9C || this->actionFunc == func_80ADF5E0)) {
            EnPoh_SetupAppear(this);
        }
    }
}

void EnPoh_Update(Actor* thisx, PlayState* play) {
    EnPoh* this = (EnPoh*)thisx;

    if (Object_IsLoaded(&play->objectCtx, this->requiredObjectSlot)) {
        this->actor.objectSlot = this->requiredObjectSlot;
        this->actor.update = EnPoh_UpdateLiving;
        Actor_SetObjectDependency(play, &this->actor);
        SkelAnime_InitFlex(play, &this->skelAnime, &gPoeComposerSkel, &gPoeComposerFloatAnim, this->jointTable,
                           this->morphTable, 12);
        this->actor.draw = EnPoh_DrawComposer;
        this->colliderJntSph.elements[0].dim.limb = 9;
        this->colliderJntSph.elements[0].dim.modelSphere.center.y *= -1;
        this->actor.shape.rot.y = this->actor.world.rot.y = -0x4000;
        this->colliderCylinder.dim.radius = 20;
        this->colliderCylinder.dim.height = 55;
        this->colliderCylinder.dim.yShift = 15;
        this->actor.flags &= ~ACTOR_FLAG_UPDATE_CULLING_DISABLED;
        EnPoh_SetupInitialAction(this);
    }
}

void func_80AE067C(EnPoh* this) {
    s16 temp_var;

    if (this->actionFunc == EnPoh_Attack) {
        this->lightColor.r = CLAMP_MAX((s16)(this->lightColor.r + 5), 255);
        this->lightColor.g = CLAMP_MIN((s16)(this->lightColor.g - 5), 50);
        temp_var = this->lightColor.b - 5;
        this->lightColor.b = CLAMP_MIN(temp_var, 0);
    } else if (this->actionFunc == func_80ADF894) {
        this->lightColor.r = CLAMP_MAX((s16)(this->lightColor.r + 5), 80);
        this->lightColor.g = CLAMP_MAX((s16)(this->lightColor.g + 5), 255);
        temp_var = this->lightColor.b + 5;
        this->lightColor.b = CLAMP_MAX(temp_var, 225);
    } else if (this->actionFunc == func_80ADEECC) {
        if (this->actor.colorFilterTimer & 2) {
            this->lightColor.r = 0;
            this->lightColor.g = 0;
            this->lightColor.b = 0;
        } else {
            this->lightColor.r = 80;
            this->lightColor.g = 255;
            this->lightColor.b = 225;
        }
    } else {
        this->lightColor.r = CLAMP_MAX((s16)(this->lightColor.r + 5), 255);
        this->lightColor.g = CLAMP_MAX((s16)(this->lightColor.g + 5), 255);
        if (this->lightColor.b >= 211) {
            temp_var = this->lightColor.b - 5;
            this->lightColor.b = CLAMP_MIN(temp_var, 210);
        } else {
            temp_var = this->lightColor.b + 5;
            this->lightColor.b = CLAMP_MAX(temp_var, 210);
        }
    }
}

void func_80AE089C(EnPoh* this) {
    f32 rand;

    if ((this->actionFunc == EnPoh_ComposerAppear) &&
        this->skelAnime.curFrame < 12.0f) {
        this->envColor.r = this->envColor.g = this->envColor.b = (s16)(this->skelAnime.curFrame * 16.66f) + 55;
        this->envColor.a = this->skelAnime.curFrame * (100.0f / 6.0f);
    } else {
        rand = Rand_ZeroOne();
        this->envColor.r = (s16)(rand * 30.0f) + 225;
        this->envColor.g = (s16)(rand * 100.0f) + 155;
        this->envColor.b = (s16)(rand * 160.0f) + 95;
        this->envColor.a = 200;
    }
}

void EnPoh_UpdateLiving(Actor* thisx, PlayState* play) {
    EnPoh* this = (EnPoh*)thisx;
    s32 pad;
    Vec3f checkPos;
    s32 bgId;

    if (this->colliderJntSph.base.atFlags & AT_HIT) {
        this->colliderJntSph.base.atFlags &= ~AT_HIT;
        func_80ADE4C8(this);
    }
    func_80AE032C(this, play);
    EnPoh_UpdateVisibility(this);
    this->actionFunc(this, play);
    if (this->actor.update == EnPoh_DropLantern)
        return;
    Actor_MoveXZGravity(&this->actor);
    if (this->actionFunc == EnPoh_Attack && this->unk_198 < 10) {
        this->actor.flags |= ACTOR_FLAG_SFX_FOR_PLAYER_BODY_HIT;
        CollisionCheck_SetAT(play, &play->colChkCtx, &this->colliderJntSph.base);
    }
    Collider_UpdateCylinder(&this->actor, &this->colliderCylinder);
    if ((this->colliderCylinder.base.acFlags & AC_ON) && this->lightColor.a == 255) {
        CollisionCheck_SetAC(play, &play->colChkCtx, &this->colliderCylinder.base);
    }
    CollisionCheck_SetOC(play, &play->colChkCtx, &this->colliderCylinder.base);
    CollisionCheck_SetOC(play, &play->colChkCtx, &this->colliderJntSph.base);
    Actor_SetFocus(&this->actor, 42.0f);
    if (this->actionFunc != func_80ADEECC && this->actionFunc != func_80ADF574) {
        if (this->actionFunc == func_80ADF894) {
            this->actor.shape.rot.y = this->actor.world.rot.y + 0x8000;
        } else {
            this->actor.shape.rot.y = this->actor.world.rot.y;
        }
    }
    checkPos.x = this->actor.world.pos.x;
    checkPos.y = this->actor.world.pos.y + 20.0f;
    checkPos.z = this->actor.world.pos.z;
    this->actor.floorHeight =
        BgCheck_EntityRaycastDown4(&play->colCtx, &this->actor.floorPoly, &bgId, &this->actor, &checkPos);
    func_80AE089C(this);
    this->actor.shape.shadowAlpha = this->lightColor.a;
}

s32 EnPoh_OverrideLimbDraw(PlayState* play, s32 limbIndex, Gfx** dList, Vec3f* pos, Vec3s* rot, void* thisx,
                           Gfx** gfxP) {
    EnPoh* this = (EnPoh*)thisx;

    if ((this->lightColor.a == 0 || limbIndex == this->info->unk_6) ||
        (this->actionFunc == func_80ADF15C && this->unk_198 >= 2)) {
        *dList = NULL;
    } else if (this->actor.params == EN_POH_FLAT && limbIndex == 0xA) {
        // Replace Sharp's head with Flat's
        *dList = gPoeComposerFlatHeadDL;
    }
    return false;
}

void EnPoh_PostLimbDraw(PlayState* play, s32 limbIndex, Gfx** dList, Vec3s* rot, void* thisx, Gfx** gfxP) {
    EnPoh* this = (EnPoh*)thisx;

    Collider_UpdateSpheres(limbIndex, &this->colliderJntSph);
    if (this->actionFunc == func_80ADF15C && this->unk_198 >= 2 && limbIndex == this->info->unk_7) {
        MATRIX_FINALIZE_AND_LOAD((*gfxP)++, play->state.gfxCtx);
        gSPDisplayList((*gfxP)++, this->info->burnDisplayList);
    }
    if (limbIndex == this->info->unk_6) {
        if (this->actionFunc == func_80ADF15C && this->unk_198 >= 19 && 0.0f != this->actor.scale.x) {
            f32 mtxScale = 0.01f / this->actor.scale.x;
            Matrix_Scale(mtxScale, mtxScale, mtxScale, MTXMODE_APPLY);
        }
        Matrix_Get(&this->unk_368);
        if (this->actionFunc == func_80ADF15C && this->unk_198 == 27) {
            this->actor.world.pos.x = this->unk_368.xw;
            this->actor.world.pos.y = this->unk_368.yw;
            this->actor.world.pos.z = this->unk_368.zw;
        }
        composerSetLanternLight(&this->lightInfo, this->colliderJntSph.elements[0].dim.worldSphere.center.x,
                                this->colliderJntSph.elements[0].dim.worldSphere.center.y,
                                this->colliderJntSph.elements[0].dim.worldSphere.center.z, this->envColor.r,
                                this->envColor.g, this->envColor.b, this->envColor.a * (200.0f / 255));
    }
}

void EnPoh_DrawComposer(Actor* thisx, PlayState* play) {
    EnPoh* this = (EnPoh*)thisx;
    Color_RGBA8* sp90;
    Color_RGBA8* phi_t0;

    OPEN_DISPS(play->state.gfxCtx);
    func_80AE067C(this);
    if (this->actor.params == EN_POH_SHARP) {
        sp90 = &D_80AE1B4C;
        phi_t0 = &D_80AE1B54;
    } else {
        sp90 = &D_80AE1B50;
        phi_t0 = &D_80AE1B58;
    }
    if (this->lightColor.a == 255 || this->lightColor.a == 0) {
        Gfx_SetupDL25_Opa(play->state.gfxCtx);
        gSPSegment(POLY_OPA_DISP++, 0x08,
                   Gfx_EnvColor(play->state.gfxCtx, this->lightColor.r, this->lightColor.g, this->lightColor.b,
                                this->lightColor.a));
        gSPSegment(POLY_OPA_DISP++, 0x0A,
                   Gfx_EnvColor(play->state.gfxCtx, sp90->r, sp90->g, sp90->b, this->lightColor.a));
        gSPSegment(POLY_OPA_DISP++, 0x0B,
                   Gfx_EnvColor(play->state.gfxCtx, phi_t0->r, phi_t0->g, phi_t0->b, this->lightColor.a));
        gSPSegment(POLY_OPA_DISP++, 0x0C, &sComposerRenderMode[2]);
        POLY_OPA_DISP =
            SkelAnime_DrawFlex(play, this->skelAnime.skeleton, this->skelAnime.jointTable, this->skelAnime.dListCount,
                               EnPoh_OverrideLimbDraw, EnPoh_PostLimbDraw, &this->actor, POLY_OPA_DISP);
    } else {
        Gfx_SetupDL25_Opa(play->state.gfxCtx);
        Gfx_SetupDL25_Xlu(play->state.gfxCtx);
        gSPSegment(POLY_XLU_DISP++, 0x08,
                   Gfx_EnvColor(play->state.gfxCtx, this->lightColor.r, this->lightColor.g, this->lightColor.b,
                                this->lightColor.a));
        gSPSegment(POLY_XLU_DISP++, 0x0A,
                   Gfx_EnvColor(play->state.gfxCtx, sp90->r, sp90->g, sp90->b, this->lightColor.a));
        gSPSegment(POLY_XLU_DISP++, 0x0B,
                   Gfx_EnvColor(play->state.gfxCtx, phi_t0->r, phi_t0->g, phi_t0->b, this->lightColor.a));
        gSPSegment(POLY_XLU_DISP++, 0x0C, sComposerRenderMode);
        POLY_XLU_DISP =
            SkelAnime_DrawFlex(play, this->skelAnime.skeleton, this->skelAnime.jointTable, this->skelAnime.dListCount,
                               EnPoh_OverrideLimbDraw, EnPoh_PostLimbDraw, &this->actor, POLY_XLU_DISP);
    }
    Matrix_Put(&this->unk_368);
    CLOSE_DISPS();
    EnPoh_DrawLantern(thisx, play);
}

static void EnPoh_DrawLantern(Actor* actor, PlayState* play)
{
    EnPoh* this = (EnPoh*)actor;
    Color_RGBA8* sp90 = actor->params == EN_POH_SHARP ? &D_80AE1B4C : &D_80AE1B50;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL25_Opa(play->state.gfxCtx);
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetEnvColor(POLY_OPA_DISP++, this->envColor.r, this->envColor.g, this->envColor.b, 255);
    MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
    gSPDisplayList(POLY_OPA_DISP++, this->info->lanternDisplayList);
    gSPDisplayList(POLY_OPA_DISP++, gPoeComposerLanternBottomDL);
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetEnvColor(POLY_OPA_DISP++, sp90->r, sp90->g, sp90->b, 255);
    gSPDisplayList(POLY_OPA_DISP++, gPoeComposerLanternTopDL);
    CLOSE_DISPS();
}


static void EnPoh_DrawSoul(Actor* actor, PlayState* play)
{
    EnPoh* this = (EnPoh*)actor;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL25_Xlu(play->state.gfxCtx);
    gSPSegment(POLY_XLU_DISP++, 8, Gfx_TwoTexScroll(play->state.gfxCtx, 0, 0, 0, 32, 64,
               1, 0, (this->visibilityTimer * this->info->unk_8) & 511, 32, 128));
    gDPSetPrimColor(POLY_XLU_DISP++, 0x80, 0x80, 255, 255, 170, this->lightColor.a);
    gDPSetEnvColor(POLY_XLU_DISP++, 100, 0, 150, 255);
    Matrix_ReplaceRotation(&play->billboardMtxF);
    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
    gSPDisplayList(POLY_XLU_DISP++, this->info->soulDisplayList);
    CLOSE_DISPS();
}
