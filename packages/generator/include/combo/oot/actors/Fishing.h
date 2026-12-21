#ifndef COMBO_OOT_ACTORS_FISHING_H
#define COMBO_OOT_ACTORS_FISHING_H

#include <combo.h>
#include <combo/player.h>

static inline int Fishing_IsActive(const PlayState* play, const Player* player)
{
    return play->sceneId == SCE_OOT_FISHING_POND &&
        player->heldItemAction == PLAYER_IA_FISHING_POLE && player->unk_860 != 0;
}

void Fishing_EndOnDeath(PlayState* play);

#endif
