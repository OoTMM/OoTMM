#ifndef OOT_FORM_COMBAT_WATER_H
#define OOT_FORM_COMBAT_WATER_H

#include <combo/entrance.h>
#include <combo/play.h>

static void waterFill(FormStrike* this, PlayState* play, u8 alpha)
{
    play->envCtx.fillScreen = 1;
    memset(play->envCtx.screenFillColor, 0, 3);
    play->envCtx.screenFillColor[3] = this->waterFadeAlpha = alpha;
    this->waterFadeOwned = 1;
}

static void returnFromWater(PlayState* play)
{
    OotFormWaterReturn* shore = &gOotFormWaterReturn;
    if (shore->room >= 0 && shore->room < play->numRooms)
    {
        Player_RespawnAtLand(play, &shore->pos, shore->yaw, shore->room);
        gSaveContext.respawnFlag = -4;
    }
    else if (!Entrance_TryWaterReturn(play))
    {
        Play_TriggerVoidOut(play);
        gSaveContext.respawnFlag = -4;
    }
    /* Deku has already faded to black before changing rooms. */
    play->transitionType = FORM_MASK == ITEM_OOT_FORM_GORON ? TRANS_TYPE_FADE_BLACK_FAST : TRANS_TYPE_INSTANT;
}

static void waterEntrySplash(PlayState* play, Player* p)
{
    f32 speed = fabsf(p->actor.velocity.y);
    Vec3f surface = p->bodyPartsPos[PLAYER_BODYPART_WAIST];
    WaterBox* box;
    surface.y += 20.f;
    if (speed <= 2.f || !WaterBox_GetSurface1(play, &play->colCtx, surface.x, surface.z, &surface.y, &box))
        return;
    f32 feet = surface.y - p->bodyPartsPos[PLAYER_BODYPART_L_FOOT].y;
    if (feet > -2.f && feet < 100.f)
    {
        EffectSsGSplash_Spawn(play, &surface, NULL, NULL, speed <= 10.f ? 0 : 1, 500);
        Player_PlaySfx(p, NA_SE_EV_DIVE_INTO_WATER);
        if (p->fallDistance > 800)
            OotForm_PlayVoice(p, 0x6804);
    }
}

static void beginWaterFailure(FormStrike* this, PlayState* play, Player* p)
{
    if (FORM_MASK == ITEM_OOT_FORM_GORON)
        Form_ResetGoronMagic(&this->base, play);
    finish(this, play, p);
    this->base.action = FORM_ACTION_WATER_FAIL;
    this->base.waterPose = NULL;
    this->waterFailFrames = 0;
    gOotFormWaterHopActive = 0;
    waterEntrySplash(play, p);
    u8 pendingMovement = p->skelAnime.moveFlags & 8;
    Player_SetupActionOoT(play, p, OverlayAddr(0x808421c8), 0);
    p->stateFlags1 &= ~PLAYER_ACTOR_STATE_WATER;
    p->stateFlags2 &= ~PLAYER_STATE2_10;
    if (FORM_MASK == ITEM_OOT_FORM_GORON)
    {
        if (play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != TRANS_MODE_OFF)
            this->waterFailFrames = -30;
        p->skelAnime.moveFlags = pendingMovement ? 0x10 : 0;
        p->stateFlags1 &= ~(PLAYER_STATE1_18 | PLAYER_STATE1_19);
    }
    else
    {
        gOotFormRemainingHops = 0;
    }
    LinkAnimation_Change(play, &p->skelAnime, (void*)&gPlayerAnim_form_water_drown,
                         1.f, 0.f, 84.f, ANIMMODE_ONCE, -6.f);
    Form_GuardReset(&this->base);
    this->base.guardBlocked = 1;
}

static void dekuReturnToShore(PlayState* play, Player* p)
{
    OotFormWaterReturn* shore = &gOotFormWaterReturn;
    if (shore->room < 0 || shore->room != play->roomCtx.curRoom.num ||
        play->roomCtx.prevRoom.num >= 0 || play->roomCtx.status)
    {
        returnFromWater(play);
        return;
    }

    Actor* actor = &p->actor;
    Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 0);
    actor->world.pos = actor->prevPos = shore->pos;
    p->yaw = actor->world.rot.y = actor->shape.rot.y = shore->yaw;
    actor->velocity = (Vec3f){0};
    actor->speed = p->speedXZ = p->pushedSpeed = 0.f;
    actor->depthInWater = 0.f;
    actor->bgCheckFlags &= ~(BGCHECKFLAG_WATER | BGCHECKFLAG_WATER_TOUCH | BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH);
    p->fallStartHeight = shore->pos.y;
    p->fallDistance = p->underwaterTimer = 0;
    p->stateFlags1 &= ~(PLAYER_ACTOR_STATE_WATER | PLAYER_STATE1_18 | PLAYER_STATE1_19);
    gOotFormRemainingHops = 5;
    LinkAnimation_PlayOnce(play, &p->skelAnime, Player_GetIdleAnimOoT(p));
}

static void waterFailure(FormStrike* this, PlayState* play, Player* p)
{
    if (!play->state.running || play->transitionTrigger == TRANS_TRIGGER_START)
        return;

    if (FORM_MASK == ITEM_OOT_FORM_GORON)
    {
        if (p->invincibilityTimer <= 0)
            p->invincibilityTimer = MIN(p->invincibilityTimer, -2);
        p->speedXZ = p->actor.speed = 0.f;
        p->actor.velocity.y = -1.f;
        p->actor.gravity = 0.f;
        if (++this->waterFailFrames >= 10 && play->transitionTrigger == TRANS_TRIGGER_OFF &&
            play->transitionMode == TRANS_MODE_OFF)
        {
            gCustomSave.playerForm = 0;
            returnFromWater(play);
            PlaySound(NA_SE_OC_ABYSS);
        }
        return;
    }
    if (play->transitionTrigger != TRANS_TRIGGER_OFF)
        return;
    int frame = ++this->waterFailFrames;
    if (frame == 1)
    {
        u16 sound;
        if (comboEnemySfxId(0x484d, &sound))
            PlaySound(sound);
    }
    if (frame <= 20)
    {
        waterFill(this, play, MIN(255, (frame - 1) * 20));
        if (frame == 14)
        {
            void (*detachHeldActor)(PlayState*, Player*) = OverlayAddr(0x80830380);
            detachHeldActor(play, p);
        }
        else if (frame == 15)
            dekuReturnToShore(play, p);
    }
    else
    {
        int alpha = 255 - (frame - 20) * 20;
        if (alpha > 0)
            waterFill(this, play, alpha);
        else
        {
            p->invincibilityTimer = MIN(p->invincibilityTimer, -40);
            finish(this, play, p);
        }
    }
}

static void waterHop(Actor* actor, PlayState* play, Player* p, u8* hops)
{
    FormStrike* this = (FormStrike*)actor;
    Actor* link = &p->actor;
    if (this->base.action == FORM_ACTION_WATER_FAIL)
        return;
    if (OotForm_IsClimbing(p) || (p->stateFlags2 & PLAYER_STATE2_CRAWLING))
    {
        this->base.waterPose = NULL;
        gOotFormWaterHopActive = 0;
        return;
    }
    if (this->base.action == FORM_ACTION_DEKU_SPIN &&
        (!(link->bgCheckFlags & BGCHECKFLAG_GROUND) ||
         (p->stateFlags1 & (PLAYER_STATE1_18 | PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2))))
    {
        finish(this, play, p);
        link->shape.rot.y = p->yaw;
    }
    if (p->actor.parent || p->csAction || play->pauseCtx.state || play->msgCtx.msgMode ||
        (p->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING | PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2)))
        return;
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    if (OotForm_CutsceneFrame())
        return;
    Form_DekuUpdateAirPose(&this->base, p);
    if (this->base.action == FORM_ACTION_DEKU_HOP_SPIN &&
        ((link->bgCheckFlags & BGCHECKFLAG_GROUND) ||
         p->skelAnime.animation == (void*)&gPlayerAnim_form_deku_landing))
    {
        finish(this, play, p);
        link->shape.rot.y = p->yaw;
    }
#endif
    f32 threshold = ((f32*)p->ageProperties)[0x2c / sizeof(f32)];
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    int grounded = link->bgCheckFlags & BGCHECKFLAG_GROUND;
    if (grounded ? link->depthInWater <= threshold : !dekuWaterIsDeep(play, p))
    {
        if (grounded)
        {
            if (p->stateFlags1 & PLAYER_ACTOR_STATE_WATER)
            {
                p->stateFlags1 &= ~PLAYER_ACTOR_STATE_WATER;
                p->stateFlags2 &= ~PLAYER_STATE2_10;
                Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 0);
                LinkAnimation_PlayOnce(play, &p->skelAnime, Player_GetIdleAnimOoT(p));
            }
            *hops = 5;
            gOotFormWaterHopActive = 0;
            if (link->depthInWater > 0.f)
                this->base.waterPose = NULL;
        }
        return;
    }
#endif
    if (((p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) || link->depthInWater > threshold) &&
        (FORM_MASK == ITEM_OOT_FORM_GORON || !*hops))
    {
        beginWaterFailure(this, play, p);
        return;
    }
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    skipOnWater(this, play, p, hops);
#endif
}

static int waterOwnsAction(FormCombatActor* combat, PlayState* play, Player* p)
{
    if (p->actor.parent || p->csAction || play->pauseCtx.state || play->msgCtx.msgMode ||
        OotForm_IsClimbing(p) || (p->stateFlags2 & PLAYER_STATE2_CRAWLING) ||
        (p->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING | PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2)))
        return 0;
    u8 form = FORM_MASK;
    f32 threshold = ((f32*)p->ageProperties)[0x2c / sizeof(f32)];
    int failing = combat->action == FORM_ACTION_WATER_FAIL;
    if (form == ITEM_OOT_FORM_GORON && (failing || (play->transitionTrigger != TRANS_TRIGGER_START &&
        (p->actor.depthInWater > threshold || (p->stateFlags1 & PLAYER_ACTOR_STATE_WATER)))))
    {
        p->unk_a87 = MAX(p->unk_a87, 1);
        if (!failing)
            beginWaterFailure((FormStrike*)combat, play, p);
        return 1;
    }
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    int swimming = p->stateFlags1 & PLAYER_ACTOR_STATE_WATER;
    if (failing || swimming || p->actor.depthInWater > threshold)
    {
        if (!failing && gOotFormRemainingHops)
        {
            waterHop(&combat->actor, play, p, &gOotFormRemainingHops);
        }
        else
        {
            p->unk_a87 = MAX(p->unk_a87, 1);
            if (!failing)
                beginWaterFailure((FormStrike*)combat, play, p);
        }
        return 1;
    }
#endif
    return 0;
}

#endif
