#ifndef OOT_FORM_COMBAT_WATER_H
#define OOT_FORM_COMBAT_WATER_H

#include <combo/entrance.h>

static void waterFill(FormStrike* this, PlayState* play, u8 alpha)
{
    play->envCtx.fillScreen = 1;
    memset(play->envCtx.screenFillColor, 0, 3);
    play->envCtx.screenFillColor[3] = this->waterFadeAlpha = alpha;
    this->waterFadeOwned = 1;
}

static void returnFromWater(FormStrike* this, PlayState* play)
{
    if (!play->state.running || play->transitionTrigger)
        return;

    OotFormWaterReturn* shore = &gOotFormWaterReturn;
    if (shore->room >= 0 && shore->room < play->numRooms)
    {
        Player_RespawnAtLand(play, &shore->pos, shore->yaw, shore->room);
        gSaveContext.respawnFlag = -4;
        return;
    }
    resetWaterFade(this, play);
    if (!Entrance_TryWaterReturn(play))
    {
        Play_TriggerVoidOut(play);
        gSaveContext.respawnFlag = -4;
    }
    if (FORM_MASK == ITEM_OOT_FORM_GORON)
        play->transitionType = TRANS_TYPE_FADE_BLACK_FAST;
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
        Actor_PlaySfx(&p->actor, NA_SE_EV_DIVE_INTO_WATER);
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
        p->skelAnime.moveFlags = pendingMovement ? 0x10 : 0;
        p->stateFlags1 &= ~(PLAYER_STATE1_18 | PLAYER_STATE1_19);
    }
    else
    {
        gOotFormRemainingHops = 0;
        comboEnemySfxActor(&p->actor, 0x484d);
    }
    LinkAnimation_Change(play, &p->skelAnime, (void*)&gPlayerAnim_form_water_drown,
                         1.f, 0.f, 84.f, ANIMMODE_ONCE, -6.f);
    Form_GuardReset(&this->base);
    this->base.guardBlocked = 1;
}

static void waterFailure(FormStrike* this, PlayState* play, Player* p)
{
    if (FORM_MASK == ITEM_OOT_FORM_GORON && p->invincibilityTimer <= 0)
        p->invincibilityTimer = MIN(p->invincibilityTimer, -2);
    if (this->base.action != FORM_ACTION_WATER_FAIL)
        beginWaterFailure(this, play, p);
    ++this->waterFailFrames;
    if (FORM_MASK == ITEM_OOT_FORM_GORON)
    {
        p->speedXZ = p->actor.speed = 0.f;
        p->actor.velocity.y = -1.f;
        p->actor.gravity = 0.f;
        if (this->waterFailFrames == 10)
            PlaySound(NA_SE_OC_ABYSS);
        if (this->waterFailFrames < 10)
            return;
        int alpha = (this->waterFailFrames - 10) * R_UPDATE_RATE * 255 / 20;
        waterFill(this, play, MIN(alpha, 255));
        if (alpha >= 255)
            returnFromWater(this, play);
        return;
    }
    int fadeFrame = this->waterFailFrames - 1;
    waterFill(this, play, MIN(255, fadeFrame * 20));
    if (fadeFrame >= 14)
        returnFromWater(this, play);
}

static void waterHop(Actor* actor, PlayState* play, Player* p, u8* hops)
{
    FormStrike* this = (FormStrike*)actor;
    Actor* link = &p->actor;
    if (OotForm_IsClimbing(p))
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
    if (this->base.action != FORM_ACTION_WATER_FAIL)
    {
        Form_DekuUpdateAirPose(&this->base, p);
        if (this->base.action == FORM_ACTION_DEKU_HOP_SPIN &&
            ((link->bgCheckFlags & BGCHECKFLAG_GROUND) ||
             p->skelAnime.animation == (void*)&gPlayerAnim_form_deku_landing))
        {
            finish(this, play, p);
            link->shape.rot.y = p->yaw;
        }
    }
#endif
    if (this->base.action == FORM_ACTION_WATER_FAIL ||
        ((p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) && (FORM_MASK == ITEM_OOT_FORM_GORON || !*hops)))
    {
        waterFailure(this, play, p);
        return;
    }
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    if (link->depthInWater > 0.f &&
        !dekuWaterIsDeep(play, p))
    {
        if (link->bgCheckFlags & BGCHECKFLAG_GROUND)
        {
            *hops = 5;
            gOotFormWaterHopActive = 0;
            this->base.waterPose = NULL;
        }
        return;
    }
#endif
    if (link->depthInWater > ((f32*)p->ageProperties)[0x2c / sizeof(f32)] &&
        (FORM_MASK == ITEM_OOT_FORM_GORON || !*hops))
    {
        waterFailure(this, play, p);
        return;
    }
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    skipOnWater(this, play, p, hops);
#endif
}

static int waterOwnsAction(FormCombatActor* combat, PlayState* play, Player* p)
{
    if (p->actor.parent || p->csAction || play->pauseCtx.state || play->msgCtx.msgMode || OotForm_IsClimbing(p) ||
        (p->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING | PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2)))
        return 0;
    u8 form = FORM_MASK;
    f32 threshold = ((f32*)p->ageProperties)[0x2c / sizeof(f32)];
    int failing = combat->action == FORM_ACTION_WATER_FAIL;
    if (form == ITEM_OOT_FORM_GORON && (failing || (!play->transitionTrigger &&
        (p->actor.depthInWater > threshold || (p->stateFlags1 & PLAYER_ACTOR_STATE_WATER)))))
    {
        p->unk_a87 = MAX(p->unk_a87, 1);
        if (!failing)
            beginWaterFailure((FormStrike*)combat, play, p);
        return 1;
    }
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    int swimming = p->stateFlags1 & PLAYER_ACTOR_STATE_WATER;
    if (failing || swimming || (p->actor.depthInWater > threshold && dekuWaterIsDeep(play, p)))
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
