#ifndef COMBO_TIME_SELECTOR_H
#define COMBO_TIME_SELECTOR_H

#include <combo/misc.h>

#define DT_HALF_TICKS 0x8000u
#define DT_HALF_COUNT 6u
#define DT_MAX_TICKS 0x2c000u
#define DT_FAST_FORWARD_SPEED 400

typedef struct
{
    u32 startTicks;
    u32 targetTicks;
    s16 holdFrames;
    s16 stickRepeatTimer;
    s8 stickRepeatDir;
} TimeSelector;

int  DtIsNight(u16 time);
int  DtSameHalf(u32 a, u32 b);
u32  DtCurrentTicks(void);
void DtTicksToDayTime(u32 ticks, u32* day, u16* time);
u32  DtGetLandingTicks(u32 ticks);
u32  DtGetFinalTargetTicks(const TimeSelector* selector);

void DtAppendDayName(char** b, u32 day, u16 time);
void DtAppendTime(char** b, u16 time);

void DtResetTarget(TimeSelector* selector);
int  DtReadHorizontalInput(TimeSelector* selector, const Input* input);
void DtStepTarget(TimeSelector* selector, int dir);
int  DtMoveTarget(TimeSelector* selector, int dir);

#endif
