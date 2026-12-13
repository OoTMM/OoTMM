#ifndef OVL_EN_ISHI_H
#define OVL_EN_ISHI_H

#include <combo.h>
#include <combo/xflags.h>

#define ISHI_GET_SWITCH_FLAG_UPPER(thisx)  ((((thisx)->params) >> (12 - 2)) & (NBITS_TO_MASK(4) << 2))
#define ISHI_GET_SWITCH_FLAG_LOWER(thisx)  PARAMS_GET_U((thisx)->params, 6, 2)
#define ISHI_GET_SWITCH_FLAG(thisx) (ISHI_GET_SWITCH_FLAG_UPPER(thisx) | ISHI_GET_SWITCH_FLAG_LOWER(thisx))

typedef enum EnIshiType {
    /* 0x00 */ ROCK_SMALL,
    /* 0x01 */ ROCK_LARGE
} EnIshiType;

struct EnIshi;

typedef void (*EnIshiActionFunc)(struct EnIshi*, struct PlayState*);
typedef void (*EnIshiEffectSpawnFunc)(struct EnIshi*, struct PlayState*);
typedef void (*EnIshiDrawFunc)(struct EnIshi*, struct PlayState*);

typedef struct EnIshi {
    Actor               actor;
    EnIshiActionFunc    actionFunc;
    ColliderCylinder    collider;
    XflagID             xflag;
    u8                  spikeHitTimer;
} EnIshi; // size = 0x019C

#endif
