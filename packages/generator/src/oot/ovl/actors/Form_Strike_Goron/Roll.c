#include <combo/oot/form_combat.h>
#include <combo/oot/regs.h>
#include <combo/oot/player_action.h>
#include <combo/magic.h>
#include <combo/player.h>
#include <combo/enemy.h>
#include <combo/collision.h>
#include <combo/config.h>
#include "form_combat/movement_stick.h"
#include "form_combat/combat.h"

static const volatile struct
{
    s16 minChargeSpin;
    s16 minSpeed;
    s16 resetChargeOnLanding;
} sSpikeParams = { 0x36b0, 12, 1 };
EXPORT_SYMBOL(GORON_SPIKE_PARAMS, sSpikeParams);

static s16 sRollStickYaw;

static s16 stickWorldYaw(PlayState* play, Input* input, s16 neutral)
{
    if (input->rel.stick_x || input->rel.stick_y)
        return play->cameraPtrs[play->activeCamId]->inputDir.y + sRollStickYaw;
    return neutral;
}

static u32 sTransitionFrame;
static f32 sTransitionSpeed;
static s16 sTransitionYaw;
static s16 sTransitionShapeYaw;
static u8 sTransitionActive;
static f32 sCurlFrame;
static u8 sRunningCurl;
static u8 sReleaseRoll;
static u8 sChargedBonk;
static FormGoronRollState* sPendingState;
static FormGoronRollState* sLandingCurlState;
static u32 sLandingCurlFrame = ~0u;
static Input sRollInput;
static u32 sRollHitFrame = ~0u;
static void advanceBall(FormCombatActor*, PlayState*, Player*, Input*, FormGoronRollState*);
static void releaseBall(PlayState*, Player*, Input*, FormGoronRollState*);

extern const ComboImportedPlayerAnimationHeader gPlayerAnim_form_goron_run_curl;

int Form_GoronTransition(PlayState* play)
{
    return (sTransitionActive && sTransitionFrame == play->gameplayFrames) ||
        (sLandingCurlState && sPendingState == sLandingCurlState && sLandingCurlFrame == play->gameplayFrames);
}

int Form_GoronRollHitActive(PlayState* play)
{
    return OotForm_GoronRolling() && sRollHitFrame == play->gameplayFrames;
}

static void rollTransition(PlayState* play, Player* player, Input* input, FormGoronRollState* state, int leaving)
{
    sTransitionFrame = play->gameplayFrames;
    sTransitionActive = 1;
    sReleaseRoll = leaving;
    sTransitionSpeed = state->speed;
    sTransitionYaw = state->yaw;
    sTransitionShapeYaw = state->shapeYaw;
    if (!leaving || state != sLandingCurlState)
    {
        player->speedXZ = player->actor.speed = leaving ? 0.f : sTransitionSpeed;
        player->yaw = player->actor.world.rot.y = sTransitionYaw;
        player->actor.shape.rot.y = sTransitionShapeYaw;
    }
    input->cur.stick_x = input->cur.stick_y = input->rel.stick_x = input->rel.stick_y = 0;
    input->cur.button &= ~B_BUTTON;
    input->press.button &= ~B_BUTTON;
    input->rel.button &= ~B_BUTTON;
}

static void beginCurl(Player* player, FormGoronRollState* state, int landing)
{
    state->speed = landing ? player->speedXZ : MAX(0.f, player->speedXZ);
    state->velocity = state->speed * 500.f;
    state->yaw = (landing || state->speed > 0.f) ? player->actor.shape.rot.y : player->yaw;
    state->shapeYaw = player->actor.shape.rot.y;
    state->steeringYaw = state->yaw;
    state->driftAngle = state->driftYaw = state->inputLock = 0;
    state->slip = 0.f;
    state->bank = 0;
    state->angle = state->bounce = 0;
    state->squash = state->poundTint = 0.f;
    state->poundHold = 0;
    sChargedBonk = 0;
    sRunningCurl = landing || state->speed > 0.f;
    sCurlFrame = 0.f;
    sLandingCurlState = landing ? state : NULL;
}

static void completeCurl(Player* player, FormGoronRollState* state)
{
    state->speed = player->speedXZ;
    state->velocity = state->speed * 500.f;
    state->yaw = state->steeringYaw = player->yaw;
    state->shapeYaw = player->actor.shape.rot.y;
    state->slip = 0.f;
}

int Form_RunGoronLanding(FormCombatActor* combat, PlayState* play, Player* player)
{
    if (player != GET_PLAYER(play) || OotPlayerForm() != ITEM_OOT_FORM_GORON ||
        player->actionFunc != OverlayAddr(0x808421c8) || !(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
        combat->action != FORM_ACTION_IDLE || !combat->roll || combat->roll->rolling || combat->roll->curlFrame ||
        Form_GoronTransition(play) || Player_HasItemActionOoT(player) ||
        player->csAction || Play_InCsMode(play) || play->msgCtx.msgMode ||
        play->pauseCtx.state || play->transitionTrigger || OotForm_IsClimbing(player) ||
        (player->stateFlags1 & (PLAYER_STATE1_26 | PLAYER_STATE1_29 | PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING |
                               PLAYER_ACTOR_STATE_GET_ITEM | PLAYER_ACTOR_STATE_HOLD_ITEM)))
        return 0;

    if ((player->stateFlags2 & PLAYER_STATE2_19) || (player->stateFlags1 & PLAYER_STATE1_HOSTILE_LOCK_ON) ||
        player->skelAnime.animation == (void*)0x04003148 || player->fallDistance <= 80 ||
        player->fallDistance >= 800)
        return 0;
    int nativeForward = player->controlStickDirections[player->controlStickDataIndex] == 0;
    int mmForward = Config_Flag(CFG_OOT_AIR_PHYSICS_MM) && OotForm_GetAirStickDirection(player, play) == 0;
    if (!nativeForward && !mmForward)
        return 0;

    player->stateFlags1 &= ~(PLAYER_STATE1_18 | PLAYER_STATE1_19);
    if (mmForward)
    {
        FormGoronRollState* state = combat->roll;
        memset(state, 0, sizeof(*state));
        beginCurl(player, state, 1);
        sLandingCurlFrame = play->gameplayFrames;
        Player_SetupActionOoT(play, player, Player_GetIdleActionOoT(), 0);
        state->curlFrame = 1;
        combat->meleePose = &gPlayerAnim_form_goron_run_curl;
        combat->meleeFrame = 0.f;
        combat->meleeRootMotion = 0;
        rollTransition(play, player, &play->state.input[0], state, 0);
        OotForm_PlaySfx(player, 0x08e6);
    }
    else
    {
        s32 impact = ((s32 (*)(PlayState*, Player*))OverlayAddr(0x80841f08))(play, player);
        if (impact >= 0)
        {
            void* anim = (player->modelAnimType == 1 || player->modelAnimType == 2) ?
                (void*)0x04003020 : (void*)0x04003028;
            ((void (*)(Player*, void*, PlayState*))OverlayAddr(0x808381b4))(player, anim, play);
            if (impact > 0)
            {
                player->skelAnime.endFrame = 8.f;
                player->av2.actionVar2 = impact == 1 ? 10 : 20;
            }
        }
    }
    return 1;
}

int Form_RunGoronRoll(FormCombatActor* combat, PlayState* play, Player* player)
{
    if (!OotForm_GoronRolling() && !Form_GoronTransition(play))
        return 0;
    if (combat->action == FORM_ACTION_GORON_POUND && (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER))
    {
        combat->action = FORM_ACTION_IDLE;
        return 0;
    }
    int landingCurl = sLandingCurlState && sPendingState == sLandingCurlState &&
        sLandingCurlFrame == play->gameplayFrames;
    if (Player_HasItemActionOoT(player) || player->csAction || Play_InCsMode(play) ||
        play->msgCtx.msgMode || play->transitionTrigger ||
        player->actionFunc == OverlayAddr(0x8084daa0) || OotForm_IsClimbing(player) ||
        (landingCurl && player->actionFunc != Player_GetIdleActionOoT()) ||
        (player->stateFlags1 & (PLAYER_STATE1_26 | PLAYER_STATE1_29 | PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING |
                               PLAYER_ACTOR_STATE_GET_ITEM | PLAYER_ACTOR_STATE_HOLD_ITEM)))
    {
        if (landingCurl)
        {
            memset(sLandingCurlState, 0, sizeof(*sLandingCurlState));
            sLandingCurlState = sPendingState = NULL;
        }
        return 0;
    }
    if (landingCurl)
    {
        FormGoronRollState* state = sPendingState;
        sPendingState = NULL;
        if (sCurlFrame < 6.f)
        {
            sCurlFrame = MIN(6.f, sCurlFrame + R_UPDATE_RATE * 0.75f);
            state->curlFrame = MIN(7, 1 + (int)sCurlFrame);
            combat->meleePose = &gPlayerAnim_form_goron_run_curl;
            combat->meleeFrame = sCurlFrame;
            combat->meleeRootMotion = 0;
            return 1;
        }
        completeCurl(player, state);
        state->curlFrame = 8;
        if (!(sRollInput.cur.button & A_BUTTON))
            releaseBall(play, player, &sRollInput, state);
        else
        {
            state->rolling = 1;
            sPendingState = state;
        }
        sLandingCurlState = NULL;
    }
    if (sPendingState)
    {
        player->stateFlags2 |= PLAYER_STATE2_5 | PLAYER_STATE2_6;
        if ((player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && ABS((s32)sPendingState->velocity) > 0xfa0)
            player->stateFlags2 |= PLAYER_STATE2_3;
        advanceBall(combat, play, player, &sRollInput, sPendingState);
        if (combat->action == FORM_ACTION_IDLE || (combat->action == FORM_ACTION_GORON_POUND &&
            sPendingState->poundPhase == GORON_POUND_IMPACT))
            sRollHitFrame = play->gameplayFrames;
        sPendingState = NULL;
    }
    if (Form_GoronTransition(play) && sReleaseRoll)
    {
        player->actor.world.pos = player->actor.prevPos;
        Player_SetupActionOoT(play, player, Player_GetIdleActionOoT(), 1);
        LinkAnimation_Change(play, &player->skelAnime, (LinkAnimationHeader*)&gPlayerAnim_pg_maru_change,
            -(2.f / 3.f), 7.f, 0.f, ANIMMODE_ONCE, 0.f);
    }
    return 1;
}

void Form_AfterGoronRoll(FormCombatActor* combat, PlayState* play, Player* player)
{
    if (sTransitionActive && sTransitionFrame == play->gameplayFrames && sLandingCurlFrame != play->gameplayFrames)
    {
        player->speedXZ = player->actor.speed = sTransitionSpeed;
        player->yaw = player->actor.world.rot.y = sTransitionYaw;
        player->actor.shape.rot.y = sTransitionShapeYaw;
    }
}

void Form_ResetGoronMagic(FormCombatActor* combat, PlayState* play)
{
    if (combat->goronMagicFlash)
    {
        combat->goronMagicFlash = 0;
        if (gSaveContext.magicState == MAGIC_STATE_IDLE)
            Magic_Reset(play);
    }
}

static int rollWallHit(FormCombatActor* combat, PlayState* play, Player* player, FormGoronRollState* state)
{
    Actor* actor = &player->actor;
    if (state->speed < 12.f)
        return 0;

    Actor* tree = player->cylinder.base.oc;
    int hitTree = (player->cylinder.base.ocFlags1 & OC1_HIT) && tree &&
        tree->id == ACTOR_EN_WOOD02 && ABS((s32)(s16)(state->yaw - tree->yawTowardsPlayer)) > 0x6000;
    if ((actor->bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH) && !hitTree &&
        !(actor->bgCheckFlags & BGCHECKFLAG_PLAYER_WALL_INTERACT))
        return 0;
    s16 incidence = state->yaw - (actor->wallYaw + 0x8000);

    int frontal = hitTree || ((actor->bgCheckFlags & BGCHECKFLAG_PLAYER_WALL_INTERACT) &&
                              ABS((s32)incidence) < 0x1c00);
    if (!frontal && (!(actor->bgCheckFlags & BGCHECKFLAG_WALL) || !actor->wallPoly))
        return 0;
    if (frontal)
    {
        if (hitTree)
            tree->home.rot.y = 1;
        else if (actor->wallBgId != BGCHECK_SCENE)
        {
            DynaPolyActor* dyna = DynaPoly_GetActor(&play->colCtx, actor->wallBgId);
            if (dyna && dyna->actor.id == ACTOR_OBJ_KIBAKO2)
                dyna->actor.home.rot.z = 1;
        }
        state->speed = -player->speedXZ * 0.1f;
        sChargedBonk = state->spikes != 0;
        state->spikes = state->spikeCharge = state->magicTimer = 0;
        Form_ResetGoronMagic(combat, play);
        actor->velocity.y = 10.f;
        actor->bgCheckFlags &= ~(BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH);
        player->stateFlags1 |= PLAYER_STATE1_18;
        player->fallStartHeight = actor->world.pos.y;
        ((void (*)(PlayState*, s32, s32, s32))OverlayAddr(0x80840a6c))(play, 33267, 3, 12);
        Rumble_Request(0.f, 255, 20, 150);
        OotForm_PlaySfx(player, 0x083e);
        OotForm_PlayVoice(player, 0x6804);
    }
    else
    {
        s32 magnitude = (ABS((s32)incidence) + 0x100) & ~0x1ff;
        s16 quantized = incidence < 0 ? -magnitude : magnitude;
        state->yaw += 0x8000 - 2 * quantized;
        state->shapeYaw = state->yaw;
        state->slip += state->speed * 0.05f;
        state->steeringYaw = state->yaw;
        state->bounce = 4;
        OotForm_PlaySfx(player, 0x185e);
    }
    return frontal;
}

static void updateShellSpring(FormGoronRollState* state);

static void releaseBall(PlayState* play, Player* player, Input* input, FormGoronRollState* state)
{
    updateShellSpring(state);
    state->squash = 0.f;
    OotForm_PlaySfx(player, 0x8e7);
    rollTransition(play, player, input, state, 1);
    sCurlFrame = 0.f;
    sRunningCurl = sChargedBonk = 0;
    state->curlFrame = 0;
    state->rolling = state->spikes = state->spikeCharge = state->magicTimer = 0;
    state->bank = player->actor.shape.rot.z = 0;
}

void Form_UpdateGoronRoll(FormCombatActor* combat, PlayState* play, Player* player, Input* input, FormGoronRollState* state)
{
    Actor* actor = &player->actor;
    FormStrike* strike = (FormStrike*)combat;
    if (state->rolling)
        player->formBodyCollision = ((strike->attack.base.atFlags | strike->pound.base.atFlags) & AT_HIT) ?
            PLAYER_FORM_BODY_ATTACK_HIT : PLAYER_FORM_BODY_GORON_SHELL;
    strike->attack.base.atFlags &= ~AT_HIT;
    strike->pound.base.atFlags &= ~AT_HIT;
    combat->roll = state;
    sTransitionActive = 0;
    sReleaseRoll = 0;
    sPendingState = NULL;
    sRollHitFrame = ~0u;
    sRollInput = *input;
    sRollStickYaw = Form_AdjustMovementStick(input, &sRollInput);
    if (combat->meleePose == &gPlayerAnim_form_goron_run_curl || combat->meleePose == &gPlayerAnim_pg_maru_change)
        combat->meleePose = NULL;
    int openDoor = player->doorType != PLAYER_DOORTYPE_NONE && (input->press.button & A_BUTTON);
    if (openDoor || Player_HasItemActionOoT(player) ||
        player->actionFunc == OverlayAddr(0x8084daa0) || Play_InCsMode(play) ||
        play->msgCtx.msgMode || play->pauseCtx.state || play->transitionTrigger ||
        (player->stateFlags1 & (PLAYER_STATE1_29 | PLAYER_ACTOR_STATE_HOLD_ITEM |
                                PLAYER_ACTOR_STATE_TRANSITION | PLAYER_ACTOR_STATE_FROZEN)))
    {
        if (openDoor && (state->curlFrame || state->rolling))
            player->speedXZ = actor->speed = 0.f;
        Form_ResetGoronMagic(combat, play);
        memset(state, 0, sizeof(*state));
        sLandingCurlState = NULL;
        actor->shape.rot.z = 0;
        return;
    }
    if (sLandingCurlState == state)
    {
        if (Config_Flag(CFG_OOT_AIR_PHYSICS_MM) && state->curlFrame && !state->rolling)
        {
            sLandingCurlFrame = play->gameplayFrames;
            sPendingState = state;
            return;
        }
        sLandingCurlState = NULL;
    }
    if (state->curlFrame || state->rolling)
        input->cur.stick_x = input->cur.stick_y = input->rel.stick_x = input->rel.stick_y = 0;
    int grounded = !!(actor->bgCheckFlags & BGCHECKFLAG_GROUND);
    if (!state->curlFrame && !state->rolling && (input->press.button & A_BUTTON) &&
        (actor->bgCheckFlags & BGCHECKFLAG_PLAYER_WALL_INTERACT) &&
        actor->wallBgId != BGCHECK_SCENE)
    {
        DynaPolyActor* wall = DynaPoly_GetActor(&play->colCtx, actor->wallBgId);
        if (wall && (wall->actor.id == ACTOR_BG_HEAVY_BLOCK || wall->actor.id == ACTOR_OBJ_OSHIHIKI))
            return;
    }
    int heldA = !!(input->cur.button & A_BUTTON);
    int curl = (heldA || state->spikes || (state->curlFrame && !state->rolling)) &&
        (state->curlFrame || grounded) && !(state->rolling && sChargedBonk && actor->velocity.y < 0.f);
    if (!state->spikes)
        Form_ResetGoronMagic(combat, play);
    if (!state->curlFrame)
    {
        int targeting = (input->cur.button & Z_TRIG) ||
            (player->stateFlags1 & (PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS | PLAYER_STATE1_PARALLEL));
        int sideOrBack = SQ((int)sRollInput.rel.stick_x) + SQ((int)sRollInput.rel.stick_y) >= 55 * 55 &&
            ((u16)(stickWorldYaw(play, &sRollInput, actor->shape.rot.y) - actor->shape.rot.y + 0x2000) >> 14) != 0;
        int wallAction = (actor->bgCheckFlags & BGCHECKFLAG_PLAYER_WALL_INTERACT) &&
            (player->stateFlags2 & PLAYER_STATE2_0);
        if (!grounded || (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER) ||
            !(input->press.button & A_BUTTON) || (input->cur.button & R_TRIG) ||
            (targeting && sideOrBack) ||
            player->stateFlags1 & (PLAYER_STATE1_ACTOR_CARRY | PLAYER_STATE1_20) ||
            ((player->stateFlags2 & PLAYER_STATE2_CAN_ACCEPT_TALK_OFFER) && player->talkActor) ||
            (player->stateFlags2 & PLAYER_STATE2_DO_ACTION_ENTER) || wallAction ||
            player->doorType != PLAYER_DOORTYPE_NONE || player->interactRangeActor)
            return;
        Player_SetupActionOoT(play, player, Player_GetIdleActionOoT(), 0);
    }
    if (curl && !state->rolling && (input->press.button & A_BUTTON))
        OotForm_PlaySfx(player, 0x08e6);
    input->press.button &= ~A_BUTTON;
    input->cur.button &= ~A_BUTTON;
    input->rel.button &= ~A_BUTTON;
    if (!curl)
    {
        releaseBall(play, player, input, state);
        return;
    }
    if (state->curlFrame < 8)
    {
        if (!state->curlFrame)
        {
            beginCurl(player, state, 0);
        }
        else
        {
            f32 last = sRunningCurl ? 6.f : 7.f;
            if (sCurlFrame >= last)
                state->curlFrame = 8;
            else
                sCurlFrame = MIN(last, sCurlFrame + R_UPDATE_RATE * (sRunningCurl ? 0.75f : (1.f / 3.f)));
        }
        if (state->curlFrame < 8)
        {
            state->curlFrame = MIN(7, 1 + (int)sCurlFrame);
            combat->meleePose = sRunningCurl ? &gPlayerAnim_form_goron_run_curl : &gPlayerAnim_pg_maru_change;
            combat->meleeFrame = sCurlFrame;
            combat->meleeRootMotion = 0;
            rollTransition(play, player, input, state, 0);
            return;
        }
        completeCurl(player, state);
        if (!heldA)
        {
            releaseBall(play, player, input, state);
            return;
        }
    }
    state->rolling = 1;
    sPendingState = state;
}

static f32 wheelFloor(PlayState* play, Player* p, f32 side)
{
    Actor* a = &p->actor;
    Vec3f pos = { a->world.pos.x + Math_CosS(a->shape.rot.y) * side, a->world.pos.y + 60.f,
                  a->world.pos.z - Math_SinS(a->shape.rot.y) * side };
    CollisionPoly* poly;
    s32 bg;
    return BgCheck_EntityRaycastDown4(&play->colCtx, &poly, &bg, a, &pos);
}

static void rollGround(PlayState* play, Player* p, FormGoronRollState* state,
                       f32 target, s16 targetYaw, f32 pitch, s16* spin)
{
    s16 drift = state->yaw - state->steeringYaw;
    f32 cosine = Math_CosS(drift);
    if (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH)
    {
        state->slip += state->speed * 0.05f;
        if (sSpikeParams.resetChargeOnLanding && !state->spikes)
            state->spikeCharge = 0;
    }
    if (!state->spikes && state->spikeCharge >= 50)
    {
        if (gSaveContext.magicState == MAGIC_STATE_IDLE && gSave.info.playerData.magic >= 2)
        {
            state->speed = 18.f;
            state->spikes = 1;
            state->magicTimer = 0;
            OotForm_PlaySfx(p, 0x9a3);
        }
        else
            state->spikeCharge = 0;
    }
    state->slip = state->spikes ? CLAMP(state->slip, 0.f, 0.9f) : 0.f;
    f32 forward = (1.f - state->slip) * state->speed * cosine;
    if (forward < 0.f || (!target && ABS((s32)drift) > 0xfa0))
        forward = 0.f;
    Math_StepToF(&state->slip, 0.f, fabsf(cosine) * 20.f);
    int traction = (s32)(forward * 500.f);
    *spin = MAX(*spin, traction);
    f32 x = state->speed * Math_SinS(state->yaw) - forward * Math_SinS(state->steeringYaw);
    f32 z = state->speed * Math_CosS(state->yaw) - forward * Math_CosS(state->steeringYaw);

    s16 turn = targetYaw - state->steeringYaw;
    int braking = 0;
    if (ABS((s32)turn) > 0x6000)
    {
        braking = !Math_StepToF(&forward, 0.f, state->spikeCharge ? 0.f : 1.f);
        if (!braking)
        {
            if (target != 0.f)
                state->steeringYaw = targetYaw;
            else
                targetYaw = state->steeringYaw;
            turn = 0;
        }
    }
    if (braking)
    {
        if (!state->spikes)
            state->spikeCharge = 0;
        if (!state->spikeCharge)
            *spin = -0xfa0;
    }
    else
    {
        int sfx = p->floorSfxOffset & 15;
        int slick = sfx == (NA_SE_PL_WALK_ICE & 15) ||
            sfx == (NA_SE_PL_WALK_SAND & 15) || (p->actor.floorPoly &&
            SurfaceType_GetFloorType(&play->colCtx, p->actor.floorPoly, p->actor.floorBgId) == 5);
        f32 accel = slick && (s32)(target * 400.f) - traction >= 2000 ? 0.08f : state->velocity * 0.0003f;
        if (!state->spikes)
        {
            if (state->velocity >= sSpikeParams.minChargeSpin && gSaveContext.magicState == MAGIC_STATE_IDLE &&
                gSave.info.playerData.isMagicAcquired && gSave.info.playerData.magic >= 2)
            {
                ++state->spikeCharge;
                comboEnemySfxFlagged(&p->actor, 0x8eb - SFX_FLAG);
            }
            else
                state->spikeCharge = 0;
        }
        Math_AsymStepToF(&forward, target, MAX(0.f, accel), MAX(0.f, pitch * 8.f + 0.6f));
        s16 rate = (s16)(fabsf(p->actor.speed) * 20.f) + 300;
        s16 bank = -(turn * 0.5f);
        state->slip += (f32)(bank * bank) * 8e-9f;
        Math_ScaledStepToS(&state->steeringYaw, targetYaw, rate);
        f32 left = wheelFloor(play, p, -30.f);
        f32 rise = wheelFloor(play, p, 30.f) - left;
        s16 slope = fabsf(rise) > 100.f ? 0 : Math_Atan2S(60.f, rise);
        if (ABS((s32)slope) > 0x2aaa)
            slope = 0;
        Math_ScaledStepToS(&state->bank, bank + slope, rate);
    }

    f32 sideways = sqrtf(x * x + z * z);
    if (state->spikes)
    {
        if (ABS((s32)drift) + ABS((s32)p->floorPitch) > 0x3a98)
        {
            state->spikes = state->spikeCharge = state->velocity = 0;
            state->inputLock = 20;
            Magic_Reset(play);
        }
    }
    else if (p->actor.floorPoly)
    {
        f32 downhillX = x + 0.6f * COLPOLY_GET_NORMAL(p->actor.floorPoly->normal.x);
        f32 downhillZ = z + 0.6f * COLPOLY_GET_NORMAL(p->actor.floorPoly->normal.z);
        f32 downhill = sqrtf(downhillX * downhillX + downhillZ * downhillZ);
        if (downhill < sideways || downhill < 6.f)
        {
            x = downhillX;
            z = downhillZ;
            sideways = downhill;
        }
    }
    if (sideways)
    {
        f32 residual = MAX(0.f, sideways - 0.3f);
        f32 factor = residual / sideways;
        x *= factor;
        z *= factor;
        if (residual)
            state->driftYaw = Math_Atan2S(z, x);
        if (!state->velocity)
        {
            s32 previous = state->driftAngle;
            s32 step = residual * 800.f;
            state->driftAngle += (s16)step;
            if (step && ((previous + step) * previous <= 0))
                OotForm_PlaySfx(p, 0x990 + (p->floorSfxOffset & 15));
        }
    }
    x += Math_SinS(state->steeringYaw) * forward;
    z += Math_CosS(state->steeringYaw) * forward;
    state->speed = MIN(18.f, sqrtf(x * x + z * z));
    state->yaw = Math_Atan2S(z, x);
}

static void updateShellSpring(FormGoronRollState* state)
{
    f32 squashTarget = ABS((s32)state->velocity) * 0.00004f;
    state->squashVelocity += state->squash < squashTarget ? 0.08f : -0.07f;
    state->squashVelocity = CLAMP(state->squashVelocity, -0.2f, 0.14f);
    if (fabsf(state->squashVelocity) >= 0.12f)
        state->squash = CLAMP(state->squash + state->squashVelocity, -0.7f, 0.3f);
    else
    {
        f32 previous = state->squash;
        state->squash += state->squashVelocity;
        if ((state->squash - squashTarget) * (previous - squashTarget) <= 0.f)
        {
            state->squash = squashTarget;
            state->squashVelocity = 0.f;
        }
    }
}

static void goronPoundImpact(PlayState* play, Player* player)
{
    Actor* actor = &player->actor;
    Vec3f zero = { 0.f, 0.f, 0.f };
    ((void (*)(PlayState*, s32, s32, s32))OverlayAddr(0x80840a6c))(play, 27767, 7, 20);
    Rumble_Request(0.f, 255, 20, 150);
    play->actorCtx.unk_02 = 4;
    comboEnemySfxActor(actor, 0x08e8);
    Actor_PlaySfx(actor, NA_SE_PL_LAND + (player->floorSfxOffset & 15));
    EffectSsBlast_SpawnWhiteShockwave(play, &actor->world.pos, &zero, &zero);
    Actor_Spawn(&play->actorCtx, play, ACTOR_OOT_GORON_IMPACT,
        actor->world.pos.x, actor->floorHeight, actor->world.pos.z, 0, 0, 0, 0);
}

static void updatePound(FormCombatActor* combat, PlayState* play, Player* player, FormGoronRollState* state)
{
    Actor* actor = &player->actor;
    player->fallStartHeight = actor->world.pos.y;
    if (state->poundPhase == GORON_POUND_START)
    {
        state->poundPhase = GORON_POUND_AIR;
        state->bounce = state->spikeCharge = 0;
        state->velocity = MAX(state->velocity, 0x1f40);
        state->squashVelocity = 1.f;
        actor->velocity.y = 14.f;
        actor->gravity = REG(68) / 100.f;
        player->stateFlags1 |= PLAYER_STATE1_18;
        actor->bgCheckFlags &= ~(BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH);
        return;
    }
    if (!(actor->bgCheckFlags & BGCHECKFLAG_GROUND))
    {
        state->driftAngle = 0;
        Math_ScaledStepToS(&state->bank, 0, 400);
        state->squashVelocity += actor->velocity.y * 0.005f;
        if (state->poundPhase != GORON_POUND_AIR)
            return;
        if (actor->velocity.y <= 0.f)
        {
            state->poundHold = 10;
            state->poundEcho = actor->velocity.y <= -1.f;
            actor->gravity = state->poundEcho ? -10.f : -0.2f;
        }
        else if (actor->velocity.y + actor->gravity < 0.f)
            actor->velocity.y = -actor->gravity;
        return;
    }
    if (actor->bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH)
    {
        if (state->poundPhase == GORON_POUND_IMPACT)
        {
            combat->action = FORM_ACTION_IDLE;
            return;
        }
        goronPoundImpact(play, player);
        state->poundPhase = GORON_POUND_IMPACT;
        state->velocity = 0;
    }
    if (!state->poundHold)
        combat->action = FORM_ACTION_IDLE;
    else
    {
        --state->poundHold;
        state->squash = 0.f;
        state->squashVelocity = 0.14f;
    }
}

static void advanceBall(FormCombatActor* combat, PlayState* play, Player* player, Input* input, FormGoronRollState* state)
{
    Actor* actor = &player->actor;
    int grounded = !!(actor->bgCheckFlags & BGCHECKFLAG_GROUND);
    int heldA = !!(input->cur.button & A_BUTTON);
    state->poundEcho = 0;
    updateShellSpring(state);
    s16 targetYaw = stickWorldYaw(play, input, state->yaw);
    f32 magnitude = sqrtf(SQ((f32)input->rel.stick_x) + SQ((f32)input->rel.stick_y));
    if (magnitude < 8.f)
    {
        magnitude = 0.f;
        targetYaw = actor->shape.rot.y;
        if (!player->focusActor && (player->stateFlags1 & (PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS |
            PLAYER_STATE1_PARALLEL | PLAYER_STATE1_LOCK_ON_FORCED_TO_RELEASE)))
            targetYaw = player->parallelYaw;
    }
    f32 pitch = Math_SinS(player->floorPitch);
    f32 cap = player->unk_880;
    if (player->unk_6c4 != 0.f)
        cap = MAX(cap - player->unk_6c4 * (player->focusActor ? 0.002f : 0.008f), 2.f);
    f32 target = magnitude != 0.f ?
        2.6f * CLAMP((MIN(60.f, magnitude) * 0.8f) * 0.14f - 8.f * pitch * pitch, 0.f, cap) : 0.f;
    f32 horizontalSpeed = player->speedXZ;
    if (combat->action != FORM_ACTION_GORON_POUND && rollWallHit(combat, play, player, state))
    {
        grounded = 0;
        horizontalSpeed = state->speed;
        state->steeringYaw = state->yaw;
    }
    if (state->inputLock)
    {
        state->inputLock--;
        target = 0.f;
        targetYaw = state->yaw;
    }
    if (state->bounce)
    {
        --state->bounce;
        targetYaw = state->yaw;
    }
    if (state->spikes)
    {
        target = 18.f;
        if (state->spikeCharge)
            --state->spikeCharge;
        if (!heldA || !gSave.info.playerData.magic ||
            (!state->spikeCharge && state->speed < sSpikeParams.minSpeed))
        {
            state->spikeCharge = 0;
            if (!--state->spikes)
            {
                state->spikeCharge = state->magicTimer = 0;
                Form_ResetGoronMagic(combat, play);
                OotForm_PlaySfx(player, 0x9a2);
            }
        }
        else if (state->spikes < 7)
            ++state->spikes;
    }
    s16 spin = target * 900.f;

    Math_AsymStepToF(&state->poundTint, state->poundHold ? 1.f : 0.f, 0.8f, 0.05f);
    if (combat->action == FORM_ACTION_GORON_POUND)
    {
        horizontalSpeed = state->speed = 0.f;
        updatePound(combat, play, player, state);
        grounded = !!(actor->bgCheckFlags & BGCHECKFLAG_GROUND);
    }
    else if (grounded)
    {
        rollGround(play, player, state, target, targetYaw, pitch, &spin);
    }
    else
    {
        Math_ScaledStepToS(&state->bank, 0, 400);
        state->driftAngle = 0;
        if (state->spikes)
        {
            actor->gravity = -1.f;
            state->speed = sqrtf(SQ(horizontalSpeed) + SQ(actor->velocity.y)) *
                (horizontalSpeed >= 0.f ? 1.f : -1.f);
            state->speed = MIN(state->speed, 18.f);
            Math_ScaledStepToS(&state->steeringYaw, targetYaw, 400);
        }
        else
        {
            state->speed = horizontalSpeed;
            state->squashVelocity += actor->velocity.y * 0.005f;
        }
    }
    Math_ScaledStepToS(&state->shapeYaw, state->steeringYaw, 0x7d0);
    if (state->velocity < spin)
        state->velocity = MIN(spin, state->velocity + (spin >= 0 ? 2000 : 1000));
    else
        state->velocity = MAX(spin, state->velocity - 1200);
    s16 previous = state->angle;
    state->angle += state->velocity;
    if (state->velocity)
        Math_ScaledStepToS(&state->driftAngle, 0, ABS((s32)state->velocity));
    if (grounded && state->velocity && ((previous + state->velocity) * previous <= 0))
        OotForm_PlaySfx(player, (state->spikes ? 0x980 : 0x990) + (player->floorSfxOffset & 15));
    player->yaw = actor->world.rot.y = state->yaw;
    actor->shape.rot.y = state->shapeYaw;
    actor->shape.rot.z = state->bank;
    player->speedXZ = actor->speed = horizontalSpeed;
    if (grounded)
    {
        player->speedXZ = actor->speed = state->speed * Math_CosS(player->floorPitch);
        actor->velocity.y = state->speed * pitch;
    }
}
