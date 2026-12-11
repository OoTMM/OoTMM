#include <combo.h>
#include <combo/age.h>
#include <combo/inventory.h>
#include <combo/item.h>
#include <combo/player.h>
#include <combo/config.h>

int Age_GetStarting(void)
{
    return Config_Flag(CFG_OOT_START_ADULT) ? AGE_ADULT : AGE_CHILD;
}

static void Age_SwapFaroreOot(void)
{
    OotFaroreWind* current;
    OotFaroreWind* prev;
    OotFaroreWind tmp;

    current = Age_GetFaroreOot(gOotSave.age);
    prev = Age_GetFaroreOot(1 - gOotSave.age);

    memcpy(&tmp, current, sizeof(tmp));
    memcpy(current, prev, sizeof(tmp));
    memcpy(prev, &tmp, sizeof(tmp));
}

OotFaroreWind* Age_GetFaroreOot(int age)
{
    OotFaroreWind* current = &gOotSave.info.fw;

    if (age == gOotSave.age)
        return current;

    return current - 1;
}

static void Age_SwapEquipmentOot(void)
{
    OotItemEquips* prevAge;
    OotItemEquips* nextAge;
    u8 item;

    if (gOotSave.age == AGE_ADULT)
    {
        prevAge = &gOotSave.info.adultEquips;
        nextAge = &gOotSave.info.childEquips;
    }
    else
    {
        prevAge = &gOotSave.info.childEquips;
        nextAge = &gOotSave.info.adultEquips;
    }

    memcpy(prevAge, &gOotSave.info.equips, sizeof(*prevAge));
    if (EV_OOT_IS_SWORDLESS())
        prevAge->buttonItems[0] = ITEM_NONE;
    memcpy(&gOotSave.info.equips, nextAge, sizeof(*nextAge));

    /* Reload bottles */
    for (int i = 0; i < 3; ++i)
    {
        item = gOotSave.info.equips.buttonItems[i + 1];
        if ((item >= ITEM_OOT_BOTTLE_EMPTY && item <= ITEM_OOT_POE) || comboIsTradeBottleOot(item))
            item = gOotSave.info.inventory.items[gOotSave.info.equips.cButtonSlots[i]];
        gOotSave.info.equips.buttonItems[i + 1] = item;
    }

    /* Fix sword */
    if (gOotSave.info.equips.buttonItems[0] == ITEM_NONE)
        EV_OOT_SET_SWORDLESS();
    else
        EV_OOT_UNSET_SWORDLESS();

    /* Fix shield, if opposite age lost it */
    if (gOotSave.info.equips.equipment.shields && !(gOotSave.info.inventory.equipment.shields & (1 << (gOotSave.info.equips.equipment.shields - 1))))
        gOotSave.info.equips.equipment.shields = 0;
}


static void Age_SwapEquipmentMm(void)
{
    MmHumanAgeLoadout* curAge;
    MmHumanAgeLoadout* newAge;

    curAge = &gSharedCustomSave.mm.humanAgeLoadouts[gMmSave.linkAge];
    newAge = &gSharedCustomSave.mm.humanAgeLoadouts[1 - gMmSave.linkAge];

    /* Save current equips */
    for (int i = EQUIP_SLOT_C_LEFT; i <= EQUIP_SLOT_C_RIGHT; ++i)
    {
        curAge->buttonItems[i] = gMmSave.info.itemEquips.buttonItems[0][i];
        curAge->cButtonSlots[i] = gMmSave.info.itemEquips.cButtonSlots[0][i];
    }
    curAge->boots = gMmSave.info.itemEquips.boots;
    curAge->tunic = gMmSave.info.itemEquips.tunic;

    /* Validate new age logical equipment */
    if (newAge->sword != MM_SWORD_NONE && !MmSword_IsOwned((MmSwordId)newAge->sword))
        newAge->sword = MM_SWORD_NONE;

    if (newAge->shield != MM_SHIELD_NONE && !MmShield_IsOwned((MmShieldId)newAge->shield))
        newAge->shield = MM_SHIELD_NONE;

    /* Load new equips */
    for (int i = EQUIP_SLOT_C_LEFT; i <= EQUIP_SLOT_C_RIGHT; ++i)
    {
        gMmSave.info.itemEquips.buttonItems[0][i] = newAge->buttonItems[i];
        gMmSave.info.itemEquips.cButtonSlots[0][i] = newAge->cButtonSlots[i];
    }
    gMmSave.info.itemEquips.boots = newAge->boots;
    gMmSave.info.itemEquips.tunic = newAge->tunic;

    /* Reload bottles */
    for (int i = EQUIP_SLOT_C_LEFT; i <= EQUIP_SLOT_C_RIGHT; ++i)
    {
        u8 slot = gMmSave.info.itemEquips.cButtonSlots[0][i];
        if (slot >= ITS_MM_BOTTLE && slot <= ITS_MM_BOTTLE6)
            gMmSave.info.itemEquips.buttonItems[0][i] = gMmSave.info.inventory.items[slot];
    }
}

static void Age_OnChangeOot(void)
{
    gSharedCustomSave.oot.playerForm = 0;
    Age_SwapFaroreOot();
    Age_SwapEquipmentOot();
#if defined(GAME_OOT)
    if (Config_Flag(CFG_MM_CROSS_AGE))
    {
        gMmSave.equippedMask = 0;
        gSharedCustomSave.mm.customMask = 0;
    }
#endif
}

#if defined(GAME_OOT)
PATCH_FUNC(0x8006f804, Age_OnChangeOot);
#endif

static void Age_OnChangeMm(void)
{
    Age_SwapEquipmentMm();
}

void Age_SetRawOot(PlayState* play, int age)
{
    if (gOotSave.age == age)
        return;

#if defined(GAME_OOT)
    /* Defer on next load if possible */
    if (play)
    {
        play->linkAgeOnLoad = age;
        return;
    }
#endif

    Age_OnChangeOot();
    gOotSave.age = age;
}

void Age_SetRawMm(PlayState* play, int age)
{
    if (gMmSave.linkAge == age)
        return;

    Age_OnChangeMm();
    gMmSave.linkAge = age;
    MmSword_RefreshNativeEquip(NULL);
    MmShield_RefreshNativeEquip(NULL);
}

void Age_SetOot(PlayState* play, int age)
{
    Age_SetRawOot(play, age);
    if (Config_Flag(CFG_MM_CROSS_AGE))
        Age_SetRawMm(play, age);
}

void Age_SwapOot(PlayState* play)
{
    Age_SetOot(play,  1 - gOotSave.age);
}

void Age_SetMm(PlayState* play, int age)
{
    Age_SetRawMm(play, age);
    if (Config_Flag(CFG_MM_CROSS_AGE))
        Age_SetRawOot(play, age);
}

void Age_SwapMm(PlayState* play)
{
    Age_SetMm(play,  1 - gMmSave.linkAge);
}

int comboCheckAgeReq(ComboAgeReq req)
{
    switch (req)
    {
    case COMBO_AGE_REQ_ADULT:
        return comboIsLinkAdult();

    case COMBO_AGE_REQ_CHILD:
        return !comboIsLinkAdult();

    default:
        return 1;
    }
}


ComboAgeReq comboGetItemAgeReqMm(u8 item)
{
    u8 packed;

    if (item == ITEM_NONE)
        return COMBO_AGE_REQ_NONE;
    packed = gComboConfig.mmAgeRequirements[item >> 2];
    return (ComboAgeReq)((packed >> ((item & 3) * 2)) & 3);
}

int comboCheckStrengthAgeReqMm(void)
{
    return comboCheckAgeReq((ComboAgeReq)gComboConfig.mmStrengthAgeRequirement);
}

int comboCheckItemAgeReqMm(u8 item)
{
    return comboCheckAgeReq(
        comboGetItemAgeReqMm(item));
}


ComboAgeReq comboGetItemAgeReqOot(u8 item)
{
    (void)item;
    return COMBO_AGE_REQ_NONE;
}


int comboCheckItemAgeReqOot(u8 item)
{
    return comboCheckAgeReq(
        comboGetItemAgeReqOot(item));
}


#if defined(GAME_MM)
int comboCheckSlotAgeReqMm(u16 slot)
{
    u8* itemPtr;
    u8 item;
    u32 flags;
    const u8* table;
    u32 tableSize;

    if (slot > ITS_MM_MASK_FIERCE_DEITY)
        return 1;

    if (comboGetSlotExtras(slot, &itemPtr, &flags, &table, &tableSize) >= 0)
        item = *itemPtr;
    else
        item = gMmSave.info.inventory.items[slot];

    return comboCheckItemAgeReqMm(item);
}
#endif
