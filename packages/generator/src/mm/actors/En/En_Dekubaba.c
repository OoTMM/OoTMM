#include <combo.h>
#include <combo/player.h>

static void EnDekubaba_InitWait(Actor* this)
{
    void (*setupWait)(Actor*) = actorAddr(ACTOR_EN_DEKUBABA, 0x808b18a8);
    if (this->params == 1)
    {
        comboRegisterEnemyHint(NAVI_ENEMY_BIG_DEKU_BABA, 0x939c04, 120);
        this->hintId = FOREIGN_ENEMY_HINT_BASE + NAVI_ENEMY_BIG_DEKU_BABA;
    }
    setupWait(this);
}

PATCH_VROM_U32(0xd2f174, 0);
PATCH_CALL(0x808b14e0, EnDekubaba_InitWait);

void EnDekubaba_GiveItemDefaultRange(Actor* this, PlayState* play, s16 gi)
{
    Player* link;
    float dist;

    link = GET_PLAYER(play);
    dist = this->xzDistToPlayer;
    if (dist < 0.f)
        dist = -dist;
    if (dist < 50.f)
    {
        dist = this->world.pos.y - link->actor.world.pos.y;
        if (dist < 0.f)
            dist = -dist;
        if (dist < 10.f)
        {
            this->parent = &link->actor;
            AddItemWithIcon(play, link, &kExtendedGetItems[gi - 1]);
        }
    }
}

PATCH_CALL(0x808b3f38, EnDekubaba_GiveItemDefaultRange);
PATCH_CALL(0x808f21f4, EnDekubaba_GiveItemDefaultRange); /* En_Karebaba */

EXPORT_SYMBOL(ENEMY_NATIVE_RENEWABLE_BABA_ITEM_V1, EnDekubaba_GiveItemDefaultRange);
