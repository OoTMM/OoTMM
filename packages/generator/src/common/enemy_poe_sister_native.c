#include <combo.h>
#include <combo/enemy_native.h>
#include <combo/rand.h>
#include <combo/souls.h>
#include <combo/global.h>
#include <combo/enemy_soul_preview.h>

#if defined(GAME_MM)
#define POE_SISTER_ID 0x1e8
#define POE_SISTER_INIT 0x80b1a3b0
#define NativePoeSisterSpawnEntry ((Actor* (*)(ActorContext*, ActorEntry*, PlayState*))0x800bb2d0)

static void poeSisterActivate(Actor* actor, PlayState* play)
{
    if (!actor->update)
        return;
    actor->flags |= ACTOR_FLAG_UPDATE_CULLING_DISABLED;
}

static void poeSisterInit(Actor* actor, PlayState* play)
{
    ActorFunc init = actorAddr(POE_SISTER_ID, POE_SISTER_INIT);
    actor->init = NULL;
    init(actor, play);
    poeSisterActivate(actor, play);
}

Actor* comboEnemyNativePoeSisterSpawn(ActorContext* ctx, ActorEntry* entry, PlayState* play)
{
    Actor* actor;
    if (!ctx || !entry || !play || ((u16)entry->id & 0x1fff) != POE_SISTER_ID ||
        ((u16)entry->params != 0 && (u16)entry->params != 0x100 && (u16)entry->params != 0x200 && (u16)entry->params != 0x300 && (u16)entry->params != 0x4000))
        return NULL;
    if ((u16)entry->params == 0x4000)
    {
        comboEnemySoulPreviewGateBegin();
        int allowed;
#if defined(DEBUG)
        extern int gDebugEnemySpawn;
        if (gDebugEnemySpawn)
            allowed = 1;
        else
#endif
            allowed = comboHasSoulMm(GI_MM_SOUL_ENEMY_POE);
        allowed = comboEnemySoulPreviewGate(play, 1, POE_SISTER_ID, entry->params,
            entry->pos.x, entry->pos.y, entry->pos.z, entry->rot.y, allowed);
        if (allowed <= 0)
        {
            if (!allowed)
                g.roomEnemyLackSoul = 1;
            return NULL;
        }
        ActorEntry copy = *entry;
        copy.id = ACTOR_ENEMY_POE_ENCOUNTER;
        copy.params = 0;
        return NativePoeSisterSpawnEntry(ctx, &copy, play);
    }
    actor = NativePoeSisterSpawnEntry(ctx, entry, play);
    if (actor && actor->init)
        actor->init = poeSisterInit;
    else if (actor)
        poeSisterActivate(actor, play);
    return actor;
}
EXPORT_SYMBOL(ENEMY_NATIVE_POE_SISTER_V1, comboEnemyNativePoeSisterSpawn);
#endif
