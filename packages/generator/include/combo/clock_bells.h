#ifndef COMBO_CLOCK_BELLS_H
#define COMBO_CLOCK_BELLS_H

#include <combo/time.h>

static inline u16 Time_NextBell(u8 day, u16 time)
{
    static const u16 dusk[] = {
        CLOCK_TIME(17, 30), CLOCK_TIME(17, 36), CLOCK_TIME(17, 42),
        CLOCK_TIME(17, 48), CLOCK_TIME(17, 54),
    };
    static const u16 dawn[] = {
        CLOCK_TIME(5, 30), CLOCK_TIME(5, 36), CLOCK_TIME(5, 42),
        CLOCK_TIME(5, 48), CLOCK_TIME(5, 54),
    };
    static const u16 finalHours[] = {
        CLOCK_TIME(0, 10), CLOCK_TIME(0, 20), CLOCK_TIME(0, 30),
        CLOCK_TIME(0, 40), CLOCK_TIME(0, 50), CLOCK_TIME(1, 0),
        CLOCK_TIME(1, 10), CLOCK_TIME(1, 20), CLOCK_TIME(1, 30) - 1,
        CLOCK_TIME(1, 40) - 1, CLOCK_TIME(1, 50) - 1, CLOCK_TIME(2, 0),
        CLOCK_TIME(2, 10), CLOCK_TIME(2, 20), CLOCK_TIME(2, 30),
        CLOCK_TIME(2, 40), CLOCK_TIME(2, 50), CLOCK_TIME(3, 0),
        CLOCK_TIME(3, 10), CLOCK_TIME(3, 20), CLOCK_TIME(3, 30),
        CLOCK_TIME(3, 40), CLOCK_TIME(3, 50), CLOCK_TIME(4, 0),
        CLOCK_TIME(4, 10), CLOCK_TIME(4, 20), CLOCK_TIME(4, 30) - 1,
        CLOCK_TIME(4, 40) - 1, CLOCK_TIME(4, 50) - 1, CLOCK_TIME(5, 0),
        CLOCK_TIME(5, 5), CLOCK_TIME(5, 10), CLOCK_TIME(5, 15) - 1,
        CLOCK_TIME(5, 20), CLOCK_TIME(5, 25) - 1, CLOCK_TIME(5, 30),
        CLOCK_TIME(5, 33) - 1, CLOCK_TIME(5, 36), CLOCK_TIME(5, 39) - 1,
        CLOCK_TIME(5, 42), CLOCK_TIME(5, 45), CLOCK_TIME(5, 48),
        CLOCK_TIME(5, 51), CLOCK_TIME(5, 54), CLOCK_TIME(5, 57),
        CLOCK_TIME(6, 0),
    };

    if (time >= CLOCK_TIME(6, 0) && time < CLOCK_TIME(18, 0))
    {
        for (int i = 0; i < ARRAY_COUNT(dusk); ++i)
            if (time < dusk[i])
                return dusk[i];
        return day == 3 ? 0 : dawn[0];
    }
    if (day == 3)
    {
        for (int i = 0; i < ARRAY_COUNT(finalHours); ++i)
            if (time < finalHours[i])
                return finalHours[i];
        return 0;
    }
    for (int i = 0; i < ARRAY_COUNT(dawn); ++i)
        if (time < dawn[i])
            return dawn[i];
    return dusk[0];
}

#endif
