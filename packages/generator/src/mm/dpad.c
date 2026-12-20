#include <combo.h>
#include <combo/age.h>
#include <combo/dpad.h>
#include <combo/inventory.h>
#include <combo/player.h>

static MmSwordId sSword;
static MmShieldId sShield;

static void fillWeapons(DpadItems* items)
{
    u32 swords = 0;
    for (int id = MM_SWORD_KOKIRI; id < MM_SWORD_MAX; ++id)
    {
        if (MmSword_IsOwned(id) && comboCheckItemAgeReqMm(MmSword_GetItemId(id)) &&
            (id != MM_SWORD_RAZOR || gSave.info.playerData.swordHealth))
            swords |= 1 << id;
    }
    u32 shields = 0;
    for (int id = MM_SHIELD_DEKU; id < MM_SHIELD_MAX; ++id)
    {
        if (MmShield_IsOwned(id) && (id == MM_SHIELD_HYLIAN || comboCheckItemAgeReqMm(MmShield_GetItemId(id))))
            shields |= 1 << id;
    }
    MmShieldId current = MmShield_GetEquipped();
    sShield = Dpad_NextEquipment(shields, current, MM_SHIELD_MAX, 1);
    sSword = Dpad_NextEquipment(swords, MmSword_GetEquipped(), MM_SWORD_MAX, 0);
    items->unequipShield = sShield == current;
    items->pages[DPAD_WEAPONS][0] = MmShield_GetItemId(sShield);
    items->pages[DPAD_WEAPONS][1] = MmSword_GetItemId(sSword);
}

void Dpad_EquipWeapon(PlayState* play, int right)
{
    if (right)
    {
        if (sSword == MmSword_GetEquipped())
            return;
        MmSword_Equip(play, sSword);
    }
    else if (sShield == MmShield_GetEquipped())
        MmShield_Unequip(play);
    else
        MmShield_Equip(play, sShield);
    PlaySound(NA_SE_PL_CHANGE_ARMS);
}

u16 Dpad_IconKey(u8 item)
{
    if (item == ITEM_MM_SWORD_GIANTS_KNIFE && !MmSword_GetGiantsKnifeHealth())
        return 0x100 | item;
    return item;
}

void Dpad_FillItems(DpadItems* items)
{
    const u8* inv = gSave.info.inventory.items;
    items->up = inv[ITS_MM_MASK_DEKU];
    items->pages[DPAD_MASKS][0] = inv[ITS_MM_MASK_GORON];
    items->pages[DPAD_MASKS][1] = inv[ITS_MM_MASK_ZORA];
    items->down = inv[ITS_MM_OCARINA];

    if (gMmExtraItems.fierceDeityAdult & 2)
        items->pages[DPAD_ADULT_MASK][0] = ITEM_MM_MASK_ADULT;

    if (gMmExtraTrade.trade2 & (1 << XITEM_MM_TRADE2_BOOTS_IRON))
        items->pages[DPAD_BOOTS][0] = ITEM_MM_BOOTS_IRON;
    if (gMmExtraTrade.trade3 & (1 << XITEM_MM_TRADE3_BOOTS_HOVER))
        items->pages[DPAD_BOOTS][1] = ITEM_MM_BOOTS_HOVER;
}

void Dpad_FillExtraEquipment(DpadItems* items)
{
    fillWeapons(items);
    if (gMmExtraTrade.trade2 & (1 << XITEM_MM_TRADE2_TUNIC_GORON))
        items->pages[DPAD_TUNICS][0] = ITEM_MM_TUNIC_GORON;
    if (gMmExtraTrade.trade3 & (1 << XITEM_MM_TRADE3_TUNIC_ZORA))
        items->pages[DPAD_TUNICS][1] = ITEM_MM_TUNIC_ZORA;
}
