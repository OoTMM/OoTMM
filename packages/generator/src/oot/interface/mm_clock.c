#include <combo.h>
#include <combo/audio.h>
#include <combo/config.h>
#include <combo/quake.h>
#include <combo/context.h>
#include <combo/dma.h>
#include <combo/draw.h>
#include <combo/dungeon.h>
#include <combo/entrance.h>
#include <combo/enemy.h>
#include <combo/sfx.h>
#include <combo/interface.h>
#include <combo/clock_bells.h>
#include <combo/text.h>
#include <combo/time_selector.h>

#define CLOCK_BANK (VROM_FOREIGN_OFFSET | 0x1ebd000)
#define WEEK_BANK  (VROM_FOREIGN_OFFSET | 0x1ec9000)
#define CLOCK_START 0x4fe0
#define CLOCK_END   0x6d30
#define DAY_SIZE    (48 * 27)

static void ClockRect(Gfx** dl, const u8* tex, int fmt, int bits, int w, int h, float x, float y, int mirror)
{
    int left = (int)(x + 0.5f);
    int top = (int)(y + 0.5f);
    int s = left * 32 - (int)(x * 32 + 0.5f);
    int t = top * 32 - (int)(y * 32 + 0.5f);

    gDPPipeSync((*dl)++);
    if (fmt == G_IM_FMT_I)
    {
        gDPSetCombineLERP((*dl)++, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0,
                                  0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0);
    }
    else
    {
        gDPSetCombineMode((*dl)++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    }
    if (bits == 4)
    {
        gDPLoadTextureBlock_4b((*dl)++, tex, fmt, w, h, 0,
            mirror ? G_TX_MIRROR : G_TX_CLAMP, G_TX_CLAMP,
            mirror ? 6 : 0, 0, G_TX_NOLOD, G_TX_NOLOD);
    }
    else
    {
        gDPLoadTextureBlock((*dl)++, tex, fmt, G_IM_SIZ_8b, w, h, 0,
            G_TX_CLAMP, G_TX_CLAMP, 0, 0, G_TX_NOLOD, G_TX_NOLOD);
    }
    gSPTextureRectangle((*dl)++, left * 4, top * 4, (left + (mirror ? 2 * w : w)) * 4,
        (top + h) * 4, G_TX_RENDERTILE, s, t, 1 << 10, 1 << 10);
}

static int FinalHoursDigitsRed(u16 time)
{
    static int red;
    static int target = 255;
    static int frames = 15;

    if (time < 5 * 0x10000 / 24)
    {
        red = 0;
        target = 255;
        frames = 15;
        return 0;
    }

    red += (target - red) / frames;
    if (--frames == 0)
    {
        target = 255 - target;
        frames = 6;
    }
    return red;
}

static void DrawFinalHours(Gfx** dl, const u8* bank, u16 time)
{
    static const u8 pos[] = { 127, 136, 144, 151, 160, 168, 175, 184 };
    int ticks = 0x4000 - time;
    int minutes = ticks * 1440 / 0x10000;
    int remainder = ticks - minutes * 0x10000 / 1440;
    u8 digits[] = { 0, minutes / 60, 10, minutes % 60 / 10, minutes % 10, 10,
                    remainder / 10, remainder % 10 };

    gDPSetPrimColor((*dl)++, 0, 0, 255, 255, 195, 255);
    ClockRect(dl, bank + (0x6b20 - CLOCK_START), G_IM_FMT_IA, 4, 80, 13, 119, 202, 0);
    int red = FinalHoursDigitsRed(time);
    gDPSetPrimColor((*dl)++, 0, 0, red, 0, 0, 255);
    for (int i = 0; i < 8; ++i)
        ClockRect(dl, bank + (0x6860 - CLOCK_START) + digits[i] * 64, G_IM_FMT_I, 8, 8, 8, pos[i], 205, 0);
}

static void DrawClock(PlayState* play, u32 dayNumber, u16 time)
{
    const u8* bank = comboCacheGetFilePartial(CLOCK_BANK, CLOCK_START, CLOCK_END - CLOCK_START);
    const u8* day = comboCacheGetFilePartial(WEEK_BANK, (dayNumber - 1) * DAY_SIZE, DAY_SIZE);
    int hour = (((u32)time * 24 + 12) >> 16) % 12;
    int final = dayNumber == 3 && time < 0x4000;
    Gfx* dl;

    if (!bank || !day)
        return;

    dl = GRAPH_ALLOC(play->state.gfxCtx, 288 * sizeof(Gfx));
    gSPDisplayList(play->state.gfxCtx->overlay.append++, dl);
    gDPPipeSync(dl++);
    Draw_Init2D(&dl);
    gDPSetPrimColor(dl++, 0, 0, 130, 130, 130, 255);
    ClockRect(&dl, bank + (0x5f60 - CLOCK_START), G_IM_FMT_I, 4, 64, 35, 96, 180, 1);
    gDPSetPrimColor(dl++, 0, 0, 255, 255, 255, 255);
    ClockRect(&dl, bank + (0x5960 - CLOCK_START), G_IM_FMT_I, 4, 64, 48, 96, 168, 1);

    if (!final)
    {
        u16 phase = time * 24;
        gDPSetPrimColor(dl++, 0, 0, 0, 170, gMmSave.daySpeed < 0 ? 255 : 100, 255);
        ClockRect(&dl, bank, G_IM_FMT_IA, 8, 40, 32, 140, 190, 0);
        gDPSetPrimColor(dl++, 0, 0, 255, 255, 155, 255);
        ClockRect(&dl, day, G_IM_FMT_IA, 8, 48, 27, 137, 192, 0);
        ClockRect(&dl, bank + (0x63c0 - CLOCK_START), G_IM_FMT_I, 4, 16, 16,
                  152 + 16 * Math_SinS(phase), 198 - 16 * Math_CosS(phase), 0);
    }

    float angle = time * (2.0f * M_PIf / 65536.0f);
    float sinTime = sinf(angle);
    float cosTime = cosf(angle);
    for (int moon = 0; moon < 2; ++moon)
    {
        float sx = moon ? sinTime : -sinTime;
        float cy = moon ? cosTime : -cosTime;
        float x = 152 + 52 * sx;
        float y = 208 - 52 * cy;
        const u8* digit = bank + (0x6440 - CLOCK_START) + hour * 88;

        if (cy < -0.36f)
            continue;
        gDPPipeSync(dl++);
        gDPSetScissor(dl++, G_SC_NON_INTERLACE, 100, 150, 220, 215);
        gDPSetPrimColor(dl++, 0, 0, 255, moon ? 255 : 100, moon ? 55 : 110, 255);
        ClockRect(&dl, bank + ((moon ? 0x54e0 : 0x5720) - CLOCK_START), G_IM_FMT_IA, 8,
                  24, 24, 148 + 40 * sx, 202 - 34 * cy, 0);
        gDPPipeSync(dl++);
        gDPSetScissor(dl++, G_SC_NON_INTERLACE, 100, 150, 220, 218);
        gDPSetPrimColor(dl++, 0, 0, 0, 0, 0, 255);
        ClockRect(&dl, digit, G_IM_FMT_I, 4, 16, 11, x + 1, y + 1, 0);
        gDPSetPrimColor(dl++, 0, 0, 255, 255, 155, 255);
        ClockRect(&dl, digit, G_IM_FMT_I, 4, 16, 11, x, y, 0);
    }
    gDPPipeSync(dl++);
    gDPSetScissor(dl++, G_SC_NON_INTERLACE, 0, 0, 320, 240);
    if (final)
        DrawFinalHours(&dl, bank, time);
    gDPPipeSync(dl++);
    gSPEndDisplayList(dl++);
}

static int Play_MmClockSpeed(void)
{
    if (Config_Flag(CFG_MM_CLOCK_SPEED_VERYSLOW)) return 1;
    if (Config_Flag(CFG_MM_CLOCK_SPEED_SLOW)) return 2;
    if (Config_Flag(CFG_MM_CLOCK_SPEED_FAST)) return 6;
    if (Config_Flag(CFG_MM_CLOCK_SPEED_VERYFAST)) return 9;
    if (Config_Flag(CFG_MM_CLOCK_SPEED_SUPERFAST)) return 18;
    return 3;
}

enum {
    SONG_IDLE,
    SONG_INVERT,
    SONG_NEXT_HALF,
    SONG_SELECT,
    SONG_CONFIRM,
    SONG_FAST_FORWARD,
};

static TimeSelector sDt;
static int sSongState;

int Interface_MmClockActive(PlayState* play)
{
    return play && (Config_Flag(CFG_ER_DOORS_MIX_ROOMS) || Config_Flag(CFG_ER_BOSS)) &&
        gSaveContext.gameMode == GAMEMODE_NORMAL && !g.isCredits && Dungeon_HasMmClock(play);
}

static void SetClock(PlayState* play, u32 linear)
{
    u32 half;
    u8 day;

    half = (linear - Time_FromHalfDay(0)) >> 15;
    while (half < DT_HALF_COUNT && !(gSharedCustomSave.mm.halfDays & (1 << half)))
        linear = Time_FromHalfDay(++half);
    if (half >= DT_HALF_COUNT)
    {
        gComboCtx.pendingMoonCrash = 1;
        comboTransition(play, MASK_FOREIGN_ENTRANCE | ENTR_MM_CLOCK_TOWN_FROM_CLOCK_TOWER);
        return;
    }

    Time_Linear2Game(&day, &gMmSave.time, linear);
    if (day != gMmSave.day)
    {
        if (!gMmSave.day)
        {
            gMmSave.info.weekEventReg[55] &= ~0x02;
            gMmSave.info.weekEventReg[90] &= ~0x01;
            gMmSave.info.weekEventReg[89] &= ~0x48;
            gMmSave.info.weekEventReg[85] &= ~0x80;
        }
        gMmSave.info.bombersCaughtNum = 0;
        bzero(gMmSave.info.bombersCaughtOrder, sizeof(gMmSave.info.bombersCaughtOrder));
        gMmSave.info.weekEventReg[73] &= ~0x10;
        gMmSave.info.weekEventReg[85] &= ~0x02;
        gMmSave.day = day;
        gMmSave.daysElapsed = day;
        if (gMmSave.time == 0x4000)
            ++gMmSave.time;
    }
    gMmSave.isNight = half & 1;
}

static void ShowTimePrompt(PlayState* play)
{
    char* b = play->msgCtx.font.msgBuf;
    u32 day;
    u16 time;

    play->msgCtx.textBoxPos = sSongState == SONG_SELECT || sSongState == SONG_CONFIRM ? 2 : 3;
    play->msgCtx.choiceIndex = 0;
    comboTextAppendHeader(&b);
    if (sSongState == SONG_INVERT)
    {
        comboTextAppendStr(&b, gMmSave.daySpeed ? "Restore normal time?" : "Slow the flow of time?");
        comboTextAppendStr(&b, TEXT_NL);
    }
    else
    {
        DtTicksToDayTime(sDt.targetTicks, &day, &time);
        comboTextAppendStr(&b, sSongState == SONG_SELECT ? "Select a time." : "Travel to");
        comboTextAppendStr(&b, TEXT_NL TEXT_COLOR_YELLOW);
        DtAppendDayName(&b, day, time);
        if (sSongState == SONG_SELECT)
        {
            comboTextAppendStr(&b, TEXT_CZ TEXT_NL "Left/Right: Change" TEXT_NL "A: Confirm  B: Cancel" TEXT_SIGNAL TEXT_END);
            return;
        }
        comboTextAppendStr(&b, " ");
        DtAppendTime(&b, time);
        comboTextAppendStr(&b, TEXT_CZ "?");
    }
    comboTextAppendStr(&b, TEXT_NL TEXT_COLOR_GREEN TEXT_CHOICE2 "Yes" TEXT_NL "No" TEXT_END);
}

int Interface_StartMmTimeSong(PlayState* play, int inverted)
{
    if (!gMmSave.info.inventory.quest.songTime)
    {
        play->msgCtx.ocarinaMode = OCARINA_MODE_04;
        sSongState = SONG_IDLE;
        return 0;
    }
    if (!gMmSave.day)
    {
        SetClock(play, Time_LinearNewCycle());
        if (gComboCtx.pendingMoonCrash)
            return 0;
    }
    DtResetTarget(&sDt);
    if (inverted)
        sSongState = SONG_INVERT;
    else if (Config_Flag(CFG_MM_SONG_OF_DOUBLE_TIME_TIME_SELECTOR))
        sSongState = SONG_SELECT;
    else
    {
        sSongState = SONG_NEXT_HALF;
        u32 half = sDt.startTicks / DT_HALF_TICKS + 1;
        while (half < DT_HALF_COUNT && !(gSharedCustomSave.mm.halfDays & (1 << half)))
            ++half;
        sDt.targetTicks = half * DT_HALF_TICKS;
    }

    if (!inverted && (sDt.startTicks >= DT_MAX_TICKS || sDt.targetTicks > DT_MAX_TICKS))
    {
        PlayerDisplayTextBox(play, 0x88c, NULL);
        char* b = play->msgCtx.font.msgBuf;
        comboTextAppendHeader(&b);
        comboTextAppendStr(&b, "You cannot travel any further." TEXT_FADE("\x28") TEXT_END);
        play->msgCtx.ocarinaMode = OCARINA_MODE_04;
        sSongState = SONG_IDLE;
        return 0;
    }

    PlayerDisplayTextBox(play, 0xe0, NULL);
    ShowTimePrompt(play);
    return 1;
}

static void ChangeTimePrompt(PlayState* play, int state)
{
    sSongState = state;
    Message_ContinueTextbox(play, 0xe0);
    ShowTimePrompt(play);
}

static void MoveClockTarget(int dir)
{
    u32 previous = sDt.targetTicks;
    if (!DtMoveTarget(&sDt, dir))
        return;

    while (!(gSharedCustomSave.mm.halfDays & (1u << (sDt.targetTicks / DT_HALF_TICKS))))
    {
        u32 boundary = sDt.targetTicks;
        DtStepTarget(&sDt, dir);
        if (boundary == sDt.targetTicks)
        {
            sDt.targetTicks = previous;
            break;
        }
    }
}

int Interface_UpdateMmTimeSong(PlayState* play)
{
    Input* input = &play->state.input[0];
    int state = Message_GetState(&play->msgCtx);

    if (state == TEXT_STATE_NONE || sSongState == SONG_IDLE || sSongState == SONG_FAST_FORWARD)
    {
        sSongState = SONG_IDLE;
        return 0;
    }
    if (sSongState == SONG_SELECT)
    {
        u32 previous = sDt.targetTicks;
        int dir = DtReadHorizontalInput(&sDt, input);
        if (input->press.button & B_BUTTON)
        {
            Message_Close(play);
            sSongState = SONG_IDLE;
        }
        else
        {
            if (dir)
                MoveClockTarget(dir);
            if (sDt.targetTicks != previous)
            {
                PlaySound(NA_SE_SY_CURSOR);
                if (!DtSameHalf(sDt.targetTicks, previous) && !(input->press.button & A_BUTTON))
                    ChangeTimePrompt(play, SONG_SELECT);
            }
            if (input->press.button & A_BUTTON)
                ChangeTimePrompt(play, SONG_CONFIRM);
            return 1;
        }
    }
    else if ((input->press.button & B_BUTTON) && state == TEXT_STATE_CHOICE)
    {
        if (sSongState == SONG_CONFIRM)
        {
            ChangeTimePrompt(play, SONG_SELECT);
            return 1;
        }
        Message_Close(play);
        sSongState = SONG_IDLE;
    }
    else if (state != TEXT_STATE_CLOSING)
        return 1;
    else if (play->msgCtx.choiceIndex && sSongState == SONG_CONFIRM)
    {
        ChangeTimePrompt(play, SONG_SELECT);
        return 1;
    }
    else
    {
        if (!play->msgCtx.choiceIndex)
        {
            if (sSongState == SONG_INVERT)
                gMmSave.daySpeed = gMmSave.daySpeed ? 0 : Time_InvertedSpeed();
            else if (sDt.targetTicks > sDt.startTicks)
            {
                if (sSongState == SONG_CONFIRM && DtSameHalf(sDt.startTicks, sDt.targetTicks))
                {
                    sDt.targetTicks = DtGetLandingTicks(sDt.targetTicks);
                    if (sDt.targetTicks > sDt.startTicks)
                        sSongState = SONG_FAST_FORWARD;
                }
                else
                    SetClock(play, Time_FromHalfDay(0) + DtGetFinalTargetTicks(&sDt));
            }
        }
        if (sSongState != SONG_FAST_FORWARD)
            sSongState = SONG_IDLE;
    }
    play->msgCtx.ocarinaMode = OCARINA_MODE_04;
    return 0;
}

extern s16 sQuakeRequestCount;

typedef struct {
    s16 index;
    s16 duration;
    Camera* camera;
    u32 type;
    s16 y, x, fov, roll;
    Vec3s orientation;
    s16 speed;
    s16 isRelativeToScreen;
    s16 timer;
    s16 camId;
} OotQuakeRequest;

extern s16 (*sQuakeCallbacks[])(OotQuakeRequest*, ShakeInfo*);
extern void Quake_UpdateShakeInfo(OotQuakeRequest* req, ShakeInfo* shake, float y, float x);
extern Vec3f Camera_CalcUpFromPitchYawRoll(s16 pitch, s16 yaw, s16 roll);

#define MOON_QUAKE_TAG 0x4d4d

static Camera* sQuakeCamera;
static s16 sMoonRoll;

static s16 UpdateCameraQuakes(Camera* camera, ShakeInfo* shake)
{
    sQuakeCamera = camera;
    sMoonRoll = 0;
    return Quake_Update(camera, shake);
}
PATCH_CALL(0x80048b98, UpdateCameraQuakes);

static s16 UpdateQuakeRequest(OotQuakeRequest* req, ShakeInfo* shake)
{
    if (req->orientation.z != MOON_QUAKE_TAG)
        return sQuakeCallbacks[req->type](req, shake);

    if (req->timer <= 0)
        return 0;

    if (req->type == QUAKE_TYPE_4)
    {
        float y = (2.f * Rand_ZeroOne() - 1.f) * ((float)req->timer / req->duration);
        Quake_UpdateShakeInfo(req, shake, y, Rand_ZeroOne() * y);
        --req->timer;
    }
    else
        sQuakeCallbacks[req->type](req, shake);

    if (req->timer && req->camera == sQuakeCamera && shake->upPitchOffset > sMoonRoll)
        sMoonRoll = shake->upPitchOffset;
    shake->upPitchOffset = 0;
    shake->upYawOffset = 0;
    return req->timer;
}
PATCH_CALL(0x8007da04, UpdateQuakeRequest);

static Vec3f QuakeCameraUp(s16 pitch, s16 yaw, s16 roll)
{
    return Camera_CalcUpFromPitchYawRoll(pitch, yaw, roll + sMoonRoll);
}
PATCH_CALL(0x80048c54, QuakeCameraUp);

static void UpdateMoonQuakes(PlayState* play)
{
    static const u16 masks[] = { 0xffc, 0x7fc, 0x3fc, 0x1fc };
    static s16 timer;
    u16 time = gMmSave.time;
    Camera* camera = play->cameraPtrs[CAM_ID_MAIN];
    s16 quake;

    if (gMmSave.day != 3 || !camera || play->activeCamId != CAM_ID_MAIN)
        return;

    if (time > 0 && time < CLOCK_TIME(6, 0) && !(time & masks[time >> 12]) && sQuakeRequestCount < 2)
    {
        quake = Quake_Request(camera, QUAKE_TYPE_4);
        if (quake)
        {
            Quake_SetSpeed(quake, 30000);
            Quake_SetOrientation(quake, 1, (Vec3s){ 0, 0, MOON_QUAKE_TAG });
            Quake_SetPerturbations(quake, (time >> 12) + 2, 1, 5, 60);
            timer = 80 + (time >> 10) - gMmSave.daySpeed;
            Quake_SetDuration(quake, timer);
        }
    }
    if ((((time + 0x4d2) & 0xdffc) == 0xc000 || !(play->state.frameCount & 0x3ff)) &&
        sQuakeRequestCount < 2)
    {
        quake = Quake_Request(camera, QUAKE_TYPE_3);
        if (quake)
        {
            Quake_SetSpeed(quake, 16000);
            Quake_SetOrientation(quake, 1, (Vec3s){ 0, 0, MOON_QUAKE_TAG });
            Quake_SetPerturbations(quake, 1, 0, 0, time & 0x3f);
            timer = 120 - gMmSave.daySpeed;
            Quake_SetDuration(quake, timer);
        }
    }
    if (timer > 0)
    {
        --timer;
        PlaySound(NA_SE_EV_EARTHQUAKE - SFX_FLAG);
    }
}

static void UpdateClockBells(u16 previous)
{
    u16 bell = Time_NextBell(gMmSave.day, previous);
    u16 sfx;

    if ((u16)(bell - previous) <= (u16)(gMmSave.time - previous) &&
        comboEnemySfxId(0x2917, &sfx))
        Audio_PlaySfxGeneral(sfx, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
}

void Interface_UpdateMmClock(PlayState* play)
{
    u32 linear;

    if (!Interface_MmClockActive(play))
    {
        sSongState = SONG_IDLE;
        return;
    }
    if (sSongState == SONG_SELECT)
    {
        u32 day;
        u16 time;
        DtTicksToDayTime(sDt.targetTicks, &day, &time);
        DrawClock(play, day, time);
        return;
    }
    if (IS_PAUSED(&play->pauseCtx) || play->msgCtx.msgMode != 0 ||
        Play_InCsMode(play) || Player_InCsMode(play))
        return;

    linear = gMmSave.day ? Time_Game2Linear(gMmSave.day, gMmSave.time) : Time_LinearNewCycle();
    u16 previous = gMmSave.time;
    u8 day = gMmSave.day;
    int elapsed = 0;
    if (sSongState == SONG_FAST_FORWARD)
    {
        u32 target = Time_FromHalfDay(0) + sDt.targetTicks;
        linear += DT_FAST_FORWARD_SPEED;
        if (linear >= target)
        {
            linear = target;
            sSongState = SONG_IDLE;
        }
    }
    else
    {
        elapsed = Play_MmClockSpeed() + gMmSave.daySpeed;
        linear += elapsed;
    }
    SetClock(play, linear);
    if (!gComboCtx.pendingMoonCrash)
    {
        if (gMmSave.day == 3 && gMmSave.time < 0x4000)
            Audio_FinalHours(play);
        if (elapsed > 0 && day == gMmSave.day && (u16)(gMmSave.time - previous) == elapsed)
            UpdateClockBells(previous);
        UpdateMoonQuakes(play);
        DrawClock(play, gMmSave.day, gMmSave.time);
    }
}
