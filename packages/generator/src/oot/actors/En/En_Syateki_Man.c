#include <combo.h>
#include <combo/item.h>
#include <combo/oot/form.h>

void EnSyatekiMan_GiveItem(Actor* actor, PlayState* play, s16 gi, float a, float b)
{
    int npc;

    npc = -1;
    switch (gi)
    {
    case GI_OOT_BULLET_BAG2:
    case GI_OOT_BULLET_BAG3:
        npc = NPC_OOT_SHOOTING_GAME_CHILD;
        break;
    case GI_OOT_QUIVER2:
    case GI_OOT_QUIVER3:
        npc = NPC_OOT_SHOOTING_GAME_ADULT;
        break;
    }
    comboGiveItemNpc(actor, play, gi, npc, a, b);
}

PATCH_CALL(0x809a130c, EnSyatekiMan_GiveItem);
PATCH_CALL(0x809a140c, EnSyatekiMan_GiveItem);

static void EnSyatekiMan_UpdateResultAnimation(SkelAnime* skel)
{
    enum
    {
        RESULT_ALMOST = 2, RESULT_FAILURE = 3
    };
    Actor* owner = (Actor*)((u8*)skel - sizeof(Actor));
    s16* result = (s16*)((u8*)owner + 0x204);
    if (*result == RESULT_ALMOST && OotPlayerForm() != ITEM_NONE)
        *result = RESULT_FAILURE;
    SkelAnime_Update(skel);
}
PATCH_CALL(0x809a117c, EnSyatekiMan_UpdateResultAnimation);
