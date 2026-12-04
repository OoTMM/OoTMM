#ifndef OOT_ZORA_FIN_H
#define OOT_ZORA_FIN_H

#include <combo.h>
#include <combo/player.h>

typedef enum {
    /* 0 */ ZORA_BOOMERANG_LEFT,
    /* 1 */ ZORA_BOOMERANG_RIGHT
} ZoraFinType;

struct ZoraFin;

typedef void (*ZoraFinActionFunc)(struct ZoraFin*, PlayState*);

typedef struct ZoraFin {
    Actor actor;
    ColliderQuad collider;
    Actor* moveTo;
    Actor* grabbed;
    u8 flightTimer;
    u8 spin;
    u8 turnTimer;
    s8 aimTimer;
    s32 effectIndex;
    WeaponInfo weaponInfo;
    ZoraFinActionFunc actionFunc;
} ZoraFin;

#endif // OOT_ZORA_FIN_H
