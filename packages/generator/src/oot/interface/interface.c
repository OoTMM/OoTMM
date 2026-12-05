#include <combo.h>
#include <combo/dma.h>
#include <combo/player.h>
#include <combo/mask.h>
#include <combo/inventory.h>
#include <combo/oot/form_combat.h>

ALIGNED(16) static u32 sIconHeader[2];

u32 GetItemTexture(u32 slotId, u8 item, u32 index);

static void lookupMmIcon(u32 pbase, int index, u32* outAddr, u32* outSize)
{
    u32 unk;

    DMARomToRam(pbase | PI_DOM1_ADDR2, sIconHeader, 4);
    unk = sIconHeader[0];
    if (index == 0)
    {
        DMARomToRam((pbase + 4) | PI_DOM1_ADDR2, sIconHeader, 4);
        *outAddr = pbase + unk;
        *outSize = sIconHeader[0];
    }
    else
    {
        DMARomToRam((pbase + index * 4) | PI_DOM1_ADDR2, sIconHeader, 8);
        *outAddr = pbase + sIconHeader[0] + unk;
        *outSize = sIconHeader[1] - sIconHeader[0];
    }
}

void comboLoadMmIcon(void* dst, u32 iconBank, int iconId)
{
    DmaEntry entry;
    u32 iconAddr;
    u32 iconSize;

    if (!comboDmaLookup(&entry, iconBank | VROM_FOREIGN_OFFSET))
        return;
    lookupMmIcon(entry.pstart, iconId, &iconAddr, &iconSize);
    if (iconSize)
        Yaz0_Decompress(iconAddr, dst, iconSize);
}

void LoadIconItem24Oot(void* dst, int iconId)
{
    LoadFile(dst, 0x846000 + iconId * 0x900, 0x900);
}

void LoadIconItem24Mm(void* dst, int iconId)
{
    comboLoadMmIcon(dst, 0xa7bee0, iconId);
}

void LoadMmItemIcon(void* dst, int iconId)
{
    comboLoadMmIcon(dst, 0xa36c10, iconId);
}

void comboItemIcon(void* dst, int itemId)
{
    switch (itemId)
    {
    case ITEM_OOT_FORM_DEKU:
        LoadMmItemIcon(dst, ITEM_MM_MASK_DEKU);
        break;
    case ITEM_OOT_FORM_GORON:
        LoadMmItemIcon(dst, ITEM_MM_MASK_GORON);
        break;
    case ITEM_OOT_FORM_ZORA:
        LoadMmItemIcon(dst, ITEM_MM_MASK_ZORA);
        break;
    case ITEM_OOT_FORM_FIERCE_DEITY:
        LoadMmItemIcon(dst, ITEM_MM_MASK_FIERCE_DEITY);
        break;
    case ITEM_OOT_MASK_BLAST:
        LoadMmItemIcon(dst, ITEM_MM_MASK_BLAST);
        break;
    case ITEM_OOT_MASK_STONE:
        LoadMmItemIcon(dst, ITEM_MM_MASK_STONE);
        break;
    case ITEM_OOT_MASK_KAMARO:
        LoadMmItemIcon(dst, ITEM_MM_MASK_KAMARO);
        break;
    case ITEM_OOT_GREAT_FAIRY_SWORD:
         LoadMmItemIcon(dst, ITEM_MM_GREAT_FAIRY_SWORD);
         break;
    case ITEM_OOT_MAGIC_MUSHROOM:
        LoadMmItemIcon(dst, ITEM_MM_MAGIC_MUSHROOM);
        break;
    case ITEM_OOT_CHATEAU:
        LoadMmItemIcon(dst, ITEM_MM_CHATEAU);
        break;
    case ITEM_OOT_GOLD_DUST:
        LoadMmItemIcon(dst, ITEM_MM_GOLD_DUST);
        break;
    case ITEM_OOT_SEAHORSE:
        LoadMmItemIcon(dst, ITEM_MM_SEAHORSE);
        break;
    case ITEM_OOT_DEKU_PRINCESS:
        LoadMmItemIcon(dst, ITEM_MM_DEKU_PRINCESS);
        break;
    case ITEM_OOT_SPRING_WATER:
        LoadMmItemIcon(dst, ITEM_MM_SPRING_WATER);
        break;
    case ITEM_OOT_SPRING_WATER_HOT:
        LoadMmItemIcon(dst, ITEM_MM_SPRING_WATER_HOT);
        break;
    case ITEM_OOT_ZORA_EGG:
        LoadMmItemIcon(dst, ITEM_MM_ZORA_EGG);
        break;
    case ITEM_OOT_POWDER_KEG:
        LoadMmItemIcon(dst, ITEM_MM_POWDER_KEG);
        break;
    default:
        LoadFile(dst, 0x7bd000 + itemId * 0x1000, 0x1000);
        break;
    }
}

static void LoadCustomItemIconSlot(PlayState* play, int slot, int isInit)
{
    Player* link;
    void* dst;
    u8 itemId;

    dst = (*(char**)((char*)&play->interfaceCtx + 0x138)) + 0x1000 * slot;
    itemId = gSave.info.equips.buttonItems[slot];

    if (slot == 0 && !isInit && GET_PLAYER(play)->rideActor == NULL)
    {
        /* Masks can overwrite the B icon */
        link = GET_PLAYER(play);
        switch (link->mask)
        {
        case MASK_BLAST:
            comboItemIcon(dst, ITEM_OOT_MASK_BLAST);
            if (gBlastMaskDelayAcc)
                Grayscale(dst, 0x400);
            return;
        case MASK_KAMARO:
            comboItemIcon(dst, ITEM_OOT_MASK_KAMARO);
            return;
        }
    }

    if (itemId == ITEM_OOT_SWORD_KOKIRI)
    {
        switch (OotChildSword_GetEquippedVariant())
        {
            case 1:
                LoadMmItemIcon(dst, ITEM_MM_SWORD_RAZOR);
                return;
            case 2:
                LoadMmItemIcon(dst, ITEM_MM_SWORD_GILDED);
                return;
            case 0:
            default:
                break;
        }
    }

    comboItemIcon(dst, itemId);
}

static void LoadCustomItemIcon(PlayState* play, int slot, int isInit)
{
    LoadCustomItemIconSlot(play, slot, 0);
}

PATCH_FUNC(0x8006fb50, LoadCustomItemIcon);
PATCH_FUNC(0x8006fc00, LoadCustomItemIcon);

static void LoadCustomItemIcon_B(void)
{
    LoadCustomItemIconSlot(gPlay, 0, 1);
}

PATCH_CALL(0x800e1dbc, LoadCustomItemIcon_B);

static void LoadCustomItemIcon_C_Left(void)
{
    LoadCustomItemIconSlot(gPlay, 1, 1);
}

PATCH_CALL(0x800e1e20, LoadCustomItemIcon_C_Left);

static void LoadCustomItemIcon_C_Down(void)
{
    LoadCustomItemIconSlot(gPlay, 2, 1);
}

PATCH_CALL(0x800e1e54, LoadCustomItemIcon_C_Down);

static void LoadCustomItemIcon_C_Right(void)
{
    LoadCustomItemIconSlot(gPlay, 3, 1);
}

PATCH_CALL(0x800e1e88, LoadCustomItemIcon_C_Right);

void LoadEquipItemTexture(void)
{
    u32 tex;
    PlayState* play;
    PauseContext* pauseCtx;

    play = gPlay;
    pauseCtx = &play->pauseCtx;
    tex = GetItemTexture(pauseCtx->equipTargetSlot, pauseCtx->equipTargetItem, 0);

    if (!tex) return;

    OPEN_DISPS(play->state.gfxCtx);
    gDPLoadTextureBlock(OVERLAY_DISP++, tex, G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    CLOSE_DISPS();
}

static u8 sWaterEnabledButtons;
static u8 sMaskDisabledButtons;

static int waterItemsAllowed(PlayState* play, Player* p)
{
    return p && (p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
        !play->pauseCtx.state && !play->msgCtx.msgMode && !OotForm_CutsceneFrame() &&
        !p->csAction && !p->rideActor && !play->transitionTrigger && play->shootingGalleryStatus <= 1 &&
        !(p->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING | PLAYER_ACTOR_STATE_GET_ITEM |
          PLAYER_STATE1_21 | PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2 |
          PLAYER_ACTOR_STATE_CUTSCENE_FROZEN)) &&
        !(p->stateFlags2 & (PLAYER_STATE2_USING_OCARINA | PLAYER_STATE2_CRAWLING)) &&
        play->sceneId != SCE_OOT_FISHING_POND &&
        !(play->sceneId == SCE_OOT_BOMBCHU_BOWLING_ALLEY && Flags_GetSwitch(play, 0x38)) &&
        OotForm_CombatAction(play) != FORM_ACTION_WATER_FAIL;
}

void Interface_UpdateButtonsPart2Wrapper(PlayState* play)
{
    u8* ptr;
    u8 itemId;
    u8 buttons[3];
    u8 previousWaterButtons = sWaterEnabledButtons;
    u8 previousMaskButtons = sMaskDisabledButtons;

    if (gFormUpdateHud)
        gFormUpdateHud(play, 0);

    /* Undo our overrides before the native HUD checks for button changes. */
    sWaterEnabledButtons = 0;
    sMaskDisabledButtons = 0;
    for (int i = 0; i < 3; ++i)
    {
        if (previousWaterButtons & (1 << i))
            gSaveContext.buttonStatus[i + 1] = BTN_DISABLED;
        if (previousMaskButtons & (1 << i))
            gSaveContext.buttonStatus[i + 1] = BTN_ENABLED;
        ptr = &gSave.info.equips.buttonItems[i + 1];
        itemId = *ptr;
        buttons[i] = itemId;

        switch (itemId)
        {
        case ITEM_OOT_FORM_DEKU:
        case ITEM_OOT_FORM_GORON:
        case ITEM_OOT_FORM_ZORA:
        case ITEM_OOT_FORM_FIERCE_DEITY:
            *ptr = ITEM_OOT_BOMB;
            break;
        case ITEM_OOT_MASK_BLAST:
        case ITEM_OOT_MASK_KAMARO:
        case ITEM_OOT_MASK_STONE:
            *ptr = ITEM_OOT_KEATON_MASK;
            break;
        }
    }

    Interface_UpdateButtonsPart2(play);

    for (int i = 0; i < 3; ++i)
    {
        ptr = &gSave.info.equips.buttonItems[i + 1];
        *ptr = buttons[i];
        if (gSaveContext.buttonStatus[i + 1] == BTN_ENABLED &&
            ((gSave.age == AGE_ADULT && OotFormMaskAgeRequirement(*ptr) == AGE_CHILD) ||
             (*ptr == ITEM_OOT_FORM_FIERCE_DEITY && !comboFierceDeitySceneAllowed(play->sceneId))))
        {
            gSaveContext.buttonStatus[i + 1] = BTN_DISABLED;
            sMaskDisabledButtons |= 1 << i;
        }
    }

    if (sMaskDisabledButtons != previousMaskButtons && gSaveContext.hudVisibilityMode == 50)
    {
        gSaveContext.hudVisibilityMode = 0;
        Interface_ChangeHudVisibilityMode(50);
    }

    Player* p = GET_PLAYER(play);
    InterfaceContext* hud = &play->interfaceCtx;
    if (waterItemsAllowed(play, p))
    {
        for (int i = 0; i < 3; ++i)
        {
            u8 item = buttons[i];
            if (gSaveContext.buttonStatus[i + 1] != BTN_DISABLED || OotForm_ItemBlocked(item))
                continue;
            if (OotForm_CanUseMaskInWater(play, item) ||
                (OotPlayerForm() == ITEM_OOT_FORM_ZORA && !hud->restrictions.ocarina &&
                 (item == ITEM_OOT_OCARINA_FAIRY || item == ITEM_OOT_OCARINA_TIME)))
            {
                gSaveContext.buttonStatus[i + 1] = BTN_ENABLED;
                sWaterEnabledButtons |= 1 << i;
            }
        }
        if (sWaterEnabledButtons != previousWaterButtons)
        {
            gSaveContext.hudVisibilityMode = 0;
            Interface_ChangeHudVisibilityMode(50);
        }
    }

    if (gFormUpdateHud)
        gFormUpdateHud(play, 1);

    /* Fix for wrong tempB restores */
    if (EV_OOT_IS_SWORDLESS() && gSave.info.equips.buttonItems[0] == 0)
        gSave.info.equips.buttonItems[0] = ITEM_NONE;
}
