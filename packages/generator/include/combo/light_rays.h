#ifndef COMBO_LIGHT_RAYS_H
#define COMBO_LIGHT_RAYS_H

#include <combo.h>

static inline s16 comboLightRaySlot(s16 id, u16 params)
{
    return id == ACTOR_EN_CLEAR_TAG && (params == 3 || params == 4) ? ACTOR_ENEMY_LIGHT_RAYS : id;
}

#endif
