#ifndef OOT_EFFECT_SS_H
#define OOT_EFFECT_SS_H

#define EFFECT_SS_DUST                   0x00
#define EFFECT_SS_KIRAKIRA               0x01
#define EFFECT_SS_BOMB                   0x02
#define EFFECT_SS_BOMB2                  0x03
#define EFFECT_SS_BLAST                  0x04
#define EFFECT_SS_G_SPK                  0x05
#define EFFECT_SS_D_FIRE                 0x06
#define EFFECT_SS_BUBBLE                 0x07
#define EFFECT_SS_UNSET                  0x08
#define EFFECT_SS_DEKU_BUBBLE_SPLASH      EFFECT_SS_UNSET
#define EFFECT_SS_G_RIPPLE               0x09
#define EFFECT_SS_G_SPLASH               0x0A
#define EFFECT_SS_G_MAGMA                0x0B
#define EFFECT_SS_G_FIRE                 0x0C
#define EFFECT_SS_LIGHTNING              0x0D
#define EFFECT_SS_DT_BUBBLE              0x0E
#define EFFECT_SS_HAHEN                  0x0F
#define EFFECT_SS_STICK                  0x10
#define EFFECT_SS_SIBUKI                 0x11
#define EFFECT_SS_SIBUKI2                0x12
#define EFFECT_SS_G_MAGMA2               0x13
#define EFFECT_SS_STONE1                 0x14
#define EFFECT_SS_HITMARK                0x15
#define EFFECT_SS_FHG_FLASH              0x16
#define EFFECT_SS_K_FIRE                 0x17
#define EFFECT_SS_SOLDER_SRCH_BALL       0x18
#define EFFECT_SS_KAKERA                 0x19
#define EFFECT_SS_ICE_PIECE              0x1A
#define EFFECT_SS_EN_ICE                 0x1B
#define EFFECT_SS_FIRE_TAIL              0x1C
#define EFFECT_SS_EN_FIRE                0x1D
#define EFFECT_SS_EXTRA                  0x1E
#define EFFECT_SS_FCIRCLE                0x1F
#define EFFECT_SS_DEAD_DB                0x20
#define EFFECT_SS_DEAD_DD                0x21
#define EFFECT_SS_DEAD_DS                0x22
#define EFFECT_SS_DEAD_SOUND             0x23
#define EFFECT_SS_ICE_SMOKE              0x24

typedef struct
{
    Vec3f pos;
    CollisionPoly* poly;
    f32 charge;
} DekuBubbleSplashParams;

#endif
