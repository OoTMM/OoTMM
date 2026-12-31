#include <combo/enemy_boss_spawn.h>
#include <combo/matrix.h>
#include <combo/enemy_flight.h>

enum { SWAMP_OCTO, JABU_OCTO };
enum { OCTO_SUCTION_LIMIT = 20, OCTO_HOLD_FRAMES = 12 };
enum { SUBMERGED, RISING, SURFACED, SUCK, HOLD, CHASE, TURN, STUN, SPIN, FATAL_HIT, BOMB_HOP, FROZEN, DEATH_SPIN, DEATH_ANIM, DEFLATE };

#define OCTO_RISE ((AnimationHeader*)0x06000444)
#define OCTO_DEATH ((AnimationHeader*)0x06000a74)
#define OCTO_STUN ((AnimationHeader*)0x06000d1c)
#define OCTO_IDLE ((AnimationHeader*)0x060014b8)
#define OCTO_WALK ((AnimationHeader*)0x06001ca4)

typedef struct
{
    Actor actor;
    SkelAnime skel;
    Vec3s joints[20], morph[20];
    ColliderCylinder body, weak;
    Vec3f damagePoints[13];
    f32 surface, lightAlpha;
    s16 timer, heading, detourTimer, cooldown, grabYaw;
    u8 state, nutStun, haveDamagePoints;
} BigOcto;

#if defined(GAME_OOT)
void FOREIGN_ENEMY_API_DAMAGE_EFFECTS(PlayState*, Actor*, Vec3f*, s16, f32, f32, f32, u8);
void FOREIGN_ENEMY_API_ICE_SHATTER(PlayState*, Actor*, Vec3f*, s32, s32, f32, f32);
#define OCTO_ICE_ARROW DMG_ARROW_ICE
#define OCTO_LIGHT_ARROW DMG_ARROW_LIGHT
#define Octo_DrawDamageEffects FOREIGN_ENEMY_API_DAMAGE_EFFECTS
#define Octo_ShatterIce FOREIGN_ENEMY_API_ICE_SHATTER
#define Octo_SpawnDust func_8002829C
#else
#define OCTO_ICE_ARROW DMG_ICE_ARROW
#define OCTO_LIGHT_ARROW DMG_LIGHT_ARROW
#define Octo_DrawDamageEffects Actor_DrawDamageEffects
#define Octo_ShatterIce Actor_SpawnIceEffects
#define Octo_SpawnDust func_800B0DE0
#endif

static DamageTable sGroundDamage = {{
#if defined(GAME_OOT)
    0x10,2,0,0x20,0x10,0,0,0, 1,2,4,0,0,0,0,0,
    0,0,0,0,0,0,1,4,2,2,8,4,0,0,0,0,
#else
    0x10,2,0,0x20,0x10,0,0,0, 0,1,0,0,0,0,1,2,
    0,0,0,0,0,0,0,1,2,0,1,0,0,0,0,0,
#endif
}};
static DamageTable sWaterDamage = {{
    0,0,0,0,1,1,0,1, 0,0,0,1,1,1,0,0,
    0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
}};

static int Swamp_FindWater(BigOcto* octo, PlayState* play)
{
    Actor* actor = &octo->actor;
    WaterBox* box;
    if (!WaterBox_GetSurface1_2(play, &play->colCtx, actor->world.pos.x, actor->world.pos.z, &octo->surface, &box))
        return 0;
    Vec3f probe = actor->world.pos;
    probe.y = octo->surface + 2.f;
    s32 bgId;
    actor->floorHeight = BgCheck_EntityRaycastDown4(&play->colCtx, &actor->floorPoly, &bgId, actor, &probe);
    if (actor->floorPoly)
        actor->floorBgId = bgId;
    return 1;
}

static f32 Swamp_DepthY(BigOcto* octo, f32 depth)
{
    f32 y = octo->surface - depth;
    return octo->actor.floorPoly ? MAX(y, octo->actor.floorHeight) : y;
}

static void Octo_StartLoop(BigOcto* octo, AnimationHeader* anim, f32 speed, f32 morphFrames)
{
    Animation_Change(&octo->skel, anim, speed, 0.f, 0.f, ANIMMODE_LOOP_INTERP, morphFrames);
}

static void Octo_Init(Actor* actor, PlayState* play)
{
    BigOcto* octo = (BigOcto*)actor;
    int ground = actor->params == JABU_OCTO;
    SkelAnime_InitFlex(play, &octo->skel, (void*)0x06006bc0, NULL,
                       octo->joints, octo->morph, ARRAY_COUNT(octo->joints));
    Octo_StartLoop(octo, ground ? OCTO_WALK : OCTO_IDLE, ground ? 1.f : .5f, 0.f);
    bossSpawnBody(actor, play, &octo->body, ground ? 35 : 70, ground ? 60 : 125);
    bossSpawnBody(actor, play, &octo->weak, 28, 55);
    Actor_SetScale(actor, ground ? .023f : .033f);
    actor->colChkInfo.health = ground ? 4 : 1;
    actor->colChkInfo.mass = MASS_IMMOVABLE;
    actor->colChkInfo.damageTable = ground ? &sGroundDamage : &sWaterDamage;
    octo->body.elem.acDmgInfo.dmgFlags = ground ? DMG_DEKU_NUT | BOSS_BOOMERANG | BOSS_EXPLOSIVE : 0x38b0;
    octo->weak.elem.acDmgInfo.dmgFlags &= ~(DMG_DEKU_NUT | BOSS_BOOMERANG | BOSS_EXPLOSIVE);
    if (ground)
    {
        actor->gravity = -1.5f;
        octo->body.elem.atDmgInfo.dmgFlags = DMG_UNBLOCKABLE;
        octo->body.elem.atDmgInfo.damage = 8;
        octo->body.elem.atElemFlags = ATELEM_ON | ATELEM_SFX_HARD;
        octo->state = CHASE;
        ActorShape_Init(&actor->shape, 0.f, ActorShadow_DrawCircle, 45.f);
        BossOotSfx(actor, OOT_SFX_OCTO_VOICE);
    }
    else
    {
        if (!Swamp_FindWater(octo, play))
        {
            g.roomEnemyLackSoul = 1;
            Actor_Kill(actor);
            return;
        }
        octo->state = SUBMERGED;
        actor->world.pos.y = actor->prevPos.y = Swamp_DepthY(octo, 99.f);
    }
}

void FOREIGN_ENEMY_API_KNOCKBACK_LARGE(PlayState*, Actor*, f32, s16, f32, u32);
void FOREIGN_ENEMY_API_KNOCKBACK_LARGE_NO_DAMAGE(PlayState*, Actor*, f32, s16, f32);

static void Octo_Release(BigOcto* octo, PlayState* play, int spit)
{
    Actor* actor = &octo->actor;
    Player* player = GET_PLAYER(play);
    if (!player || player->actor.parent != actor)
        return;
    player->actor.parent = NULL;
    player->av2.actionVar2 = 101;
    player->actor.velocity.y = 0.f;
    if (!spit)
        return;
    Vec3f from = player->actor.world.pos;
    Vec3f to = from;
    f32 rise = CLAMP(octo->surface + 2.f - from.y, 0.f, 10.f);
    to.x += 20.f * Math_SinS(octo->grabYaw);
    to.z += 20.f * Math_CosS(octo->grabYaw);
    from.y += MAX(12.f, player->cylinder.dim.height * .5f);
    to.y = from.y + rise;
    if (enemyFlightClear(play, &from, &to))
    {
        player->actor.world.pos.x = to.x;
        player->actor.world.pos.y += rise;
        player->actor.world.pos.z = to.z;
    }
    player->stateFlags1 &= ~PLAYER_ACTOR_STATE_WATER;
    FOREIGN_ENEMY_API_KNOCKBACK_LARGE(play, actor, 22.f, octo->grabYaw, 12.f, 4);
}

static void Octo_Splash(BigOcto* octo, PlayState* play)
{
    Vec3f pos = octo->actor.world.pos;
    pos.y = octo->surface;
    for (int i = 0; i < 8; ++i)
    {
        pos.x = octo->actor.world.pos.x + 70.f * Math_SinS(i * 0x2000);
        pos.z = octo->actor.world.pos.z + 70.f * Math_CosS(i * 0x2000);
        EffectSsGSplash_Spawn(play, &pos, NULL, NULL, 0, 1000 + Rand_ZeroOne() * 200.f);
    }
}

static void Octo_StartDeath(BigOcto* octo, PlayState* play)
{
    Actor* actor = &octo->actor;
    Octo_Release(octo, play, 0);
    actor->flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
    actor->speed = 0.f;
    Animation_MorphToPlayOnce(&octo->skel, OCTO_DEATH, -5.f);
    Actor_PlaySfx(actor, NA_SE_EN_DAIOCTA_DEAD2);
    octo->state = actor->params == JABU_OCTO ? DEATH_SPIN : DEATH_ANIM;
    octo->timer = 38;
}

void EffectSsDtBubble_SpawnCustomColor(PlayState*, Vec3f*, Vec3f*, Vec3f*, Color_RGBA8*, Color_RGBA8*, s16, s16, s16);

static void Octo_Die(BigOcto* octo, PlayState* play)
{
    Actor* actor = &octo->actor;
    int swamp = actor->params == SWAMP_OCTO;
    if (octo->state == DEATH_SPIN)
    {
        if (--octo->timer >= 10)
            actor->shape.rot.y += 0x2000;
        if (!octo->timer)
            octo->state = DEATH_ANIM;
        return;
    }
    if (octo->state == DEATH_ANIM)
    {
        if (swamp)
            Math_StepToF(&actor->world.pos.y, Swamp_DepthY(octo, 16.5f), 15.f);
        if (SkelAnime_Update(&octo->skel))
        {
            octo->state = DEFLATE;
            octo->timer = 10;
        }
        return;
    }
    if (swamp)
    {
        actor->world.pos.y -= .2f;
        if (actor->floorPoly)
            actor->world.pos.y = MAX(actor->world.pos.y, actor->floorHeight);
    }
    if (octo->timer)
    {
        if (--octo->timer == 6)
        {
            Vec3f pos = actor->world.pos;
            Color_RGBA8 prim = {255,255,255,255}, env = {100,255,255,255};
            pos.y += actor->scale.y * (150.f / .033f);
            Octo_SpawnDust(play, &pos, &gZeroVec3f, &gZeroVec3f, &prim, &env, 1200, 20);
            Actor_PlaySfx(actor, NA_SE_EN_OCTAROCK_DEAD2);
        }
        return;
    }
    if (Math_StepToF(&actor->scale.y, .001f, .001f))
    {
        if (swamp)
        {
            Octo_Splash(octo, play);
            BossMmWorldSfx(play, &actor->world.pos, 50, MM_SFX_WATER);
            Color_RGBA8 prim = {255,255,255,255}, env = {150,150,150,0};
            Vec3f accel = {0,-.5f,0};
            for (int i = 0; i < 20; ++i)
            {
                Vec3f vel = {(Rand_ZeroOne() - .5f) * 10.f, 5.5f + Rand_ZeroOne() * 5.5f, (Rand_ZeroOne() - .5f) * 10.f};
                Vec3f pos = {actor->world.pos.x + 2.f * vel.x, actor->world.pos.y, actor->world.pos.z + 2.f * vel.z};
                EffectSsDtBubble_SpawnCustomColor(play, &pos, &vel, &accel, &prim, &env, 150 + Rand_ZeroOne() * 50.f, 25, 0);
            }
        }
        else
            BossOotWorldSfx(play, &actor->world.pos, 50, OOT_SFX_OCTO_BUBBLE);
        bossSpawnDrop(actor, play, swamp ? 0 : 0xb0);
    }
}

static void Swamp_EndGrab(BigOcto* octo, PlayState* play)
{
    Actor* actor = &octo->actor;
    if (GET_PLAYER(play)->actor.parent == actor)
    {
        Octo_Release(octo, play, 1);
        BossMmSfx(actor, MM_SFX_OCTO_SPIT);
    }
    octo->skel.playSpeed = 1.f;
    octo->cooldown = 24;
    octo->state = SURFACED;
}

static void Swamp_Update(BigOcto* octo, PlayState* play)
{
    Actor* actor = &octo->actor;
    Player* player = GET_PLAYER(play);
    if (!Swamp_FindWater(octo, play))
    {
        Octo_Release(octo, play, 0);
        g.roomEnemyLackSoul = 1;
        Actor_Kill(actor);
        return;
    }
    if (actor->floorPoly)
        actor->world.pos.y = MAX(actor->world.pos.y, actor->floorHeight);
    const f32 surface = octo->surface;
    const f32 playerY = player->actor.world.pos.y - surface;
    if (octo->state == FROZEN)
    {
        Actor_PlaySfx(actor, NA_SE_EV_ICE_FREEZE - SFX_FLAG);
        if (!--octo->timer)
        {
            if (octo->haveDamagePoints)
                Octo_ShatterIce(play, actor, octo->damagePoints, ARRAY_COUNT(octo->damagePoints), 2, .5f, .35f);
            Octo_StartDeath(octo, play);
        }
        return;
    }
    u32 hit = bossSpawnHit(&octo->body);
    if (hit)
    {
        Enemy_StartFinishingBlow(play, actor);
        Octo_Release(octo, play, 1);
        if (hit & OCTO_ICE_ARROW)
        {
            actor->flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
            octo->state = FROZEN;
            octo->timer = 3;
            return;
        }
        if (hit & OCTO_LIGHT_ARROW)
            octo->lightAlpha = 4.f;
        Actor_SetColorFilter(actor, 0x4000, 255, 0, Animation_GetLastFrame(OCTO_DEATH));
        Octo_StartDeath(octo, play);
        return;
    }
    if (play->gameplayFrames % 7 == 0)
    {
        Vec3f pos = actor->world.pos;
        pos.y = surface;
        EffectSsGRipple_Spawn(play, &pos, 1000, 1400, 0);
    }
    int animDone = SkelAnime_Update(&octo->skel);
    if (octo->cooldown > 1 || (octo->cooldown && actor->xzDistToPlayer >= 160.f))
        --octo->cooldown;
    if (octo->state == SUBMERGED)
    {
        Math_StepToF(&actor->world.pos.y, Swamp_DepthY(octo, 99.f), 2.5f);
        Math_ApproachS(&actor->shape.rot.y, actor->yawTowardsPlayer, 5, 0x1000);
        if (actor->xzDistToPlayer < 300.f && playerY < 100.f)
        {
            Animation_MorphToPlayOnce(&octo->skel, OCTO_RISE, 0.f);
            Octo_Splash(octo, play);
            BossMmSfx(actor, MM_SFX_OCTO_RISE);
            octo->state = RISING;
        }
    }
    else if (octo->state == RISING)
    {
        Math_StepToF(&actor->world.pos.y, Swamp_DepthY(octo, 16.5f), 15.f);
        if (animDone)
        {
            Octo_StartLoop(octo, OCTO_IDLE, 1.f, -5.f);
            octo->state = SURFACED;
        }
    }
    else if (octo->state == SURFACED)
    {
        Math_StepToF(&actor->world.pos.y, Swamp_DepthY(octo, 16.5f), 2.5f);
        Math_ApproachS(&actor->shape.rot.y, actor->yawTowardsPlayer, 5, 0x1000);
        if (actor->xzDistToPlayer > 400.f || playerY > 200.f)
        {
            Actor_PlaySfx(actor, NA_SE_EN_DAIOCTA_SINK);
            octo->skel.playSpeed = .5f;
            octo->state = SUBMERGED;
        }
        else if (!octo->cooldown && actor->xzDistToPlayer < 150.f && fabsf(playerY) < 65.f && !player->actor.parent)
        {
            Vec3f from = actor->world.pos, to = player->actor.world.pos, hit;
            CollisionPoly* poly;
            s32 bgId;
            from.y = surface + 20.f;
            to.y += 20.f;
            if (!BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &poly, 1, 1, 1, 0, &bgId) && play->grabPlayer(play, player))
            {
                player->actor.parent = actor;
                octo->grabYaw = Math_Vec3f_Yaw(&actor->world.pos, &player->actor.world.pos);
                actor->shape.rot.y = octo->grabYaw;
                Animation_Change(&octo->skel, OCTO_IDLE, 0.f, 12.f, 0.f, ANIMMODE_LOOP_INTERP, -3.f);
                octo->timer = 0;
                octo->state = SUCK;
                BossMmSfx(actor, MM_SFX_OCTO_SUCK);
            }
        }
    }
    else if (player->actor.parent != actor)
        Swamp_EndGrab(octo, play);
    else
    {
        f32 holdY = Swamp_DepthY(octo, 49.5f);
        Math_StepToF(&actor->world.pos.y, holdY, 10.f);
        Vec3f mouth = { actor->world.pos.x + 66.f * Math_SinS(octo->grabYaw), holdY + 42.9f,
                        actor->world.pos.z + 66.f * Math_CosS(octo->grabYaw) };
        player->av2.actionVar2 = 0;
        player->actor.velocity.y = 0.f;
        if (octo->state == SUCK)
        {
            ++octo->timer;
            Vec3f next = player->actor.world.pos;
            f32 remaining = Math_Vec3f_StepTo(&next, &mouth, sqrtf(MIN(octo->timer, 9)) * 5.f);
            Vec3f from = player->actor.world.pos, to = next;
            f32 clearance = MAX(12.f, player->cylinder.dim.height * .5f);
            from.y += clearance;
            to.y += clearance;
            if (!enemyFlightClear(play, &from, &to))
                Swamp_EndGrab(octo, play);
            else
            {
                player->actor.world.pos = next;
                if (remaining < .1f)
                {
                    octo->state = HOLD;
                    octo->timer = OCTO_HOLD_FRAMES;
                }
                else if (octo->timer >= OCTO_SUCTION_LIMIT)
                    Swamp_EndGrab(octo, play);
            }
        }
        else
        {
            player->actor.world.pos = mouth;
            if (!--octo->timer)
                Swamp_EndGrab(octo, play);
        }
    }
    Collider_UpdateCylinder(actor, &octo->body);
    CollisionCheck_SetAC(play, &play->colChkCtx, &octo->body.base);
    if (octo->state != SUCK && octo->state != HOLD)
        CollisionCheck_SetOC(play, &play->colChkCtx, &octo->body.base);
    Actor_SetFocus(actor, 82.5f);
}

static int Jabu_ClearPath(BigOcto* octo, PlayState* play, s16 yaw)
{
    Actor* actor = &octo->actor;
    Vec3f from = actor->world.pos, to, hit;
    CollisionPoly* poly;
    s32 bgId;
    from.y += 24.f;
    to = from;
    to.x += 42.f * Math_SinS(yaw);
    to.z += 42.f * Math_CosS(yaw);
    return !BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &poly, 1, 0, 0, 0, &bgId) &&
           bossSpawnHasFooting(play, actor, yaw, 42.f);
}

static void Jabu_BeginTurn(BigOcto* octo, s16 heading, s16 pause)
{
    octo->actor.speed = 0.f;
    octo->state = TURN;
    octo->timer = pause;
    octo->heading = heading;
    octo->detourTimer = 16;
    Animation_MorphToLoop(&octo->skel, OCTO_IDLE, -5.f);
}

static void Jabu_Detour(BigOcto* octo, PlayState* play)
{
    Actor* actor = &octo->actor;
    s16 yaw = actor->world.rot.y;
    static const s16 turns[] = { 0x4000, -0x4000, 0x6000, -0x6000, -0x8000 };
    s16 sign = (s16)(actor->yawTowardsPlayer - yaw) < 0 ? -1 : 1;
    s16 heading = yaw + 0x8000;
    for (int i = 0; i < ARRAY_COUNT(turns); ++i)
    {
        s16 candidate = yaw + turns[i] * sign;
        if (Jabu_ClearPath(octo, play, candidate))
        {
            heading = candidate;
            break;
        }
    }
    Jabu_BeginTurn(octo, heading, 0);
}

static void Jabu_OnContact(BigOcto* octo, PlayState* play)
{
    Collider* body = &octo->body.base;
    if (!(body->atFlags & AT_HIT))
        return;
    body->atFlags &= ~(AT_HIT | AT_BOUNCED);
    if (body->at != &GET_PLAYER(play)->actor)
        return;

    Actor* actor = &octo->actor;
    s16 yaw = actor->yawTowardsPlayer;
    s16 side = yaw - actor->world.rot.y;
    if (octo->state == CHASE && ABS(side) < 0x2000)
        yaw = actor->world.rot.y + (side < 0 ? -0x2000 : 0x2000);
    FOREIGN_ENEMY_API_KNOCKBACK_LARGE_NO_DAMAGE(play, actor, 10.f, yaw, 5.f);
    if (octo->state == CHASE)
        Jabu_BeginTurn(octo, actor->world.rot.y + 0x8000, 40);
}

static void Jabu_Chase(BigOcto* octo, PlayState* play)
{
    Actor* actor = &octo->actor;
    if (octo->state == TURN)
    {
        if (octo->timer)
        {
            if (--octo->timer == 20)
                BossOotSfx(actor, OOT_SFX_OCTO_VOICE);
            return;
        }
        if (Math_ScaledStepToS(&actor->shape.rot.y, octo->heading, 0x800))
        {
            actor->world.rot.y = octo->heading;
            octo->state = CHASE;
            Octo_StartLoop(octo, OCTO_WALK, 1.f, -4.f);
        }
        return;
    }
    if (!(actor->bgCheckFlags & BGCHECKFLAG_GROUND))
        return;
    if (octo->detourTimer)
        --octo->detourTimer;
    else
        Math_ScaledStepToS(&actor->world.rot.y, actor->yawTowardsPlayer, 0x900);
    actor->shape.rot.y = actor->world.rot.y;
    if (!Jabu_ClearPath(octo, play, actor->world.rot.y))
    {
        Jabu_Detour(octo, play);
        return;
    }
    Math_StepToF(&actor->speed, 3.4f, .3f);
    octo->skel.playSpeed = MAX(.5f, actor->speed * (1.3f / 3.4f));
    if (Animation_OnFrame(&octo->skel, 0.f))
        BossOotSfx(actor, OOT_SFX_OCTO_BUBBLE);
}

static void Jabu_StartSpin(BigOcto* octo)
{
    octo->state = SPIN;
    octo->timer = octo->nutStun ? 4 : (Rand_ZeroOne() < .5f ? 24 : 28);
    Animation_MorphToLoop(&octo->skel, OCTO_IDLE, -4.f);
    BossOotSfx(&octo->actor, OOT_SFX_OCTO_VOICE);
}

static void Jabu_Damage(BigOcto* octo, PlayState* play, u32 shellHit, u32 rearHit)
{
    Actor* actor = &octo->actor;
    if (octo->state != STUN && (shellHit & (BOSS_BOOMERANG | DMG_DEKU_NUT)))
    {
        octo->nutStun = (shellHit & DMG_DEKU_NUT) != 0;
        octo->timer = octo->nutStun ? 20 : 80;
        octo->state = STUN;
        Animation_MorphToPlayOnce(&octo->skel, OCTO_STUN, -5.f);
        Actor_SetColorFilter(actor, 0, 255, 0, octo->timer);
        BossOotSfx(actor, OOT_SFX_OCTO_STUN);
    }
    else if (shellHit & BOSS_EXPLOSIVE)
    {
        octo->state = BOMB_HOP;
        octo->timer = 16;
        actor->velocity.y = 7.f;
        actor->colorFilterTimer = 0;
        Animation_MorphToPlayOnce(&octo->skel, OCTO_RISE, -3.f);
    }
    else if (rearHit && actor->colChkInfo.damage && ABS((s16)(actor->shape.rot.y - actor->yawTowardsPlayer)) >= 0x4000)
    {
        actor->velocity.y = 8.f;
        if (Actor_ApplyDamage(actor))
        {
            Actor_PlaySfx(actor, NA_SE_EN_DAIOCTA_DAMAGE);
            Jabu_StartSpin(octo);
        }
        else
        {
            octo->state = FATAL_HIT;
            octo->timer = 24;
            Animation_MorphToPlayOnce(&octo->skel, OCTO_RISE, -5.f);
            Actor_PlaySfx(actor, NA_SE_EN_DAIOCTA_DEAD);
            Enemy_StartFinishingBlow(play, actor);
        }
        Actor_SetColorFilter(actor, 0x4000, 255, 0, MIN(octo->timer, 24));
    }
}

static void Jabu_Update(BigOcto* octo, PlayState* play)
{
    Actor* actor = &octo->actor;
    Jabu_OnContact(octo, play);
    u32 body = bossSpawnHit(&octo->body), rear = bossSpawnHit(&octo->weak);
    if (octo->state == CHASE || octo->state == TURN || octo->state == STUN)
    {
        Jabu_Damage(octo, play, body, rear);
        if (octo->state == CHASE || octo->state == TURN)
            Jabu_Chase(octo, play);
    }
    if (octo->state != CHASE && octo->state != TURN)
    {
        actor->speed = 0.f;
        if (octo->state == SPIN)
            actor->shape.rot.y += 0x2000;
        if (!--octo->timer)
        {
            if (octo->state == STUN)
                Jabu_StartSpin(octo);
            else if (octo->state == FATAL_HIT)
            {
                Octo_StartDeath(octo, play);
                return;
            }
            else
            {
                Octo_StartLoop(octo, OCTO_WALK, 1.f, -4.f);
                actor->world.rot.y = actor->shape.rot.y;
                octo->state = CHASE;
                octo->nutStun = 0;
                octo->detourTimer = 0;
            }
        }
    }
    SkelAnime_Update(&octo->skel);
    Actor_MoveWithGravity(actor);
    Actor_UpdateBgCheckInfo(play, actor, 32.f, 32.f, 45.f, UPDBGCHECKINFO_FLAG_WALL | UPDBGCHECKINFO_FLAG_FLOOR | UPDBGCHECKINFO_FLAG_CEILING);
    int landed = (actor->bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH) &&
                 (octo->state == SPIN || octo->state == FATAL_HIT || octo->state == BOMB_HOP);
    if (landed)
        Actor_PlaySfx(actor, NA_SE_EN_GOLON_LAND_BIG);
    if ((actor->bgCheckFlags & BGCHECKFLAG_WATER) && (landed || (octo->state == CHASE && actor->speed > 0.f)))
    {
        Vec3f pos = actor->world.pos;
        pos.y += actor->depthInWater;
        if (landed || !(play->gameplayFrames & 3))
        {
            EffectSsGSplash_Spawn(play, &pos, NULL, NULL, 1, landed ? 2000 : 800);
            EffectSsGRipple_Spawn(play, &pos, 100, 500, 0);
        }
        BossOotSfx(actor, landed ? OOT_SFX_OCTO_LAND_WATER : OOT_SFX_OCTO_SPLASH - SFX_FLAG);
    }
    Collider_UpdateCylinder(actor, &octo->body);
    CollisionCheck_SetOC(play, &play->colChkCtx, &octo->body.base);
    if ((octo->state == CHASE && actor->speed > 0.f) || octo->state == SPIN)
    {
        actor->flags |= ACTOR_FLAG_SFX_FOR_PLAYER_BODY_HIT;
        CollisionCheck_SetAT(play, &play->colChkCtx, &octo->body.base);
    }
    if (octo->state == CHASE || octo->state == TURN || octo->state == STUN)
    {
        CollisionCheck_SetAC(play, &play->colChkCtx, &octo->body.base);
#if defined(GAME_MM)
        if (GET_PLAYER(play)->transformation == MM_PLAYER_FORM_GORON)
            octo->weak.elem.acDmgInfo.dmgFlags |= DMG_NORMAL_ROLL;
        else
            octo->weak.elem.acDmgInfo.dmgFlags &= ~DMG_NORMAL_ROLL;
#endif
        Collider_UpdateCylinder(actor, &octo->weak);
        octo->weak.dim.pos.x -= 32.f * Math_SinS(actor->shape.rot.y);
        octo->weak.dim.pos.z -= 32.f * Math_CosS(actor->shape.rot.y);
        CollisionCheck_SetAC(play, &play->colChkCtx, &octo->weak.base);
    }
    Actor_SetFocus(actor, 48.f);
}

static void Octo_Update(Actor* actor, PlayState* play)
{
    BigOcto* octo = (BigOcto*)actor;
    if (octo->lightAlpha > 0.f)
        Math_StepToF(&octo->lightAlpha, 0.f, .05f);
    if (octo->state >= DEATH_SPIN)
        Octo_Die(octo, play);
    else if (actor->params == JABU_OCTO)
        Jabu_Update(octo, play);
    else
        Swamp_Update(octo, play);
}

static s32 Octo_Limb(PlayState* play, s32 limb, Gfx** dl, Vec3f* pos, Vec3s* rot, Actor* actor)
{
    BigOcto* octo = (BigOcto*)actor;
    if (limb == 17)
    {
        if (octo->state == DEFLATE)
        {
            int t = octo->timer;
            f32 wide = 1.f, longAxis = 1.f;
            if (t < 5)
                longAxis += t * .05f;
            else if (t < 8)
            {
                wide += (t - 5) / 12.f;
                longAxis += .25f - (t - 5) / 12.f;
            }
            else
                wide += .25f - (t - 8) * .125f;
            if (actor->params == SWAMP_OCTO)
                Matrix_Scale(wide, wide, longAxis, MTXMODE_APPLY);
            else
                Matrix_Scale(longAxis, wide, wide, MTXMODE_APPLY);
        }
        else if (octo->state == SUCK || octo->state == HOLD)
        {
            f32 pulse = .5f * Math_SinS(octo->timer * 0x2aab);
            f32 amount = octo->state == SUCK ? MIN(octo->timer, 9) / 9.f : 1.f;
            Matrix_Scale(1.f + amount * .2f * (.5f + pulse), 1.f + amount * .2f * (.5f - pulse),
                         1.f - amount * .3f, MTXMODE_APPLY);
        }
    }
    if (limb == 15 || limb == 10)
    {
        int value = 255;
        if (limb == 15 && (octo->state == STUN || octo->state == FATAL_HIT ||
                           (octo->state == SPIN && actor->colorFilterTimer)))
            value = 130 + 125.f * Math_SinS(octo->timer * (octo->timer < 20 ? 0x2aaa : 0x1555));
        else if (limb == 10 && octo->state >= DEATH_SPIN)
        {
            if (actor->params == SWAMP_OCTO && octo->state == DEATH_ANIM)
                value = 255.f * (1.f - octo->skel.curFrame / Animation_GetLastFrame(OCTO_DEATH));
            else
                value = octo->state == DEATH_SPIN ? octo->timer * 255 / 38 : 0;
        }
        if (limb == 10 && (octo->state == SUCK || octo->state == HOLD))
            rot->x -= octo->state == SUCK ? MIN(octo->timer, 9) * 0x1800 / 9 : 0x1800;
        OPEN_DISPS(play->state.gfxCtx);
        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetEnvColor(POLY_OPA_DISP++, value, value, value, value);
        CLOSE_DISPS();
    }
    return 0;
}

static void Octo_PostLimb(PlayState* play, s32 limb, Gfx** dl, Vec3s* rot, Actor* actor)
{
    static const s8 pointForLimb[20] = { -1,-1,-1,0,-1,1,-1,2,-1,3,8,4,-1,5,-1,-1,-1,-1,6,7 };
    static Vec3f headOffsets[] = {
        {0,2000,1000}, {0,2000,-2000}, {1700,700,-600}, {-1700,700,-600}, {0,500,-2500},
    };
    BigOcto* octo = (BigOcto*)actor;
    int index = pointForLimb[limb];
    if (index < 0)
        return;
    if (index == 8)
    {
        for (int i = 0; i < ARRAY_COUNT(headOffsets); ++i)
            Matrix_MultVec3f(&headOffsets[i], &octo->damagePoints[index + i]);
    }
    else
    {
        Vec3f offset = {index < 6 ? 800.f : 0.f, 0.f, 0.f};
        Matrix_MultVec3f(&offset, &octo->damagePoints[index]);
    }
}

static void Octo_Draw(Actor* actor, PlayState* play)
{
    static Gfx opaque[] = { gsSPEndDisplayList() };
    BigOcto* octo = (BigOcto*)actor;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL25_Opa(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 0x0c, opaque);
    gDPSetEnvColor(POLY_OPA_DISP++, 255, 255, 255, 255);
    SkelAnime_DrawFlexOpa(play, octo->skel.skeleton, octo->joints, octo->skel.dListCount, Octo_Limb,
                          actor->params == SWAMP_OCTO ? Octo_PostLimb : NULL, actor);
    if (actor->params == SWAMP_OCTO)
    {
        octo->haveDamagePoints = 1;
        if (octo->state == FROZEN || octo->lightAlpha > 0.f)
        {
            int frozen = octo->state == FROZEN;
            Octo_DrawDamageEffects(play, actor, octo->damagePoints, ARRAY_COUNT(octo->damagePoints),
                                   1.2f, 1.2f + octo->timer * (frozen ? .18f : 0.f),
                                   frozen ? 1.f : octo->lightAlpha, frozen ? 10 : 20);
        }
    }
    CLOSE_DISPS();
}

static void Octo_Destroy(Actor* actor, PlayState* play)
{
    Octo_Release((BigOcto*)actor, play, 0);
    Collider_DestroyCylinder(play, &((BigOcto*)actor)->weak);
    Collider_DestroyCylinder(play, &((BigOcto*)actor)->body);
}

static ActorProfile sProfile = {
    ACTOR_ENEMY_BIG_OCTO, ACTORCAT_ENEMY, BOSS_SPAWN_FLAGS, OBJECT_BIGOKUTA, sizeof(BigOcto),
    Octo_Init, Octo_Destroy, Octo_Update, Octo_Draw,
};
OVL_INFO_ACTOR(ACTOR_ENEMY_BIG_OCTO, sProfile);
