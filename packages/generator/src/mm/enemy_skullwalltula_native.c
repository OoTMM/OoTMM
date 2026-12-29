#include <combo.h>
#include <combo/global.h>
#include <combo/enemy_native.h>
#define NativeWallSpawnEntry ((Actor* (*)(ActorContext*, ActorEntry*, PlayState*))0x800bb2d0)

static void nativeWallReject(Actor* actor)
{
    g.roomEnemyLackSoul = 1;
    if (actor)
    {
        actor->init = NULL;
        Actor_Kill(actor);
    }
}

static ActorProfile* nativeWallProfile(Actor* actor)
{
    if ((u16)actor->params != 0xff00)
        return NULL;
    return comboEnemyNativeProfile(actor, 0x50, 0x20);
}

static int nativeWallAttach(Actor* actor, CollisionPoly* poly)
{
    s32 (*align)(Actor*, CollisionPoly*) = actorAddr(0x50, 0x808d91c4);
    void (*rotate)(Actor*) = actorAddr(0x50, 0x808d93bc);
    if (!poly || !align || !rotate)
        return 0;
    align(actor, poly);
    rotate(actor);
    actor->shape.rot.x = -actor->world.rot.x;
    actor->shape.rot.y = actor->world.rot.y;
    actor->shape.rot.z = actor->world.rot.z;
    actor->world.pos = actor->home.pos;
    actor->world.pos.x += poly->normal.x * (2.f / 32767.f);
    actor->world.pos.y += poly->normal.y * (2.f / 32767.f);
    actor->world.pos.z += poly->normal.z * (2.f / 32767.f);
    actor->home.pos = actor->world.pos;
    actor->prevPos = actor->world.pos;
    actor->floorPoly = poly;
    actor->floorBgId = BGCHECK_SCENE;
    return 1;
}

static void nativeWallInit(Actor* actor, PlayState* play)
{
    ActorProfile* profile = nativeWallProfile(actor);
    ActorFunc init = profile ? profile->init : NULL;
    if (!init || init == nativeWallInit)
    {
        nativeWallReject(actor);
        return;
    }
    CollisionPoly* wall = actor->floorPoly;
    actor->floorPoly = NULL;
    actor->init = init;
    init(actor, play);
    actor->init = NULL;
    if (!actor->update || !nativeWallAttach(actor, wall))
        nativeWallReject(actor);
}

Actor* comboEnemyNativeSkullwalltulaSpawn(ActorContext* ctx, ActorEntry* entry, PlayState* play)
{
    ActorEntry adjusted;
    Actor* actor;
    if (!ctx || !entry || !play || ((u16)entry->id & 0x1fff) != 0x50 ||
        (u16)entry->params != 0xff00)
        return NULL;
    u32 index = ((u16)entry->rot.x >> 7) | (((u16)entry->rot.z >> 7) << 9);
    CollisionHeader* header = play->colCtx.colHeader;
    CollisionPoly* wall = index && header && header->polyList && index <= header->numPolygons ? &header->polyList[index - 1] : NULL;
    adjusted = *entry;
    adjusted.rot.x &= 0x7f;
    adjusted.rot.z &= 0x7f;
    actor = NativeWallSpawnEntry(ctx, &adjusted, play);
    if (!actor)
    {
        nativeWallReject(NULL);
        return NULL;
    }
    if (!wall || wall->normal.y < -6553 || wall->normal.y > 6553)
        return actor;
    if (actor->init)
    {
        actor->floorPoly = wall;
        actor->init = nativeWallInit;
    }
    else if (!actor->update || !nativeWallProfile(actor) || !nativeWallAttach(actor, wall))
        nativeWallReject(actor);
    return actor;
}
EXPORT_SYMBOL(ENEMY_NATIVE_SKULLWALLTULA_V1, comboEnemyNativeSkullwalltulaSpawn);
EXPORT_SYMBOL(ENEMY_NATIVE_SKULLWALLTULA_WALL_V3, comboEnemyNativeSkullwalltulaSpawn);
