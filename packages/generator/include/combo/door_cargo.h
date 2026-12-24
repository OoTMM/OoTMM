#ifndef COMBO_DOOR_CARGO_H
#define COMBO_DOOR_CARGO_H

int Door_StickButton(void);

static inline Actor* Door_SpawnPortableRuto(PlayState* play, Player* player)
{
    Vec3f pos = player->actor.world.pos;
    return Actor_Spawn(&play->actorCtx, play, ACTOR_DOOR_CARGO, pos.x, pos.y, pos.z,
                       0, player->actor.shape.rot.y, 0, 0);
}
#endif
