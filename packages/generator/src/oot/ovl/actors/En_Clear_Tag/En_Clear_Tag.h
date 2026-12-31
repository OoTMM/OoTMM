#ifndef OVL_EN_CLEAR_TAG_H
#define OVL_EN_CLEAR_TAG_H

#include <combo.h>
#include <combo/clear_tag.h>

struct EnClearTag;

#define CLEAR_TAG_PARAMS(type) (type)

typedef enum {
    /* 0x00 */ CLEAR_TAG_SMALL_EXPLOSION,
    /* 0x01 */ CLEAR_TAG_LARGE_EXPLOSION,
    /* 0x02 */ CLEAR_TAG_POP,
    /* 0x03 */ CLEAR_TAG_SMALL_LIGHT_RAYS,
    /* 0x04 */ CLEAR_TAG_LARGE_LIGHT_RAYS,
    /* 0x23 */ CLEAR_TAG_SPLASH = 35,
    /* 0xC8 */ CLEAR_TAG_SMOKE = 200
} ClearTagType;

#endif // OVL_EN_CLEAR_TAG_H
