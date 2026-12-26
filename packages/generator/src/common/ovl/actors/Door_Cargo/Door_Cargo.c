#include <combo.h>
#include <combo/actor.h>
#include <combo/player.h>
#include <combo/door_cargo.h>
#include <combo/effect.h>
#include <combo/rand.h>

enum { HELD, RELEASED, SEATED, IMMERSION, BOBBING, SINKING };

static ColliderCylinderInit sRutoCollider = {
    { COL_MATERIAL_HIT0, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_ON | OC1_TYPE_PLAYER, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEM_MATERIAL_UNK0, { 0x101, 0, 0 }, { 0, 0, 0 }, ATELEM_ON | ATELEM_SFX_NORMAL, ACELEM_NONE, OCELEM_ON },
    { 20, 30, 0, { 0, 0, 0 } },
};

typedef struct
{
    Actor actor;
    SkelAnime anime;
    Vec3s joints[17];
    Vec3s morph[17];
    void* poseObject;
    ColliderCylinder collider;
    u8 state;
    u8 collide;
    u8 blink;
    u8 idle;
    u8 squirm;
    u8 headTimer;
    s16 headYaw;
    s16 headTarget;
    s16 bobPhase;
    f32 bobDepth;
    f32 bobCenter;
} DoorCargo;

static void Cargo_Init(Actor* actor, PlayState* play)
{
    actor->gravity = -1.5f;
    actor->minVelocityY = -20.f;
    Actor_SetScale(actor, 0.01f);
    DoorCargo* ruto = (DoorCargo*)actor;
    ActorShape_Init(&actor->shape, 0.f, ActorShadow_DrawCircle, 30.f);
    Collider_InitCylinder(play, &ruto->collider);
    Collider_SetCylinder(play, &ruto->collider, actor, &sRutoCollider);
}

static void Cargo_Destroy(Actor* actor, PlayState* play)
{
    Collider_DestroyCylinder(play, &((DoorCargo*)actor)->collider);
}

static void Ruto_Carried(DoorCargo* ruto, PlayState* play)
{
    Actor* actor = &ruto->actor;
    if (ruto->state != HELD)
    {
        Actor_PlaySfx(&GET_PLAYER(play)->actor, NA_SE_PL_PULL_UP_RUTO);
        Actor_PlaySfx(actor, NA_SE_VO_RT_LIFT);
        ruto->state = HELD;
        ruto->collide = 0;
    }
    actor->room = -1;
    actor->bgCheckFlags = 0;

    s32 bgId = BGCHECK_SCENE;
    actor->floorHeight = BgCheck_EntityRaycastDown4(&play->colCtx, &actor->floorPoly, &bgId, actor, &actor->world.pos);
    actor->floorBgId = bgId;

    if (!(GET_PLAYER(play)->stateFlags2 & (1 << 28)))
    {
        ruto->idle = 0;
        ruto->squirm = 0;
    }
    else if (++ruto->idle > (ruto->squirm ? 50 : 30))
    {
        ruto->idle = 0;
        ruto->squirm = !ruto->squirm && Rand_S16Offset(0, 3) == 0;
        if (ruto->squirm)
            Actor_PlaySfx(actor, NA_SE_VO_RT_UNBALLANCE);
    }
    if (!ruto->headTimer)
    {
        ruto->headTimer = Rand_S16Offset(10, 25);
        int side = ruto->headTimer % 5;
        ruto->headTarget = side == 0 ? -0x2aaa : side == 1 ? 0x2aaa : 0;
    }
    --ruto->headTimer;
}

static void Ruto_Bounce(Actor* actor, PlayState* play)
{
    if ((actor->bgCheckFlags & BGCHECKFLAG_GROUND) && actor->velocity.y <= 0.f)
    {
        DynaPolyActor* floor = DynaPoly_GetActor(&play->colCtx, actor->floorBgId);
        if (floor && floor->actor.id != ACTOR_EN_BOX)
        {
            actor->speed = 0.f;
            actor->velocity.y = 0.f;
        }
        else if (floor)
        {
            actor->speed = actor->speed ? actor->speed * 1.1f : 1.f;
            actor->velocity.y *= -1.f;
        }
        else
        {
            actor->speed *= 0.8f;
            actor->velocity.y *= -0.6f;
            if (actor->velocity.y <= 0.78f)
                actor->velocity.y = 0.f;
        }
        Actor_PlaySfx(actor, NA_SE_EV_LAND_DIRT);
    }
    if ((actor->bgCheckFlags & BGCHECKFLAG_CEILING) && actor->velocity.y > 0.f)
    {
        actor->speed *= 0.8f;
        actor->velocity.y *= -0.6f;
        Actor_PlaySfx(actor, NA_SE_EV_LAND_DIRT);
    }
    if ((actor->bgCheckFlags & BGCHECKFLAG_WALL) && actor->speed > 0.f)
    {
        s16 yaw = 2 * actor->wallYaw - actor->world.rot.y + 0x8000;
        s16 angle = yaw - actor->wallYaw;
        if (angle >= -0x4000 && angle <= 0x4000)
        {
            actor->world.rot.y = yaw;
            actor->speed *= 0.6f;
            Actor_PlaySfx(actor, NA_SE_EV_LAND_DIRT);
            Actor_PlaySfx(actor, NA_SE_VO_RT_CRASH);
        }
    }
    actor->speed = actor->speed >= 3.f ? actor->speed * 0.98f : 0.f;
}

static void Ruto_Water(DoorCargo* ruto, PlayState* play)
{
    Actor* actor = &ruto->actor;
    if (ruto->state == RELEASED)
    {
        Vec3f pos = actor->world.pos;
        pos.y += actor->depthInWater;
        EffectSsGSplash_Spawn(play, &pos, NULL, NULL, 1, 0);
        EffectSsGRipple_Spawn(play, &pos, 100, 500, 0);
        Actor_PlaySfx(actor, NA_SE_EV_DIVE_INTO_WATER);
        ruto->state = IMMERSION;
    }
    if (ruto->state == IMMERSION)
    {
        actor->gravity = 0.f;
        actor->velocity.y *= 0.2f;
        actor->speed *= 0.5f;
        if (fabsf(actor->velocity.y) < 0.1f && actor->speed < 0.1f)
        {
            actor->velocity.y = actor->speed = 0.f;
            ruto->bobPhase = 0;
            ruto->bobDepth = (actor->depthInWater - 10.f) * 0.5f;
            ruto->bobCenter = actor->world.pos.y + ruto->bobDepth;
            ruto->state = BOBBING;
        }
    }
    else if (ruto->state == BOBBING)
    {
        actor->world.pos.y = ruto->bobCenter - Math_CosS(ruto->bobPhase) * ruto->bobDepth;
        ruto->bobPhase += 1000;
        ruto->bobDepth *= 0.95f;
        if (ruto->bobDepth <= 1.f)
        {
            actor->gravity = -0.1f;
            actor->minVelocityY = -0.7f;
            ruto->state = SINKING;
        }
    }
}

static void Ruto_Update(DoorCargo* ruto, PlayState* play)
{
    Actor* actor = &ruto->actor;
    if (!ruto->blink)
        ruto->blink = Rand_S16Offset(60, 60);
    --ruto->blink;
    Math_SmoothStepToS(&ruto->headYaw, actor->parent ? ruto->headTarget : 0, 3, 0x900, 100);
    if (actor->parent)
    {
        Ruto_Carried(ruto, play);
        return;
    }
    if (ruto->state == HELD)
    {
        actor->room = play->roomCtx.curRoom.num;
        ruto->idle = ruto->squirm = 0;
        if (actor->speed != 0.f)
            Actor_PlaySfx(actor, NA_SE_VO_RT_THROW);
    }
    if (ruto->state == HELD || (ruto->state >= IMMERSION && actor->depthInWater <= 0.f))
    {
        actor->gravity = -1.3f;
        actor->minVelocityY = -6.8f;
        ruto->state = RELEASED;
    }
    if (ruto->state != SEATED)
        Actor_MoveWithGravity(actor);
    f32 velocity = actor->velocity.y;
    actor->velocity.y = -4.f;
    Ruto_UpdateBgCheckInfo(play, actor, 19.f, 25.f, 30.f, 7);
    actor->velocity.y = velocity;
    Collider_UpdateCylinder(actor, &ruto->collider);
    if (ruto->state == RELEASED)
    {
        CollisionCheck_SetAT(play, &play->colChkCtx, &ruto->collider.base);
        Ruto_Bounce(actor, play);
    }
    if ((actor->bgCheckFlags & BGCHECKFLAG_GROUND) &&
        (ruto->state >= IMMERSION || (!actor->speed && !actor->velocity.y)))
    {
        ruto->state = SEATED;
        actor->speed = actor->velocity.y = 0.f;
        if (actor->xzDistToPlayer > 32.f)
            ruto->collide = 1;
        if (ruto->collide)
            CollisionCheck_SetOC(play, &play->colChkCtx, &ruto->collider.base);
        Actor_OfferGetItem(actor, play, GI_NONE, 36.f, 30.f);
    }
    else if (actor->depthInWater > 0.f)
        Ruto_Water(ruto, play);
    else if (ruto->state == SEATED)
        ruto->state = RELEASED;
}

static void Cargo_Update(Actor* actor, PlayState* play)
{
    Ruto_Update((DoorCargo*)actor, play);
}

static void Cargo_Draw(Actor* actor, PlayState* play)
{
    DoorCargo* cargo = (DoorCargo*)actor;
    int id = 0xa3;
#if defined(GAME_MM)
    id ^= MASK_FOREIGN_OBJECT;
#endif
    void* object = comboGetObject(id);
    if (!object)
        return;
    u32 saved = gSegments[6];
    gSegments[6] = (u32)object & 0x1fffffff;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL25_Opa(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 6, object);
    static const u32 eyes[] = { 0xe3b8, 0xf238, 0xf638 };
    AnimationHeader* animation = cargo->squirm ? (AnimationHeader*)0x06004350 : (AnimationHeader*)0x06006b9c;
    if (cargo->poseObject != object)
    {
        SkelAnime_InitFlex(play, &cargo->anime, (FlexSkeletonHeader*)0x06012700,
            animation, cargo->joints, cargo->morph, 17);
        cargo->poseObject = object;
    }
    else if (cargo->anime.animation != animation)
        Animation_MorphToLoop(&cargo->anime, animation, -8.f);
    SkelAnime_Update(&cargo->anime);
    cargo->joints[15].x += cargo->headYaw;
    gSPSegment(POLY_OPA_DISP++, 8, (u8*)object + eyes[cargo->blink < 3 ? cargo->blink : 0]);
    gSPSegment(POLY_OPA_DISP++, 9, (u8*)object + 0xe838);
    gSPSegment(POLY_OPA_DISP++, 12, kDListEmpty);
    SkelAnime_DrawFlexOpa(play, cargo->anime.skeleton, cargo->joints, cargo->anime.dListCount, NULL, NULL, actor);
    cargo->joints[15].x -= cargo->headYaw;
    CLOSE_DISPS();
    gSegments[6] = saved;
}

ActorProfile Door_Cargo_Profile = {
    ACTOR_DOOR_CARGO, ACTORCAT_PROP,
    ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_CAN_PRESS_SWITCHES,
    OBJECT_GAMEPLAY_KEEP, sizeof(DoorCargo),
    Cargo_Init, Cargo_Destroy, Cargo_Update, Cargo_Draw,
};

OVL_INFO_ACTOR(ACTOR_DOOR_CARGO, Door_Cargo_Profile);
