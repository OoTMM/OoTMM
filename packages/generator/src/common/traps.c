#include <combo.h>
#include <combo/traps.h>

#if defined(GAME_OOT)
# include <combo/oot/actors/Fishing.h>
# include <combo/oot/form_combat.h>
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
    Player_ApplyDamage(play, player, 0x03, 0, 0, 0, 20);
    return 1;
}

static int Play_UpdateTrapsFire(PlayState* play, Player* player)
{
#if defined(GAME_OOT)
    u8 form = OotPlayerForm();
    if (form == ITEM_OOT_FORM_GORON || (form == ITEM_NONE && player->currentTunic == 2))
        return 1;
#endif

#if defined(GAME_MM)
    if (Player_IsGoronOrGoronTunic(player))
        return 1;
#endif

    player->actor.colChkInfo.damage = 0;
    Player_ApplyDamage(play, player, 0, 0, 0, 0, 20);
    player->isBurning = 1;
    g.sharedTrapBurning = g.sharedTrapActive;
    for (int i = 0; i < PLAYER_BODYPART_MAX; ++i)
        player->flameTimers[i] = Rand_S16Offset(0, 200);
    return 1;
}

static int Play_UpdateTrapsShock(PlayState* play, Player* player)
{
    player->actor.colChkInfo.damage = 0;
    Player_ApplyDamage(play, player, 0x04, 0, 0, 0, 20);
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
    if (!player || !player->isBurning)
        g.sharedTrapBurning = 0;
    if (!player || player->actionFunc != g.sharedTrapAction)
        g.sharedTrapAction = NULL;

    type = Play_GetFirstPendingTrapType();
    if (type < 0 || !player)
        return;

    if (player->stateFlags1 & (PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_TALKING | PLAYER_ACTOR_STATE_DEATH | PLAYER_ACTOR_STATE_FROZEN | PLAYER_ACTOR_STATE_EPONA | PLAYER_ACTOR_STATE_GET_ITEM))
        return;
    if (player->invincibilityTimer)
        return;
    if (Player_InCsMode(play) || Message_GetState(&play->msgCtx))
        return;
#if defined(GAME_OOT)
    if (Fishing_IsActive(play, player))
        return;
    u8 form = OotPlayerForm();
    if ((type == TRAP_FIRE && (form == ITEM_OOT_FORM_DEKU || form == ITEM_OOT_FORM_ZORA)) ||
        (type == TRAP_ICE && form == ITEM_OOT_FORM_ZORA))
    {
        if (OotForm_CutsceneFrame() || OotForm_CombatAction(play) == FORM_ACTION_WATER_FAIL)
            return;
        FormCombatActor* combat = OotForm_PrepareCombat(play, player);
        if (!combat || !combat->playerAction || (type == TRAP_FIRE && !gFormUpdateBodyBurn))
            return;
    }
#endif
#if defined(GAME_MM)
    /* Shops safety */
    if (player->gi && player->interactRangeActor && (player->interactRangeActor->id == ACTOR_EN_OSSAN || player->interactRangeActor->id == ACTOR_EN_TRT || player->interactRangeActor->id == ACTOR_EN_SOB1))
        return;
#endif

    g.sharedTrapActive = Config_Flag(CFG_SHARED_TRAPS) || type == TRAP_KNOCKBACK;
    if (kTrapHandlers[type](play, player))
    {
        gSharedCustomSave.traps[type]--;
        if (g.sharedTrapActive && (type == TRAP_ICE || type == TRAP_SHOCK))
            g.sharedTrapAction = player->actionFunc;
    }
    g.sharedTrapActive = 0;
}
