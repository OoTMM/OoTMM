#ifndef COMBO_DOOR_CARGO_H
#define COMBO_DOOR_CARGO_H

#if defined(GAME_OOT)
# include <combo/oot/actors/Bg_Bdan_Switch.h>
#endif

int Door_StickButton(void);

static inline void Ruto_UpdateBgCheckInfo(PlayState* play, Actor* actor, float height, float radius, float ceiling, u32 flags)
{
    Actor_UpdateBgCheckInfo(play, actor, height, radius, ceiling, flags);
#if defined(GAME_OOT)
    if (actor->parent || !(actor->bgCheckFlags & BGCHECKFLAG_GROUND) || actor->floorBgId == BGCHECK_SCENE)
        return;

    DynaPolyActor* floor = DynaPoly_GetActor(&play->colCtx, actor->floorBgId);
    if (!floor)
        return;

    if ((floor->actor.id == ACTOR_OBJ_SWITCH && (floor->actor.params & 7) == 0) ||
        (floor->actor.id == ACTOR_BG_BDAN_SWITCH && (floor->actor.params & 0xff) == YELLOW))
        floor->interactFlags |= DYNA_INTERACT_PLAYER_ON_TOP;
#endif
}

static inline Actor* Door_SpawnPortableRuto(PlayState* play, Player* player)
{
    Vec3f pos = player->actor.world.pos;
    return Actor_Spawn(&play->actorCtx, play, ACTOR_DOOR_CARGO, pos.x, pos.y, pos.z,
                       0, player->actor.shape.rot.y, 0, 0);
}
#endif
