#include <combo.h>
#include <combo/enemy_native.h>
#include <combo/global.h>

#if defined(GAME_OOT)
static int sTentacleSelected;
s32 comboEnemyNativeTentacleGet(PlayState* play, s32 flag)
{
    return sTentacleSelected && flag == 0xff ? 0 : Flags_GetSwitch(play, flag);
}

void comboEnemyNativeTentacleSet(PlayState* play, s32 flag)
{
    if (!sTentacleSelected || flag != 0xff)
        Flags_SetSwitch(play, flag);
}

static void tentacleUpdate(Actor* actor, PlayState* play)
{
    ActorProfile* profile = comboEnemyNativeProfile(actor, 0xde, -1);
    int previous = sTentacleSelected;
    sTentacleSelected = 1;
    if (profile && profile->update)
        profile->update(actor, play);
    sTentacleSelected = previous;
}

static void tentacleInit(Actor* actor, PlayState* play)
{
    ActorProfile* profile = comboEnemyNativeProfile(actor, 0xde, -1);
    ActorFunc init = profile ? profile->init : NULL;
    int previous = sTentacleSelected;
    actor->init = NULL;
    sTentacleSelected = 1;
    if (init && init != tentacleInit)
        init(actor, play);
    sTentacleSelected = previous;
    if (actor->update)
        actor->update = tentacleUpdate;
}

Actor* comboEnemyNativeTentacleSpawn(ActorContext* ctx, ActorEntry* entry, PlayState* play)
{
    Actor* actor;
    int previous;
    if (!ctx || !entry || !play || ((u16)entry->id & 0x1fff) != 0xde ||
        (u16)entry->params < 0xff00 || (u16)entry->params > 0xff02)
        return NULL;
    previous = sTentacleSelected;
    sTentacleSelected = 1;
    actor = ((Actor * (*)(ActorContext*, ActorEntry*, PlayState*))0x800255c4)(ctx, entry, play);
    sTentacleSelected = previous;
    if (actor && actor->init)
        actor->init = tentacleInit;
    else if (actor && actor->update)
        actor->update = tentacleUpdate;
    return actor;
}
EXPORT_SYMBOL(ENEMY_NATIVE_TENTACLE_V1, comboEnemyNativeTentacleSpawn);
EXPORT_SYMBOL(ENEMY_NATIVE_TENTACLE_GET_V1, comboEnemyNativeTentacleGet);
EXPORT_SYMBOL(ENEMY_NATIVE_TENTACLE_SET_V1, comboEnemyNativeTentacleSet);
#endif
