#ifndef COMBO_ENEMY_BOSS_SPAWN_H
#define COMBO_ENEMY_BOSS_SPAWN_H

#include <combo.h>
#include <combo/effect.h>
#include <combo/rand.h>
#include <combo/sfx_source.h>

void FOREIGN_ENEMY_API_SFX_ACTOR(Actor*, u16);
void FOREIGN_ENEMY_API_SFX_WORLD(PlayState*, Vec3f*, s32, u16);
#if defined(GAME_OOT)
# define BossMmSfx FOREIGN_ENEMY_API_SFX_ACTOR
# define BossMmWorldSfx FOREIGN_ENEMY_API_SFX_WORLD
# define BossOotWorldSfx SfxSource_PlaySfxAtFixedWorldPos
# define BossOotSfx Actor_PlaySfx
# define BOSS_BOOMERANG DMG_BOOMERANG
# define BOSS_EXPLOSIVE DMG_EXPLOSIVE
#else
# define BossMmSfx Actor_PlaySfx
# define BossMmWorldSfx SfxSource_PlaySfxAtFixedWorldPos
# define BossOotWorldSfx FOREIGN_ENEMY_API_SFX_WORLD
# define BossOotSfx FOREIGN_ENEMY_API_SFX_ACTOR
# define BOSS_BOOMERANG DMG_ZORA_BOOMERANG
# define BOSS_EXPLOSIVE DMG_EXPLOSIVES
#endif

enum {
    MM_SFX_REMAINS_FLY = 0x2975, MM_SFX_BUG_HIT = 0x3807, MM_SFX_OCTO_SPIT = 0x3896,
    MM_SFX_FREEZE = 0x389e, MM_SFX_OCTO_SUCK = 0x38be, MM_SFX_OCTO_RISE = 0x38c3,
    MM_SFX_WATER = 0x38c5, MM_SFX_REMAINS_BREAK = 0x393d, MM_SFX_BUG_WALK = 0x399d,
    MM_SFX_REMAINS_BEAM = 0x3a0b, MM_SFX_REMAINS_HIT = 0x3a0c, MM_SFX_REMAINS_DEAD = 0x3a0d,
    MM_SFX_EXTINCT = 0x3a1f, OOT_SFX_OCTO_BUBBLE = 0x38c5, OOT_SFX_OCTO_STUN = 0x3904,
    OOT_SFX_OCTO_SPLASH = 0x3905, OOT_SFX_OCTO_VOICE = 0x3906, OOT_SFX_OCTO_LAND_WATER = 0x39ed,
};

#define BOSS_SPAWN_FLAGS (ACTOR_FLAG_HOSTILE | ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_UPDATE_CULLING_DISABLED)

static inline void bossSpawnBody(Actor* actor, PlayState* play, ColliderCylinder* body, s16 radius, s16 height)
{
    static ColliderCylinderInit init = {
        { COL_MATERIAL_HIT3, AT_ON | AT_TYPE_ENEMY, AC_ON | AC_TYPE_PLAYER, OC1_ON | OC1_TYPE_ALL, OC2_TYPE_1, COLSHAPE_CYLINDER },
        { ELEM_MATERIAL_UNK0, { 0xffcfffff, 0, 4 }, { 0xffcfffff, 0, 0 },
          ATELEM_ON | ATELEM_SFX_NORMAL, ACELEM_ON, OCELEM_ON },
        { 0, 0, 0, { 0, 0, 0 } },
    };
    Collider_InitCylinder(play, body);
    Collider_SetCylinder(play, body, actor, &init);
    body->dim.radius = radius;
    body->dim.height = height;
}

static inline u32 bossSpawnHit(ColliderCylinder* body)
{
    if (!(body->base.acFlags & AC_HIT))
        return 0;
    body->base.acFlags &= ~AC_HIT;
    return body->elem.acHitElem ? body->elem.acHitElem->atDmgInfo.dmgFlags : 0;
}

static inline void bossSpawnCollide(Actor* actor, PlayState* play, ColliderCylinder* body, int attack)
{
    Collider_UpdateCylinder(actor, body);
    CollisionCheck_SetAC(play, &play->colChkCtx, &body->base);
    CollisionCheck_SetOC(play, &play->colChkCtx, &body->base);
    if (attack)
        CollisionCheck_SetAT(play, &play->colChkCtx, &body->base);
}

static inline void bossSpawnDrop(Actor* actor, PlayState* play, s16 table)
{
    Item_DropCollectibleRandom(play, actor, &actor->world.pos, table);
    Actor_Kill(actor);
}

static inline int bossSpawnHasFooting(PlayState* play, Actor* actor, s16 yaw, f32 ahead)
{
    Vec3f probe = actor->world.pos;
    probe.x += ahead * Math_SinS(yaw);
    probe.y += 30.f;
    probe.z += ahead * Math_CosS(yaw);
    CollisionPoly* poly = NULL;
    s32 bgId;
    f32 floor = BgCheck_EntityRaycastDown4(&play->colCtx, &poly, &bgId, actor, &probe);
    return poly && fabsf(floor - actor->world.pos.y) < 40.f;
}

#endif
