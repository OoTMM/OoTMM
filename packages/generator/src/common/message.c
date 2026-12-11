#include <combo.h>
#include <combo/message.h>
#include <combo/dma.h>

#if defined(GAME_OOT)
# define DUMMY_MSG 0xb4
#else
# define DUMMY_MSG 0x52
#endif

void Message_StartBlocking(PlayState* play)
{
    g.blockingMessage = 1;
    PlayerDisplayTextBox(play, DUMMY_MSG, NULL);
    Player_Freeze(play);
}

void Message_UpdateBlocking(PlayState* play)
{
    if (!g.blockingMessage)
        return;

    if (Message_GetState(&play->msgCtx) == TEXT_STATE_CLOSING)
    {
        g.blockingMessage = 0;
        Player_Unfreeze(play);
    }
    else
    {
        Player_Freeze(play);
    }
}

void Message_FindMessageNES(PlayState* play, u16 textId);

#if defined(GAME_OOT)
# define FAIRY_TEXT_BASE 0x0600
# define NATIVE_TEXT_VROM 0x92d000
# define FOREIGN_HINT_PAGE 0xb10000
# define LAST_FOREIGN_HINT TATL_HINT_ID_MUSHROOM
#else
# define FAIRY_TEXT_BASE 0x1900
# define NATIVE_TEXT_VROM 0xad1000
# define FOREIGN_HINT_PAGE 0x930000
# define LAST_FOREIGN_HINT NAVI_ENEMY_POE_WASTELAND
#endif

static EnemyHintRange* sEnemyHints;

int Message_IsEnemyHintActive(PlayState* play)
{
    Player* player = GET_PLAYER(play);
    if (!(player->stateFlags1 & PLAYER_ACTOR_STATE_TALKING))
        return 0;

    u16 textId = player->actor.messageId;
    if (play->msgCtx.msgMode != MSGMODE_NONE)
    {
#if defined(GAME_OOT)
        textId = play->msgCtx.textId;
#else
        textId = play->msgCtx.currentTextId;
#endif
    }
    return (textId & 0xff00) == FAIRY_TEXT_BASE;
}

EnemyHintRange* comboEnemyHintRanges(void)
{
    if (!sEnemyHints)
    {
        const u32 bytes = (LAST_FOREIGN_HINT + 1) * sizeof(*sEnemyHints);
        sEnemyHints = malloc(bytes);
        if (sEnemyHints)
            memset(sEnemyHints, 0, bytes);
    }
    return sEnemyHints;
}

static void findEnemyMessage(PlayState* play, u16 textId)
{
    u32 hint = textId - (FAIRY_TEXT_BASE + FOREIGN_ENEMY_HINT_BASE);
    if (hint <= LAST_FOREIGN_HINT && sEnemyHints && sEnemyHints[hint].size)
    {
        u32 vrom = VROM_FOREIGN_OFFSET | FOREIGN_HINT_PAGE | sEnemyHints[hint].offset;
        Font* font = &play->msgCtx.font;
#if defined(GAME_OOT)
        font->msgOffset = vrom - NATIVE_TEXT_VROM;
        font->msgLength = sEnemyHints[hint].size;
        font->charTexBuf[0] = 0x20;
#else
        font->messageStart = (u8*)(vrom - NATIVE_TEXT_VROM);
        font->messageEnd = (u8*)(u32)sEnemyHints[hint].size;
#endif
        return;
    }
    Message_FindMessageNES(play, textId);
}

#if defined(GAME_OOT)
PATCH_CALL(0x800dcc04, findEnemyMessage);
#else
PATCH_CALL(0x80151224, findEnemyMessage);
#endif
