#ifndef COMBO_DARK_LINK_H
#define COMBO_DARK_LINK_H

#include <combo.h>

Gfx* DarkLink_DrawModel(PlayState*, void**, Vec3s*, s32, void*, void*, Actor*, Gfx*);

static inline s32 DarkLink_CheckDamage(Player* player, PlayState* play, s32* floorType,
                                      s32 (*damage)(Player*, PlayState*))
{
    s32 saved = *floorType;
    if (saved != FLOOR_TYPE_2 && saved != FLOOR_TYPE_3)
        return damage(player, play);

    *floorType = FLOOR_TYPE_0;
    s32 result = damage(player, play);
    *floorType = saved;
    return result;
}

#endif
