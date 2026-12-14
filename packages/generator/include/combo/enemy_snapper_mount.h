#ifndef COMBO_ENEMY_SNAPPER_MOUNT_H
#define COMBO_ENEMY_SNAPPER_MOUNT_H

#include <combo.h>

#if defined(GAME_MM)
#define ACTOR_ENEMY_SNAPPER_MOUNT 0x052
#else
#define ACTOR_ENEMY_SNAPPER_MOUNT 0x1aa
#endif

enum
{
    SNAPPER_MOUNT_EMERGE,
    SNAPPER_MOUNT_READY,
    SNAPPER_MOUNT_REAR,
    SNAPPER_MOUNT_RETREAT,
    SNAPPER_MOUNT_EXTEND,
    SNAPPER_MOUNT_SPINUP,
    SNAPPER_MOUNT_CHARGE,
    SNAPPER_MOUNT_RETRACT,
    SNAPPER_MOUNT_RECOVER,
    SNAPPER_MOUNT_FLIPPING,
    SNAPPER_MOUNT_OVERTURNED,
    SNAPPER_MOUNT_DEFEAT,
};

typedef struct
{
    Vec3f pos, velocity;
    Vec3s rotation;
    f32 scale;
} SnapperMountDebris;

typedef struct
{
    Actor actor;
    void* model;
    SkelAnime normalSkel, shellSkel;
    Vec3s normalJoints[13], normalMorph[13], shellJoints[4], shellMorph[4];
    ColliderCylinder body;
    u8 mode;
    u8 previousMode;
    u8 carrying;
    u8 walkToRider;
    u8 chargeFrames;
    u8 wallImpact;
    u8 spinTimer;
    f32 spikes;
    f32 shellScale;
    f32 limbStretch;
    f32 bodyHeight;
    f32 riderLift;
    f32 sfxVolume;
    s16 spin;
    u8 debrisTimer;
    SnapperMountDebris debris[20];
} EnemySnapperMount;

static inline int enemySnapperHasLanding(PlayState* play, Actor* actor, Vec3f* probe)
{
    CollisionContext* ctx = &play->colCtx;
    CollisionPoly* floor = NULL;
    s32 bgId;
#if defined(GAME_MM)
    f32 height = BgCheck_EntityRaycastFloor5_2(play, ctx, &floor, &bgId, actor, probe);
#else
    f32 height = BgCheck_EntityRaycastDown4(ctx, &floor, &bgId, actor, probe);
#endif
    if (!floor || height <= BGCHECK_Y_MIN || height > actor->world.pos.y + 24.f)
        return 0;
    u32 property = SurfaceType_GetFloorProperty(ctx, floor, bgId);
    return property != 5 && property != 12 && property != 13 && !SurfaceType_GetSceneExitIndex(ctx, floor, bgId) &&
           SurfaceType_GetFloorType(ctx, floor, bgId) != FLOOR_TYPE_9;
}

static inline void enemySnapperUpdateBgCheck(PlayState* play, Actor* actor, f32 wallHeight, f32 wallRadius,
                                            f32 ceilingHeight, u32 extraFlags)
{
    const u32 walls = UPDBGCHECKINFO_FLAG_WALL | UPDBGCHECKINFO_FLAG_CEILING;
    const u32 floor = UPDBGCHECKINFO_FLAG_FLOOR | extraFlags;
    if (actor->bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        Actor_UpdateBgCheckInfo(play, actor, wallHeight, wallRadius, ceilingHeight, walls | floor);
    }
    else
    {
        Actor_UpdateBgCheckInfo(play, actor, wallHeight, wallRadius, ceilingHeight, walls);
        f32 previousY = actor->prevPos.y;
        Vec3f from = actor->world.pos;
        Vec3f to = { from.x, previousY + 50.f, from.z };
        Vec3f hit;
        CollisionPoly* poly;
        s32 bgId;
        if (to.y > from.y &&
            BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &poly, 0, 0, 1, 0, &bgId))
            actor->prevPos.y = hit.y - 1.f - 50.f;
        Actor_UpdateBgCheckInfo(play, actor, wallHeight, wallRadius, ceilingHeight, floor);
        actor->prevPos.y = previousY;
    }
    if ((actor->bgCheckFlags & BGCHECKFLAG_CEILING) && actor->velocity.y > 0.f)
        actor->velocity.y = 0.f;
}

#endif
