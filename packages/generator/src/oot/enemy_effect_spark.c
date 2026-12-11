#include <combo.h>
#include <combo/enemy_debris.h>
#include <combo/patch.h>

typedef struct
{
    Vec3s position;
    s32 numElements;
} EnemySparkHeader;

_Static_assert(__builtin_offsetof(EnemySparkHeader, numElements) == 0x8,
               "Native OoT spark element count");

void comboEnemyDrawSpark(void* thisx, GraphicsContext* gfxCtx)
{
    const EnemySparkHeader* spark = (const EnemySparkHeader*)thisx;
    unsigned count;
    unsigned opa;
    unsigned xlu;

    if (!spark || spark->numElements < 1 || spark->numElements > 32)
        return;
    count = (unsigned)spark->numElements;

    opa = count * (4 * sizeof(Vtx) + sizeof(Mtx));
    xlu = (18 + 3 * count) * sizeof(Gfx);
    if (!comboEnemyDebrisGfxRoom(gfxCtx, ENEMY_DEBRIS_EFFECT_OPA_MIN + opa,
                                ENEMY_DEBRIS_EFFECT_XLU_MIN + xlu))
        return;

    EffectSpark_Draw(thisx, gfxCtx);
}

PATCH_VROM_U32(0xb5da60, comboEnemyDrawSpark);
