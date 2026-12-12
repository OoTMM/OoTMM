#include <combo.h>
#include <combo/item.h>

typedef struct
{
    Actor actor;
    u8 pad[0x3dc - sizeof(Actor)];
    s16 flags;
} EnRd;

ASSERT_OFFSET(EnRd, flags, 0x3dc);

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
