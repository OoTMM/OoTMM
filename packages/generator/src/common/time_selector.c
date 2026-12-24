#include <combo.h>
#include <combo/time_selector.h>

#define DT_SNAP_MINUTES 30u
#define DT_MINUTES_PER_DAY 1440u

int DtIsNight(u16 time)
{
    return time < CLOCK_TIME(6, 0) || time >= CLOCK_TIME(18, 0);
}

static u32 DtTicksToMinutes(u32 ticks)
{
    return (ticks * DT_MINUTES_PER_DAY) >> 16;
}

static u32 DtMinutesToTicks(u32 minutes)
{
    return ((minutes << 16) + DT_MINUTES_PER_DAY - 1) / DT_MINUTES_PER_DAY;
}

int DtSameHalf(u32 a, u32 b)
{
    return a / DT_HALF_TICKS == b / DT_HALF_TICKS;
}

u32 DtCurrentTicks(void)
{
    return ((gMmSave.day - 1) << 16) + (u16)(gMmSave.time - CLOCK_TIME(6, 0));
}

void DtTicksToDayTime(u32 ticks, u32* day, u16* time)
{
    *day = (ticks >> 16) + 1;
    *time = (u16)((ticks & 0xffff) + CLOCK_TIME(6, 0));
}

static u32 DtNextSnapTicks(u32 ticks)
{
    u32 m = DtTicksToMinutes(ticks);
    u32 snap = ((m + DT_SNAP_MINUTES - 1) / DT_SNAP_MINUTES) * DT_SNAP_MINUTES;
    u32 result = DtMinutesToTicks(snap);
    if (result <= ticks)
        result = DtMinutesToTicks(snap + DT_SNAP_MINUTES);
    return result > DT_MAX_TICKS ? DT_MAX_TICKS : result;
}

static u32 DtPrevSnapTicks(u32 ticks)
{
    u32 m = DtTicksToMinutes(ticks);
    u32 snap = (m / DT_SNAP_MINUTES) * DT_SNAP_MINUTES;
    u32 result = DtMinutesToTicks(snap);
    if (result < ticks)
        return result;
    return snap < DT_SNAP_MINUTES ? 0 : DtMinutesToTicks(snap - DT_SNAP_MINUTES);
}

u32 DtGetLandingTicks(u32 ticks)
{
    if (ticks && (!(ticks % DT_HALF_TICKS) || ticks == DT_MAX_TICKS))
        return DtMinutesToTicks(DtTicksToMinutes(ticks) - 1);
    return ticks;
}

static u32 DtGetAvailabilityHalf(u32 ticks)
{
    u32 half = ticks / DT_HALF_TICKS;
    if (ticks && !(ticks % DT_HALF_TICKS))
        half--;
    return half >= DT_HALF_COUNT ? DT_HALF_COUNT - 1 : half;
}

void DtAppendDayName(char** b, u32 day, u16 time)
{
    static const char* names[2][3] = {
        { "First Day", "Second Day", "Final Day" },
        { "Night of the First Day", "Night of the Second Day", "Night of the Final Day" },
    };
    comboTextAppendStr(b, names[DtIsNight(time)][day - 1]);
}

void DtAppendTime(char** b, u16 time)
{
    char tmp[9];
    char* p = tmp;
    u32 m = ((u32)time * DT_MINUTES_PER_DAY) >> 16;
    u32 h24 = m / 60, h = h24 % 12, min = m % 60;
    if (!h)
        h = 12;
    if (h >= 10)
        *p++ = '0' + h / 10;
    *p++ = '0' + h % 10;
    *p++ = ':';
    *p++ = '0' + min / 10;
    *p++ = '0' + min % 10;
    *p++ = ' ';
    *p++ = h24 >= 12 ? 'P' : 'A';
    *p++ = 'M';
    *p = '\0';
    comboTextAppendStr(b, tmp);
}

int DtReadHorizontalInput(TimeSelector* selector, const Input* input)
{
    s8 dir = 0;
    if (input->cur.button & L_JPAD)
        dir = -1;
    else if (input->cur.button & R_JPAD)
        dir = 1;
    else if (input->rel.stick_x < -30)
        dir = -1;
    else if (input->rel.stick_x > 30)
        dir = 1;
    if (!dir)
    {
        selector->stickRepeatDir = selector->stickRepeatTimer = selector->holdFrames = 0;
        return 0;
    }
    if (dir != selector->stickRepeatDir)
    {
        selector->stickRepeatDir = dir;
        selector->stickRepeatTimer = 6;
        selector->holdFrames = 0;
        return dir;
    }
    if (selector->holdFrames < 0x7fff)
        selector->holdFrames++;
    if (selector->stickRepeatTimer > 0)
    {
        selector->stickRepeatTimer--;
        return 0;
    }
    selector->stickRepeatTimer = selector->holdFrames < 6 ? 4 :
                                selector->holdFrames < 12 ? 2 :
                                selector->holdFrames < 20 ? 1 : 0;
    return dir;
}

void DtStepTarget(TimeSelector* selector, int dir)
{
    u32 old = selector->targetTicks, next, half, target;
    s32 i;
    if (dir > 0)
    {
        next = DtNextSnapTicks(old);
        half = DtGetAvailabilityHalf(next);
        if (!(gSharedCustomSave.mm.halfDays & (1u << half)))
        {
            next = old;
            for (i = (s32)(DtNextSnapTicks(old) / DT_HALF_TICKS) + 1; i < DT_HALF_COUNT; i++)
            {
                if (!(gSharedCustomSave.mm.halfDays & (1u << i)))
                    continue;
                next = (u32)i * DT_HALF_TICKS;
                break;
            }
        }
        selector->targetTicks = next;
    }
    else
    {
        next = old <= selector->startTicks ? selector->startTicks : DtPrevSnapTicks(old);
        if (next <= selector->startTicks)
        {
            selector->targetTicks = selector->startTicks;
        }
        else
        {
            half = DtGetAvailabilityHalf(next);
            if (gSharedCustomSave.mm.halfDays & (1u << half))
            {
                selector->targetTicks = next;
            }
            else
            {
                selector->targetTicks = selector->startTicks;
                for (i = (s32)half - 1; i >= 0; i--)
                {
                    if (!(gSharedCustomSave.mm.halfDays & (1u << i)))
                        continue;
                    target = DtMinutesToTicks(DtTicksToMinutes(((u32)i + 1) * DT_HALF_TICKS) - DT_SNAP_MINUTES);
                    selector->targetTicks = target > selector->startTicks ? target : selector->startTicks;
                    break;
                }
            }
        }
    }
}

u32 DtGetFinalTargetTicks(const TimeSelector* selector)
{
    u32 target = selector->targetTicks;
    if (target == DT_MAX_TICKS)
        target = DtMinutesToTicks(DtTicksToMinutes(target) - 1);

    return target;
}

void DtResetTarget(TimeSelector* selector)
{
    selector->startTicks = selector->targetTicks = DtCurrentTicks();
    selector->stickRepeatDir = selector->stickRepeatTimer = selector->holdFrames = 0;
}

int DtMoveTarget(TimeSelector* selector, int dir)
{
    u32 start = selector->targetTicks;
    s16 steps = selector->holdFrames < 20 ? 1 :
                selector->holdFrames < 30 ? 2 :
                selector->holdFrames < 40 ? 4 :
                selector->holdFrames < 50 ? 8 : 12;

    for (s16 i = 0; i < steps; i++)
    {
        u32 old = selector->targetTicks;
        DtStepTarget(selector, dir);
        if (old == selector->targetTicks)
            break;
    }
    return start != selector->targetTicks;
}
