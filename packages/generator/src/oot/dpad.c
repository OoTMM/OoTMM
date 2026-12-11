#include <combo.h>
#include <combo/age.h>
#include <combo/config.h>
#include <combo/dpad.h>
#include <combo/inventory.h>
#include <combo/player.h>

static MmSwordId sSword;
static MmShieldId sShield;

static MmSwordId equippedSword(void)
{
    switch (gSave.info.equips.equipment.swords)
    {
    case 1: return MM_SWORD_KOKIRI + OotChildSword_GetEquippedVariant();
    case 2: return MM_SWORD_MASTER;
    case 3: return gSave.info.isBiggoronSword ? MM_SWORD_BIGGORON : MM_SWORD_GIANTS_KNIFE;
    default: return MM_SWORD_NONE;
    }
}

static MmShieldId equippedShield(void)
{
    switch (gSave.info.equips.equipment.shields)
    {
    case 1: return OotChildShield_GetEquippedVariant() == OOT_CHILD_SHIELD_HERO ? MM_SHIELD_HERO : MM_SHIELD_DEKU;
    case 2: return MM_SHIELD_HYLIAN;
    case 3: return MM_SHIELD_MIRROR;
    default: return MM_SHIELD_NONE;
    }
}

static void fillWeapons(DpadItems* items)
{
    static const u8 swordItems[MM_SWORD_MAX] = {
        ITEM_NONE, ITEM_OOT_SWORD_KOKIRI, ITEM_OOT_SWORD_KOKIRI, ITEM_OOT_SWORD_KOKIRI,
        ITEM_OOT_SWORD_MASTER, ITEM_OOT_SWORD_KNIFE_BIGGORON, ITEM_OOT_SWORD_KNIFE_BIGGORON,
    };
    static const u8 shieldItems[MM_SHIELD_MAX] = {
        ITEM_NONE, ITEM_OOT_SHIELD_DEKU, ITEM_OOT_SHIELD_HERO, ITEM_OOT_SHIELD_HYLIAN, ITEM_OOT_SHIELD_MIRROR,
    };
    int child = gSave.age == AGE_CHILD;
    int ageless = Config_Flag(CFG_OOT_AGELESS_SWORDS);
    u32 swords = (child || ageless) ? (OotChildSword_GetOwnedMask() << MM_SWORD_KOKIRI) : 0;
    if (!child || ageless)
    {
        u8 owned = gSave.info.inventory.equipment.swords;
        if (owned & EQ_OOT_SWORD_MASTER)
            swords |= 1 << MM_SWORD_MASTER;
        if (owned & (EQ_OOT_SWORD_KNIFE | EQ_OOT_SWORD_KNIFE_BROKEN))
            swords |= 1 << (gSave.info.isBiggoronSword ? MM_SWORD_BIGGORON : MM_SWORD_GIANTS_KNIFE);
    }
    u32 shields = 0;
    ageless = Config_Flag(CFG_OOT_AGELESS_SHIELDS);
    for (int id = MM_SHIELD_DEKU; id < MM_SHIELD_MAX; ++id)
    {
        if (!ageless && ((child && id == MM_SHIELD_MIRROR) || (!child && id <= MM_SHIELD_HERO)))
            continue;
        if (OotShield_IsOwned(id))
            shields |= 1 << id;
    }
    MmShieldId current = equippedShield();
    sShield = Dpad_NextEquipment(shields, current, MM_SHIELD_MAX, 1);
    sSword = Dpad_NextEquipment(swords, equippedSword(), MM_SWORD_MAX, 0);
    items->unequipShield = sShield == current;
    items->pages[DPAD_WEAPONS][0] = shieldItems[sShield];
    items->pages[DPAD_WEAPONS][1] = sSword == MM_SWORD_GIANTS_KNIFE && !gSave.info.playerData.swordHealth ?
        ITEM_OOT_SWORD_KNIFE_BROKEN : swordItems[sSword];
}

void Dpad_EquipWeapon(PlayState* play, int right)
{
    if (right)
    {
        if (sSword == equippedSword())
            return;
        if (sSword <= MM_SWORD_GILDED)
        {
            gOotChildSwordVariant = gOotChildSwordEquippedVariant = sSword - MM_SWORD_KOKIRI;
            gSave.info.equips.equipment.swords = 1;
        }
        else
            gSave.info.equips.equipment.swords = sSword == MM_SWORD_MASTER ? 2 : 3;
        ReloadSword(play);
    }
    else if (sShield == equippedShield())
        gSave.info.equips.equipment.shields = 0;
    else if (sShield <= MM_SHIELD_HERO)
    {
        gOotChildShieldVariant = gOotChildShieldEquippedVariant = sShield - MM_SHIELD_DEKU;
        gSave.info.equips.equipment.shields = 1;
    }
    else
        gSave.info.equips.equipment.shields = sShield == MM_SHIELD_HYLIAN ? 2 : 3;
    UpdateEquipment(play, GET_PLAYER(play));
    PlaySound(0x835);
}

u16 Dpad_IconKey(u8 item)
{
    if (item == ITEM_OOT_SHIELD_HERO)
        return 0x100 | ITEM_MM_SHIELD_HERO;
    if (item == ITEM_OOT_SWORD_KOKIRI && sSword == MM_SWORD_RAZOR)
        return 0x100 | ITEM_MM_SWORD_RAZOR;
    if (item == ITEM_OOT_SWORD_KOKIRI && sSword == MM_SWORD_GILDED)
        return 0x100 | ITEM_MM_SWORD_GILDED;
    return item;
}

static u8 formMask(u8 item, int slot, int config)
{
    return Config_Flag(config) && (gOotExtraAmmo.spellMaskSlots[slot >> 2] & (1 << (slot & 3))) ? item : ITEM_NONE;
}

void Dpad_FillItems(DpadItems* items)
{
    items->up = formMask(ITEM_OOT_FORM_DEKU, XITEM_OOT_DIN_DEKU, CFG_OOT_TRANSFORM_DEKU);
    items->pages[DPAD_MASKS][0] = formMask(ITEM_OOT_FORM_GORON, XITEM_OOT_FARORE_GORON, CFG_OOT_TRANSFORM_GORON);
    items->pages[DPAD_MASKS][1] = formMask(ITEM_OOT_FORM_ZORA, XITEM_OOT_NAYRU_ZORA, CFG_OOT_TRANSFORM_ZORA);
    items->down = gSave.info.inventory.items[ITS_OOT_OCARINA];

    int child = gSave.age == AGE_CHILD;
    int tradeSlot = child || Config_Flag(CFG_OOT_AGELESS_CHILD_TRADE) ? ITS_OOT_TRADE_CHILD : ITS_OOT_TRADE_ADULT;
    u8 trade = gSave.info.inventory.items[tradeSlot];
    if (!comboIsTradeBottleOot(trade))
        items->pages[DPAD_TRADE][0] = trade;

    if (!child || Config_Flag(CFG_OOT_AGELESS_BOOTS))
    {
        if (gSave.info.inventory.equipment.boots & EQ_OOT_BOOTS_IRON)
            items->pages[DPAD_BOOTS][0] = ITEM_OOT_BOOTS_IRON;
        if (gSave.info.inventory.equipment.boots & EQ_OOT_BOOTS_HOVER)
            items->pages[DPAD_BOOTS][1] = ITEM_OOT_BOOTS_HOVER;
    }
}

void Dpad_FillExtraEquipment(DpadItems* items)
{
    fillWeapons(items);
    if (gSave.age != AGE_CHILD || Config_Flag(CFG_OOT_AGELESS_TUNICS))
    {
        if (gSave.info.inventory.equipment.tunics & EQ_OOT_TUNIC_GORON)
            items->pages[DPAD_TUNICS][0] = ITEM_OOT_TUNIC_GORON;
        if (gSave.info.inventory.equipment.tunics & EQ_OOT_TUNIC_ZORA)
            items->pages[DPAD_TUNICS][1] = ITEM_OOT_TUNIC_ZORA;
    }
}
