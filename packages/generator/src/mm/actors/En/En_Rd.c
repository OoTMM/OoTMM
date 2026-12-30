#include <combo.h>
#include <combo/item.h>
#include <combo/player.h>

typedef struct
{
    Actor actor;
    u8 pad[0x188 - sizeof(Actor)];
    ActorFunc actionFunc;
    u8 pad2[0x3dc - 0x18c];
    s16 flags;
} EnRd;

ASSERT_OFFSET(EnRd, actionFunc, 0x188);
ASSERT_OFFSET(EnRd, flags, 0x3dc);

#define EN_RD_FLAG_CANNOT_FREEZE_PLAYER 0x80

static void EnRd_RunAction(EnRd* this, PlayState* play)
{
    s16 flags = this->flags;
    if (GET_PLAYER(play)->stateFlags1 & PLAYER_ACTOR_STATE_EPONA)
        this->flags |= EN_RD_FLAG_CANNOT_FREEZE_PLAYER;
    this->actionFunc(&this->actor, play);
    this->flags = flags;
}

PATCH_CALL(0x808d6c98, EnRd_RunAction);

static void EnRd_EnterCorpseCategory(PlayState* play, ActorContext* ctx, Actor* actor, u8 category)
{
    s16 flag = ((EnRd*)actor)->flags & 0x7f;
    Actor_ChangeCategory(play, ctx, actor, category);
    if (flag != 0x7f && !Flags_GetSwitch(play, flag))
        Flags_SetSwitch(play, flag);
}

PATCH_CALL(0x808d63b4, EnRd_EnterCorpseCategory);

int EnRd_ShouldNotDance(PlayState* play)
{
    int mask = Player_GetMask(play);
    if (mask == PLAYER_MASK_GIBDO || mask == PLAYER_MASK_CAPTAIN || mask == PLAYER_MASK_GARO)
    {
        return 0;
    }

    if (Audio_GetActiveSeqId(SEQ_PLAYER_BGM_SUB) == NA_BGM_SARIAS_SONG)
    {
        return 0;
    }

    return 1;
}

PATCH_FUNC(0x808d41fc, EnRd_ShouldNotDance)
