#include <combo/oot/form_combat.h>
#include <combo/config.h>
#include <combo/player.h>
#include <combo/oot/player_action.h>
#include <combo/oot/regs.h>
#include <combo/effect.h>
#include <combo/collision.h>
#include <combo/enemy.h>
#include "form_combat/movement_stick.h"

static Input sSwimInput;
static s16 sStickYaw;

s16 Form_AdjustZoraStick(const Input* input, Input* adjusted)
{
    return Form_AdjustMovementStick(input, adjusted);
}

static FormCombatActor* sInputOwner;
static u32 sInputFrame;
static u8 sReleasedBoots;
static u8 sRunningDive;
static u8 sSwimRecoil;
static f32 sDiveSpeed;
static u8 sStartedSink;

void Form_CancelZoraAction(FormCombatActor* combat, PlayState* play, Player* player);

static void setBoots(PlayState* play, Player* player, int boots)
{
    if (player->currentBoots != boots)
    {
        player->currentBoots = boots;
        ((void (*)(PlayState*, Player*))0x80079200)(play, player);
    }
}

static int surfaceSpray(PlayState* play, Player* player, f32 speed, s32 scale)
{
    Vec3f pos = player->bodyPartsPos[PLAYER_BODYPART_WAIST];
    WaterBox* water;
    pos.y += 20.f;
    if (fabsf(speed) > 2.f && WaterBox_GetSurface1(play, &play->colCtx, pos.x, pos.z, &pos.y, &water))
    {
        f32 depth = pos.y - player->bodyPartsPos[PLAYER_BODYPART_L_FOOT].y;
        if (depth > -2.f && depth < 100.f)
        {
            EffectSsGSplash_Spawn(play, &pos, NULL, NULL, fabsf(speed) <= 10.f ? 0 : 1, scale);
            return 1;
        }
    }
    return 0;
}

static void surfaceSplash(PlayState* play, Player* player, u16 sound)
{
    surfaceSpray(play, player, player->actor.velocity.y, 500);
    Actor_PlaySfx(&player->actor, sound);
}

static void floorWake(PlayState* play, Player* player)
{
    static Color_RGBA8 white = { 255, 255, 255, 255 };
    Vec3f pos = player->actor.world.pos;
    Vec3f velocity = { Rand_CenteredFloat(3.f), 0.f, Rand_CenteredFloat(3.f) };
    Vec3f accel = { 0.f, 0.04f, 0.f };
    pos.x += Rand_CenteredFloat(40.f);
    pos.y += Rand_CenteredFloat(10.f);
    pos.z += Rand_CenteredFloat(40.f);
    EffectSsDust_Spawn(play, 0, &pos, &velocity, &accel, &white, &white, 160, 20, 42, 0);
}

int Form_ZoraWaterEffects(FormCombatActor* combat, PlayState* play, Player* player)
{
    Actor* actor = &player->actor;
    u16 water = actor->bgCheckFlags & BGCHECKFLAG_WATER;
    actor->bgCheckFlags &= ~BGCHECKFLAG_WATER;
    ((void (*)(PlayState*, Player*))OverlayAddr(0x8083b7a0))(play, player);
    actor->bgCheckFlags |= water;
    if (!water)
        return 1;
    FormZoraSwimState* state = combat->swimState;
    int rolling = state && (state->phase == FORM_SWIM_START || state->phase == FORM_SWIM_FAST || state->phase == FORM_SWIM_EXIT);
    int fast = state && (state->phase == FORM_SWIM_FAST || state->phase == FORM_SWIM_AIR ||
        (state->phase == FORM_SWIM_START && state->frame >= 13.f));
    f32 surface = actor->world.pos.y + actor->depthInWater;
    if (actor->depthInWater < 50.f)
    {
        Vec3f* waist = &player->bodyPartsPos[PLAYER_BODYPART_WAIST];
        player->unk_854 += MIN(fabsf(waist->x - player->unk_a88.x) + fabsf(waist->y - player->unk_a88.y) +
            fabsf(waist->z - player->unk_a88.z), 4.f);
        if (player->unk_854 > 15.f)
        {
            player->unk_854 = 0.f;
            Vec3f pos = { actor->world.pos.x + Rand_ZeroFloat(10.f), surface, actor->world.pos.z + Rand_ZeroFloat(10.f) };
            EffectSsGRipple_Spawn(play, &pos, 100, 500, 0);
            int swimming = (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER) && !gOotFormZoraSink;
            if (player->speedXZ > 4.f && !swimming && surface < waist->y)
                surfaceSpray(play, player, 20.f, fabsf(player->speedXZ) * 50.f + actor->depthInWater * 5.f);
            else if (fast)
            {
                for (int i = 0; i < PLAYER_BODYPART_MAX; ++i)
                {
                    f32 height = player->bodyPartsPos[i].y - (surface - 5.f);
                    if (height > 0.f)
                        surfaceSpray(play, player, 20.f, fabsf(player->speedXZ) * 20.f + height * 10.f);
                }
            }
        }
    }
    const f32* age = player->ageProperties;
    if (actor->depthInWater > age[0x2c / 4])
    {
        f32 movement = player->stateFlags1 & PLAYER_STATE1_26 ? -fabsf(player->speedXZ) :
            rolling ? ABS(state->bankVelocity) * -0.004f + state->speed * -0.38f : actor->velocity.y;
        int count = (movement > -1.f || (gOotFormZoraSink && (actor->bgCheckFlags & BGCHECKFLAG_GROUND))) ?
            (Rand_ZeroOne() < 0.2f) : MIN((int)(movement * -0.3f), 8);
        for (int i = 0; i < count; ++i)
            EffectSsBubble_Spawn(play, &actor->world.pos, 20.f, 10.f, 20.f, 0.13f);
    }
    return 1;
}

static int blocked(PlayState* play, Player* player)
{
    return player->csAction || player->rideActor || OotForm_IsClimbing(player) || Play_InCsMode(play) || play->msgCtx.msgMode ||
        play->pauseCtx.state || play->transitionTrigger ||
        (player->stateFlags1 & (PLAYER_STATE1_26 | PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING |
         PLAYER_ACTOR_STATE_HOLD_ITEM | PLAYER_ACTOR_STATE_TRANSITION | PLAYER_ACTOR_STATE_CLIMB |
         PLAYER_ACTOR_STATE_CLIMB2 | PLAYER_ACTOR_STATE_GET_ITEM | PLAYER_ACTOR_STATE_FROZEN)) ||
        (player->stateFlags2 & (PLAYER_STATE2_CRAWLING | PLAYER_STATE2_USING_OCARINA));
}

static void stopSwim(FormCombatActor* combat, Player* player, FormZoraSwimState* state)
{
    memset(state, 0, sizeof(*state));
    combat->swimPose = NULL;
    combat->swimFrame = 0;
    player->actor.shape.rot.x = player->actor.shape.rot.z = 0;
}

static void finishSwim(FormCombatActor* combat, PlayState* play, Player* player, FormZoraSwimState* state)
{
    stopSwim(combat, player, state);
    player->stateFlags2 &= ~PLAYER_STATE2_10;
    if (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER)
        ((void (*)(PlayState*, Player*))OverlayAddr(0x80837014))(play, player);
    else
    {
        Player_SetupActionOoT(play, player, Player_GetIdleActionOoT(), 0);
        LinkAnimation_PlayOnce(play, &player->skelAnime, Player_GetIdleAnimOoT(player));
    }
}

static void setPose(FormCombatActor* combat, PlayState* play, Player* player,
                    const ComboImportedPlayerAnimationHeader* pose, f32 speed, f32 start, int loop, f32 morph)
{
    combat->swimPose = pose;
    LinkAnimation_Change(play, &player->skelAnime, (LinkAnimationHeader*)pose, speed,
        start, Animation_GetLastFrame((void*)pose), loop ? ANIMMODE_LOOP : ANIMMODE_ONCE, morph);
}

static void resetTurn(FormZoraSwimState* state)
{
    state->bank = state->bankVelocity = state->bankDraw = 0;
    state->bounce = 0;
}

static int underwaterJump(FormCombatActor* combat, Player* player)
{
    return gOotFormZoraSink && (combat->action == FORM_ACTION_ZORA_JUMPKICK || combat->action == FORM_ACTION_ZORA_JUMPKICK_LAND || player->actionFunc == OverlayAddr(0x808421c8));
}

static void waitSwim(FormCombatActor* combat, PlayState* play, Player* player, FormZoraSwimState* state)
{
    if (state->phase != FORM_SWIM_WAIT)
    {
        state->timer = 0;
        resetTurn(state);
    }
    state->phase = FORM_SWIM_WAIT;
    state->released = 0;
    setPose(combat, play, player, &gPlayerAnim_form_zora_swim_wait, 1.f, 0.f, 1, -16.f);
}

static void beginStroke(FormCombatActor* combat, PlayState* play, Player* player,
                        FormZoraSwimState* state, int targeted, s16 yaw)
{
    state->phase = targeted ? FORM_SWIM_TARGET : FORM_SWIM_SLOW;
    if (!targeted)
        player->yaw = player->actor.shape.rot.y = yaw;
    setPose(combat, play, player, &gPlayerAnim_form_zora_swim_forward, 1.f, 0.f, 1, -16.f);
}

static void updateStroke(PlayState* play, Player* player)
{
    player->skelAnime.playSpeed = CLAMP(player->speedXZ *
        ((sSwimInput.press.button & (A_BUTTON | B_BUTTON)) ? 1.f : 0.5f), 1.f, 2.5f);
    LinkAnimation_Update(play, &player->skelAnime);
}

static void startSwim(FormCombatActor* combat, PlayState* play, Player* player, FormZoraSwimState* state)
{
    if (state->phase != FORM_SWIM_START && state->phase != FORM_SWIM_FAST && state->phase != FORM_SWIM_EXIT)
        resetTurn(state);
    state->phase = FORM_SWIM_START;
    state->timer = 5;
    state->released = 0;
    state->speed = player->speedXZ;
    state->finScale = 0.5f;
    player->actor.velocity.y = 0.f;
    player->stateFlags2 |= PLAYER_STATE2_10;
    setPose(combat, play, player, &gPlayerAnim_pz_waterroll, 2.f / 3.f, 4.f, 0, -6.f);
    OotForm_PlaySfx(player, 0x8ec);
}

static void buoyancy(Player* player)
{
    Actor* actor = &player->actor;
    const f32* age = player->ageProperties;
    f32 surface = age[0x28 / 4];
    f32 depth = actor->depthInWater - surface;
    f32 cap = -5.f;
    f32 acceleration;
    if (actor->velocity.y < 0.f)
        surface += 1.f;
    if (actor->depthInWater < surface)
        acceleration = CLAMP(depth, -0.4f, -0.1f) - MAX(actor->velocity.y, 0.f) * 0.5f;
    else
    {
        if (((gOotFormZoraSink && !sStartedSink) || sReleasedBoots) && actor->velocity.y >= -5.f)
            acceleration = -0.3f;
        else
        {
            cap = 2.f;
            acceleration = MAX(-actor->velocity.y * 0.3f, 0.f) + CLAMP(depth, 0.1f, 0.4f);
        }
        if (actor->depthInWater > 100.f)
            player->stateFlags2 |= PLAYER_STATE2_10;
    }
    actor->velocity.y += acceleration;
    if ((actor->velocity.y - cap) * acceleration > 0.f)
        actor->velocity.y = cap;
    actor->gravity = 0.f;
}

static f32 movementInput(PlayState* play, Player* player, s16* yaw)
{
    f32 x = sSwimInput.rel.stick_x;
    f32 y = sSwimInput.rel.stick_y;
    f32 magnitude = MIN(sqrtf(x*x + y*y), 60.f);
    f32 nativeSpeed;
    int moving = ((int (*)(Player*, f32*, s16*, f32, PlayState*))OverlayAddr(0x80835338))(
        player, &nativeSpeed, yaw, 0.f, play);
    if (!moving)
        return 0.f;
    if (magnitude < 8.f)
    {
        *yaw = player->actor.shape.rot.y;
        if (player->focusActor)
        {
            if (play->actorCtx.targetCtx.unk_4B && !(player->stateFlags2 & PLAYER_STATE2_6))
                *yaw = Math_Vec3f_Yaw(&player->actor.world.pos, &player->focusActor->focus.pos);
        }
        else if (((int (*)(Player*))OverlayAddr(0x80831b84))(player))
            *yaw = player->parallelYaw;
        return 0.f;
    }
    *yaw = GET_ACTIVE_CAM(play)->inputDir.y + sStickYaw;
    f32 slope = Math_SinS(player->floorPitch);
    f32 cap = player->unk_880;
    if (player->unk_6c4 != 0.f)
        cap = MAX(cap - player->unk_6c4 * (player->focusActor ? 0.002f : 0.008f), 2.f);
    return CLAMP(magnitude * 0.112f - 8.f * slope * slope, 0.f, cap);
}

static void slowSpeed(Player* player, f32 target, s16 yaw)
{
    f32 step = player->skelAnime.curFrame - 10.f;
    player->speedXZ = MIN(player->speedXZ, R_RUN_SPEED_LIMIT * 0.008f);
    if (step > 0.f && step < 16.f)
        step *= 0.5f;
    else
    {
        step = 0.f;
        target = 0.f;
    }
    Math_AsymStepToF(&player->speedXZ, target * 0.8f, step, fabsf(player->speedXZ) * 0.02f + 0.05f);
    Math_ScaledStepToS(&player->yaw, yaw, 0x640);
}

static int canDash(void)
{
    return !gOotFormZoraSink && (sSwimInput.cur.button & A_BUTTON);
}

static int waterHandlers(PlayState* play, Player* player, int upperBody)
{
    Input* native = *(Input**)OverlayAddr(0x80856734);
    u16 held = native->cur.button;
    u16 press = native->press.button;
    u16 release = native->rel.button;
    native->cur.button = (held & ~A_BUTTON) | (sSwimInput.cur.button & A_BUTTON);
    native->press.button = (press & ~A_BUTTON) | (sSwimInput.press.button & A_BUTTON);
    native->rel.button = (release & ~A_BUTTON) | (sSwimInput.rel.button & A_BUTTON);
    int adjustClimb = upperBody && !gOotFormZoraSink && player->ledgeClimbType >= 2 &&
                      (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER);
    f32* age = player->ageProperties;
    f32 depth = player->actor.depthInWater;
    f32 reach = age[0x10 / 4];
    if (adjustClimb)
    {
        f32 offset = age[0x28 / 4] - 44.8f;
        player->actor.depthInWater = depth - offset;
        age[0x10 / 4] = reach + offset;
    }
    int handled = ((int (*)(PlayState*, Player*, s8*, int))OverlayAddr(0x80835418))(
        play, player, OverlayAddr(0x80852304), upperBody);
    if (adjustClimb)
    {
        age[0x10 / 4] = reach;
        player->actor.depthInWater = depth;
    }
    native->cur.button = held;
    native->press.button = press;
    native->rel.button = release;
    return handled;
}

void Form_UpdateZoraSwim(FormCombatActor* combat, PlayState* play, Player* player, Input* input, FormZoraSwimState* state)
{
    combat->swimState = state;
    sSwimInput = *input;
    if (player->stateFlags1 & (PLAYER_STATE1_5 | PLAYER_STATE1_29))
        memset(&sSwimInput, 0, sizeof(sSwimInput));
    else if (player->unk_88e)
    {
        sSwimInput.cur.button &= ~(A_BUTTON | B_BUTTON | U_CBUTTONS);
        sSwimInput.press.button &= ~(A_BUTTON | B_BUTTON | U_CBUTTONS);
    }
    sInputOwner = combat;
    sInputFrame = play->gameplayFrames;
    sReleasedBoots = 0;
    sRunningDive = 0;
    sStartedSink = 0;
    sSwimRecoil &= player->actionFunc == OverlayAddr(0x808427bc) && player->av2.actionVar2 == 1;
    player->underwaterTimer = 0;
    if (underwaterJump(combat, player) || sSwimRecoil)
    {
        stopSwim(combat, player, state);
        sInputOwner = NULL;
        return;
    }
    if (blocked(play, player))
    {
        stopSwim(combat, player, state);
        return;
    }
    Actor* actor = &player->actor;
    int water = (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER) != 0;
    int grounded = (actor->bgCheckFlags & BGCHECKFLAG_GROUND) != 0;
    int chestOrBlock = (player->interactRangeActor && player->gi < 0) ||
        (player->stateFlags2 & PLAYER_STATE2_0);
    int bootInput = state->phase != FORM_SWIM_BONK && state->phase != FORM_SWIM_SURFACE && state->phase != FORM_SWIM_AIR && combat->action != FORM_ACTION_ZORA_JUMPKICK && combat->action != FORM_ACTION_ZORA_JUMPKICK_LAND;
    if (!water && !state->phase && grounded && actor->depthInWater <= 0.f)
        gOotFormZoraSink = 0;
    else if (bootInput && gOotFormZoraSink && (sSwimInput.press.button & A_BUTTON) &&
             !player->doorType && !(sSwimInput.cur.button & R_TRIG) &&
             (!grounded || (!chestOrBlock && !(sSwimInput.cur.button & Z_TRIG) && !player->focusActor)))
    {
        gOotFormZoraSink = 0;
        sReleasedBoots = 1;
        state->timer = water ? 20 : 0;
        input->press.button &= ~A_BUTTON;
        sSwimInput.press.button &= ~A_BUTTON;
    }
    else if (bootInput && water && !gOotFormZoraSink && !Player_HasItemActionOoT(player) &&
               (sSwimInput.press.button & B_BUTTON) &&
               !(sSwimInput.cur.button & R_TRIG) && !combat->aiming)
    {
        gOotFormZoraSink = 1;
        sStartedSink = 1;
        input->press.button &= ~B_BUTTON;
    }
    setBoots(play, player, gOotFormZoraSink);
    if (gOotFormZoraSink && grounded)
    {
        if (state->phase)
            finishSwim(combat, play, player, state);
        return;
    }
    if ((sSwimInput.press.button & (U_CBUTTONS | D_CBUTTONS | L_CBUTTONS | R_CBUTTONS)) ||
        ((sSwimInput.press.button & A_BUTTON) && (player->doorType || player->interactRangeActor ||
          (player->stateFlags2 & PLAYER_STATE2_CAN_ACCEPT_TALK_OFFER))))
    {
        if (state->phase)
            finishSwim(combat, play, player, state);
        sInputOwner = NULL;
        return;
    }
    if (state->phase || water)
    {
        input->press.button &= ~A_BUTTON;
        input->cur.button &= ~A_BUTTON;
        input->rel.button &= ~A_BUTTON;
        if (state->phase != FORM_SWIM_AIR)
            player->actor.gravity = 0.f;
    }
}

int Form_ZoraWaterOwnsAction(FormCombatActor* combat, PlayState* play, Player* player)
{
    FormZoraSwimState* state = combat->swimState;
    if (player->actor.parent || blocked(play, player))
        return 0;
    if (underwaterJump(combat, player))
        return 1;
    if (sSwimRecoil)
        return 0;
    if (!state || sInputOwner != combat || sInputFrame != play->gameplayFrames)
        return 0;
    Actor* actor = &player->actor;
    const f32* age = player->ageProperties;
    if (gOotFormZoraSink && (actor->bgCheckFlags & BGCHECKFLAG_GROUND) &&
        actor->depthInWater < age[0x2c / 4])
    {
        gOotFormZoraSink = 0;
        setBoots(play, player, 0);
    }
    if (!state->phase && actor->depthInWater > age[0x2c / 4] &&
        player->actionFunc == OverlayAddr(0x80842af8))
    {
        sRunningDive = 1;
        sDiveSpeed = sqrtf(SQ(player->speedXZ) + SQ(actor->velocity.y));
    }
    if (!state->phase || state->phase == FORM_SWIM_AIR || !(player->stateFlags1 & PLAYER_ACTOR_STATE_WATER))
        return 0;
    int dashAction = state->phase == FORM_SWIM_START || state->phase == FORM_SWIM_FAST || state->phase == FORM_SWIM_EXIT;
    if (actor->depthInWater > age[0x2c / 4] || actor->depthInWater >= age[0x24 / 4] ||
        (dashAction && (actor->bgCheckFlags & BGCHECKFLAG_WATER) && !(actor->bgCheckFlags & BGCHECKFLAG_GROUND)))
        return 0;
    stopSwim(combat, player, state);
    sInputOwner = NULL;
    Input* native = *(Input**)OverlayAddr(0x80856734);
    native->cur.button = (native->cur.button & ~A_BUTTON) | (sSwimInput.cur.button & A_BUTTON);
    native->press.button = (native->press.button & ~A_BUTTON) | (sSwimInput.press.button & A_BUTTON);
    native->rel.button = (native->rel.button & ~A_BUTTON) | (sSwimInput.rel.button & A_BUTTON);
    if (!player->skelAnime.moveFlags)
        ((void (*)(PlayState*, Player*, s16))OverlayAddr(0x8083ae04))(play, player, actor->shape.rot.y);
    player->stateFlags2 &= ~PLAYER_STATE2_10;
    ((void (*)(PlayState*, Player*, f32))OverlayAddr(0x8083b154))(play, player, actor->velocity.y);
    return 1;
}

static int swimImpact(FormCombatActor* combat, PlayState* play, Player* player)
{
    Actor* actor = &player->actor;
    if (player->speedXZ < 0.f)
        return 0;
    Actor* tree = player->cylinder.base.oc;
    s16 incidence = player->yaw - (actor->wallYaw + 0x8000);
    if ((actor->bgCheckFlags & BGCHECKFLAG_PLAYER_WALL_INTERACT) && ABS((s32)incidence) < 0x1c00)
    {
        if (actor->wallBgId != BGCHECK_SCENE)
        {
            DynaPolyActor* dyna = DynaPoly_GetActor(&play->colCtx, actor->wallBgId);
            if (dyna && dyna->actor.id == ACTOR_OBJ_KIBAKO2)
                dyna->actor.home.rot.z = 1;
        }
    }
    else if ((player->cylinder.base.ocFlags1 & OC1_HIT) && tree && tree->id == ACTOR_EN_WOOD02 &&
               ABS((s32)(s16)(actor->world.rot.y - tree->yawTowardsPlayer)) > 0x6000)
    {
        tree->home.rot.y = 1;
    }
    else
    {
        return 0;
    }
    FormZoraSwimState* state = combat->swimState;
    const f32* age = player->ageProperties;
    int swimming = (state->phase != FORM_SWIM_AIR && (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER)) ||
        ((actor->bgCheckFlags & BGCHECKFLAG_WATER) && actor->depthInWater > age[0x2c / 4]);
    if (swimming)
    {
        if (state->phase == FORM_SWIM_AIR)
        {
            gOotFormZoraSink = 0;
            setBoots(play, player, 0);
        }
        player->stateFlags2 &= ~(PLAYER_STATE2_10 | PLAYER_STATE2_11);
        player->stateFlags1 |= PLAYER_ACTOR_STATE_WATER;
        actor->shape.rot.x = actor->shape.rot.z = 0;
        actor->shape.yOffset = 0.f;
        actor->gravity = 0.f;
        sSwimRecoil = 0;
        state->phase = FORM_SWIM_BONK;
        player->speedXZ *= 0.2f;
        resetTurn(state);
        setPose(combat, play, player, &gPlayerAnim_form_zora_swim_hit, 2.f / 3.f, 0.f, 0, 0.f);
    }
    else
    {
        stopSwim(combat, player, state);
        Player_SetupActionOoT(play, player, OverlayAddr(0x808427bc), 0);
        LinkAnimation_PlayOnce(play, &player->skelAnime, (LinkAnimationHeader*)0x04002fc0);
        player->av2.actionVar2 = 1;
        sSwimRecoil = 1;
    }
    player->speedXZ = -player->speedXZ;
    if (swimming)
        state->speed = player->speedXZ;
    ((void (*)(PlayState*, s32, s32, s32))OverlayAddr(0x80840a6c))(play, 33267, 3, 12);
    Rumble_Request(0.f, 255, 20, 150);
    Player_PlaySfx(player, NA_SE_PL_BODY_HIT);
    OotForm_PlayVoice(player, 0x6804);
    return 1;
}

static void targetedStroke(FormCombatActor* combat, PlayState* play, Player* player, f32* speed, s16* yaw)
{
    const ComboImportedPlayerAnimationHeader* animation;
    s16 difference = player->yaw - *yaw;
    if (ABS((s32)difference) > 0x6000)
    {
        animation = &gPlayerAnim_form_zora_swim_wait;
        if (Math_StepToF(&player->speedXZ, 0.f, 1.f))
            player->yaw = *yaw;
        else
        {
            *speed = 0.f;
            *yaw = player->yaw;
        }
    }
    else
    {
        int direction = ((int (*)(Player*, f32*, s16*, PlayState*))OverlayAddr(0x8083ddec))(player, speed, yaw, play);
        if (direction > 0)
            animation = &gPlayerAnim_form_zora_swim_forward;
        else if (direction < 0)
            animation = &gPlayerAnim_form_zora_swim_back;
        else if ((s16)(player->actor.shape.rot.y - *yaw) > 0)
            animation = &gPlayerAnim_form_zora_swim_right;
        else
            animation = &gPlayerAnim_form_zora_swim_left;
    }
    if (combat->swimPose != animation)
        setPose(combat, play, player, animation, 1.f, 0.f, 1, -16.f);
}

int Form_RunZoraAction(FormCombatActor* combat, PlayState* play, Player* player)
{
    if (sInputOwner != combat ||
        sInputFrame != play->gameplayFrames || !combat->swimState)
        return 0;
    FormZoraSwimState* state = combat->swimState;
    Actor* actor = &player->actor;
    const f32* age = player->ageProperties;
    if (underwaterJump(combat, player) || sSwimRecoil)
    {
        stopSwim(combat, player, state);
        return 0;
    }
    if (blocked(play, player))
    {
        stopSwim(combat, player, state);
        return 0;
    }
    if (gOotFormZoraSink && (actor->bgCheckFlags & BGCHECKFLAG_GROUND))
    {
        if (state->phase)
            finishSwim(combat, play, player, state);
        return 0;
    }
    if (!state->phase || sReleasedBoots)
    {
        if (!(player->stateFlags1 & PLAYER_ACTOR_STATE_WATER))
            return 0;
        u8 delay = state->timer;
        s16 pitch = state->pitch;
        memset(state, 0, sizeof(*state));
        state->phase = FORM_SWIM_ENTER;
        state->timer = delay;
        state->pitch = pitch;
        state->speed = player->speedXZ;
        state->finScale = 0.5f;
        Form_CancelZoraAction(combat, play, player);
        ((void (*)(PlayState*, Player*))OverlayAddr(0x80837014))(play, player);
        player->stateFlags2 |= PLAYER_STATE2_10;
        if (sRunningDive && !sReleasedBoots)
        {
            gOotFormZoraSink = 0;
            setBoots(play, player, 0);
            state->phase = FORM_SWIM_FAST;
            state->speed = sDiveSpeed;
            setPose(combat, play, player, &gPlayerAnim_pz_fishswim, 2.f / 3.f, 0.f, 1, 0.f);
        }
        else
        {
            setPose(combat, play, player, actor->bgCheckFlags & BGCHECKFLAG_GROUND ?
                &gPlayerAnim_form_zora_swim_enter_ground : &gPlayerAnim_form_zora_swim_enter,
                1.f, 0.f, 0, -6.f);
        }
        if (sReleasedBoots)
            player->stateFlags2 &= ~PLAYER_STATE2_10;
    }
    player->stateFlags2 &= ~PLAYER_STATE2_11;
    sStickYaw = Form_AdjustZoraStick(*(Input**)OverlayAddr(0x80856734), &sSwimInput);
    if (state->phase != FORM_SWIM_TARGET && state->phase != FORM_SWIM_BONK)
        player->stateFlags2 |= PLAYER_STATE2_5;
    Math_ScaledStepToS(&state->pitch, 0, 0x190);
    if (state->phase == FORM_SWIM_AIR)
    {
        int reenter = actor->velocity.y < -2.f && actor->depthInWater > age[0x2c / 4];
        if (!reenter)
        {
            if (LinkAnimation_Update(play, &player->skelAnime))
                setPose(combat, play, player, &gPlayerAnim_pz_fishswim, 2.f / 3.f, 0.f, 1, 0.f);
            Math_SmoothStepToS(&state->bank, 0, 6, 0x7d0, 0x190);
        }
        if (reenter)
        {
            gOotFormZoraSink = 0;
            setBoots(play, player, 0);
            resetTurn(state);
            state->released = state->timer = 0;
            state->phase = FORM_SWIM_FAST;
            state->finScale = 0.5f;
            state->speed = sqrtf(SQ(player->speedXZ) + SQ(actor->velocity.y));
            player->stateFlags1 |= PLAYER_ACTOR_STATE_WATER;
            player->stateFlags2 |= PLAYER_STATE2_10;
            if (surfaceSpray(play, player, actor->velocity.y, 500))
            {
                Player_PlaySfx(player, NA_SE_EV_DIVE_INTO_WATER);
                if (player->fallDistance > 800)
                    OotForm_PlayVoice(player, 0x6804);
            }
        }
        else if (swimImpact(combat, play, player))
        {
            return 1;
        }
        else if (actor->bgCheckFlags & BGCHECKFLAG_GROUND)
        {
            s16 pitch = state->pitch;
            player->stateFlags1 &= ~PLAYER_ACTOR_STATE_WATER;
            stopSwim(combat, player, state);
            if (pitch > 0x36b0)
            {
                actor->colChkInfo.damage = 0x10;
                ((void (*)(PlayState*, Player*, int, f32, f32, s16, int))OverlayAddr(0x80835d08))(
                    play, player, 1, 4.f, 5.f, actor->shape.rot.y, 20);
            }
            else
            {
                player->yaw = actor->world.rot.y = actor->shape.rot.y;
                ((void (*)(Player*, PlayState*))OverlayAddr(0x80839ccc))(player, play);
                LinkAnimationHeader* animation = player->skelAnime.animation;
                LinkAnimation_Change(play, &player->skelAnime, animation, player->skelAnime.playSpeed, 4.f,
                    Animation_GetLastFrame(animation), ANIMMODE_ONCE, 0.f);
            }
            return 1;
        }
        else
        {
            player->stateFlags1 &= ~PLAYER_ACTOR_STATE_WATER;
            state->pitch = Config_Flag(CFG_OOT_AIR_PHYSICS_MM) ?
                Player_MmAtan2S(actor->speed, -actor->velocity.y) : Math_Atan2S(actor->speed, -actor->velocity.y);
            actor->gravity = -1.f;
            goto pose;
        }
    }
    int fast = state->phase == FORM_SWIM_FAST || (state->phase == FORM_SWIM_START && state->frame >= 13.f);
    int tread = state->phase == FORM_SWIM_WAIT || state->phase == FORM_SWIM_ENTER;
    if (tread && LinkAnimation_Update(play, &player->skelAnime))
    {
        state->phase = FORM_SWIM_WAIT;
        setPose(combat, play, player, &gPlayerAnim_form_zora_swim_wait, 1.f, 0.f, 1, 0.f);
    }
    else if (state->phase == FORM_SWIM_TARGET)
    {
        updateStroke(play, player);
    }
    if (state->phase != FORM_SWIM_SURFACE)
        buoyancy(player);
    if (tread)
    {
        if (state->timer && !sReleasedBoots)
            --state->timer;
        if (sSwimInput.press.button & A_BUTTON)
            state->timer = 0;
    }
    if (state->phase != FORM_SWIM_BONK && state->phase != FORM_SWIM_SURFACE &&
        waterHandlers(play, player, state->phase >= FORM_SWIM_ENTER))
    {
        stopSwim(combat, player, state);
        return 1;
    }
    if (state->phase != FORM_SWIM_BONK && state->phase != FORM_SWIM_SURFACE &&
        (player->stateFlags2 & PLAYER_STATE2_10) &&
        ((state->phase != FORM_SWIM_START && state->phase != FORM_SWIM_FAST && state->phase != FORM_SWIM_EXIT) ||
         state->pitch < -0x1555) &&
        actor->depthInWater - actor->velocity.y < age[0x30 / 4])
    {
        player->stateFlags2 &= ~PLAYER_STATE2_10;
        if (fast)
        {
            state->bankVelocity = state->bankDraw = state->bounce = 0;
            state->finScale = 0.5f;
            state->phase = FORM_SWIM_AIR;
            state->speed = MIN(state->speed * 1.5f, 13.5f);
            player->stateFlags1 &= ~PLAYER_ACTOR_STATE_WATER;
            player->speedXZ = Math_CosS(state->pitch) * state->speed;
            actor->velocity.y = -Math_SinS(state->pitch) * state->speed;
            surfaceSplash(play, player, NA_SE_EV_JUMP_OUT_WATER);
            goto pose;
        }
        state->phase = FORM_SWIM_SURFACE;
        resetTurn(state);
        setPose(combat, play, player, &gPlayerAnim_form_zora_swim_surface, 1.f, 0.f, 0, -6.f);
        surfaceSplash(play, player, NA_SE_PL_FACE_UP);
        goto pose;
    }
    if ((state->phase == FORM_SWIM_START || state->phase == FORM_SWIM_FAST || state->phase == FORM_SWIM_EXIT) &&
        swimImpact(combat, play, player))
    {
        if (!state->phase)
            return 1;
        goto pose;
    }
    if (state->phase == FORM_SWIM_BONK)
    {
        Math_StepToF(&player->speedXZ, 0.f, 0.4f);
        if (LinkAnimation_Update(play, &player->skelAnime) && player->speedXZ < 10.f)
            waitSwim(combat, play, player, state);
        goto pose;
    }
    if (state->phase == FORM_SWIM_SURFACE)
    {
        if (player->skelAnime.curFrame > 1.f && canDash())
        {
            startSwim(combat, play, player, state);
        }
        else if (LinkAnimation_Update(play, &player->skelAnime))
        {
            waitSwim(combat, play, player, state);
        }
        else if (LinkAnimation_OnFrame(&player->skelAnime, 5.f))
        {
            OotForm_PlayVoice(player, 0x680a);
        }
        buoyancy(player);
        slowSpeed(player, 0.f, actor->shape.rot.y);
        if (state->phase != FORM_SWIM_START)
            state->speed = player->speedXZ;
        goto pose;
    }
    if (tread || state->phase == FORM_SWIM_SLOW || state->phase == FORM_SWIM_TARGET)
    {
        s16 yaw = actor->shape.rot.y;
        f32 target = 0.f;
        if (tread)
        {
            if (!state->timer && canDash())
            {
                startSwim(combat, play, player, state);
                goto pose;
            }
            if (!gOotFormZoraSink)
            {
                target = movementInput(play, player, &yaw);
                if (target != 0.f)
                {
                    s16 difference = actor->shape.rot.y - yaw;
                    if (ABS((s32)difference) > 0x6000 && !Math_StepToF(&player->speedXZ, 0.f, 1.f))
                        goto pose;
                    int targeted = ((int (*)(Player*))OverlayAddr(0x80831c60))(player);
                    beginStroke(combat, play, player, state, targeted, yaw);
                }
            }
            slowSpeed(player, target, yaw);
        }
        else if (state->phase == FORM_SWIM_SLOW)
        {
            updateStroke(play, player);
            target = movementInput(play, player, &yaw);
            if (canDash())
            {
                startSwim(combat, play, player, state);
                goto pose;
            }
            if (((int (*)(Player*))OverlayAddr(0x80831c60))(player))
            {
                beginStroke(combat, play, player, state, 1, yaw);
            }
            else
            {
                s16 difference = actor->shape.rot.y - yaw;
                if (target == 0.f || ABS((s32)difference) > 0x6000 || gOotFormZoraSink)
                    waitSwim(combat, play, player, state);
            }
            slowSpeed(player, target, yaw);
            if (LinkAnimation_OnFrame(&player->skelAnime, 0.f))
                Actor_PlaySfx(actor, NA_SE_PL_SWIM);
        }
        else
        {
            target = movementInput(play, player, &yaw);
            if (target == 0.f)
            {
                waitSwim(combat, play, player, state);
            }
            else if (!((int (*)(Player*))OverlayAddr(0x80831c60))(player))
            {
                beginStroke(combat, play, player, state, 0, yaw);
            }
            else
            {
                targetedStroke(combat, play, player, &target, &yaw);
            }
            slowSpeed(player, target, yaw);
            if (LinkAnimation_OnFrame(&player->skelAnime, 0.f))
                Actor_PlaySfx(actor, NA_SE_PL_SWIM);
        }
        state->speed = player->speedXZ;
        goto pose;
    }

    f32 target = 0.f;
    int x = sSwimInput.rel.stick_x;
    int dash = (sSwimInput.cur.button & A_BUTTON) != 0;
    if (state->phase == FORM_SWIM_START)
    {
        state->released |= !dash || gOotFormZoraSink;
        if (LinkAnimation_Update(play, &player->skelAnime) && --state->timer == 0)
        {
            state->phase = state->released ? FORM_SWIM_EXIT : FORM_SWIM_FAST;
            setPose(combat, play, player, state->released ? &gPlayerAnim_pz_swimtowait : &gPlayerAnim_pz_fishswim,
                2.f / 3.f, 0.f, !state->released, 0.f);
        }
        else
        {
            s16 yaw;
            movementInput(play, player, &yaw);
            Math_ScaledStepToS(&player->yaw, yaw, 0x640);
            if (player->skelAnime.curFrame >= 13.f)
            {
                if (LinkAnimation_OnFrame(&player->skelAnime, 13.f))
                    state->speed = 16.f;
                target = 12.f;
            }
        }
        Math_SmoothStepToS(&state->bank, x * 200, 10, 1000, 100);
    }
    else if (state->phase == FORM_SWIM_FAST)
    {
        LinkAnimation_Update(play, &player->skelAnime);
        if (!dash || gOotFormZoraSink)
        {
            state->phase = FORM_SWIM_EXIT;
            setPose(combat, play, player, &gPlayerAnim_pz_swimtowait, 2.f / 3.f, 0.f, 0, 0.f);
        }
        else
        {
            target = 9.f;
            u16 sound;
            if (comboEnemySfxId(0x8ed - SFX_FLAG, &sound))
                Actor_PlaySfx_Flagged2(actor, sound);
        }
        s16 pitch = sSwimInput.rel.stick_y * 200;
        if (state->bounce)
        {
            --state->bounce;
            pitch = MIN(pitch, (s16)(player->floorPitch - 4000));
        }
        if (state->pitch >= -0x1555 && actor->depthInWater < age[0x24 / 4] + 10.f)
            pitch = MAX(pitch, 2000);
        Math_SmoothStepToS(&state->pitch, pitch, 4, 4000, 400);
        if (Math_ScaledStepToS(&state->bankVelocity, x * 100, 900) && !x)
            Math_SmoothStepToS(&state->bank, 0, 4, 1500, 100);
        else
        {
            int threshold = state->bankVelocity < 0 ? -15000 : 15000;
            s16 previous = state->bank;
            state->bank += state->bankVelocity;
            if (ABS(state->bankVelocity) > 4000 &&
                (previous - threshold) * (previous + state->bankVelocity - threshold) <= 0)
                OotForm_PlaySfx(player, 0x8ee);
        }
        if (state->phase == FORM_SWIM_FAST)
            state->finScale = ABS(state->bankVelocity) * 0.00003f + 0.5f;
        if (actor->world.pos.y - actor->floorHeight < 20.f)
            floorWake(play, player);
    }
    else if (state->phase == FORM_SWIM_EXIT)
    {
        Math_SmoothStepToS(&state->bank, 0, 4, 4000, 400);
        if (player->skelAnime.curFrame > 5.f && canDash())
        {
            startSwim(combat, play, player, state);
        }
        else if (LinkAnimation_Update(play, &player->skelAnime))
        {
            waitSwim(combat, play, player, state);
        }
    }
    if (state->bounce < 8 && (actor->bgCheckFlags & BGCHECKFLAG_GROUND))
    {
        state->pitch += (s16)((-player->floorPitch - state->pitch) * 2);
        state->bounce = 15;
        floorWake(play, player);
        OotForm_PlaySfx(player, 0x83b);
    }
    Math_AsymStepToF(&state->speed, target, 1.f, fabsf(state->speed) * 0.01f + 0.4f);
    s16 turn = (s16)((x >= 0 ? 1 : -1) * (1.f - Math_CosS(x * 0x10e)) * -1100.f);
    player->yaw += CLAMP(turn, -0x1f40, 0x1f40);
    player->speedXZ = Math_CosS(state->pitch) * state->speed;
    actor->velocity.y = -Math_SinS(state->pitch) * state->speed;
pose:
    state->frame = player->skelAnime.curFrame;
    combat->swimFrame = state->frame;
    return 1;
}

void Form_AfterZoraSwim(FormCombatActor* combat, PlayState* play, Player* player, FormZoraSwimState* state)
{
    player->underwaterTimer = 0;
    if (state->phase && (blocked(play, player) || combat->interrupted))
        stopSwim(combat, player, state);
}
