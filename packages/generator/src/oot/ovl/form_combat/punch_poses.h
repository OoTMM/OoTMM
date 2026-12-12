#ifndef FORM_PUNCH_POSES_H
#define FORM_PUNCH_POSES_H

typedef struct
{
    const ComboImportedPlayerAnimationHeader* swing;
    const ComboImportedPlayerAnimationHeader* end;
    const ComboImportedPlayerAnimationHeader* endTargeted;
    u8 firstHit;
    u8 lastHit;
} PunchAnimation;
#define PUNCH(name, first, last) \
    { &gPlayerAnim_##name, &gPlayerAnim_##name##end, &gPlayerAnim_##name##endR, first, last }
static const PunchAnimation kPunches[2][3] = {
    { PUNCH(pg_punchA, 6, 8), PUNCH(pg_punchB, 12, 18), PUNCH(pg_punchC, 8, 14) },
    { PUNCH(pz_attackA, 2, 5), PUNCH(pz_attackB, 3, 8), PUNCH(pz_attackC, 3, 10) },
};
#undef PUNCH

#endif
