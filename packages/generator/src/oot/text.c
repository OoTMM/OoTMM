#include <combo.h>
#include <combo/dma.h>
#include <combo/oot/form.h>
#include <combo/text.h>

int comboMultibyteCharSize(u8 c)
{
    switch (c)
    {
    case 0x05:
    case 0x13:
    case 0x0e:
    case 0x0c:
    case 0x1e:
    case 0x06:
    case 0x14:
    case 0x11:
        return 2;
    case 0x07:
    case 0x12:
        return 3;
    case 0x15:
        return 4;
    }
    return 1;
}

static int formMinigameOffer(PlayState* play)
{
    u16 id = play->msgCtx.textId;
    switch (play->sceneId)
    {
    case SCE_OOT_SHOOTING_GALLERY: return id == 0x2b;
    case SCE_OOT_BOMBCHU_BOWLING_ALLEY: return id == 0x18 || id == 0x1a;
    case SCE_OOT_FISHING_POND: return id == 0x407b || id == 0x4093;
    case SCE_OOT_GERUDO_VALLEY:
    case SCE_OOT_GERUDO_FORTRESS: return id == 0x6041;
    case SCE_OOT_LON_LON_RANCH:
        return id == 0x2030 || id == 0x2031 || id == 0x2038 || id == 0x205b ||
            id == 0x2002 || id == 0x2003;
    default: return 0;
    }
}

static u8 sFormMinigameRefused;

static int formMinigameMessageState(MessageContext* ctx)
{
    int state = Message_GetState(ctx);
    if (sFormMinigameRefused && state == TEXT_STATE_DONE)
    {
        ctx->choiceIndex = 1;
        return TEXT_STATE_CHOICE;
    }
    return state;
}
PATCH_CALL(0x809a0d84, formMinigameMessageState);
PATCH_CALL(0x80aade20, formMinigameMessageState);
PATCH_CALL(0x80a41b34, formMinigameMessageState);
PATCH_CALL(0x80a903a4, formMinigameMessageState);
PATCH_CALL(0x809c0b08, formMinigameMessageState);
PATCH_CALL(0x80b76754, formMinigameMessageState);

/* Instant text */
static int DisplayTextBox_LoadFile(u8* dst, u32 vromAddr, u32 size)
{
    u8 buffer[1024];
    int ret;
    u32 i;
    u8 c;
    int len;

    u8* start = dst;
    int foreign = (vromAddr & VROM_FOREIGN_OFFSET) != 0;
    sFormMinigameRefused = !foreign && OotPlayerForm() != ITEM_NONE && formMinigameOffer(gPlay);
    if (sFormMinigameRefused)
    {
        static const char refusal[] = TEXT_FAST "Take off that mask" TEXT_NL "before you play." TEXT_END;
        memcpy(dst, refusal, sizeof(refusal) - 1);
        gPlay->msgCtx.msgLength = sizeof(refusal) - 1;
        return 0;
    }
    if (!foreign && gPlay->sceneId == SCE_OOT_TREASURE_SHOP && Config_Flag(CFG_OOT_CHEST_GAME_DUNGEON_KEYS))
    {
        static const char offer[] = TEXT_FAST "Feeling lucky? I've got a" TEXT_NL
            "surprise for you!" TEXT_BB TEXT_FAST
            "Just " TEXT_COLOR_RED "10 Rupees" TEXT_CZ "! Care to" TEXT_NL
            "try your luck?" TEXT_NL TEXT_CHOICE2 TEXT_COLOR_GREEN "Yes" TEXT_NL "No" TEXT_CZ TEXT_END;
        static const char thanks[] = TEXT_FAST "Like your prize? Heh heh!" TEXT_NL
            "Good luck out there!" TEXT_END;
        if (gPlay->msgCtx.textId == 0x6d)
        {
            memcpy(dst, offer, sizeof(offer) - 1);
            gPlay->msgCtx.msgLength = sizeof(offer) - 1;
            return 0;
        }
        if (gPlay->msgCtx.textId == 0x704c)
        {
            memcpy(dst, thanks, sizeof(thanks) - 1);
            gPlay->msgCtx.msgLength = sizeof(thanks) - 1;
            return 0;
        }
    }
    ret = LoadFile(buffer, vromAddr, size);
    *dst++ = 8;

    i = foreign ? 11 : 0;
    while (i < size)
    {
        c = buffer[i++];
        if (foreign)
        {
            if (c == 0xbf)
            {
                *dst++ = 2;
                gPlay->msgCtx.msgLength = dst - start;
                break;
            }
            if (c < 0x10)
            {
                *dst++ = 5;
                *dst++ = c == 5 ? 0x44 : 0x40 + c;
                continue;
            }
            if (c == 0x13)
                continue;
            if (c == 0x11)
                c = 1;
            if (c == 0x12)
                c = 4;
        }
        if (c == 0x10)
        {
            *dst++ = 9;
        }
        *dst++ = c;
        len = comboMultibyteCharSize(c);
        while (len-- > 1)
            *dst++ = buffer[i++];
        if (c == 0x04)
        {
            *dst++ = 8;
        }
    }
    return ret;
}

PATCH_CALL(0x800dcc7c, DisplayTextBox_LoadFile);
