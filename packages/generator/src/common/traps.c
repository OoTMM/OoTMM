#include <combo.h>
#include <combo/traps.h>

#if defined(GAME_OOT)
# include <combo/oot/actors/Fishing.h>
#endif

typedef int (*TrapHandler)(PlayState* play, Player* player);

static int Play_GetFirstPendingTrapType(void)
{
    for (int i = 0; i < TRAP_MAX; ++i)
    {
        if (gSharedCustomSave.traps[i])
        {
            return i;
        }
    }

    return -1;
}

static int Play_UpdateTrapsIce(PlayState* play, Player* player)
{
    player->actor.colChkInfo.damage = 0;
    Player_ApplyDamage(play, player, PLAYER_HIT_RESPONSE_FROZEN, 0, 0, 0, 20);
    return 1;
}

static int Play_UpdateTrapsFire(PlayState* play, Player* player)
{
    if (Player_IsFireproof(player))
        return 1;

    player->actor.colChkInfo.damage = 0;
    Player_ApplyDamage(play, player, 0, 0, 0, 0, 20);
    Player_StartBurning(player);
    return 1;
}

static int Play_UpdateTrapsShock(PlayState* play, Player* player)
{
    player->actor.colChkInfo.damage = 0;
    Player_ApplyDamage(play, player, PLAYER_HIT_RESPONSE_ELECTRIFIED, 0, 0, 0, 20);
    return 1;
}

static int Play_UpdateTrapsDrain(PlayState* play, Player* player)
{
    int lost = gSave.info.playerData.health - 1;
    gSave.info.playerData.health = 1;
    Player_ApplyGloom(lost, Player_GloomWholeHearts(lost));
    player->actor.colChkInfo.damage = 0;
    Player_ApplyDamage(play, player, 0x00, 0, 0, 0, 20);
    return 1;
}

static int Play_UpdateTrapsAntiMagic(PlayState* play, Player* player)
{
    gSave.info.playerData.magic = 0;
    if (comboIsChateauActive())
        MM_CLEAR_EVENT_WEEK(EV_MM_WEEK_DRANK_CHATEAU_ROMANI);
    player->actor.colChkInfo.damage = 0;
    Player_ApplyDamage(play, player, 0x00, 0, 0, 0, 20);
    return 1;
}

static int Play_UpdateTrapsKnockback(PlayState* play, Player* player)
{
    player->actor.colChkInfo.damage = 0;
    Player_ApplyDamage(play, player, 0x01, Rand_ZeroFloat(20.f), Rand_ZeroFloat(15.f) , Rand_Next() & 0xffff, 20);
    return 1;
}

static int Play_UpdateTrapsRupoor(PlayState* play, Player* player)
{
    AddRupees(-10);
    return 1;
}

static const TrapHandler kTrapHandlers[] = {
    [TRAP_ICE] = Play_UpdateTrapsIce,
    [TRAP_FIRE] = Play_UpdateTrapsFire,
    [TRAP_SHOCK] = Play_UpdateTrapsShock,
    [TRAP_DRAIN] = Play_UpdateTrapsDrain,
    [TRAP_ANTI_MAGIC] = Play_UpdateTrapsAntiMagic,
    [TRAP_KNOCKBACK] = Play_UpdateTrapsKnockback,
    [TRAP_RUPOOR] = Play_UpdateTrapsRupoor,
};

void Play_UpdateTraps(PlayState* play)
{
    int type;
    Player* player;

    if (gSaveContext.gameMode)
        return;

    player = GET_PLAYER(play);
    type = Play_GetFirstPendingTrapType();
    if (type < 0 || !player)
        return;

    if (player->stateFlags1 & (PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_TALKING | PLAYER_ACTOR_STATE_DEATH | PLAYER_ACTOR_STATE_FROZEN | PLAYER_ACTOR_STATE_EPONA | PLAYER_ACTOR_STATE_GET_ITEM))
        return;
    if (player->invincibilityTimer || (player->stateFlags2 & PLAYER_ACTOR_STATE2_GRABBED))
        return;
    if (Player_InCsMode(play) || Message_GetState(&play->msgCtx))
        return;
#if defined(GAME_OOT)
    if (Fishing_IsActive(play, player))
        return;
    if ((type == TRAP_FIRE && !Player_CanApplyEffect(play, player, HIT_SPECIAL_EFFECT_FIRE)) ||
        (type == TRAP_ICE && !Player_CanApplyEffect(play, player, HIT_SPECIAL_EFFECT_ICE)))
        return;
#endif
#if defined(GAME_MM)
    /* Shops safety */
    if (player->gi && player->interactRangeActor && (player->interactRangeActor->id == ACTOR_EN_OSSAN || player->interactRangeActor->id == ACTOR_EN_TRT || player->interactRangeActor->id == ACTOR_EN_SOB1))
        return;
#endif

    g.sharedTrapActive = Config_Flag(CFG_SHARED_TRAPS) || type == TRAP_KNOCKBACK ||
        type == TRAP_FIRE || type == TRAP_ICE || type == TRAP_SHOCK;
    if (kTrapHandlers[type](play, player))
        gSharedCustomSave.traps[type]--;
    g.sharedTrapActive = 0;
}
