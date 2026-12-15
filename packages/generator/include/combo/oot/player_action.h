#ifndef COMBO_OOT_PLAYER_ACTION_H
#define COMBO_OOT_PLAYER_ACTION_H

#include <combo.h>
#include <combo/oot/player.h>

#include "combo/common/animation.h"

typedef void (*PlayerActionFunc)(Player*, PlayState*);

static inline int Player_IsFrozenInIceOoT(const Player* player)
{
    return player->actionFunc == OverlayAddr(0x8084dc10);
}

int Player_HasItemActionOoT(const Player* player);
PlayerActionFunc Player_GetIdleActionOoT(void);
void Player_ResetItemAction(Player* player);

LinkAnimationHeader* Player_GetIdleAnimOoT(Player* link);

s32 Player_SetupActionOoT(PlayState* play, Player* link, PlayerActionFunc actionFunc, s32 flags);
void Player_SetupActionPreserveItemActionOoT(PlayState* play, Player* link, PlayerActionFunc actionFunc, s32 flags);

s32 Player_DecelerateToZeroOoT(Player* link);

#endif
