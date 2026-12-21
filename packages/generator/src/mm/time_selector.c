#include <combo.h>
#include <combo/config.h>
#include <combo/dma.h>
#include <combo/text.h>
#include <combo/mm/regs.h>
#include <combo/mm/interface.h>
#include <combo/mm/message.h>
#include <combo/mm/environment.h>
#include <combo/common/ocarina.h>
#include <combo/entrance.h>

#define DT_SNAP_MINUTES 30u
#define DT_MINUTES_PER_DAY 1440u
#define DT_HALF_TICKS 0x8000u
#define DT_HALF_COUNT 6u
#define DT_MAX_TICKS 0x2c000u
#define DT_BASE_TEXT_ID 0x1b91
#define DT_FINAL_NIGHT_FAIL_TEXT_ID 0x1b94
#define DT_RESTRICTED_TEXT_ID 0x1b95
#define DT_CLOCK_DRAW_TEXT_ID 0x0100
#define DT_FAST_FORWARD_SPEED 400
#define DT_SELECTOR_BOX_Y 90
#define DT_EN_TEST6_TIMER_OFFSET 0x27a
#define WEEK_STATIC_FILE_ID 1127
#define WEEK_STATIC_TEX_SIZE (48 * 27)
#define DO_ACTION_OFFSET_DAY_NUMBER (5 * DO_ACTION_TEX_SIZE)

typedef enum {
    DT_STATE_NONE,
    DT_STATE_SELECT,
    DT_STATE_CONFIRM,
    DT_STATE_FAST_FORWARD,
} DoubleTimeState;

static DoubleTimeState sDtState;
static u8 sDtClockTextureDay;
static s16 sDtHoldFrames, sDtOldTimeSpeed, sDtStickRepeatTimer;
static s8 sDtStickRepeatDir;
static s32 sDtDisplayedHalf = -1;
static u32 sDtStartTicks, sDtTargetTicks;
static u8 sDtTextDirty;
static u8 sDtNativeDoubleTime;
static u8 sDtNativeSawActor;
static u8 sDtSceneReloadsOnBoundary;
static int DtIsNight(u16 time) { return time < CLOCK_TIME(6, 0) || time >= CLOCK_TIME(18, 0); }
static u32 DtTicksToMinutes(u32 ticks) { return (ticks * DT_MINUTES_PER_DAY) >> 16; }
static u32 DtMinutesToTicks(u32 minutes) { return ((minutes << 16) + DT_MINUTES_PER_DAY - 1) / DT_MINUTES_PER_DAY; }
static int DtSameHalf(u32 a, u32 b) { return a / DT_HALF_TICKS == b / DT_HALF_TICKS; }

u8 gDoubleTimeTargetPending;
u8 gDoubleTimeTargetDayChanged;

static u32 DtCurrentTicks(void) {
    return ((gSave.day - 1) << 16) + (u16)(gSave.time - CLOCK_TIME(6, 0));
}

static void DtTicksToDayTime(u32 ticks, u32* day, u16* time) {
    *day = (ticks >> 16) + 1;
    *time = (u16)((ticks & 0xffff) + CLOCK_TIME(6, 0));
}

static u32 DtNextSnapTicks(u32 ticks) {
    u32 m = DtTicksToMinutes(ticks);
    u32 snap = ((m + DT_SNAP_MINUTES - 1) / DT_SNAP_MINUTES) * DT_SNAP_MINUTES;
    u32 result = DtMinutesToTicks(snap);
    if (result <= ticks)
        result = DtMinutesToTicks(snap + DT_SNAP_MINUTES);
    return result > DT_MAX_TICKS ? DT_MAX_TICKS : result;
}

static u32 DtPrevSnapTicks(u32 ticks) {
    u32 m = DtTicksToMinutes(ticks);
    u32 snap = (m / DT_SNAP_MINUTES) * DT_SNAP_MINUTES;
    u32 result = DtMinutesToTicks(snap);
    if (result < ticks)
        return result;
    return snap < DT_SNAP_MINUTES ? 0 : DtMinutesToTicks(snap - DT_SNAP_MINUTES);
}

static u32 DtGetLandingTicks(u32 ticks) {
    if (ticks && (!(ticks % DT_HALF_TICKS) || ticks == DT_MAX_TICKS))
        return DtMinutesToTicks(DtTicksToMinutes(ticks) - 1);
    return ticks;
}

static u32 DtGetAvailabilityHalf(u32 ticks) {
    u32 half = ticks / DT_HALF_TICKS;
    if (ticks && !(ticks % DT_HALF_TICKS))
        half--;
    return half >= DT_HALF_COUNT ? DT_HALF_COUNT - 1 : half;
}

static void DtLoadClockDayTexture(PlayState* play, u32 day) {
    if (sDtClockTextureDay == day)
        return;
    u32 index = day >= 1 && day <= 3 ? day - 1 : 0;
    LoadFile(play->interfaceCtx.doActionSegment + DO_ACTION_OFFSET_DAY_NUMBER,
             gDmaData[WEEK_STATIC_FILE_ID].vstart + index * WEEK_STATIC_TEX_SIZE, WEEK_STATIC_TEX_SIZE);
    sDtClockTextureDay = day;
}

static void DtAppendDayName(char** b, u32 day, u16 time) {
    static const char* names[2][3] = {
        { "First Day", "Second Day", "Final Day" },
        { "Night of the First Day", "Night of the Second Day", "Night of the Final Day" },
    };
    comboTextAppendStr(b, names[DtIsNight(time)][day - 1]);
}
static void DtAppendTime(char** b, u16 time) {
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

static void DtShowSelectorText(PlayState* play) {
    char* b;
    u32 day;
    u16 time;
    Message_ContinueTextbox(play, DT_BASE_TEXT_ID);
    DtTicksToDayTime(sDtTargetTicks, &day, &time);
    b = play->msgCtx.font.textBuffer.schar;
    comboTextAppendHeader(&b);
    comboTextAppendStr(&b, "Select a time." TEXT_NL TEXT_COLOR_YELLOW);
    DtAppendDayName(&b, day, time);
    comboTextAppendClearColor(&b);
    comboTextAppendStr(&b, TEXT_NL "Left/Right: Change" TEXT_NL "A: Confirm  B: Cancel" TEXT_NOCLOSE);
    play->msgCtx.ocarinaMode = OCARINA_MODE_PROCESS_DOUBLE_TIME;
    sDtDisplayedHalf = sDtTargetTicks / DT_HALF_TICKS;
    sDtTextDirty = 1;
}

static void DtShowConfirmation(PlayState* play) {
    char* b;
    u32 day;
    u16 time;
    DtTicksToDayTime(sDtTargetTicks, &day, &time);
    play->msgCtx.ocarinaMode = OCARINA_MODE_14;
    Message_ContinueTextbox(play, DT_BASE_TEXT_ID);
    b = play->msgCtx.font.textBuffer.schar;
    comboTextAppendHeader(&b);
    comboTextAppendStr(&b, "Travel to" TEXT_NL TEXT_COLOR_YELLOW);
    DtAppendDayName(&b, day, time);
    comboTextAppendStr(&b, " ");
    DtAppendTime(&b, time);
    comboTextAppendClearColor(&b);
    comboTextAppendStr(&b, "?" TEXT_NL TEXT_CHOICE2 TEXT_COLOR_GREEN "Yes" TEXT_NL "No" TEXT_END);
    Font_LoadMessageBoxEndIcon(&play->msgCtx.font, 2);
    play->msgCtx.choiceIndex = 0;
    sDtTextDirty = 1;
}

static int DtReadHorizontalInput(Input* input) {
    s8 dir = 0;
    if (input->cur.button & L_JPAD)
        dir = -1;
    else if (input->cur.button & R_JPAD)
        dir = 1;
    else if (input->rel.stick_x < -30)
        dir = -1;
    else if (input->rel.stick_x > 30)
        dir = 1;
    if (!dir) {
        sDtStickRepeatDir = sDtStickRepeatTimer = sDtHoldFrames = 0;
        return 0;
    }
    if (dir != sDtStickRepeatDir) {
        sDtStickRepeatDir = dir;
        sDtStickRepeatTimer = 6;
        sDtHoldFrames = 0;
        return dir;
    }
    if (sDtHoldFrames < 0x7fff)
        sDtHoldFrames++;
    if (sDtStickRepeatTimer > 0) {
        sDtStickRepeatTimer--;
        return 0;
    }
    sDtStickRepeatTimer = sDtHoldFrames < 6 ? 4 : sDtHoldFrames < 12 ? 2 : sDtHoldFrames < 20 ? 1 : 0;
    return dir;
}

static void DtMoveTarget(PlayState* play, int dir) {
    u32 old = sDtTargetTicks, next, half, target;
    s32 i;
    if (dir > 0) {
        next = DtNextSnapTicks(old);
        half = DtGetAvailabilityHalf(next);
        if (!(gSharedCustomSave.mm.halfDays & (1u << half))) {
            next = old;
            for (i = (s32)(DtNextSnapTicks(old) / DT_HALF_TICKS) + 1; i < DT_HALF_COUNT; i++) {
                if (!(gSharedCustomSave.mm.halfDays & (1u << i)))
                    continue;
                next = (u32)i * DT_HALF_TICKS;
                break;
            }
        }
        sDtTargetTicks = next;
    } else {
        next = old <= sDtStartTicks ? sDtStartTicks : DtPrevSnapTicks(old);
        if (next <= sDtStartTicks) {
            sDtTargetTicks = sDtStartTicks;
        } else {
            half = DtGetAvailabilityHalf(next);
            if (gSharedCustomSave.mm.halfDays & (1u << half)) {
                sDtTargetTicks = next;
            } else {
                sDtTargetTicks = sDtStartTicks;
                for (i = (s32)half - 1; i >= 0; i--) {
                    if (!(gSharedCustomSave.mm.halfDays & (1u << i)))
                        continue;
                    target = DtMinutesToTicks(DtTicksToMinutes(((u32)i + 1) * DT_HALF_TICKS) - DT_SNAP_MINUTES);
                    sDtTargetTicks = target > sDtStartTicks ? target : sDtStartTicks;
                    break;
                }
            }
        }
    }
    if (sDtTargetTicks != old)
        Audio_PlaySfx(NA_SE_SY_CURSOR);
    DtLoadClockDayTexture(play, (sDtTargetTicks >> 16) + 1);
    if ((s32)(sDtTargetTicks / DT_HALF_TICKS) != sDtDisplayedHalf)
        DtShowSelectorText(play);
}
static int DtShouldRejectFourthDay(PlayState* play) {
    return gSave.day > 3 && play->msgCtx.ocarinaMode == OCARINA_MODE_PROCESS_DOUBLE_TIME;
}

static void DtRejectFourthDay(PlayState* play) {
    Message_ContinueTextbox(play, DT_RESTRICTED_TEXT_ID);
    play->msgCtx.ocarinaMode = OCARINA_MODE_PROCESS_RESTRICTED_SONG;
    sDtTextDirty = 0;
}

static int DtShouldBegin(PlayState* play) {
    MessageContext* msg = &play->msgCtx;
    if (DtCurrentTicks() >= DT_MAX_TICKS)
        return 0;
    return msg->ocarinaMode == OCARINA_MODE_PROCESS_DOUBLE_TIME ||
           (msg->ocarinaMode == OCARINA_MODE_END && msg->songPlayed == OCARINA_SONG_DOUBLE_TIME &&
            msg->currentTextId == DT_FINAL_NIGHT_FAIL_TEXT_ID);
}

static void DtBegin(PlayState* play) {
    sDtStartTicks = sDtTargetTicks = DtCurrentTicks();
    sDtClockTextureDay = 0;
    sDtStickRepeatDir = sDtStickRepeatTimer = sDtHoldFrames = 0;
    sDtDisplayedHalf = -1;
    sDtState = DT_STATE_SELECT;
    DtShowSelectorText(play);
}

static void DtCancel(PlayState* play) {
    u32 day = gSave.day;
    if (sDtClockTextureDay && sDtClockTextureDay != day)
        DtLoadClockDayTexture(play, day);
    Message_Close(play);
    play->msgCtx.ocarinaMode = OCARINA_MODE_END;
    sDtState = DT_STATE_NONE;
}

static void DtConfigureFastForwardSpeed(void) {
    u32 now = DtCurrentTicks(), remaining;
    s32 speed;
    if (now >= sDtTargetTicks)
        return;
    remaining = sDtTargetTicks - now;
    if (remaining > (u32)(DT_FAST_FORWARD_SPEED + gSave.daySpeed)) {
        R_TIME_SPEED = DT_FAST_FORWARD_SPEED;
        return;
    }
    speed = (s32)remaining - gSave.daySpeed;
    R_TIME_SPEED = speed <= 0 ? 1 : speed;
}

static void DtFinishFastForward(void) {
    u32 day;
    u16 time;
    DtTicksToDayTime(sDtTargetTicks, &day, &time);
    gSave.day = day;
    gSave.time = time;
    gSave.isNight = DtIsNight(time);
    R_TIME_SPEED = sDtOldTimeSpeed;
    sDtState = DT_STATE_NONE;
}

static void DtStartFastForward(PlayState* play) {
    sDtTargetTicks = DtGetLandingTicks(sDtTargetTicks);
    sDtOldTimeSpeed = R_TIME_SPEED;
    Message_Close(play);
    play->msgCtx.ocarinaMode = OCARINA_MODE_END;
    Environment_StartTime();
    R_TIME_SPEED = DT_FAST_FORWARD_SPEED;
    DtConfigureFastForwardSpeed();
    sDtState = DT_STATE_FAST_FORWARD;
}

static void DtUpdateFastForward(PlayState* play) {
    if (DtCurrentTicks() >= sDtTargetTicks || !play->envCtx.sceneTimeSpeed) {
        DtFinishFastForward();
        return;
    }
    DtConfigureFastForwardSpeed();
}

static Actor* DtFindDoubleTimeActor(PlayState* play) {
    Actor* actor;

    actor = play->actorCtx.actors[ACTORCAT_ITEMACTION].first;
    while (actor) {
        if (actor->id == ACTOR_EN_TEST6 && actor->params == OCARINA_MODE_APPLY_DOUBLE_SOT)
            return actor;
        actor = actor->next;
    }

    return NULL;
}

static s16 DtGetDoubleTimeTimer(Actor* actor) {
    return *(s16*)((u8*)actor + DT_EN_TEST6_TIMER_OFFSET);
}

static u32 DtGetFinalTargetTicks(void) {
    u32 target = sDtTargetTicks;
    if (target == DT_MAX_TICKS)
        target = DtMinutesToTicks(DtTicksToMinutes(target) - 1);

    return target;
}

static int DtSetDoubleTimeTarget(void) {
    u32 oldDay = gSave.day;
    u32 target, day;
    u16 time;
    
    target = DtGetFinalTargetTicks();
    DtTicksToDayTime(target, &day, &time);
    if (day > 3)
        day = 3;
    while (gSave.day < day && gSave.day < 3)
        Sram_IncrementDay();
    gSave.day = day;
    gSave.daysElapsed = day;
    gSave.time = time;
    gSaveContext.skyboxTime = time;
    gSave.isNight = DtIsNight(time);
    gDoubleTimeTargetDayChanged = oldDay != day;
    return gDoubleTimeTargetDayChanged;
}

static void DtReloadAtCurrentEntrance(PlayState* play) {
    Player* link;

    link = GET_PLAYER(play);
    Play_SetRespawnData(play, 1, gSave.entrance, play->roomCtx.curRoom.num, 0xdff, &link->actor.world.pos, link->actor.shape.rot.y);
    gSaveContext.respawnFlag = 2;
    gSaveContext.nextCutscene = 0;
    comboTransition(play, gSave.entrance);
}

static void DtFinishNormalDoubleTime(PlayState* play, int nativeTransition) {
    u32 target;
    int crossedHalf;
    int reload;

    target = DtGetFinalTargetTicks();
    crossedHalf = !DtSameHalf(sDtStartTicks, target);
    reload = nativeTransition || (crossedHalf && sDtSceneReloadsOnBoundary);
    DtSetDoubleTimeTarget();
    sDtNativeDoubleTime = 0;
    sDtNativeSawActor = 0;
    sDtSceneReloadsOnBoundary = 0;
    gSaveContext.nextDayTime = NEXT_TIME_NONE;
    MM_CLEAR_EVENT_INF(EVENTINF_TRIGGER_DAYTELOP);
    play->msgCtx.ocarinaMode = OCARINA_MODE_END;
    if (reload) {
        gDoubleTimeTargetPending = 0;
        gDoubleTimeTargetDayChanged = 0;
        DtReloadAtCurrentEntrance(play);
        return;
    }
    gDoubleTimeTargetPending = 1;
}

static void DtUpdateNormalDoubleTime(PlayState* play) {
    Actor* actor;

    actor = DtFindDoubleTimeActor(play);
    if (actor)
        sDtNativeSawActor = 1;
    if (!sDtNativeSawActor)
        return;
    if (play->transitionTrigger != TRANS_TRIGGER_OFF) {
        DtFinishNormalDoubleTime(play, 1);
        return;
    }
    if (!actor || DtGetDoubleTimeTimer(actor) <= 0)
        DtFinishNormalDoubleTime(play, 0);
}

static void DtStartNormalDoubleTime(PlayState* play) {
    sDtNativeDoubleTime = 1;
    sDtNativeSawActor = 0;
    sDtSceneReloadsOnBoundary = MM_CHECK_EVENT_INF(EVENTINF_HAS_DAYTIME_TRANSITION_CS);
    gDoubleTimeTargetPending = 0;
    gDoubleTimeTargetDayChanged = 0;
    gSaveContext.nextDayTime = NEXT_TIME_NONE;
    MM_CLEAR_EVENT_INF(EVENTINF_TRIGGER_DAYTELOP);
    if (!DtSameHalf(sDtStartTicks, sDtTargetTicks))
        gSave.time = gSave.isNight ? CLOCK_TIME(6, 0) : CLOCK_TIME(18, 0);
    gSaveContext.timerStates[TIMER_ID_MOON_CRASH] = 0;
    Message_Close(play);
    play->msgCtx.ocarinaMode = OCARINA_MODE_APPLY_DOUBLE_SOT;
    sDtState = DT_STATE_NONE;
}
static void DtAcceptTarget(PlayState* play) {
    if (sDtTargetTicks <= sDtStartTicks) {
        DtCancel(play);
        return;
    }
    if (DtSameHalf(sDtStartTicks, sDtTargetTicks) && play->envCtx.sceneTimeSpeed)
        DtStartFastForward(play);
    else
        DtStartNormalDoubleTime(play);
}

static void DtUpdateSelector(PlayState* play) {
    Input* input = &play->state.input[0];
    int dir = DtReadHorizontalInput(input);
    if (input->press.button & B_BUTTON) {
        DtCancel(play);
        return;
    }
    if (dir) {
        s16 steps = sDtHoldFrames < 20 ? 1 : sDtHoldFrames < 30 ? 2 : sDtHoldFrames < 40 ? 4 : sDtHoldFrames < 50 ? 8 : 12;
        for (s16 i = 0; i < steps; i++) {
            u32 old = sDtTargetTicks;
            DtMoveTarget(play, dir);
            if (old == sDtTargetTicks)
                break;
        }
    }
    if (input->press.button & A_BUTTON) {
        DtShowConfirmation(play);
        sDtState = DT_STATE_CONFIRM;
    }
}

static void DtUpdateConfirmation(PlayState* play) {
    Input* input = &play->state.input[0];
    if (input->press.button & B_BUTTON) {
        Audio_PlaySfx_MessageCancel();
        DtShowSelectorText(play);
        sDtState = DT_STATE_SELECT;
        return;
    }
    if (Message_GetState(&play->msgCtx) != TEXT_STATE_CHOICE || !(input->press.button & A_BUTTON))
        return;
    if (!play->msgCtx.choiceIndex) {
        Audio_PlaySfx_MessageDecide();
        DtAcceptTarget(play);
    } else {
        Audio_PlaySfx_MessageCancel();
        DtShowSelectorText(play);
        sDtState = DT_STATE_SELECT;
    }
}

void DoubleTimeSelector_Update(PlayState* play) {
    if (sDtNativeDoubleTime) {
        DtUpdateNormalDoubleTime(play);
        return;
    }
    if (!Config_Flag(CFG_MM_SONG_OF_DOUBLE_TIME_TIME_SELECTOR))
        return;
    switch (sDtState) {
    case DT_STATE_NONE:
        if (DtShouldRejectFourthDay(play))
            DtRejectFourthDay(play);
        else if (DtShouldBegin(play))
            DtBegin(play);
        break;
    case DT_STATE_SELECT:
        DtUpdateSelector(play);
        break;
    case DT_STATE_CONFIRM:
        DtUpdateConfirmation(play);
        break;
    case DT_STATE_FAST_FORWARD:
        DtUpdateFastForward(play);
        break;
    }
}

void DoubleTimeSelector_Draw(PlayState* play) {
    InterfaceContext* iface = &play->interfaceCtx;
    u32 targetDay, oldDay;
    u16 targetTime, oldTime, oldTextId;
    s32 oldNight;
    s16 oldSpeed, oldAlpha;
    u8 stopped;
    if (!Config_Flag(CFG_MM_SONG_OF_DOUBLE_TIME_TIME_SELECTOR) || sDtState != DT_STATE_SELECT)
        return;
    DtTicksToDayTime(sDtTargetTicks, &targetDay, &targetTime);
    oldDay = gSave.day;
    oldTime = gSave.time;
    oldNight = gSave.isNight;
    oldTextId = play->msgCtx.currentTextId;
    oldSpeed = R_TIME_SPEED;
    oldAlpha = iface->bAlpha;
    stopped = Environment_IsTimeStopped();
    gSave.day = targetDay;
    gSave.time = targetTime;
    gSave.isNight = DtIsNight(targetTime);
    if (!R_TIME_SPEED)
        R_TIME_SPEED = 1;
    play->msgCtx.currentTextId = DT_CLOCK_DRAW_TEXT_ID;
    iface->bAlpha = 255;
    if (stopped)
        Environment_StartTime();
    Interface_DrawClock(play);
    if (stopped)
        Environment_StopTime();
    iface->bAlpha = oldAlpha;
    play->msgCtx.currentTextId = oldTextId;
    gSave.day = oldDay;
    gSave.time = oldTime;
    gSave.isNight = oldNight;
    R_TIME_SPEED = oldSpeed;
}

static void DtMessageDrawMain(PlayState* play, Gfx** gfxP) {
    MessageContext* msg = &play->msgCtx;
    s16 oldBoxY, oldBoxTarget, oldTextY, oldTextTarget, offset;
    int move = Config_Flag(CFG_MM_SONG_OF_DOUBLE_TIME_TIME_SELECTOR) && sDtState == DT_STATE_SELECT;
    if (sDtTextDirty) {
        Message_DecodeNES(play);
        msg->unk_11fee = msg->unk_11ff0 + 1;
        if (sDtState == DT_STATE_CONFIRM) {
            msg->unk_11ffe[1] = msg->unk_11ffa + msg->unk_11ffc * 2;
            msg->unk_11ffe[2] = msg->unk_11ffa + msg->unk_11ffc * 3;
        }
        sDtTextDirty = 0;
    }
    if (move) {
        oldBoxY = msg->unk_1206a;
        oldBoxTarget = msg->unk_12006;
        oldTextY = msg->unk_11ff6;
        oldTextTarget = msg->unk_11ffa;
        offset = DT_SELECTOR_BOX_Y - msg->unk_12006;
        msg->unk_12006 += offset;
        msg->unk_1206a += offset;
        msg->unk_11ff6 += offset;
        msg->unk_11ffa += offset;
    }
    Message_DrawMain(play, gfxP);
    if (move) {
        msg->unk_1206a = oldBoxY;
        msg->unk_12006 = oldBoxTarget;
        msg->unk_11ff6 = oldTextY;
        msg->unk_11ffa = oldTextTarget;
    }
    DoubleTimeSelector_Draw(play);
}

PATCH_CALL(0x801567C8, DtMessageDrawMain);