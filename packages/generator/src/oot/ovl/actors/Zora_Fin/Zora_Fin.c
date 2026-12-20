#include <combo.h>
#include <combo/player.h>

typedef enum
{
    ZORA_BOOMERANG_LEFT,
    ZORA_BOOMERANG_RIGHT
} ZoraFinType;

struct ZoraFin;

typedef void (*ZoraFinActionFunc)(struct ZoraFin*, PlayState*);

typedef struct ZoraFin
{
    Actor actor;
    ColliderQuad collider;
    Actor* moveTo;
    Actor* grabbed;
    u8 flightTimer;
    u8 spin;
    u8 turnTimer;
    s8 aimTimer;
    s32 effectIndex;
    WeaponInfo weaponInfo;
    ZoraFinActionFunc actionFunc;
} ZoraFin;

#include <combo/custom.h>
#include <combo/common/actors/En_Item00.h>
#include <combo/effect.h>

#define ACTOR_FLAG_HOOKSHOT_ATTACHED (1 << 13)
#define FLAGS (ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_DRAW_CULLING_DISABLED)

void ZoraFin_Init(Actor* thisx, PlayState* play);
void ZoraFin_Destroy(Actor* thisx, PlayState* play);
void ZoraFin_Update(Actor* thisx, PlayState* play);
void ZoraFin_Draw(Actor* thisx, PlayState* play);

void ZoraFin_Fly(ZoraFin* this, PlayState* play);

ActorProfile ZoraFin_Profile = {
      ACTOR_OOT_ZORA_FIN,
      ACTORCAT_ITEMACTION,
      FLAGS,
      OBJECT_GAMEPLAY_KEEP,
      sizeof(ZoraFin),
      ZoraFin_Init,
      ZoraFin_Destroy,
      ZoraFin_Update,
      ZoraFin_Draw,
};

static ColliderQuadInit sQuadInit = {
    {
        COL_MATERIAL_NONE,
        AT_ON | AT_TYPE_PLAYER,
        AC_NONE,
        OC1_NONE,
        OC2_TYPE_PLAYER,
        COLSHAPE_QUAD,
    },
    {
        ELEM_MATERIAL_UNK2,
        { 0x00000010, 0x00, 0x02 },
        { 0xF7CFFFFF, 0x00, 0x00 },
        ATELEM_ON | ATELEM_NEAREST | ATELEM_SFX_NORMAL,
        ACELEM_NONE,
        OCELEM_NONE,
    },
    { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } } },
};

static InitChainEntry sInitChain[] = {
    ICHAIN_S8(attentionRangeType, ATTENTION_RANGE_5, ICHAIN_CONTINUE),
    ICHAIN_VEC3S(shape.rot, 0, ICHAIN_STOP),
};

static void ZoraFin_WaterEffects(ZoraFin* this, PlayState* play)
{
    WaterBox* waterBox;
    f32 sp50 = this->actor.world.pos.y;
    u16 sp4E = this->actor.bgCheckFlags & BGCHECKFLAG_WATER;

    if (WaterBox_GetSurface1(play, &play->colCtx, this->actor.world.pos.x, this->actor.world.pos.z, &sp50,
                                         &waterBox) &&
        (this->actor.world.pos.y < sp50))
    {
        Vec3f sp40;

        this->actor.bgCheckFlags |= BGCHECKFLAG_WATER;
        sp40.x = this->actor.world.pos.x;
        sp40.y = this->actor.world.pos.y - 20.0f;
        sp40.z = this->actor.world.pos.z;
        EffectSsBubble_Spawn(play, &sp40, 20.0f, 10.0f, 20.0f, 0.13f);
    }
    else
    {
        this->actor.bgCheckFlags &= ~BGCHECKFLAG_WATER;
    }

    if ((this->actor.bgCheckFlags & BGCHECKFLAG_WATER_TOUCH) &&
        ((this->actor.bgCheckFlags & BGCHECKFLAG_WATER) != sp4E))
    {
        Vec3f sp34 = this->actor.world.pos;

        Math_Vec3f_Diff(&this->actor.world.pos, &this->actor.prevPos, &sp34);
        if (sp34.y != 0.0f)
        {
            f32 temp_fv0 = sqrtf(SQ(sp34.x) + SQ(sp34.z));

            if (temp_fv0 != 0.0f)
            {
                temp_fv0 = (((sp50 - this->actor.prevPos.y) / sp34.y) * temp_fv0) / temp_fv0;
            }

            sp34.x = this->actor.prevPos.x + (sp34.x * temp_fv0);
            sp34.y = sp50;
            sp34.z = this->actor.prevPos.z + (sp34.z * temp_fv0);
            EffectSsGSplash_Spawn(play, &sp34, NULL, NULL, 0, 300);
        }

        Actor_PlaySfx(&this->actor, NA_SE_EV_DIVE_INTO_WATER_L);

        EffectSsGRipple_Spawn(play, &sp34, 100, 500, 0);
        EffectSsGRipple_Spawn(play, &sp34, 100, 500, 4);
        EffectSsGRipple_Spawn(play, &sp34, 100, 500, 8);
    }

    this->actor.bgCheckFlags |= BGCHECKFLAG_WATER_TOUCH;
}

void ZoraFin_Init(Actor* thisx, PlayState* play)
{
    static u8 D_808A3068[4] = { 255, 255, 100, 255 };
    static u8 D_808A306C[4] = { 255, 255, 100, 64 };
    static u8 D_808A3070[4] = { 255, 255, 100, 0 };
    static u8 D_808A3074[4] = { 255, 255, 100, 0 };
    ZoraFin* this = (ZoraFin*)thisx;
    EffectBlureInit1 sp30;
    s32 i;

    this->actor.room = -1;
    this->moveTo = GET_PLAYER(play)->focusActor;
    this->aimTimer = this->moveTo ? 16 : 0;
    this->flightTimer = this->aimTimer + 36;
    Actor_ProcessInitChain(&this->actor, sInitChain);

    for (i = 0; i < 4; i++)
    {
        sp30.p1StartColor[i] = D_808A3068[i];
        sp30.p2StartColor[i] = D_808A306C[i];
        sp30.p1EndColor[i] = D_808A3070[i];
        sp30.p2EndColor[i] = D_808A3074[i];
    }

    sp30.elemDuration = 8;
    sp30.unkFlag = 0;
    sp30.calcMode = 0;

    Effect_Add(play, &this->effectIndex, EFFECT_BLURE1, 0, 0, &sp30);

    Collider_InitQuad(play, &this->collider);
    Collider_SetQuad(play, &this->collider, &this->actor, &sQuadInit);
    this->actionFunc = ZoraFin_Fly;
}

void ZoraFin_Destroy(Actor* thisx, PlayState* play)
{
    ZoraFin* this = (ZoraFin*)thisx;
    Player* player = GET_PLAYER(play);
    if (player && player->boomerangActor == thisx)
    {
        Actor* otherFin = thisx->child ? thisx->child : thisx->parent;
        player->boomerangActor = otherFin && otherFin->update ? otherFin : NULL;
        if (!player->boomerangActor)
            player->stateFlags1 &= ~PLAYER_STATE1_BOOMERANG_THROWN;
    }
    Effect_Delete(play, this->effectIndex);
    Collider_DestroyQuad(play, &this->collider);
    if (this->actor.child)
        this->actor.child->parent = NULL;
    if (this->actor.parent)
        this->actor.parent->child = NULL;
    if (this->grabbed && this->grabbed->update && this->grabbed->id == ACTOR_EN_SI)
        this->grabbed->flags &= ~ACTOR_FLAG_HOOKSHOT_ATTACHED;
}

static int ZoraFin_CanPassThrough(PlayState* play, Actor* fin, s32 bgId, Vec3f* hitPos)
{
    DynaPolyActor* dyna;

    if (Actor_HitJabuWall(play, fin, fin->wallPoly, bgId, hitPos) ||
        SurfaceType_IsIgnoredByProjectiles(&play->colCtx, fin->wallPoly, bgId))
        return true;

    dyna = bgId != BGCHECK_SCENE ? DynaPoly_GetActor(&play->colCtx, bgId) : NULL;
    return dyna && dyna->actor.id == ACTOR_BG_BDAN_OBJECTS && dyna->actor.params == 0;
}

void ZoraFin_Fly(ZoraFin* this, PlayState* play)
{
    Actor* targetActor;
    Player* player = GET_PLAYER(play);
    s16 sp72;
    s16 sp70;
    s16 sp6E;
    s16 sp6C;

    f32 sp64;
    f32 distXYZ;

    targetActor = this->moveTo;

    if (targetActor != NULL)
    {
        sp72 = Math_Vec3f_Yaw(&this->actor.world.pos, &targetActor->focus.pos);
        sp70 = this->actor.world.rot.y - sp72;
        sp6E = Math_Vec3f_Pitch(&this->actor.world.pos, &targetActor->focus.pos);
        sp6C = this->actor.world.rot.x - sp6E;

        sp64 = (200.0f - Math_Vec3f_DistXYZ(&this->actor.world.pos, &targetActor->focus.pos)) * 0.005f;
        if (sp64 < 0.12f)
        {
            sp64 = 0.12f;
        }

        if ((&player->actor != targetActor) &&
            ((targetActor->update == NULL) || ((this->aimTimer < 0) && (ABS(sp70) > 0x4000))))
        {
            this->moveTo = NULL;
        }
        else
        {
            if (this->turnTimer != 0)
            {
                this->turnTimer--;
                this->actor.world.rot.y += (this->actor.params == ZORA_BOOMERANG_LEFT) ? 0x190 : -0x190;
            }
            else
            {
                if (this->aimTimer > 0)
                {
                    this->aimTimer--;
                }
                else
                {
                    this->aimTimer = -1;
                }

                Math_ScaledStepToS(&this->actor.world.rot.y, sp72,
                                   (this->aimTimer > 0) ? 0x3E8 : (s16)(ABS(sp70) * sp64));
            }

            Math_ScaledStepToS(&this->actor.world.rot.x, sp6E, ABS(sp6C) * sp64);
        }
    }

    this->actor.speed = Math_CosS(this->actor.world.rot.x) * 12.0f;
    this->actor.velocity.y = -Math_SinS(this->actor.world.rot.x) * 12.0f;
    Actor_MoveWithGravity(&this->actor);
    ZoraFin_WaterEffects(this, play);
    Actor_PlaySfx_Flagged(&this->actor, NA_SE_IT_BOOMERANG_FLY - SFX_FLAG);

    if ((this->collider.base.atFlags & AT_HIT) && (((this->collider.base.at->id == ACTOR_EN_ITEM00) &&
                                                    (this->collider.base.at->params != ITEM00_HEART_CONTAINER) &&
                                                    (this->collider.base.at->params != ITEM00_HEART_PIECE)) ||
                                                   (this->collider.base.at->id == ACTOR_EN_SI)))
    {
        this->grabbed = this->collider.base.at;
        if (this->collider.base.at->id == ACTOR_EN_SI)
        {
            this->collider.base.at->flags |= ACTOR_FLAG_HOOKSHOT_ATTACHED;
        }
    }

    if (DECR(this->flightTimer) != 0)
    {
        s32 bgId;
        Vec3f hitPos;

        if (BgCheck_EntityLineTest1(&play->colCtx, &this->actor.prevPos, &this->actor.world.pos, &hitPos,
                                    &this->actor.wallPoly, true, true, true, true, &bgId) &&
            !ZoraFin_CanPassThrough(play, &this->actor, bgId, &hitPos))
        {
            CollisionCheck_SpawnShieldParticlesMetal(play, &hitPos);
            this->actor.world.rot.x = -this->actor.world.rot.x;
            this->actor.world.rot.y += 0x8000;
            this->moveTo = &player->actor;
            this->flightTimer = 0;
        }
    }

    if (this->flightTimer <= 16)
    {
        distXYZ = Math_Vec3f_DistXYZ(&this->actor.world.pos, &player->actor.focus.pos);

        if (&player->actor != this->moveTo)
        {
            if (this->moveTo == 0)
            {
                this->turnTimer = 8;
            }
            this->moveTo = &player->actor;
        }

        if (distXYZ < 40.0f)
        {
            targetActor = this->grabbed;
            if (targetActor != NULL)
            {
                Math_Vec3f_Copy(&targetActor->world.pos, &player->actor.world.pos);
                if (targetActor->id == ACTOR_EN_ITEM00)
                {
                    targetActor->gravity = -0.9f;
                    targetActor->bgCheckFlags &= ~(BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH);
                }
                else
                {
                    targetActor->flags &= ~ACTOR_FLAG_HOOKSHOT_ATTACHED;
                }
            }
            Actor_Kill(&this->actor);
        }
    }

    targetActor = this->grabbed;
    if (targetActor != NULL)
    {
        if (targetActor->update == NULL)
        {
            this->grabbed = NULL;
        }
        else
        {
            Math_Vec3f_Copy(&targetActor->world.pos, &this->actor.world.pos);
        }
    }
}

void ZoraFin_Update(Actor* thisx, PlayState* play)
{
    ZoraFin* this = (ZoraFin*)thisx;
    Player* player = GET_PLAYER(play);
    Actor* actor;

    if (!(player->stateFlags1 & PLAYER_STATE1_29))
    {
        this->actionFunc(this, play);

        if (((actor = this->actor.child) != NULL) || ((actor = this->actor.parent) != NULL))
        {
            this->actor.focus.pos.x = (this->actor.world.pos.x + actor->world.pos.x) * 0.5f;
            this->actor.focus.pos.y = (this->actor.world.pos.y + actor->world.pos.y) * 0.5f;
            this->actor.focus.pos.z = (this->actor.world.pos.z + actor->world.pos.z) * 0.5f;
        }
        else
        {
            Actor_SetFocus(&this->actor, 0.0f);
        }

        if (this->actor.params != ZORA_BOOMERANG_LEFT)
        {
            this->spin--;
        }
        else
        {
            this->spin++;
        }
    }
}

typedef struct
{
      Gfx* unk_00;
      Vec3f unk_04;
      Vec3f unk_10;
} ZoraFinStruct;

ZoraFinStruct D_808A3078[] = {
    { (Gfx*)CUSTOM_OBJECT_FORM_PROJECTILES_0, { -960.0f, 0.0f, 0.0f }, { 960.0f, 0.0f, 0.0f } },
    { (Gfx*)CUSTOM_OBJECT_FORM_PROJECTILES_1, { -960.0f, 0.0f, 0.0f }, { 960.0f, 0.0f, 0.0f } },
};

void ZoraFin_Draw(Actor* thisx, PlayState* play)
{
    ZoraFin* this = (ZoraFin*)thisx;
    ZoraFinStruct* sp58 = &D_808A3078[this->actor.params];
    Vec3f sp4C;
    Vec3f sp40;

    void* object = comboGetObject(CUSTOM_OBJECT_ID_FORM_PROJECTILES);
    if (!object)
        return;
    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 0x06, object);

    Matrix_RotateYS(this->actor.world.rot.y, MTXMODE_APPLY);
    Matrix_RotateZS((this->actor.params != ZORA_BOOMERANG_LEFT) ? 0x1F40 : -0x1F40, MTXMODE_APPLY);
    Matrix_RotateXS(this->actor.world.rot.x, MTXMODE_APPLY);
    Matrix_MultVec3f(&sp58->unk_04, &sp4C);
    Matrix_MultVec3f(&sp58->unk_10, &sp40);

    if (Collider_UpdatePlayerWeapon(play, &this->collider, &this->weaponInfo, &sp4C, &sp40))
    {
        EffectBlure_AddVertex(Effect_GetByIndex(this->effectIndex), &sp4C, &sp40);
    }

    Gfx_SetupDL25_Opa(play->state.gfxCtx);
    Matrix_RotateYS(this->spin * 0x2EE0, MTXMODE_APPLY);

    gSPMatrix(POLY_OPA_DISP++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPDisplayList(POLY_OPA_DISP++, sp58->unk_00);

    CLOSE_DISPS();
}

OVL_INFO_ACTOR(ACTOR_OOT_ZORA_FIN, ZoraFin_Profile);
