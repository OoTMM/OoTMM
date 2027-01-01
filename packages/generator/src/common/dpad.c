#include <combo.h>
#include <combo/age.h>
#include <combo/dpad.h>
#include <combo/draw.h>
#include <combo/global.h>
#include <combo/mask.h>
#include <combo/player.h>
#if defined(GAME_OOT)
#include <combo/oot/form.h>
#endif

static DpadItems sItems;
static int sPage;
static int sHasItems;

static const int kDpadPosX = 275;
static const int kDpadPosY = 75;
static Color_RGB8 sDpadColor = { 0x60, 0x60, 0x60 };
EXPORT_SYMBOL(DPAD_COLOR, sDpadColor);
static u8 sDpadEquipment;
EXPORT_SYMBOL(DPAD_EQUIPMENT, sDpadEquipment);

#define ICON_SIZE 0x1000
static void* sIconBuffer;
static u16 sIconKeys[6] = { ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE, ITEM_NONE };

static int hasPage(int page)
{
    return sItems.pages[page][0] != ITEM_NONE || sItems.pages[page][1] != ITEM_NONE;
}

static int nextPage(int page, int step)
{
    for (page += step; page >= 0 && page < DPAD_PAGE_COUNT; page += step)
    {
        if (hasPage(page))
            break;
    }
    return page;
}

void Dpad_Update(PlayState* play)
{
    memset(&sItems, ITEM_NONE, sizeof(sItems));
    Dpad_FillItems(&sItems);
    if (sDpadEquipment)
        Dpad_FillExtraEquipment(&sItems);
    if (!hasPage(sPage))
    {
        int page = nextPage(sPage, 1);
        if (page == DPAD_PAGE_COUNT)
            page = nextPage(sPage, -1);
        sPage = page < 0 ? DPAD_MASKS : page;
    }
    sHasItems = hasPage(sPage) || sItems.up != ITEM_NONE || sItems.down != ITEM_NONE;
}

int Dpad_NextEquipment(u32 owned, int equipped, int count, int shield)
{
    for (int id = equipped + 1; id < count; ++id)
    {
        if (owned & (1u << id))
            return id;
    }
    if (shield && equipped && (owned & (1u << equipped)))
        return equipped;
    for (int id = 1; id <= equipped; ++id)
    {
        if (owned & (1u << id))
            return id;
    }
    return 0;
}

static int canShowDpad(void)
{
    return sHasItems && !gSaveContext.gameMode && gSaveContext.minigameState != 1;
}

static int canUseDpad(PlayState* play)
{
    Player* link = GET_PLAYER(play);
    return link && canShowDpad() && !(link->stateFlags1 & (PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2 |
        PLAYER_ACTOR_STATE_EPONA | PLAYER_ACTOR_STATE_USE_ITEM | PLAYER_ACTOR_STATE_CUTSCENE_FROZEN |
        PLAYER_ACTOR_STATE_GET_ITEM | PLAYER_ACTOR_STATE_DEATH | PLAYER_ACTOR_STATE_TRANSITION | PLAYER_ACTOR_STATE_TRANSFORM));
}

static int canUseItem(PlayState* play, u8 item, int page)
{
    Player* link = GET_PLAYER(play);
    if (!link || item == ITEM_NONE)
        return 0;
#if defined(GAME_OOT)
    if (OotForm_ItemBlocked(item))
        return 0;
    if (page == DPAD_WEAPONS && (play->shootingGalleryStatus || play->bombchuBowlingStatus ||
        gSave.info.equips.buttonItems[0] == ITEM_OOT_FISHING_POLE))
        return 0;
    if (page == DPAD_MASKS && ((gSave.age == AGE_ADULT && OotFormMaskAgeRequirement(item) == AGE_CHILD) ||
        !OotForm_MaskAllowed(play, item)))
        return 0;
    if (page == DPAD_TRADE && play->interfaceCtx.restrictions.tradeItems)
    {
        int bossRoom = (play->sceneId >= SCE_OOT_LAIR_GOHMA && play->sceneId <= SCE_OOT_LAIR_GANONDORF) ||
                       play->sceneId == SCE_OOT_GANON_BATTLE_ARENA;
        int mask = (item >= ITEM_OOT_KEATON_MASK && item <= ITEM_OOT_MASK_OF_TRUTH) ||
                   item == ITEM_OOT_MASK_BLAST || item == ITEM_OOT_MASK_STONE || item == ITEM_OOT_MASK_KAMARO;
        if (!bossRoom || !mask)
            return 0;
    }
    if ((item == ITEM_OOT_OCARINA_FAIRY || item == ITEM_OOT_OCARINA_TIME) && play->interfaceCtx.restrictions.ocarina)
        return 0;
#else
    if (item != ITEM_MM_SHIELD_HYLIAN && !comboCheckItemAgeReqMm(item))
        return 0;
    if (gSave.equippedMask == MASK_GIANT || (link->stateFlags3 & (1 << 22)) || (link->stateFlags1 & (1 << 5)))
        return 0;
    if (page == DPAD_ADULT_MASK && (link->transformation != MM_PLAYER_FORM_HUMAN || link->underwaterTimer))
        return 0;
    if ((page == DPAD_WEAPONS || page == DPAD_BOOTS || page == DPAD_TUNICS) && link->transformation != MM_PLAYER_FORM_HUMAN)
        return 0;
    if (page == DPAD_WEAPONS && play->bButtonAmmoPlusOne)
        return 0;
#endif
    int inWater = (link->stateFlags1 & PLAYER_ACTOR_STATE_WATER) || (page == DPAD_MASKS && link->underwaterTimer);
    if (page == DPAD_BOOTS || page == DPAD_TUNICS || !inWater)
        return 1;
#if defined(GAME_OOT)
    return item == ITEM_OOT_FORM_ZORA || (OotPlayerForm() == ITEM_OOT_FORM_ZORA &&
        (item == ITEM_OOT_OCARINA_FAIRY || item == ITEM_OOT_OCARINA_TIME));
#else
    return item == ITEM_MM_MASK_ZORA || (gSave.playerForm == MM_PLAYER_FORM_ZORA &&
        (item == ITEM_MM_OCARINA_FAIRY || item == ITEM_MM_OCARINA_OF_TIME));
#endif
}

static void drawItem(PlayState* play, Gfx** gfx, int slot, u8 item, int page, float dx, float dy, int preview)
{
    if (item == ITEM_NONE)
        return;
    u16 key = Dpad_IconKey(item);
    if (key != sIconKeys[slot])
    {
        void* dst = (char*)sIconBuffer + slot * ICON_SIZE;
#if defined(GAME_OOT)
        if (key & 0x100)
            LoadMmItemIcon(dst, key & 0xff);
        else
#endif
            comboItemIcon(dst, item);
        sIconKeys[slot] = key;
    }

    u8 alpha = play->interfaceCtx.healthAlpha;
    u8 brightness = 0xff;
    if (!canUseItem(play, item, page))
    {
        brightness = 0x80;
        alpha /= 2;
    }
    if (page == DPAD_WEAPONS && dx < 0 && sItems.unequipShield)
        brightness = 0x60;
    if (preview)
        alpha /= 2;
    float scale = preview ? 0.3f : 0.4f;
    float x = kDpadPosX + 8.f + dx * 12.8f - 16.f * scale;
    float y = kDpadPosY + 8.f + dy * 12.8f - 16.f * scale;
    gDPSetPrimColor((*gfx)++, 0, 0x80, brightness, brightness, brightness, alpha);
    Draw_Blit2D_RGBA32(gfx, 0x07000000 | (slot * ICON_SIZE), 32, 32, x, y, scale);
}

void Dpad_Draw(PlayState* play)
{
    if (!canShowDpad())
        return;
    if (!sIconBuffer)
        sIconBuffer = malloc(ARRAY_COUNT(sIconKeys) * ICON_SIZE);
    if (!sIconBuffer)
        return;

    OPEN_DISPS(play->state.gfxCtx);
    gDPPipeSync(OVERLAY_DISP++);
    gSPSegment(OVERLAY_DISP++, 0x06, g.customKeep);
    gSPSegment(OVERLAY_DISP++, 0x07, sIconBuffer);
    gDPSetPrimColor(OVERLAY_DISP++, 0, 0x80, sDpadColor.r, sDpadColor.g, sDpadColor.b, play->interfaceCtx.healthAlpha);
    Draw_Init2D(&OVERLAY_DISP);
#ifndef OOTMM_OPTIMIZATIONS
    Draw_Blit2D_RGBA16(&OVERLAY_DISP, 0x06000000, 32, 32, kDpadPosX, kDpadPosY, 0.5f);
#else
    gDPPipeSync(OVERLAY_DISP++);
    gDPSetTextureLUT(OVERLAY_DISP++, G_TT_RGBA16);
    gDPLoadTLUT_pal256(OVERLAY_DISP++, 0x06000400);
    gDPLoadTextureBlock(OVERLAY_DISP++, 0x06000000, G_IM_FMT_CI, G_IM_SIZ_8b, 32, 32, 0,
        G_TX_WRAP, G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    gSPTextureRectangle(OVERLAY_DISP++, kDpadPosX*4, kDpadPosY*4, (kDpadPosX+16)*4,
        (kDpadPosY+16)*4, 0, 0, 0, 2048, 2048);
    gDPPipeSync(OVERLAY_DISP++);
    gDPSetTextureLUT(OVERLAY_DISP++, G_TT_NONE);
#endif

    for (int step = -1; step <= 1; ++step)
    {
        int page = step ? nextPage(sPage, step) : sPage;
        int slot = 2 * (step + 1);
        if (page < 0)
            drawItem(play, &OVERLAY_DISP, slot, sItems.up, DPAD_MASKS, 0, -1, 0);
        else if (page == DPAD_PAGE_COUNT)
            drawItem(play, &OVERLAY_DISP, slot, sItems.down, -1, 0, 1, 0);
        else
        {
            float dx = step ? 0.5f : 1.f;
            drawItem(play, &OVERLAY_DISP, slot, sItems.pages[page][0], page, -dx, step, step != 0);
            drawItem(play, &OVERLAY_DISP, slot + 1, sItems.pages[page][1], page, dx, step, step != 0);
        }
    }
    CLOSE_DISPS();
}

static u8 pressedItem(u16 press, int* page, int* right, int* destination)
{
    *page = sPage;
    *destination = sPage;
    *right = 0;
    if (press & (U_JPAD | D_JPAD))
    {
        int up = !!(press & U_JPAD);
        int next = nextPage(sPage, up ? -1 : 1);
        if (next >= 0 && next < DPAD_PAGE_COUNT)
        {
            *destination = next;
            return ITEM_NONE;
        }
        *page = up ? DPAD_MASKS : -1;
        return up ? sItems.up : sItems.down;
    }
    *right = !(press & L_JPAD);
    return sItems.pages[sPage][*right];
}

#if defined(GAME_OOT)
u8 Dpad_GetPressedFormMask(PlayState* play, u16 press)
{
    int page, right, destination;
    if (!(press & (U_JPAD | D_JPAD | L_JPAD | R_JPAD)) || !canUseDpad(play))
        return ITEM_NONE;
    u8 item = pressedItem(press, &page, &right, &destination);
    return page == DPAD_MASKS && canUseItem(play, item, page) ? item : ITEM_NONE;
}
#endif

int Dpad_Use(PlayState* play, int flags)
{
    u16 press = play->state.input[0].press.button;
    if (!(press & (U_JPAD | D_JPAD | L_JPAD | R_JPAD)) || !canUseDpad(play))
        return 0;
    int page, right, destination;
    u8 item = pressedItem(press, &page, &right, &destination);
    if (flags & DPF_EQUIP)
        sPage = destination;
    int required = (page == DPAD_BOOTS || page == DPAD_TUNICS) ? DPF_EQUIP : DPF_ITEMS;
    if ((flags & required) && canUseItem(play, item, page))
    {
        if (page == DPAD_WEAPONS)
        {
            Dpad_EquipWeapon(play, right);
            Dpad_Update(play);
        }
        else
            Player_UseItem(play, GET_PLAYER(play), item);
    }
    return 1;
}
