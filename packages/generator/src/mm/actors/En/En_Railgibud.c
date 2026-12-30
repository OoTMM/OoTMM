#include <combo.h>
#include <combo/actor_ovl.h>
#include <combo/player.h>

typedef struct
{
    Actor actor;
    u8 pad[0x1d4 - sizeof(Actor)];
    ActorFunc actionFunc;
} EnRailgibud;

ASSERT_OFFSET(EnRailgibud, actionFunc, 0x1d4);

static int EnRailgibud_GetMask(PlayState* play)
{
    if (GET_PLAYER(play)->stateFlags1 & PLAYER_ACTOR_STATE_EPONA)
        return PLAYER_MASK_GIBDO;
    return Player_GetMask(play);
}

PATCH_CALL(0x80ba58b4, EnRailgibud_GetMask);

static void EnRailgibud_RunAction(EnRailgibud* this, PlayState* play)
{
    ActorFunc action = this->actionFunc;
    if (GET_PLAYER(play)->stateFlags1 & PLAYER_ACTOR_STATE_EPONA)
    {
        if (action == (ActorFunc)actorAddr(ACTOR_EN_RAILGIBUD, 0x80ba5a34) ||
            action == (ActorFunc)actorAddr(ACTOR_EN_RAILGIBUD, 0x80ba5b64))
        {
            void (*setupWalkToHome)(Actor*) = actorAddr(ACTOR_EN_RAILGIBUD, 0x80ba6284);
            setupWalkToHome(&this->actor);
            return;
        }
    }
    action(&this->actor, play);
}

PATCH_CALL(0x80ba77e4, EnRailgibud_RunAction);
