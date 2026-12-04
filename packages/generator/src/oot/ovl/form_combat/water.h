#ifndef OOT_FORM_COMBAT_WATER_H
#define OOT_FORM_COMBAT_WATER_H

static void waterFill(FormStrike* this, PlayState* play, u8 alpha)
{
    play->envCtx.fillScreen = 1;
    memset(play->envCtx.screenFillColor, 0, 3);
    play->envCtx.screenFillColor[3] = this->waterFadeAlpha = alpha;
    this->waterFadeOwned = 1;
}

static void returnFromWater(FormStrike* this, PlayState* play, Player* p)
{
    RoomContext* rooms = &play->roomCtx;
    OotFormWaterReturn shore = gOotFormWaterReturn;
    OotRespawnData* down = &gSaveContext.respawn[RESPAWN_MODE_DOWN];
    if (shore.room < 0 && down->entrance == gSave.entrance && down->roomIndex < play->numRooms) {
        shore.pos = down->pos;
        shore.yaw = down->yaw;
        shore.room = down->roomIndex;
    }
    if (shore.room >= 0 && shore.room < play->numRooms) {
        if (rooms->status)
            return;
        if (rooms->prevRoom.num >= 0)
            ((void (*)(PlayState*, RoomContext*))0x80080c98)(play, rooms);
        if (rooms->curRoom.num != shore.room) {
            Room_StartRoomTransition(play, rooms, shore.room);
            return;
        }
        Vec3f probe = shore.pos;
        probe.y += 5.f;
        CollisionPoly* floor;
        s32 bgId;
        f32 floorY = BgCheck_EntityRaycastDown4(&play->colCtx, &floor, &bgId, &p->actor, &probe);
        WaterBox* box;
        f32 surface = shore.pos.y;
        if (floor && bgId == BGCHECK_SCENE && fabsf(floorY - shore.pos.y) <= 5.f &&
            (!WaterBox_GetSurface1(play, &play->colCtx, shore.pos.x, shore.pos.z, &surface, &box) ||
             surface - floorY <= ((f32*)p->ageProperties)[0x2c / sizeof(f32)])) {
            shore.pos.y = floorY;
            Actor* a = &p->actor;
            ((void (*)(PlayState*, Player*))OverlayAddr(0x80830380))(play, p);
            Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 0);
            ((void (*)(PlayState*, SkelAnime*, LinkAnimationHeader*))0x8008c178)(
                play, &p->skelAnime, Player_GetIdleAnimOoT(p));
            a->world.pos = a->prevPos = shore.pos;
            p->yaw = a->world.rot.y = a->shape.rot.y = shore.yaw;
            a->velocity = (Vec3f){0};
            a->speed = p->speedXZ = 0.f;
            p->fallDistance = 0;
            p->fallStartHeight = shore.pos.y;
            a->bgCheckFlags = 0;
            a->depthInWater = BGCHECK_Y_MIN;
            p->stateFlags1 &= ~(PLAYER_ACTOR_STATE_WATER | PLAYER_STATE1_18 | PLAYER_STATE1_19);
            p->stateFlags2 &= ~PLAYER_STATE2_10;
            this->base.waterPose = NULL;
            gOotFormRemainingHops = 5;
            ((void (*)(Camera*, Player*))0x80047c38)(play->cameraPtrs[CAM_ID_MAIN], p);
            this->waterReturnFrames = 1;
            return;
        }
    }
    resetWaterFade(this, play);
    Play_TriggerVoidOut(play);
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
    if (feet > -2.f && feet < 100.f) {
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
    this->waterFailFrames = this->waterReturnFrames = 0;
    gOotFormWaterHopActive = 0;
    waterEntrySplash(play, p);
#if FORM_MASK == ITEM_OOT_FORM_GORON
    u8 pendingMovement = p->skelAnime.moveFlags & 8;
    Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 0);
    LinkAnimation_Change(play, &p->skelAnime, (void*)&gPlayerAnim_form_goron_drown,
                         1.f, 0.f, 84.f, ANIMMODE_ONCE, -6.f);
    p->skelAnime.moveFlags = pendingMovement ? 0x10 : 0;
    p->stateFlags1 &= ~(PLAYER_ACTOR_STATE_WATER | PLAYER_STATE1_18 | PLAYER_STATE1_19);
    p->stateFlags2 &= ~PLAYER_STATE2_10;
#else
    /* Keep OoT in its airborne action so its fall setup preserves the current animation. */
    Player_SetupActionOoT(play, p, OverlayAddr(0x808421c8), 0);
    comboEnemySfxActor(&p->actor, 0x484d);
#endif
    Form_GuardReset(&this->base);
    this->base.guardBlocked = 1;
}

static void waterFailure(FormStrike* this, PlayState* play, Player* p)
{
    if (FORM_MASK == ITEM_OOT_FORM_GORON && p->invincibilityTimer <= 0)
        p->invincibilityTimer = MIN(p->invincibilityTimer, -2);
    if (this->base.action != FORM_ACTION_WATER_FAIL)
        beginWaterFailure(this, play, p);
    if (this->waterReturnFrames) {
        int frame = this->waterReturnFrames++;
        int fade = FORM_MASK == ITEM_OOT_FORM_GORON ? 255 * frame * R_UPDATE_RATE / 20 : (frame - 5) * 20;
        if (fade >= 255) {
            finish(this, play, p);
            this->waterReturnFrames = 0;
            p->invincibilityTimer = MIN(p->invincibilityTimer, -40);
        } else if (fade > 0) {
            waterFill(this, play, 255 - fade);
        }
        return;
    }
    ++this->waterFailFrames;
    if (FORM_MASK == ITEM_OOT_FORM_GORON) {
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
            returnFromWater(this, play, p);
        return;
    }
    int fadeFrame = this->waterFailFrames - 1;
    waterFill(this, play, MIN(255, fadeFrame * 20));
    if (fadeFrame >= 14)
        returnFromWater(this, play, p);
}

static void waterHop(Actor* actor, PlayState* play, Player* p, u8* hops)
{
    FormStrike* this = (FormStrike*)actor;
    Actor* link = &p->actor;
    if (OotForm_IsClimbing(p)) {
        this->base.waterPose = NULL;
        gOotFormWaterHopActive = 0;
        return;
    }
    if (this->base.action == FORM_ACTION_DEKU_SPIN &&
        (!(link->bgCheckFlags & BGCHECKFLAG_GROUND) ||
         (p->stateFlags1 & (PLAYER_STATE1_18 | PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2)))) {
        finish(this, play, p);
        link->shape.rot.y = p->yaw;
    }
    if (p->actor.parent || p->csAction || play->pauseCtx.state || play->msgCtx.msgMode ||
        (p->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING | PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2)))
        return;
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    if (this->base.action != FORM_ACTION_WATER_FAIL) {
        Form_DekuUpdateAirPose(&this->base, p);
        if (this->base.action == FORM_ACTION_DEKU_HOP_SPIN &&
            ((link->bgCheckFlags & BGCHECKFLAG_GROUND) ||
             p->skelAnime.animation == (void*)&gPlayerAnim_form_deku_landing)) {
            finish(this, play, p);
            link->shape.rot.y = p->yaw;
        }
    }
#endif
    if (this->base.action == FORM_ACTION_WATER_FAIL) {
        waterFailure(this, play, p);
        return;
    }
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    if (link->depthInWater > 0.f &&
        !dekuWaterIsDeep(play, p)) {
        if (link->bgCheckFlags & BGCHECKFLAG_GROUND) {
            *hops = 5;
            gOotFormWaterHopActive = 0;
            this->base.waterPose = NULL;
        }
        return;
    }
#endif
    if (link->depthInWater > ((f32*)p->ageProperties)[0x2c / sizeof(f32)] &&
        (FORM_MASK == ITEM_OOT_FORM_GORON || !*hops)) {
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
    if (form == ITEM_OOT_FORM_GORON && (failing || p->actor.depthInWater > threshold)) {
        p->unk_a87 = MAX(p->unk_a87, 1);
        if (!failing)
            p->state3 |= PLAYER_STATE3_2;
        return 1;
    }
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    if (form == ITEM_OOT_FORM_DEKU &&
        (failing || (p->actor.depthInWater > threshold && dekuWaterIsDeep(play, p)))) {
        if (!failing && gOotFormRemainingHops) {
            waterHop(&combat->actor, play, p, &gOotFormRemainingHops);
        } else {
            /* Suppress OoT's hit response without starting its red damage flash. */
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
