#include <combo/enemy_boss_spawn.h>
#include <combo/enemy_placement.h>
#include <combo/custom.h>
#include <combo/matrix.h>

#define REMAINS_SIZE 0.7f

enum { REMAINS_ORB = 4 };
enum { FLY, DAMAGED, STUNNED, DYING, ORB_FLY, ORB_BURST };

typedef struct
{
    Actor actor;
    ColliderCylinder body;
    Vec3f goal;
    f32 speedTarget, recoil;
    s16 recoilYaw, turnRate, moveTimer, fireTimer, spin;
    u8 state, color;
} BossRemains;

static DamageTable sDamage = {{
#if defined(GAME_MM)
    0,1,0,2,1,1,0,0x10, 1,1,1,2,2,2,1,1,
    1,1,0,0,0,0,1,1, 1,2,0,0,0,0,0,2,
#else
    0,1,1,2,1,1,2,0x10, 1,2,4,2,2,2,1,1,
    1,2,2,2,0,0,1,4,2,2,8,4,0,0,2,0,
#endif
}};

static const Color_RGBA8 sColors[] = {
    {255,255,100,128}, {255,100,100,128}, {100,255,100,128}, {100,100,255,128},
};

static void Remains_Init(Actor* actor, PlayState* play)
{
    BossRemains* mask = (BossRemains*)actor;
    const s16 radius = 50 * REMAINS_SIZE;
    bossSpawnBody(actor, play, &mask->body, radius, 2 * radius);
    mask->body.dim.yShift = -radius;
    if (actor->params == REMAINS_ORB)
    {
        Actor_ChangeCategory(play, &play->actorCtx, actor, ACTORCAT_PROP);
        actor->flags &= ~(ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_HOSTILE);
        mask->body.dim.radius = 15;
        mask->body.dim.height = 30;
        mask->body.dim.yShift = -15;
        mask->body.elem.atDmgInfo.damage = 16;
        mask->body.elem.atDmgInfo.effect = 4;
        mask->state = ORB_FLY;
        mask->color = Rand_Next() >> 30;
        mask->spin = Rand_Next() >> 16;
        mask->moveTimer = 60;
        Vec3f to = GET_PLAYER(play)->actor.world.pos;
        to.y += 20.f;
        f32 dx = to.x - actor->world.pos.x, dy = to.y - actor->world.pos.y, dz = to.z - actor->world.pos.z;
        f32 length = sqrtf(dx * dx + dy * dy + dz * dz);
        if (length > 0.f)
            actor->velocity = (Vec3f){ dx * 30.f / length, dy * 30.f / length, dz * 30.f / length };
        Actor_SetScale(actor, 3.5f);
        return;
    }
    Actor_SetScale(actor, .03f * REMAINS_SIZE);
    ActorShape_Init(&actor->shape, 0.f, ActorShadow_DrawCircle, 40.f);
    actor->gravity = -.75f;
    actor->colChkInfo.damageTable = &sDamage;
    actor->colChkInfo.health = 5;
    mask->fireTimer = 100 + Rand_ZeroOne() * 100.f;
    BossMmSfx(actor, MM_SFX_REMAINS_BREAK);
}

static void Orb_Update(BossRemains* orb, PlayState* play)
{
    Actor* actor = &orb->actor;
    if (!--orb->moveTimer)
    {
        Actor_Kill(actor);
        return;
    }
    if (orb->state == ORB_BURST)
        return;
    BossMmSfx(actor, MM_SFX_REMAINS_BEAM - SFX_FLAG);
    orb->spin += 0x1200;
    Vec3f next = { actor->world.pos.x + actor->velocity.x, actor->world.pos.y + actor->velocity.y,
                   actor->world.pos.z + actor->velocity.z };
    Vec3f hit;
    CollisionPoly* poly;
    s32 bgId;
    if (BgCheck_EntityLineTest1(&play->colCtx, &actor->world.pos, &next, &hit, &poly, 1, 1, 1, 0, &bgId))
        actor->world.pos = hit;
    else if (!(orb->body.base.atFlags & AT_HIT))
    {
        actor->world.pos = next;
        Collider_UpdateCylinder(actor, &orb->body);
        CollisionCheck_SetAT(play, &play->colChkCtx, &orb->body.base);
        return;
    }
    orb->state = ORB_BURST;
    orb->moveTimer = 26;
}

static void Remains_Hit(BossRemains* mask, PlayState* play)
{
    Actor* actor = &mask->actor;
    if (actor->colChkInfo.damageEffect == 1)
    {
        mask->state = STUNNED;
        mask->moveTimer = 50;
        actor->speed = 0.f;
        Actor_SetColorFilter(actor, 0, 120, 0, 15);
        return;
    }
    mask->recoil = -20.f;
    mask->recoilYaw = actor->yawTowardsPlayer;
    mask->moveTimer = 15;
    actor->speed = 0.f;
    actor->velocity.y = 0.f;
    Actor_SetColorFilter(actor, 0x4000, 255, 0, 15);
    if (Actor_ApplyDamage(actor))
    {
        mask->state = DAMAGED;
        BossMmSfx(actor, MM_SFX_REMAINS_HIT);
    }
    else
    {
        mask->state = DYING;
        actor->flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
        Enemy_StartFinishingBlow(play, actor);
        BossMmSfx(actor, MM_SFX_REMAINS_DEAD);
    }
}

void EffectSsKFire_Spawn(PlayState*, Vec3f*, Vec3f*, Vec3f*, s16, u8);

static void Remains_Die(BossRemains* mask, PlayState* play)
{
    Actor* actor = &mask->actor;
    Math_ApproachS(&actor->shape.rot.x, -0x4000, 1, 0x500);
    Actor_MoveWithGravity(actor);
    Actor_UpdateBgCheckInfo(play, actor, 24.f * REMAINS_SIZE, 25.f * REMAINS_SIZE, 30.f * REMAINS_SIZE,
                            UPDBGCHECKINFO_FLAG_WALL | UPDBGCHECKINFO_FLAG_FLOOR);
    if (!(actor->bgCheckFlags & BGCHECKFLAG_GROUND))
    {
        actor->shape.rot.z += 0x200;
        if (actor->world.pos.y < actor->home.pos.y - 1000.f)
            Actor_Kill(actor);
        return;
    }
    Vec3f pos = actor->world.pos, velocity = {0}, accel = {0.f,.03f,0.f};
    pos.x += (Rand_ZeroOne() - .5f) * (70.f * REMAINS_SIZE);
    pos.z += (Rand_ZeroOne() - .5f) * (70.f * REMAINS_SIZE);
    pos.y += Rand_ZeroOne() * (10.f * REMAINS_SIZE);
    EffectSsKFire_Spawn(play, &pos, &velocity, &accel, 30 + Rand_ZeroOne() * 30.f, 0);
    BossMmSfx(actor, MM_SFX_EXTINCT - SFX_FLAG);
    if (Math_StepToF(&actor->scale.z, 0.f, .001f * REMAINS_SIZE))
        bossSpawnDrop(actor, play, 0);
}

static void Remains_Fly(BossRemains* mask, PlayState* play)
{
    Actor* actor = &mask->actor;
    BossMmSfx(actor, MM_SFX_REMAINS_FLY - SFX_FLAG);
    if (!mask->moveTimer || (actor->bgCheckFlags & BGCHECKFLAG_WALL))
    {
        mask->moveTimer = 20 + Rand_ZeroOne() * 50.f;
        mask->goal = actor->home.pos;
        mask->goal.x += (Rand_ZeroOne() - .5f) * 300.f;
        mask->goal.z += (Rand_ZeroOne() - .5f) * 300.f;
        mask->goal.y += 25.f + Rand_ZeroOne() * 75.f;
        mask->speedTarget = Rand_ZeroOne() < .35f ? 1.f : 5.f + Rand_ZeroOne() * 5.f;
        mask->turnRate = 100;
        if (actor->bgCheckFlags & BGCHECKFLAG_WALL)
            actor->world.rot.y = actor->wallYaw;
    }
    --mask->moveTimer;
    Math_ApproachS(&actor->world.rot.y, Math_Vec3f_Yaw(&actor->world.pos, &mask->goal), 10, mask->turnRate);
    s16 pitch = -Math_Vec3f_Pitch(&actor->world.pos, &mask->goal);
    Math_ApproachS(&actor->world.rot.x, pitch + (s16)(4000.f * Math_SinS(play->gameplayFrames * 5000)), 5, mask->turnRate);
    Math_ApproachS(&mask->turnRate, 2000, 1, 100);
    Math_StepToF(&actor->speed, mask->speedTarget, 1.f);
    Math_ApproachS(&actor->shape.rot.y, mask->speedTarget < 8.f ? actor->yawTowardsPlayer : actor->world.rot.y, 10, 0x1000);
    f32 forward = actor->speed * Math_CosS(actor->world.rot.x);
    actor->world.pos.x += forward * Math_SinS(actor->world.rot.y);
    actor->world.pos.z += forward * Math_CosS(actor->world.rot.y);
    actor->world.pos.y += actor->speed * Math_SinS(actor->world.rot.x);
    Actor_UpdateBgCheckInfo(play, actor, 22.f * REMAINS_SIZE, 25.f * REMAINS_SIZE, 30.f * REMAINS_SIZE,
                            UPDBGCHECKINFO_FLAG_WALL | UPDBGCHECKINFO_FLAG_CEILING | UPDBGCHECKINFO_FLAG_FLOOR);
    if (!mask->fireTimer && comboEnemyCanEngage(actor->xzDistToPlayer < 650.f))
    {
        mask->fireTimer = 100 + Rand_ZeroOne() * 200.f;
        if (ABS((s16)(actor->shape.rot.y - actor->yawTowardsPlayer)) < 0x3000 &&
            ABS((s16)(GET_PLAYER(play)->actor.shape.rot.y + 0x8000 - actor->yawTowardsPlayer)) < 0x3000)
            Actor_Spawn(&play->actorCtx, play, ACTOR_ENEMY_BOSS_REMAINS, actor->world.pos.x, actor->world.pos.y,
                        actor->world.pos.z, 0, 0, 0, REMAINS_ORB);
    }
}

static void Remains_Update(Actor* actor, PlayState* play)
{
    BossRemains* mask = (BossRemains*)actor;
    if (actor->params == REMAINS_ORB)
    {
        Orb_Update(mask, play);
        return;
    }
    if (mask->fireTimer)
        --mask->fireTimer;
    if (bossSpawnHit(&mask->body) && !actor->colorFilterTimer && mask->state != DYING)
        Remains_Hit(mask, play);
    actor->world.pos.x += mask->recoil * Math_SinS(mask->recoilYaw);
    actor->world.pos.z += mask->recoil * Math_CosS(mask->recoilYaw);
    Math_StepToF(&mask->recoil, 0.f, 1.f);
    if (mask->state == DYING)
    {
        Remains_Die(mask, play);
        return;
    }
    if (mask->state == FLY)
        Remains_Fly(mask, play);
    else
    {
        if (mask->state == DAMAGED)
        {
            Actor_MoveWithGravity(actor);
            Actor_UpdateBgCheckInfo(play, actor, 24.f * REMAINS_SIZE, 25.f * REMAINS_SIZE, 30.f * REMAINS_SIZE,
                                    UPDBGCHECKINFO_FLAG_WALL | UPDBGCHECKINFO_FLAG_FLOOR);
        }
        if (!--mask->moveTimer)
            mask->state = FLY;
    }
    bossSpawnCollide(actor, play, &mask->body, mask->state == FLY);
    Actor_SetFocus(actor, 0.f);
}

static void Remains_Draw(Actor* actor, PlayState* play)
{
    BossRemains* mask = (BossRemains*)actor;
    static Gfx* const models[] = { (Gfx*)CUSTOM_OBJECT_BOSS_REMAINS_0, (Gfx*)CUSTOM_OBJECT_BOSS_REMAINS_1,
                                   (Gfx*)CUSTOM_OBJECT_BOSS_REMAINS_2, (Gfx*)CUSTOM_OBJECT_BOSS_REMAINS_3 };
    if ((u16)actor->params < ARRAY_COUNT(models))
    {
        if (mask->state == DAMAGED)
            Matrix_RotateYS(Math_SinS(mask->moveTimer * 0x4500) * mask->moveTimer * 520.f, MTXMODE_APPLY);
        Gfx_DrawDListOpa(play, models[actor->params]);
        return;
    }
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL25_Xlu(play->state.gfxCtx);
    const Color_RGBA8* color = &sColors[mask->color];
    gDPSetEnvColor(POLY_XLU_DISP++, color->r, color->g, color->b, 128);
    if (mask->state == ORB_FLY)
    {
        Matrix_ReplaceRotation(&play->billboardMtxF);
        Matrix_RotateZS(mask->spin, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
        gDPSetPrimColor(POLY_XLU_DISP++, 0, 0, 255, 255, 255, 255);
        gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_BOSS_REMAINS_4);
        gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_BOSS_REMAINS_5);
    }
    else
    {
        f32 age = 26 - mask->moveTimer;
        gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_BOSS_REMAINS_6);
        gDPSetPrimColor(POLY_XLU_DISP++, 0, 0, 255, 255, 255, mask->moveTimer * 9);
        for (int i = 0; i < 44; ++i)
        {
            f32 scale = .8f + (i % 7) * .06f;
            Matrix_Translate(actor->world.pos.x, actor->world.pos.y, actor->world.pos.z, MTXMODE_NEW);
            Matrix_RotateYS(mask->spin + i * 25033, MTXMODE_APPLY);
            Matrix_RotateXS(i * 17123, MTXMODE_APPLY);
            Matrix_Translate(0, 0, age * (20.f + (i % 13)) / (1.f + age * .08f), MTXMODE_APPLY);
            Matrix_Scale(scale * .5f, scale * .5f, scale * MIN(age, 10.f), MTXMODE_APPLY);
            Matrix_RotateXS(0x4000, MTXMODE_APPLY);
            MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_BOSS_REMAINS_7);
        }
    }
    CLOSE_DISPS();
}

static void Remains_Destroy(Actor* actor, PlayState* play)
{
    Collider_DestroyCylinder(play, &((BossRemains*)actor)->body);
}

static ActorProfile sProfile = {
    ACTOR_ENEMY_BOSS_REMAINS, ACTORCAT_ENEMY, BOSS_SPAWN_FLAGS, CUSTOM_OBJECT_ID_BOSS_REMAINS,
    sizeof(BossRemains), Remains_Init, Remains_Destroy, Remains_Update, Remains_Draw,
};
OVL_INFO_ACTOR(ACTOR_ENEMY_BOSS_REMAINS, sProfile);
