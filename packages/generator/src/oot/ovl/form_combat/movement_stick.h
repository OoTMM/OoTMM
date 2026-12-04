#ifndef OOT_FORM_MOVEMENT_STICK_H
#define OOT_FORM_MOVEMENT_STICK_H

#include <combo/oot/form_combat.h>

static s8 sStickLimits[4] = { 61, 61, 63, 63 };

static f32 swimAxis(s8 raw, s8* limits, int calibrate)
{
    int distance = ABS((s32)raw) - 7;
    if (distance <= 0)
        return 0.f;
    s8* limit = &limits[raw < 0];
    if (calibrate && distance - 3 > *limit)
        *limit = distance - 3;
    return MIN((f32)distance / *limit, 1.f);
}

static s16 Form_AdjustMovementStick(const Input* native, Input* adjusted)
{
    enum
    {
        PAD_RESET = 0x0080
    };
    int x = native->cur.stick_x;
    int y = native->cur.stick_y;
    if (native->press.button & PAD_RESET)
    {
        sStickLimits[0] = sStickLimits[1] = 61;
        sStickLimits[2] = sStickLimits[3] = 63;
    }
    int calibrate = native->cur.button & PAD_RESET;
    f32 dx = swimAxis(x, sStickLimits, calibrate);
    f32 dy = swimAxis(y, sStickLimits + 2, calibrate);
    int major = MAX(ABS(x), ABS(y));
    s16 yaw = major ? Math_Atan2S(y * 1024 / major, -x * 1024 / major) : 0;
    f32 angle = BINANG_TO_RAD(yaw);
    f32 magnitude = MIN(sqrtf(SQ(dx) + SQ(dy)), 1.f);
    adjusted->rel.stick_x = (-sinf(angle) * magnitude) * 60.5f;
    adjusted->rel.stick_y = (cosf(angle) * magnitude) * 60.5f;
    return yaw;
}

#endif
