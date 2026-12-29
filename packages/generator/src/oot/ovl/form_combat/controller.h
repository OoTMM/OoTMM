#ifndef OOT_FORM_COMBAT_CONTROLLER_H
#define OOT_FORM_COMBAT_CONTROLLER_H

static int guardBlocked(FormStrike* this, PlayState* play)
{
#if FORM_MASK == ITEM_OOT_FORM_GORON
    if (OotForm_GoronRolling() || Form_GoronTransition(play))
        return 1;
#elif FORM_MASK == ITEM_OOT_FORM_ZORA
    if (this->finsInFlight || findItemAction(play, ACTOR_OOT_ZORA_FIN, -1))
        return 1;
#endif
    switch (this->base.action)
    {
    case FORM_ACTION_IDLE:
    case FORM_ACTION_BUBBLE:
    case FORM_ACTION_FIN_AIM:
    case FORM_ACTION_ZORA_BARRIER:
        return 0;
    case FORM_ACTION_PUNCH_LEFT:
    case FORM_ACTION_PUNCH_RIGHT:
    case FORM_ACTION_FINISHER:
        return !this->recovering;
    case FORM_ACTION_DEITY_SLASH:
        return !this->recovering && !this->swordCharging;
    default:
        return 1;
    }
}

static void combatInput(Actor* actor, PlayState* play, Player* p, Input* input)
{
    FormStrike* this = (FormStrike*)actor;
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    if (this->attack.base.atFlags & AT_HIT)
    {
        if (input && (this->base.action == FORM_ACTION_DEKU_SPIN || this->base.action == FORM_ACTION_LAUNCH))
            p->formBodyCollision = PLAYER_FORM_BODY_ATTACK_HIT;
        this->attack.base.atFlags &= ~AT_HIT;
    }
#endif
    this->base.spinEffects = 0;
    u8 form = FORM_MASK;
    if (form == ITEM_OOT_FORM_ZORA && input && p->equippedItemAction == PLAYER_IA_NONE &&
        p->activeItemAction == -1 && !(p->stateFlags1 & PLAYER_STATE1_SHIELDING) &&
        !Player_HasItemActionOoT(p) && !Play_InCsMode(play))
        Player_ResetItemAction(p);
    if (this->base.action == FORM_ACTION_WATER_FAIL &&
        !p->csAction && !(p->stateFlags1 & PLAYER_STATE1_DEAD) && (input || play->transitionTrigger))
    {
        if (input)
            memset(input, 0, sizeof(*input));
        this->base.aiming = this->base.barrierAlpha = 0;
        this->base.guardBlocked = 1;
        Form_GuardReset(&this->base);
        return;
    }
    int blocked = !input || play->csCtx.state != CS_STATE_IDLE || Player_InBlockingCsMode(play, p) ||
        play->msgCtx.msgMode || play->pauseCtx.state || OotForm_IsClimbing(p) ||
        (p->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING |
         PLAYER_ACTOR_STATE_TRANSITION | PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2 |
         PLAYER_ACTOR_STATE_GET_ITEM | PLAYER_ACTOR_STATE_FROZEN)) || (p->stateFlags2 & PLAYER_STATE2_CRAWLING);
    if (blocked || (p->stateFlags1 & PLAYER_STATE1_ACTOR_CARRY))
    {
#if FORM_MASK == ITEM_OOT_FORM_GORON
        setShellBody(p, 0);
#endif
        resetFormMagic(this, play);
        if (FORM_MASK == ITEM_OOT_FORM_GORON)
            Form_ResetGoronMagic(&this->base, play);
        finish(this, play, p);
        Form_GuardReset(&this->base);
        this->base.guardBlocked = blocked || !p->heldActor || p->heldActor->parent != &p->actor ||
            guardBlocked(this, play);
        this->holdB = this->finsInFlight = 0;
        if (form != ITEM_OOT_FORM_ZORA || p->equippedItemAction != PLAYER_IA_NONE ||
            (p->stateFlags1 & (PLAYER_ACTOR_STATE_GET_ITEM | PLAYER_ACTOR_STATE_HOLD_ITEM)) ||
            (p->stateFlags2 & PLAYER_STATE2_USING_OCARINA))
            this->base.zoraFinArmed = 0;
        this->base.aiming = this->base.barrierAlpha = 0;
        this->base.waterPose = NULL;
        if (form == ITEM_OOT_FORM_ZORA)
            this->base.swimPose = NULL;
        this->waterLanding = this->waterFailFrames = 0;
        return;
    }
    Form_GuardBefore(&this->base, play, p);
    if (Player_HasItemActionOoT(p) || Play_InCsMode(play))
    {
        if (this->base.action != FORM_ACTION_DEKU_HOP_SPIN)
            finish(this, play, p);
        this->holdB = this->finsInFlight = 0;
        this->base.aiming = this->base.barrierAlpha = this->base.zoraFinArmed = 0;
        this->base.guardBlocked = guardBlocked(this, play);
        return;
    }
    this->base.guardBlocked = guardBlocked(this, play);
    int zoraBarrierInput = form == ITEM_OOT_FORM_ZORA &&
        ((input->cur.button & B_BUTTON) || this->base.barrierAlpha || OotForm_ZoraSwimming() ||
         ((p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
          !(gOotFormZoraSink && (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND))));
    if (input->cur.button & R_TRIG)
    {
        if (this->base.guardBlocked)
        {
            input->cur.button &= ~(R_TRIG | B_BUTTON);
            input->press.button &= ~(R_TRIG | B_BUTTON);
            input->rel.button &= ~(R_TRIG | B_BUTTON);
        }
        else if (!zoraBarrierInput)
        {
            finish(this, play, p);
            this->base.aiming = this->base.barrierAlpha = this->holdB = 0;
            input->cur.button &= ~B_BUTTON;
            input->press.button &= ~B_BUTTON;
            input->rel.button &= ~B_BUTTON;
            return;
        }
    }
    u8 previousAction = this->base.action;
    Form_UpdateAim(&this->base, p, input);

    updateFormInput(this, play, p, input);
    if (this->base.action != previousAction)
        Form_UpdateAim(&this->base, p, input);
    this->base.guardBlocked = guardBlocked(this, play);
    input->press.button &= ~B_BUTTON;
    input->cur.button &= ~B_BUTTON;
    input->rel.button &= ~B_BUTTON;
}

static void afterPlayerUpdate(FormCombatActor* combat, PlayState* play, Player* p)
{
    FormStrike* this = (FormStrike*)combat;
    u8 form = FORM_MASK;
    if ((form == ITEM_OOT_FORM_DEKU || form == ITEM_OOT_FORM_ZORA) &&
        !(p->stateFlags1 & PLAYER_STATE1_DEAD) && !p->isBurning &&
        (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && p->actor.floorPoly)
    {
        u32 (*isWallDamage)(CollisionContext*, CollisionPoly*, s32) = (void*)0x800347c8;
        CollisionPoly* poly = p->actor.floorPoly;
        s32 bgId = p->actor.floorBgId;
        s32 floorType = SurfaceType_GetFloorType(&play->colCtx, poly, bgId);
        if ((floorType == FLOOR_TYPE_2 || floorType == FLOOR_TYPE_3) &&
            SurfaceType_GetMaterial(&play->colCtx, poly, bgId) == 7 &&
            !isWallDamage(&play->colCtx, poly, bgId))
        {
            memset(p->flameTimers, 40, sizeof(p->flameTimers));
            p->isBurning = 1;
            OotForm_PlayVoice(p, NA_SE_VO_LI_FALL_L);
        }
    }
    combat->interrupted = 0;
    combat->poseUpperBody = 0;
    if (combat->action == FORM_ACTION_WATER_FAIL && FORM_MASK == OotPlayerForm() &&
        !p->csAction && !(p->stateFlags1 & PLAYER_STATE1_DEAD))
        return;
    if (combat->action == FORM_ACTION_BUBBLE && combat->bubbleAimMode == FORM_BUBBLE_AIM_ACTOR &&
        !p->focusActor)
        finish(this, play, p);
    if (combatInterrupted(this, play, p))
    {
        combat->interrupted = 1;
        if (FORM_MASK == ITEM_OOT_FORM_GORON)
            Form_ResetGoronMagic(combat, play);
        finish(this, play, p);
        Form_GuardReset(combat);
        combat->guardBlocked = 1;
        combat->aiming = combat->barrierAlpha = this->holdB = 0;
        if (FORM_MASK != OotPlayerForm() || p->equippedItemAction != PLAYER_IA_NONE ||
            (p->stateFlags1 & (PLAYER_ACTOR_STATE_GET_ITEM | PLAYER_ACTOR_STATE_HOLD_ITEM)) ||
            (p->stateFlags2 & PLAYER_STATE2_USING_OCARINA))
            combat->zoraFinArmed = 0;
        combat->waterPose = NULL;
        return;
    }
    if ((Player_HasItemActionOoT(p) || Play_InCsMode(play)) && combat->action != FORM_ACTION_WATER_FAIL &&
        combat->action != FORM_ACTION_DEKU_HOP_SPIN)
    {
        finish(this, play, p);
        this->holdB = this->finsInFlight = 0;
        combat->aiming = combat->barrierAlpha = combat->zoraFinArmed = 0;
        combat->guardBlocked = guardBlocked(this, play);
    }
    else if (p->leftHandType == PLAYER_MODELTYPE_LH_BOTTLE &&
             (form == ITEM_OOT_FORM_FIERCE_DEITY || combat->action == FORM_ACTION_PUNCH_LEFT ||
              combat->action == FORM_ACTION_BUBBLE || combat->action == FORM_ACTION_ZORA_JUMPKICK))
    {
        p->heldItemId = ITEM_NONE;
        Player_UseItem(play, p, ITEM_NONE);
        if (form == ITEM_OOT_FORM_FIERCE_DEITY)
            p->modelAnimType = 3;
    }
#if FORM_MASK == ITEM_OOT_FORM_GORON || FORM_MASK == ITEM_OOT_FORM_ZORA
    afterFormMovement(this, play, p);
#endif
    Form_GuardAfter(combat, play, p);
    if (combat->afterDeityUpdate)
        combat->afterDeityUpdate(combat, play, p);
    if (combat->action == FORM_ACTION_BUBBLE || combat->action == FORM_ACTION_FIN_AIM ||
        combat->action == FORM_ACTION_FIN_THROW || combat->action == FORM_ACTION_FIN_CATCH ||
        combat->action == FORM_ACTION_FIN_CHANGE)
    {
        combat->poseUpperBody = p->speedXZ != 0.f ||
            (p->skelAnime.animation != Player_GetIdleAnimOoT(p) &&
             !(p->stateFlags2 & PLAYER_STATE2_IDLE_FIDGET)) || (p->skelAnime.moveFlags & 8);
    }
}

static void drawAttack(Actor* actor, PlayState* play, Player* p, int limb)
{
    FormStrike* this = (FormStrike*)actor;
    if (FORM_MASK != OotPlayerForm())
        return;
#if FORM_MASK == ITEM_OOT_FORM_GORON
    if (limb == PLAYER_LIMB_TORSO && sGoronTorsoScaled)
    {
        Matrix_Pop();
        sGoronTorsoScaled = 0;
    }
#endif
    Form_GuardLimb(&this->base, play, p, limb);
    drawFormAttack(this, play, p, limb);
}

static void Strike_Init(FormStrike* this, PlayState* play)
{
    this->base.actor.room = -1;
    gFormDrawHud = Form_DrawHud;
#if defined(DEBUG)
    gFlowerPlacerDebugDraw = FlowerPlacer_Draw;
#endif
    gFormGetItemCamera = Form_GetItemCamera;
    sBurnVoidTimer = 0;
    gFormUpdateBodyBurn = Form_UpdateBodyBurn;
    gFormUpdateHud = Form_UpdateHud;
    this->base.input = combatInput;
    this->base.afterPlayerUpdate = afterPlayerUpdate;
    this->base.drawAttack = drawAttack;
    this->base.playerAction = Form_RunPlayerAction;
    this->base.instrumentPose = Form_InstrumentPose;
    this->base.drawAppendage = Form_DrawAppendage;
    this->base.applyBoots = Form_ApplyBoots;
    this->base.selectPose = Form_SelectPose;
    this->base.drawGuard = Form_GuardDraw;
    initForm(this);
    for (int i = 0; i < 2; ++i)
    {
        Collider_InitQuad(play, &this->blade[i]);
        Collider_SetQuad(play, &this->blade[i], &this->base.actor, &sBlade);
    }
    Collider_InitCylinder(play, &this->attack);
    Collider_SetCylinder(play, &this->attack, &this->base.actor, &sHitbox);
#if FORM_MASK == ITEM_OOT_FORM_ZORA
    Collider_InitCylinder(play, &this->barrier);
    Collider_SetCylinder(play, &this->barrier, &this->base.actor, &sBarrierHitbox);
#elif FORM_MASK == ITEM_OOT_FORM_GORON
    Collider_InitCylinder(play, &this->pound);
    Collider_SetCylinder(play, &this->pound, &this->base.actor, &sPoundHitbox);
#endif
}

static void Strike_Update(FormStrike* this, PlayState* play)
{
    this->base.actor.world.pos = GET_PLAYER(play)->actor.world.pos;
#if defined(DEBUG)
    FlowerPlacer_Track(play);
#endif
    if (OotPlayerForm() != FORM_MASK)
    {
        Actor_Kill(&this->base.actor);
        return;
    }
#if FORM_MASK != ITEM_OOT_FORM_FIERCE_DEITY
    updateFormEffects(this, play);
#endif
}

static void Strike_Destroy(FormStrike* this, PlayState* play)
{
#if FORM_MASK == ITEM_OOT_FORM_GORON
    gFormGoronBodyHit = NULL;
#endif
#if FORM_MASK == ITEM_OOT_FORM_DEKU
    gFormPlayerBgCheck = Actor_UpdateBgCheckInfo;
    gFormPlayerMove = Actor_UpdatePos;
#endif
    if (gOotMovementCamera && gOotMovementCamera == GET_ACTIVE_CAM(play))
        gOotMovementCamera->animState = 0;
    gOotMovementCamera = NULL;
    gOotMovementCameraUpdate = NULL;
    gOotMovementCameraData = NULL;
    gOotMovementEye = NULL;
    gOotTravelAngle = NULL;
    gOotFormAimCamera = NULL;
    gFormAimCameraPrepare = NULL;
#if FORM_MASK == ITEM_OOT_FORM_GORON
    if (gFormAttackDistortion && play->cameraPtrs[play->activeCamId])
        clearGoronDistortion(play->cameraPtrs[play->activeCamId]);
#endif
    gFormAttackDistortion = NULL;
    resetWaterFade(this, play);
    resetFormMagic(this, play);
    if (FORM_MASK == ITEM_OOT_FORM_GORON)
        Form_ResetGoronMagic(&this->base, play);
    cancelBubble(this);
#if FORM_MASK == ITEM_OOT_FORM_DEKU || FORM_MASK == ITEM_OOT_FORM_GORON
    Form_GroundEffectsDestroy(play);
#elif FORM_MASK == ITEM_OOT_FORM_ZORA
    Player* player = GET_PLAYER(play);
    if (player && (player->stateFlags1 & PLAYER_STATE1_BOOMERANG_THROWN) &&
        player->boomerangActor && player->boomerangActor->id == ACTOR_OOT_ZORA_FIN)
    {
        player->boomerangActor = NULL;
        player->stateFlags1 &= ~PLAYER_STATE1_BOOMERANG_THROWN;
    }
    Form_ZoraEffectsDestroy(play);
#endif
    Form_GuardDestroy(&this->base, play);
    Form_UpdateHud(play, -1);
    gFormDrawHud = NULL;
#if defined(DEBUG)
    gFlowerPlacerDebugDraw = NULL;
#endif
    gFormGetItemCamera = NULL;
    gFormUpdateBodyBurn = NULL;
    gFormUpdateHud = NULL;
    for (int i = 0; i < 2; ++i)
        Collider_DestroyQuad(play, &this->blade[i]);
    Collider_DestroyCylinder(play, &this->attack);
#if FORM_MASK == ITEM_OOT_FORM_ZORA
    Collider_DestroyCylinder(play, &this->barrier);
#elif FORM_MASK == ITEM_OOT_FORM_GORON
    Collider_DestroyCylinder(play, &this->pound);
#endif
}

#if FORM_MASK == ITEM_OOT_FORM_ZORA || FORM_MASK == ITEM_OOT_FORM_FIERCE_DEITY
static void Strike_Draw(FormStrike* this, PlayState* play)
{
}
#endif

static ActorProfile FormStrike_Profile = {
    ACTOR_OOT_FORM_STRIKE, ACTORCAT_ITEMACTION, ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_DRAW_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP,
    sizeof(FormStrike), (ActorFunc)Strike_Init, (ActorFunc)Strike_Destroy, (ActorFunc)Strike_Update, (ActorFunc)Strike_Draw
};
OVL_INFO_ACTOR(ACTOR_OOT_FORM_STRIKE, FormStrike_Profile);

#endif
