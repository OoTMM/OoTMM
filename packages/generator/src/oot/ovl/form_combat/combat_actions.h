#ifndef OOT_FORM_COMBAT_COMBAT_ACTIONS_H
#define OOT_FORM_COMBAT_COMBAT_ACTIONS_H

static void resetFormMagic(FormStrike* this, PlayState* play)
{
    if (this->magicFlash) {
        this->magicFlash = 0;
        if (gSaveContext.magicState == MAGIC_STATE_IDLE)
            Magic_Reset(play);
    }
}

static inline void flashFormMagic(FormStrike* this)
{
    if (gSaveContext.magicState == MAGIC_STATE_IDLE && !comboIsChateauActive()) {
        Magic_FlashMeterBorder();
        this->magicFlash = 1;
    }
}

static ColliderCylinderInit sHitbox = {
    { COL_MATERIAL_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_TYPE_PLAYER, COLSHAPE_CYLINDER },
    { ELEM_MATERIAL_UNK2, { DMG_DEKU_STICK, 0, 1 }, { 0, 0, 0 }, ATELEM_ON, ACELEM_NONE, OCELEM_NONE },
    { 20, 34, 0, { 0, 0, 0 } },
};

static inline Actor* findItemAction(PlayState* play, s16 id, s16 params)
{
    for (Actor* a = play->actorCtx.actors[ACTORCAT_ITEMACTION].first; a; a = a->next)
        if (a->id == id && a->update && (params < 0 || a->params == params))
            return a;
    return NULL;
}

static inline Actor* spawnAtPlayer(PlayState* play, Player* p, s16 id, Vec3f pos, s16 yaw, s16 params)
{
    return Actor_Spawn(&play->actorCtx, play, id, pos.x, pos.y, pos.z,
        p->actor.focus.rot.x, yaw, 0, params);
}

static inline void hit(FormStrike* this, PlayState* play, Player* p, u32 flags, u8 mmAttack,
                s16 radius, s16 height, f32 reach, u8 power)
{
    Vec3f pos = p->actor.world.pos;
    pos.x += reach * Math_SinS(p->actor.shape.rot.y);
    pos.z += reach * Math_CosS(p->actor.shape.rot.y);
    this->base.mmAttack = mmAttack;
    this->attack.elem.atDmgInfo.dmgFlags = flags;
    this->attack.elem.atDmgInfo.damage = power;
    this->attack.dim.pos.x = pos.x;
    this->attack.dim.pos.y = pos.y;
    this->attack.dim.pos.z = pos.z;
    this->attack.dim.radius = radius;
    this->attack.dim.height = height;
    this->attack.dim.yShift = 0;
    CollisionCheck_SetAT(play, &play->colChkCtx, &this->attack.base);
}

static void cancelBubble(FormStrike* this)
{
    Actor* held = this->base.actor.child;
    if (held && held->id == ACTOR_OOT_DEKU_BUBBLE && held->parent == &this->base.actor) {
        held->parent = NULL;
        this->base.actor.child = NULL;
        Actor_Kill(held);
    }
    this->base.bubbleCharge = 0.f;
}

static void resetWaterFade(FormStrike* this, PlayState* play)
{
    u8* color = play->envCtx.screenFillColor;
    if (this->waterFadeOwned && play->envCtx.fillScreen == 1 &&
        !color[0] && !color[1] && !color[2] && color[3] == this->waterFadeAlpha) {
        play->envCtx.fillScreen = 0;
        color[3] = 0;
    }
    this->waterFadeOwned = 0;
}

static int combatInterrupted(FormStrike* this, PlayState* play, Player* p)
{
    return FORM_MASK != OotPlayerForm() || p->csAction || Play_InCsMode(play) || OotForm_IsClimbing(p) ||
        play->msgCtx.msgMode || play->pauseCtx.state || play->transitionTrigger ||
        (p->stateFlags1 & (PLAYER_STATE1_26 | PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING |
         PLAYER_ACTOR_STATE_HOLD_ITEM | PLAYER_ACTOR_STATE_TRANSITION | PLAYER_ACTOR_STATE_CLIMB |
         PLAYER_ACTOR_STATE_CLIMB2 | PLAYER_ACTOR_STATE_GET_ITEM | PLAYER_ACTOR_STATE_FROZEN)) ||
        (p->stateFlags2 & (PLAYER_STATE2_CRAWLING | PLAYER_STATE2_USING_OCARINA));
}

static void finish(FormStrike* this, PlayState* play, Player* p)
{
    if (this->base.action == FORM_ACTION_BUBBLE) {
        this->base.aiming = 0;
        this->base.bubbleAimMode = FORM_BUBBLE_AIM_NONE;
        this->base.bubbleAimDelay = 0;
        gOotFormAimCamera = NULL;
        gFormAimCameraPrepare = NULL;
        p->upperLimbRot = p->headLimbRot = (Vec3s){0};
        p->upperLimbYawSecondary = 0;
        if (!p->focusActor) {
            p->actor.focus.rot.x = 0;
            p->actor.focus.rot.y = p->actor.shape.rot.y;
        }
    }
    resetWaterFade(this, play);
    resetFormMagic(this, play);
    cancelBubble(this);
    if (this->flowerShadowOwned) {
        if (p->actor.shape.shadowDraw == ActorShadow_DrawCircle) {
            p->actor.shape.shadowDraw = this->flowerShadow;
            p->actor.shape.shadowScale = this->flowerShadowScale;
        }
        this->flowerShadowOwned = 0;
        p->actor.shape.yOffset = 0.f;
        p->upperLimbRot.x = 0;
        if (FORM_MASK == ITEM_OOT_FORM_DEKU)
            Actor_SetScale(&p->actor, 0.01f);
    }
    this->swordActive = this->slashCount = this->swordComboTimer = this->swordCharging = this->swordChargeTime = this->swordLunge = 0;
    this->swordSpeed = 0.f;
    this->base.meleeRootMotion = 0;
    this->base.meleePose = NULL;
    this->base.poseUpperBody = 0;
    this->queuedPunch = this->recovering = 0;
    this->base.spinEffects = 0;
    this->base.action = FORM_ACTION_IDLE;
    this->timer = 0;
}

static ColliderQuadInit sBlade = {
    { COL_MATERIAL_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_TYPE_PLAYER, COLSHAPE_QUAD },
    { ELEM_MATERIAL_UNK2, { DMG_SLASH_GIANT, 0, 4 }, { 0, 0, 0 }, ATELEM_ON | ATELEM_NEAREST, ACELEM_NONE, OCELEM_NONE },
};

s16 Camera_GetInputDirYaw(Camera* camera);

static inline int stickDirection(PlayState* play, Player* p, Input* input)
{
    int dir = -1;
    if (SQ((int)input->rel.stick_x) + SQ((int)input->rel.stick_y) >= 55 * 55) {
        s16 stickYaw = Math_Atan2S(input->rel.stick_y, -input->rel.stick_x) + Camera_GetInputDirYaw(GET_ACTIVE_CAM(play));
        dir = (u16)(stickYaw - p->actor.shape.rot.y + 0x2000) >> 14;
    }
    return dir;
}

#endif
