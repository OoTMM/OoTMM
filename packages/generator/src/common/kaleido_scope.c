#include <combo.h>
#include <combo/age.h>
#include <combo/config.h>
#include <combo/entrance.h>
#include <combo/context.h>

static u8 sSaveState;

int KaleidoScope_CanSave(PlayState* play)
{
#if defined(GAME_MM)
    Player* link;

    link = GET_PLAYER(play);
    if (link->stateFlags1 & PLAYER_ACTOR_STATE_EPONA)
        return 0;

    switch (play->sceneId)
    {
    case SCE_MM_MOON:
    case SCE_MM_MOON_DEKU:
    case SCE_MM_MOON_GORON:
    case SCE_MM_MOON_LINK:
    case SCE_MM_MOON_ZORA:
        return Config_Flag(CFG_ER_DOORS);
    case SCE_MM_LAIR_MAJORA:
        return 0;
    case SCE_MM_CLOCK_TOWER_ROOFTOP:
        return !!Config_Flag(CFG_ER_MOON) || !!Config_Flag(CFG_MM_MOON_CRASH_CYCLE);
    case SCE_MM_SOUTHERN_SWAMP:
        return gSave.entrance != 0x8460 && !MM_CHECK_EVENT_INF(0x35) && !MM_CHECK_EVENT_INF(0x41);
    default:
        return 1;
    }
#else
    return 1;
#endif
}

static void saveMessage(PlayState* play)
{
    char* b;

#if defined(GAME_OOT)
    b = play->msgCtx.font.msgBuf;
#else
    b = play->msgCtx.font.textBuffer.schar;
#endif
    comboTextAppendHeader(&b);
    comboTextAppendStr(&b, "Would you like to " TEXT_COLOR_RED);
    comboTextAppendStr(&b, "save");
    comboTextAppendClearColor(&b);
    comboTextAppendStr(&b, "?" TEXT_NL TEXT_NL TEXT_COLOR_GREEN TEXT_CHOICE2 "Yes" TEXT_NL "No" TEXT_END);
#if defined(GAME_OOT)
    play->msgCtx.msgLength = b - play->msgCtx.font.msgBuf;
#endif
}

static void gameSavedMessage(PlayState* play)
{
    char* b;

#if defined(GAME_OOT)
    b = play->msgCtx.font.msgBuf;
#else
    b = play->msgCtx.font.textBuffer.schar;
#endif
    comboTextAppendHeader(&b);
    comboTextAppendStr(&b, "Game saved." TEXT_NL);

    RespawnData* dungeonEntranceRespawn = &gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE];
    if (dungeonEntranceRespawn->playerParams)
    {
        comboTextAppendStr(&b, TEXT_COLOR_GREEN TEXT_CHOICE3 "Continue" TEXT_NL "Return to Spawn" TEXT_NL "Return to Dungeon Entrance" TEXT_END);
    }
    else
    {
        comboTextAppendStr(&b, TEXT_NL TEXT_COLOR_GREEN TEXT_CHOICE2 "Continue" TEXT_NL "Return to Spawn" TEXT_END);
    }
#if defined(GAME_OOT)
    play->msgCtx.msgLength = b - play->msgCtx.font.msgBuf;
#endif
}

static void spawnSelectMessage(PlayState* play)
{
    char* b;

#if defined(GAME_OOT)
    b = play->msgCtx.font.msgBuf;
#else
    b = play->msgCtx.font.textBuffer.schar;
#endif
    comboTextAppendHeader(&b);
    comboTextAppendStr(&b, "Go to spawn:" TEXT_NL TEXT_NL TEXT_COLOR_GREEN TEXT_CHOICE2 "Child" TEXT_NL "Adult" TEXT_END);
#if defined(GAME_OOT)
    play->msgCtx.msgLength = b - play->msgCtx.font.msgBuf;
#endif
}

static void nextSavePage(PlayState* play, u8 page)
{
#if defined(GAME_OOT)
    Message_ContinueTextbox(play, 0);
    play->msgCtx.choiceIndex = 0;
    play->msgCtx.msgMode = MSGMODE_TEXT_NEXT_MSG;
#else
    PlayerDisplayTextBox(play, 0, NULL);
#endif
    if (page == 1)
        gameSavedMessage(play);
    else
        spawnSelectMessage(play);
    sSaveState = page;
}

static void close(PlayState* play)
{
    PauseContext* pauseCtx = &play->pauseCtx;

    Message_Close(play);
    pauseCtx->state = 6; /* PAUSE_STATE_MAIN */
    play->state.input[0].press.button = START_BUTTON;
    gSaveContext.prevHudVisibilityMode = HUD_VISIBILITY_ALL;
}

typedef int (*KaleidoScopePauseHandler)(PlayState* play);

static void KaleidoScope_GoBackToSpawn(PlayState* play, int age)
{
    u32 entrance = gComboConfig.entrancesSpawns[age];

    comboClearCustomRespawn(CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE);

#if defined(GAME_MM)
    Age_SetRawOot(NULL, age);
    entrance |= MASK_FOREIGN_ENTRANCE;
#else
    Age_SetOot(play, age);
#endif

    comboTransition(play, entrance);
    Player_Freeze(play);
}

static int KaleidoScope_HandleAfterSave(PlayState* play)
{
    u16 buttons = play->state.input[0].press.button;

    if (buttons & (A_BUTTON | U_CBUTTONS))
    {
        if (play->msgCtx.choiceIndex == 0)
        {
            Save_DoSave(play, SF_OWL);
            PlaySound(NA_SE_SY_PIECE_OF_HEART);
            nextSavePage(play, 1);
        }
        else
        {
            return 1;
        }
    }
    else if (buttons & (START_BUTTON | B_BUTTON))
    {
        return 1;
    }
    return 0;
}

static int KaleidoScope_CanReturnToEitherSpawn(void)
{
    if (!gSharedCustomSave.oot.hasTimeTraveledAtTemple)
        return FALSE;
    if (gOotSave.age == Age_GetStarting())
        return FALSE;

    return TRUE;
}

static int KaleidoScope_HandleAfterSaveAction(PlayState* play)
{
    u16 buttons = play->state.input[0].press.button;

    if (buttons & (A_BUTTON | U_CBUTTONS))
    {
        if (play->msgCtx.choiceIndex == 0)
        {
            return 1;
        }
        else if (play->msgCtx.choiceIndex == 1)
        {
            PlaySound(NA_SE_SY_DECIDE);
            if (!KaleidoScope_CanReturnToEitherSpawn())
            {
                KaleidoScope_GoBackToSpawn(play, Age_GetStarting());
                return 1;
            }
            else
            {
                nextSavePage(play, 2);
            }
        }
        else
        {
            if (Entrance_TryReturnToDungeon(play))
            {
                PlaySound(NA_SE_SY_DECIDE);
                Player_Freeze(play);
            }
            return 1;
        }
    }
    else if (buttons & (START_BUTTON | B_BUTTON))
    {
        return 1;
    }
    return 0;
}

static int KaleidoScope_HandleAfterSaveReturnSpawnSelection(PlayState* play)
{
    u16 buttons = play->state.input[0].press.button;

    if (buttons & (A_BUTTON | U_CBUTTONS))
    {
        PlaySound(NA_SE_SY_DECIDE);
        KaleidoScope_GoBackToSpawn(play, !play->msgCtx.choiceIndex);
        return 1;
    }
    else if (buttons & (START_BUTTON | B_BUTTON))
    {
        return 1;
    }
    return 0;
}

static const KaleidoScopePauseHandler kAfterSaveHandlers[] = {
    KaleidoScope_HandleAfterSave,
    KaleidoScope_HandleAfterSaveAction,
    KaleidoScope_HandleAfterSaveReturnSpawnSelection,
};

s32 KaleidoScope_Update(PlayState* play)
{
    PauseContext* pauseCtx = &play->pauseCtx;
    u16 buttons = play->state.input[0].press.button;

    switch (pauseCtx->state)
    {
    case 6: /* PAUSE_STATE_MAIN */
        switch (pauseCtx->mainState)
        {
        case 0: /* PAUSE_MAIN_STATE_IDLE */
        case 5: /* PAUSE_MAIN_STATE_SONG_PROMPT */
        case 8: /* PAUSE_MAIN_STATE_IDLE_CURSOR_ON_SONG */
            if (KaleidoScope_CanSave(play))
            {
                u16 shouldSave = (buttons & B_BUTTON);
#if defined (GAME_MM)
                if (play->msgCtx.msgLength != 0)
                {
                    if (gSaveContext.buttonStatus[0] != BTN_DISABLED)
                    {
                        gSaveContext.buttonStatus[0] = BTN_DISABLED;
                        gSaveContext.hudVisibility = HUD_VISIBILITY_IDLE;
                        Interface_SetHudVisibility(HUD_VISIBILITY_ALL);
                    }
                    if (shouldSave)
                    {
                        return 1;
                    }
                }
                else if (gSaveContext.buttonStatus[0] == BTN_DISABLED)
                {
                    gSaveContext.buttonStatus[0] = BTN_ENABLED;
                    gSaveContext.hudVisibility = HUD_VISIBILITY_IDLE;
                    Interface_SetHudVisibility(HUD_VISIBILITY_ALL);
                }
#endif
                if (shouldSave)
                {
                    PlaySound(NA_SE_SY_DECIDE);
                    PlayerDisplayTextBox(play, 0, NULL);
                    saveMessage(play);
                    pauseCtx->state = 7; /* PAUSE_STATE_SAVE_PROMPT */
                    sSaveState = 0;
                    return 1;
                }
            }
            break;
        }
        break;
    case 7: /* PAUSE_STATE_SAVE_PROMPT */
#if defined(GAME_OOT)
        if (Message_GetState(&play->msgCtx) != TEXT_STATE_CHOICE)
        {
            MessageContext* msg = &play->msgCtx;
            if (buttons & (B_BUTTON | START_BUTTON))
            {
                close(play);
                return 0;
            }
            if (sSaveState && (!msg->msgLength || msg->msgMode == MSGMODE_NONE ||
                msg->msgMode == MSGMODE_TEXT_CLOSING || msg->msgMode == MSGMODE_TEXT_DONE))
                nextSavePage(play, sSaveState);
            else if (msg->msgMode == MSGMODE_TEXT_DISPLAYING)
                msg->textDrawPos = msg->decodedTextLen + 1;
            return 1;
        }
#endif
        if (kAfterSaveHandlers[sSaveState](play))
        {
            close(play);
            return 0;
        }
        return 1;
    }

    return 0;
}

typedef void (*KaleidoScopeUpdateFunc)(PlayState* play);

#if defined(GAME_MM)
void KaleidoScope_BeforeUpdateCustomMm(PlayState* play);
void KaleidoScope_AfterUpdateCustomMm(PlayState* play);
#endif

void KaleidoScope_UpdateWrapper(PlayState* play, KaleidoScopeUpdateFunc update)
{
    if (!KaleidoScope_Update(play))
    {
#if defined(GAME_MM)
        KaleidoScope_BeforeUpdateCustomMm(play);
#endif
        update(play);
#if defined(GAME_MM)
        KaleidoScope_AfterUpdateCustomMm(play);
#endif
    }
}
