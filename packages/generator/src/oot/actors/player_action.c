#include <combo.h>
#include <combo/oot/player.h>
#include <combo/oot/player_action.h>

typedef s32 (*PlayerSetupActionFunc)(PlayState*, Player*, PlayerActionFunc, s32);
typedef void (*PlayerSetupActionPreserveItemActionFunc)(PlayState*, Player*, PlayerActionFunc, s32);
typedef LinkAnimationHeader* (*PlayerGetIdleAnimFunc)(Player*);

#define OOT_PLAYER_ACTION_IDLE_ADDR                         0x8083ec4c
#define OOT_PLAYER_SETUP_ACTION_ADDR                        0x80833cfc
#define OOT_PLAYER_SETUP_ACTION_PRESERVE_ITEM_ACTION_ADDR   0x80833e8c
#define OOT_PLAYER_GET_IDLE_ANIM_ADDR                       0x80831328
#define OOT_PLAYER_UPPER_CHANGE_HELD_ITEM_ADDR              0x80832a90
#define OOT_PLAYER_ACTION_DRINK_BOTTLE_ADDR                 0x8084cbac
#define OOT_PLAYER_ACTION_EXCHANGE_ITEM_ADDR                0x8084d200

int Player_HasItemActionOoT(const Player* player)
{
    if (player->heldActor ||
        (player->stateFlags1 & (PLAYER_STATE1_ACTOR_CARRY | PLAYER_STATE1_SWINGING_BOTTLE |
                               PLAYER_STATE1_START_CHANGING_HELD_ITEM)) ||
        player->upperActionFunc == OverlayAddr(OOT_PLAYER_UPPER_CHANGE_HELD_ITEM_ADDR))
        return 1;

    if (player->equippedItemAction == PLAYER_IA_NONE && player->activeItemAction <= PLAYER_IA_NONE)
        return 0;
    int shielding = player->activeItemAction == -1 && (player->stateFlags1 & PLAYER_STATE1_SHIELDING);
    if (player->leftHandType != PLAYER_MODELTYPE_LH_BOTTLE || player->unk_6ad ||
        (player->activeItemAction != player->equippedItemAction && !shielding))
        return 1;
    u32 action = (u32)player->actionFunc - (u32)OverlayAddr(OOT_PLAYER_ACTION_DRINK_BOTTLE_ADDR);
    return action <= OOT_PLAYER_ACTION_EXCHANGE_ITEM_ADDR - OOT_PLAYER_ACTION_DRINK_BOTTLE_ADDR;
}

PlayerActionFunc Player_GetIdleActionOoT(void)
{
    return OverlayAddr(OOT_PLAYER_ACTION_IDLE_ADDR);
}

LinkAnimationHeader* Player_GetIdleAnimOoT(Player* link)
{
    PlayerGetIdleAnimFunc fn;

    fn = OverlayAddr(OOT_PLAYER_GET_IDLE_ANIM_ADDR);
    return fn(link);
}

s32 Player_SetupActionOoT(PlayState* play, Player* link, PlayerActionFunc actionFunc, s32 flags)
{
    PlayerSetupActionFunc fn;

    fn = OverlayAddr(OOT_PLAYER_SETUP_ACTION_ADDR);
    return fn(play, link, actionFunc, flags);
}

void Player_SetupActionPreserveItemActionOoT(PlayState* play, Player* link, PlayerActionFunc actionFunc, s32 flags)
{
    PlayerSetupActionPreserveItemActionFunc fn;

    fn = OverlayAddr(OOT_PLAYER_SETUP_ACTION_PRESERVE_ITEM_ACTION_ADDR);
    fn(play, link, actionFunc, flags);
}

s32 Player_DecelerateToZeroOoT(Player* link)
{
    return Math_StepToF(&link->speedXZ, 0.0f, R_DECELERATE_RATE / 100.0f);
}