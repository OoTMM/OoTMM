#include <combo.h>
#include <combo/enemy_native.h>
#include <combo/enemy_placement.h>
#include <combo/item.h>

typedef struct
{
    u16 id, params, operation, enabled;
} PoeHutChoice;

static PoeHutChoice sChoices[4] __attribute__((section(".data")));
static EnemyFamily sFamilies[4];
static ActorFunc sOwnerUpdate;
static ActorFunc sOwnerFini;
EXPORT_SYMBOL(ENEMY_MM_POE_HUT_CHOICES, sChoices);

static void EnGb2_BattleUpdate(Actor* owner, PlayState* play)
{
    u16* flags = (u16*)((u8*)owner + 0x26c);
    for (u32 slot = 0; slot < ARRAY_COUNT(sFamilies); ++slot)
    {
        EnemyFamily* family = &sFamilies[slot];
        if (family->blocked)
            gSaveContext.timerCurTimes[TIMER_ID_MINIGAME_1] = 0;
        else if (comboEnemyFamilyDone(family))
        {
            *flags |= slot == 1 ? 0x400 : 0x200;
            family->started = 0;
        }
    }
    sOwnerUpdate(owner, play);
}

static void EnGb2_BattleFini(Actor* owner, PlayState* play)
{
    for (u32 i = 0; i < ARRAY_COUNT(sFamilies); ++i)
        comboEnemyFamilyClear(&sFamilies[i]);
    if (sOwnerFini)
        sOwnerFini(owner, play);
}

static Actor* EnGb2_SpawnOpponent(ActorContext* ctx, Actor* owner, PlayState* play, s16 id,
                                  f32 x, f32 y, f32 z, s16 rx, s16 ry, s16 rz, s32 params)
{
    u32 slot = 3 - (params >> 8);
    if (play->sceneId != SCE_MM_GHOST_HUT || id != ACTOR_EN_PO_SISTERS || slot >= ARRAY_COUNT(sChoices) ||
        !(sChoices[0].enabled || sChoices[1].enabled || sChoices[2].enabled || sChoices[3].enabled))
        return Actor_SpawnAsChild(ctx, owner, play, id, x, y, z, rx, ry, rz, params);

    if (owner->update != EnGb2_BattleUpdate)
    {
        sOwnerUpdate = owner->update;
        sOwnerFini = owner->fini;
        owner->update = EnGb2_BattleUpdate;
        owner->fini = EnGb2_BattleFini;
    }
    EnemyFamily* family = &sFamilies[slot];
    const PoeHutChoice* choice = &sChoices[slot];
    Actor* actor;
    if (choice->enabled && (choice->id != id || choice->params != params))
    {
        owner->child = NULL;
        if (choice->operation == ENEMY_NATIVE_EMPTY)
        {
            family->started = 1;
            return NULL;
        }
        ActorEntry entry = { .id = choice->id, .params = choice->params,
            .pos = { x, y, z }, .rot = { 7, 0x7f, 0x7f } };
        if (choice->enabled == 2)
            entry.pos.y += 40;
        u32 segment = gSegments[6];
        family->flags = ENEMY_FAMILY_COMBAT_CHILDREN;
        actor = comboEnemyFamilySpawn(family, ctx, &entry, play, choice->operation);
        gSegments[6] = segment;
    }
    else
        actor = Actor_SpawnAsChild(ctx, owner, play, id, x, y, z, rx, ry, rz, params);
    if (!actor || (!actor->init && !actor->update))
        family->blocked = 1;
    return actor;
}

PATCH_CALL(0x80b102f8, EnGb2_SpawnOpponent);
PATCH_CALL(0x80b0fe00, EnGb2_SpawnOpponent);

void EnGb2_GiveItem(Actor* this, PlayState* play, s16 gi, float a, float b)
{
    int npc;

    npc = -1;
    if (gi == GI_MM_HEART_PIECE)
        npc = NPC_MM_GHOST_HUT_HEART_PIECE;
    comboGiveItemNpc(this, play, gi, npc, a, b);
}

PATCH_CALL(0x80b109c4, EnGb2_GiveItem);
