#include <combo.h>
#include <combo/player.h>
#include <combo/souls.h>

#include "combo/custom.h"
#include "combo/inventory.h"

extern const size_t customIconSize;

void Interface_LoadItemIconCustom(u32 vrom, s32 id, void* dst, size_t size)
{
    DmaEntry dma;
    if (id == ITEM_NONE)
    {
        bzero(dst, size);
        return;
    }
    if (id < ITEM_MM_CUSTOM_MIN)
    {
        LoadIcon(vrom, id, dst, size);
    }
    else
    {
        switch(id)
        {
        case ITEM_MM_MASK_ADULT:
            if (size >= customIconSize)
            {
                LoadFile(dst, CUSTOM_ADULT_MASK_ICON_ADDR, customIconSize);
            }
            else
            {
                void* src = comboCacheGetFile(CUSTOM_ADULT_MASK_ICON_ADDR);
                if (src)
                    memcpy(dst, src, size);
            }
            return;
        case ITEM_MM_SPELL_FIRE:
            id = ITEM_OOT_SPELL_FIRE;
            break;
        case ITEM_MM_SPELL_WIND:
            id = ITEM_OOT_SPELL_WIND;
            break;
        case ITEM_MM_SPELL_LOVE:
            id = ITEM_OOT_SPELL_LOVE;
            break;
        case ITEM_MM_BOOTS_IRON:
            id = ITEM_OOT_BOOTS_IRON;
            break;
        case ITEM_MM_BOOTS_HOVER:
            id = ITEM_OOT_BOOTS_HOVER;
            break;
        case ITEM_MM_TUNIC_GORON:
            id = ITEM_OOT_TUNIC_GORON;
            break;
        case ITEM_MM_TUNIC_ZORA:
            id = ITEM_OOT_TUNIC_ZORA;
            break;
        case ITEM_MM_HAMMER:
            id = ITEM_OOT_HAMMER;
            break;
        case ITEM_MM_BOOMERANG:
            id = ITEM_OOT_BOOMERANG;
            break;
        case ITEM_MM_RUTO_LETTER:
            id = ITEM_OOT_RUTO_LETTER;
            break;
        case ITEM_MM_SLINGSHOT:
            id = ITEM_OOT_SLINGSHOT;
            break;
        case ITEM_MM_MASK_GERUDO:
            id = ITEM_OOT_GERUDO_MASK;
            break;
        case ITEM_MM_MASK_SKULL:
            id = ITEM_OOT_SKULL_MASK;
            break;
        case ITEM_MM_MASK_SPOOKY:
            id = ITEM_OOT_SPOOKY_MASK;
            break;
        case ITEM_MM_SWORD_MASTER:
            id = ITEM_OOT_SWORD_MASTER;
            break;
        case ITEM_MM_SHIELD_DEKU:
            id = ITEM_OOT_SHIELD_DEKU;
            break;
        case ITEM_MM_SHIELD_HYLIAN:
            id = ITEM_OOT_SHIELD_HYLIAN;
            break;

        case ITEM_MM_SWORD_GIANTS_KNIFE:
            if (MmSword_GetGiantsKnifeHealth() == 0)
                id = ITEM_OOT_SWORD_KNIFE_BROKEN;
            else
                id = ITEM_OOT_SWORD_KNIFE_BIGGORON;
            break;

        case ITEM_MM_SWORD_BIGGORON:
            id = ITEM_OOT_SWORD_KNIFE_BIGGORON;
            break;
        }

        comboDmaLookupForeignId(&dma, 8);
        u32 textureFileAddress = dma.pstart;
        u32 textureOffset = 0x1000 * id;
        DMARomToRam((textureFileAddress + textureOffset) | PI_DOM1_ADDR2, dst, size);
    }
}

PATCH_CALL(0x80112BCC, Interface_LoadItemIconCustom)

void comboItemIcon(void* dst, int itemId)
{
    Interface_LoadItemIconCustom(0xa36c10, itemId, dst, 0x1000);
}

extern u32 gCustomIconAddr;

u32 Interface_GetCustomIconTexture(PlayState* play, PauseContext* pauseCtx)
{
    u32* gItemIcons = (u32*)0x801c1e6c;
    u32 texture;
    u16 item = pauseCtx->equipTargetItem;
    if (item < ITEM_MM_CUSTOM_MIN)
    {
        texture = gItemIcons[item];
    }
    else
    {
        u8 customItem = item - ITEM_MM_CUSTOM_MIN;
        texture = gCustomIconAddr + (customIconSize * customItem);
    }
    return texture;
}

extern s8 gPlayerFormCustomItemRestrictions[5][ITEM_MM_CUSTOM_USABLE_MAX - ITEM_MM_CUSTOM_MIN];

/* button and item are stored in SP10 and SP14 by HOOK_SAVE */
s8 Interface_GetItemRestriction(u8 playerForm, PlayState* play, s16* restoreHudVisibility, s32 nothing, u8 item, s16 button)
{
    if (item == ITEM_MM_MASK_GIANT && !comboHasSoulMm(GI_MM_SOUL_BOSS_TWINMOLD))
    {
        return 0;
    }

    if (item < ITEM_MM_CUSTOM_MIN)
    {
        return gPlayerFormItemRestrictions[playerForm][item];
    }

    switch (item)
    {
        case ITEM_MM_SWORD_MASTER:
        case ITEM_MM_SWORD_GIANTS_KNIFE:
        case ITEM_MM_SWORD_BIGGORON:
            return
                playerForm == MM_PLAYER_FORM_HUMAN
                    ? 1
                    : 0;
    }

    if (item == ITEM_MM_SPELL_WIND && play->interfaceCtx.restrictions.songOfSoaring)
        return 0;

    u8 customItem = item - ITEM_MM_CUSTOM_MIN;
    s8 result = gPlayerFormCustomItemRestrictions[playerForm][customItem];
    if (result < 0)
    {
        if (gSaveContext.buttonStatus[button] == 0xFF) /* BTN_DISABLED */
        {
            *restoreHudVisibility = 1;
            gSaveContext.buttonStatus[button] = 0; /* BTN_ENABLED */
        }
    }
    return result;
}

s32 Items_ShouldCheckItemUsabilityWhileSwimming(PlayState* play, u8 item)
{
    if (item == ITEM_MM_MASK_ZORA)
    {
        return 0;
    }

    Player* player = GET_PLAYER(play);
    if (player->transformation == MM_PLAYER_FORM_HUMAN)
    {
        switch (item)
        {
        case ITEM_MM_BOOTS_IRON:
        case ITEM_MM_BOOTS_HOVER:
        case ITEM_MM_TUNIC_ZORA:
        case ITEM_MM_TUNIC_GORON:
            return 0;
        case ITEM_MM_HOOKSHOT:
        case 0x11: /* Short Hookshot */
            return Player_GetEnvironmentalHazard(play) != PLAYER_ENV_HAZARD_UNDERWATER_FLOOR;
        }

        if (item >= ITEM_MM_BOTTLE_EMPTY && item <= ITEM_MM_CHATEAU)
        {
            return Player_GetEnvironmentalHazard(play) != PLAYER_ENV_HAZARD_UNDERWATER_FLOOR;
        }
    }
    return 1;
}

s32 Interface_ShouldStartHazardTimer(Player* player, s16 envHazard)
{
    return envHazard == PLAYER_ENV_HAZARD_HOTROOM
        || envHazard == PLAYER_ENV_HAZARD_UNDERWATER_FREE
        || (player->transformation != MM_PLAYER_FORM_ZORA && envHazard == PLAYER_ENV_HAZARD_UNDERWATER_FLOOR);
}

const static u8* gAmmoDigit0Tex = (u8*)0x02004aa0;

void Interface_CustomDrawAmmoCount(PlayState* play, s16 button, s16 alpha)
{
    static s16 sAmmoDigitsXPositions[] = { 162, 228, 250, 272 };
    static s16 sAmmoDigitsYPositions[] = { 35, 35, 51, 35 };
    u8 i;
    s16 ammo;
    s16 maxAmmo;

    OPEN_DISPS(play->state.gfxCtx);

    i = GET_CUR_FORM_BTN_ITEM(button);

    switch (i)
    {
    case ITEM_MM_BOMBCHU:
        ammo = gSave.info.inventory.ammo[ITS_MM_BOMBCHU];
        maxAmmo = gMaxBombchuMm;
        break;
    case ITEM_MM_SLINGSHOT:
        ammo = gMmExtraAmmo.slingshotSeeds;
        maxAmmo = kMaxSeeds[gMmSave.info.inventory.upgrades.bulletBag];
        break;
    default:
        return;
    }

    gDPPipeSync(OVERLAY_DISP++);

    if (button == 0 && gSaveContext.minigameState == 1) /* MINIGAME_STATUS_ACTIVE */
    {
        ammo = play->interfaceCtx.minigameAmmo;
    }
    else if (button == 0 && play->bButtonAmmoPlusOne > 1)
    {
        ammo = play->bButtonAmmoPlusOne - 1;
    }
    else if (ammo == maxAmmo)
    {
        gDPSetPrimColor(OVERLAY_DISP++, 0, 0, 120, 255, 0, alpha);
    }

    if (ammo == 0)
    {
        gDPSetPrimColor(OVERLAY_DISP++, 0, 0, 100, 100, 100, alpha);
    }

    i = 0;
    while (ammo >= 10)
    {
        i++;
        ammo -= 10;
    }

    if (i != 0)
    {
        OVERLAY_DISP = Gfx_TextureIA8(OVERLAY_DISP, ((u8*)gAmmoDigit0Tex + ((8 * 8) * i)), 8, 8,
                                        sAmmoDigitsXPositions[button], sAmmoDigitsYPositions[button], 8, 8, 1 << 10, 1 << 10);
    }

    OVERLAY_DISP = Gfx_TextureIA8(OVERLAY_DISP, ((u8*)gAmmoDigit0Tex + ((8 * 8) * ammo)), 8, 8,
                                    sAmmoDigitsXPositions[button] + 6, sAmmoDigitsYPositions[button], 8, 8, 1 << 10, 1 << 10);

    CLOSE_DISPS();
}

void Interface_DrawAmmoCountWrapper(PlayState* play, s16 button, s16 alpha)
{
    u8 item = GET_CUR_FORM_BTN_ITEM(button);
    switch (item)
    {
    case ITEM_MM_SLINGSHOT:
    case ITEM_MM_BOMBCHU:
        Interface_CustomDrawAmmoCount(play, button, alpha);
        break;
    case ITEM_MM_BOOMERANG:
        /* No ammo, draw nothing */
        break;
    default:
        Interface_DrawAmmoCount(play, button, alpha);
        break;
    }
}

PATCH_CALL(0x801181a4, Interface_DrawAmmoCountWrapper)
PATCH_CALL(0x801183e8, Interface_DrawAmmoCountWrapper)
PATCH_CALL(0x80118998, Interface_DrawAmmoCountWrapper)
PATCH_CALL(0x80118a94, Interface_DrawAmmoCountWrapper)
PATCH_CALL(0x80118b8c, Interface_DrawAmmoCountWrapper)
