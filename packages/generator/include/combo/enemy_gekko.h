#ifndef COMBO_ENEMY_GEKKO_H
#define COMBO_ENEMY_GEKKO_H

#include <combo.h>
#include <combo/sfx.h>

#if defined(GAME_OOT)
void FOREIGN_ENEMY_API_SFX_GENERAL(u16, Vec3f*, u8, f32*, f32*, s8*);
#endif

static inline f32 enemyGekkoSfxVolume(Actor* actor)
{
    const f32 near = 300.f;
    const f32 far = 1000.f;
    if (actor->xyzDistToPlayerSq >= SQ(far))
        return 0.f;
    if (actor->xyzDistToPlayerSq <= SQ(near))
        return 1.f;
    return (far - sqrtf(actor->xyzDistToPlayerSq)) / (far - near);
}

static inline void enemyGekkoPlaySfx(Actor* actor, u16 id, f32* volume)
{
    if (*volume <= 0.f)
        return;
#if defined(GAME_OOT)
    FOREIGN_ENEMY_API_SFX_GENERAL(id, &actor->projectedPos, 4, &gSfxDefaultFreqAndVolScale, volume, &gSfxDefaultReverb);
#else
    AudioSfx_PlaySfx(id, &actor->projectedPos, 4, &gSfxDefaultFreqAndVolScale, volume, &gSfxDefaultReverb);
#endif
}

#endif
