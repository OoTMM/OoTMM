#ifndef COMBO_DPAD_H
#define COMBO_DPAD_H

#include <combo/types.h>

#define DPF_ITEMS      0x01
#define DPF_EQUIP      0x02

typedef struct PlayState PlayState;

enum
{
    DPAD_MASKS,
    DPAD_WEAPONS,
#if defined(GAME_OOT)
    DPAD_TRADE,
#else
    DPAD_ADULT_MASK,
#endif
    DPAD_BOOTS,
    DPAD_TUNICS,
    DPAD_PAGE_COUNT,
};

typedef struct
{
    u8 up;
    u8 down;
    u8 pages[DPAD_PAGE_COUNT][2];
    u8 unequipShield;
} DpadItems;

void Dpad_FillItems(DpadItems* items);
void Dpad_FillExtraEquipment(DpadItems* items);
void Dpad_EquipWeapon(PlayState* play, int right);
u16  Dpad_IconKey(u8 item);
int  Dpad_NextEquipment(u32 owned, int equipped, int count, int shield);

void Dpad_Draw(PlayState* play);
void Dpad_Update(PlayState* play);
int  Dpad_Use(PlayState* play, int flags);
#if defined(GAME_OOT)
u8 Dpad_GetPressedFormMask(PlayState* play, u16 press);
#endif

#endif
