#ifndef OOT_FORM_COMBAT_COMBAT_ACTIONS_H
#define OOT_FORM_COMBAT_COMBAT_ACTIONS_H

#include <combo/oot/form_combat.h>
#include <combo/oot/regs.h>
#include <combo/object.h>
#include <combo/common/animation.h>
#include <combo/oot/player_action.h>
#include <combo/camera.h>

static void resetFormMagic(FormStrike* this, PlayState* play)
{
    if (this->magicFlash)
    {
        this->magicFlash = 0;
        if (gSaveContext.magicState == MAGIC_STATE_IDLE)
            Magic_Reset(play);
    }
}

static inline void flashFormMagic(FormStrike* this)
{
    if (gSaveContext.magicState == MAGIC_STATE_IDLE && !comboIsChateauActive())
    {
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
    if (held && held->id == ACTOR_OOT_DEKU_BUBBLE && held->parent == &this->base.actor)
    {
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
        !color[0] && !color[1] && !color[2] && color[3] == this->waterFadeAlpha)
    {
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
        (p->stateFlags2 & (PLAYER_STATE2_GRABBED | PLAYER_STATE2_CRAWLING | PLAYER_STATE2_USING_OCARINA));
}

static void finish(FormStrike* this, PlayState* play, Player* p)
{
    if (this->base.action == FORM_ACTION_BUBBLE)
    {
        this->base.aiming = 0;
        this->base.bubbleAimMode = FORM_BUBBLE_AIM_NONE;
        this->base.bubbleAimDelay = 0;
        gOotFormAimCamera = NULL;
        gFormAimCameraPrepare = NULL;
        p->upperLimbRot = p->headLimbRot = (Vec3s){0};
        p->upperLimbYawSecondary = 0;
        if (!p->focusActor)
        {
            p->actor.focus.rot.x = 0;
            p->actor.focus.rot.y = p->actor.shape.rot.y;
        }
    }
    resetWaterFade(this, play);
    resetFormMagic(this, play);
    cancelBubble(this);
    if (this->flowerShadowOwned)
    {
        if (p->actor.shape.shadowDraw == ActorShadow_DrawCircle)
        {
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
    if (SQ((int)input->rel.stick_x) + SQ((int)input->rel.stick_y) >= 55 * 55)
    {
        s16 stickYaw = Math_Atan2S(input->rel.stick_y, -input->rel.stick_x) + Camera_GetInputDirYaw(GET_ACTIVE_CAM(play));
        dir = (u16)(stickYaw - p->actor.shape.rot.y + 0x2000) >> 14;
    }
    return dir;
}

static ColliderCylinder sShield;
static SkelAnime sGoron;
static Vec3s sGoronJoints[5];
static Vec3s sGoronMorph[5];
static void* sGoronObject;
static u8 sInitialized;
static u8 sGuardForm;
static const ComboImportedPlayerAnimationHeader* sGuardPose;

static int formGuardPose(FormCombatActor* combat, Player* player, u8 form)
{
    const ComboImportedPlayerAnimationHeader* pose = NULL;
    SkelAnime* skel = &player->skelAnime;
    int upper = 0;
    if (form == ITEM_OOT_FORM_ZORA)
    {
        switch ((u32)skel->animation)
        {
        case 0x04002ea0:
        case 0x04002eb8: pose = &gPlayerAnim_form_zora_guard; break;
        case 0x04002ed0:
        case 0x04002ed8: pose = &gPlayerAnim_form_zora_guard_wait; break;
        case 0x04002ea8:
        case 0x04002eb0: pose = &gPlayerAnim_form_zora_guard_end; break;
        case 0x04002ec0: pose = &gPlayerAnim_form_zora_guard_hit; break;
        }
    }
    if (!pose)
    {
        upper = 1;
        skel = &player->upperSkelAnime;
        if (form == ITEM_OOT_FORM_ZORA)
        {
            switch ((u32)skel->animation)
            {
            case 0x040025c0: pose = &gPlayerAnim_form_zora_guard_right; break;
            case 0x04002580: pose = &gPlayerAnim_form_zora_guard_left; break;
            case 0x04002510: pose = &gPlayerAnim_form_zora_guard_target_hit; break;
            }
        }
        else if (form == ITEM_OOT_FORM_FIERCE_DEITY && player->equippedItemAction == PLAYER_IA_NONE)
        {
            switch ((u32)skel->animation)
            {
            case 0x040025c0:
            case 0x040025c8: pose = &gPlayerAnim_form_deity_guard_right; break;
            case 0x04002580:
            case 0x04002588: pose = &gPlayerAnim_form_deity_guard_left; break;
            case 0x04002518: pose = &gPlayerAnim_form_deity_guard_hit_left; break;
            case 0x04002520: pose = &gPlayerAnim_form_deity_guard_hit_right; break;
            case 0x04002a08: pose = &gPlayerAnim_form_deity_guard_hit; break;
            }
        }
    }
    if (!pose)
        return 0;
    combat->meleePose = sGuardPose = pose;
    combat->meleeFrame = MIN(skel->curFrame, pose->frameCount - 1.f);
    combat->meleeRootMotion = 0;
    combat->poseUpperBody = upper && (player->speedXZ != 0.f ||
        (player->skelAnime.animation != Player_GetIdleAnimOoT(player) &&
         !(player->stateFlags2 & PLAYER_STATE2_IDLE_FIDGET)) || (player->skelAnime.moveFlags & 8));
    return 1;
}

static ColliderCylinderInit sShieldInit = {
    { COL_MATERIAL_METAL, AT_ON | AT_TYPE_PLAYER, AC_ON | AC_HARD | AC_TYPE_ENEMY,
      OC1_NONE, OC2_TYPE_PLAYER, COLSHAPE_CYLINDER },
    { ELEM_MATERIAL_UNK2, { DMG_SHIELD, 0, 2 }, { 0xdfcfffff, 0, 0 },
      ATELEM_NONE, ACELEM_ON, OCELEM_NONE },
    { 25, 60, 0, { 0, 0, 0 } },
};

static void Form_GuardReset(FormCombatActor* combat)
{
    sGuardForm = ITEM_NONE;
    sShield.base.acFlags &= ~(AC_HIT | AC_BOUNCED);
    sShield.base.ac = NULL;
    sShield.elem.acElemFlags &= ~ACELEM_HIT;
    sShield.elem.acHit = NULL;
    sShield.elem.acHitElem = NULL;
    if (combat->meleePose == &gPlayerAnim_pn_gurd || (sGuardPose && combat->meleePose == sGuardPose))
    {
        combat->meleePose = NULL;
        combat->meleeRootMotion = 0;
        combat->poseUpperBody = 0;
    }
    sGuardPose = NULL;
}

static void Form_GuardBefore(FormCombatActor* combat, PlayState* play, Player* player)
{
    if (!sInitialized)
    {
        Collider_InitCylinder(play, &sShield);
        Collider_SetCylinder(play, &sShield, &player->actor, &sShieldInit);
        sInitialized = 1;
        sGuardForm = ITEM_NONE;
    }
    if (sShield.base.acFlags & AC_BOUNCED)
    {
        player->shieldQuad.base.acFlags |= sShield.base.acFlags & (AC_HIT | AC_BOUNCED);
        player->shieldQuad.base.ac = sShield.base.ac;
        player->shieldQuad.elem.acElemFlags |= sShield.elem.acElemFlags & ACELEM_HIT;
        player->shieldQuad.elem.acHit = sShield.elem.acHit;
        player->shieldQuad.elem.acHitElem = sShield.elem.acHitElem;
        player->shieldQuad.elem.acDmgInfo.hitPos = sShield.elem.acDmgInfo.hitPos;
        if (!(player->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_13 | PLAYER_STATE1_14 | PLAYER_STATE1_21)))
        {
            player->speedXZ = -18.f;
            player->yaw = player->actor.shape.rot.y;
        }
    }
    sShield.base.acFlags &= ~(AC_HIT | AC_BOUNCED);
    sShield.base.ac = NULL;
    sShield.elem.acElemFlags &= ~ACELEM_HIT;
    sShield.elem.acHit = NULL;
    sShield.elem.acHitElem = NULL;
}

static void Form_GuardAfter(FormCombatActor* combat, PlayState* play, Player* player)
{
    u8 form = FORM_MASK;
    u8 previous = sGuardForm;
    if (OotForm_CutsceneFrame() || (player->stateFlags2 & PLAYER_STATE2_USING_OCARINA) ||
        (player->equippedItemAction != PLAYER_IA_NONE && !(player->stateFlags1 & PLAYER_STATE1_SHIELDING)) ||
        (form == ITEM_OOT_FORM_ZORA && OotForm_ZoraSwimming()))
    {
        Form_GuardReset(combat);
        return;
    }
    if ((form == ITEM_OOT_FORM_ZORA || form == ITEM_OOT_FORM_FIERCE_DEITY) &&
        combat->action != FORM_ACTION_IDLE && combat->action != FORM_ACTION_ZORA_BARRIER)
    {
        Form_GuardReset(combat);
        return;
    }
    if (!(player->stateFlags1 & PLAYER_STATE1_SHIELDING) || combat->guardBlocked)
    {
        if ((form == ITEM_OOT_FORM_FIERCE_DEITY || form == ITEM_OOT_FORM_ZORA) && !combat->guardBlocked &&
            player->upperActionFunc == OverlayAddr(0x80832bc0) && formGuardPose(combat, player, form))
        {
            sGuardForm = form;
            return;
        }
        if (previous == ITEM_OOT_FORM_DEKU || previous == ITEM_OOT_FORM_GORON)
            player->skelAnime.moveFlags &= ~4;
        if ((form == ITEM_OOT_FORM_ZORA || form == ITEM_OOT_FORM_FIERCE_DEITY) && !combat->guardBlocked &&
            previous == form && (player->upperActionFunc == OverlayAddr(0x80832ce0) ||
                (form == ITEM_OOT_FORM_ZORA && (player->skelAnime.animation == (void*)0x04002ea8 ||
                                                player->skelAnime.animation == (void*)0x04002eb0))) &&
            formGuardPose(combat, player, form))
            return;
        if (form == ITEM_OOT_FORM_DEKU && !combat->guardBlocked)
        {
            SkelAnime* skel = &player->skelAnime;
            if (previous == form && skel->animation == (void*)0x04002400 && skel->endFrame == 0.f)
            {
                ((void (*)(PlayState*, SkelAnime*, LinkAnimationHeader*))0x8008c178)(
                    play, skel, (LinkAnimationHeader*)&gPlayerAnim_pn_gurd);
                skel->startFrame = skel->curFrame = gPlayerAnim_pn_gurd.frameCount - 1.f;
                skel->endFrame = 0.f;
            }
            if (skel->animation == (void*)&gPlayerAnim_pn_gurd)
            {
                combat->meleePose = &gPlayerAnim_pn_gurd;
                combat->meleeFrame = skel->curFrame;
                combat->meleeRootMotion = 0;
                return;
            }
        }
        Form_GuardReset(combat);
        return;
    }
    sGuardForm = form;
    if (form != ITEM_OOT_FORM_DEKU && form != ITEM_OOT_FORM_GORON)
    {
        if (!formGuardPose(combat, player, form) && sGuardPose && combat->meleePose == sGuardPose)
            combat->meleePose = NULL;
        return;
    }

    player->skelAnime.moveFlags &= ~4;
    sShield.dim.radius = form == ITEM_OOT_FORM_GORON ? 30 : 20;
    sShield.dim.height = form == ITEM_OOT_FORM_GORON ? 35 : 30;
    Collider_UpdateCylinder(&player->actor, &sShield);
    CollisionCheck_SetAC(play, &play->colChkCtx, &sShield.base);
    player->cylinder.dim.yShift = 0;
    player->cylinder.dim.height = sShield.dim.height;
    Collider_UpdateCylinder(&player->actor, &player->cylinder);

    if (form == ITEM_OOT_FORM_DEKU)
    {
        if (player->skelAnime.animation != (void*)&gPlayerAnim_pn_gurd)
        {
            ((void (*)(PlayState*, SkelAnime*, LinkAnimationHeader*))0x8008c178)(
                play, &player->skelAnime, (LinkAnimationHeader*)&gPlayerAnim_pn_gurd);
            player->skelAnime.playSpeed = 2.f / 3.f;
        }
        combat->meleePose = &gPlayerAnim_pn_gurd;
        combat->meleeFrame = player->skelAnime.curFrame;
        combat->meleeRootMotion = 0;
    }
    else
    {
        void* object = comboGetObject(0x14c | MASK_FOREIGN_OBJECT);
        if (object)
        {
            u32 previousSegment = gSegments[6];
            gSegments[6] = (u32)object & 0x1fffffff;
            if (object != sGoronObject)
            {
                SkelAnime_InitFlex(play, &sGoron, (FlexSkeletonHeader*)0x060177b8,
                    (AnimationHeader*)0x060178d0, sGoronJoints, sGoronMorph, 5);
                sGoronObject = object;
            }
            else if (previous == form)
            {
                SkelAnime_Update(&sGoron);
            }
            gSegments[6] = previousSegment;
        }
    }
}

static void Form_GuardLimb(FormCombatActor* combat, PlayState* play, Player* player, int limb)
{
    static Vec3f corners[4] = {
        { -4500.f, -3000.f, -600.f }, { 1500.f, -3000.f, -600.f },
        { -4500.f, 3000.f, -600.f }, { 1500.f, 3000.f, -600.f },
    };
    u8 form = FORM_MASK;
    Vec3f vertices[4];
    if (form == ITEM_OOT_FORM_DEKU && limb == PLAYER_LIMB_HEAD &&
        combat->meleePose == &gPlayerAnim_pn_gurd)
    {
        f32 frame = CLAMP(player->skelAnime.curFrame, 0.f, 3.f);
        f32 x = frame <= 2.f ? frame * 0.4f : 0.8f + (frame - 2.f) * 0.2f;
        f32 y = frame <= 2.f ? frame * 0.55f : 1.1f - (frame - 2.f) * 0.1f;
        OPEN_DISPS(play->state.gfxCtx);
        Matrix_Push();
        Matrix_Scale(x, y, x, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, 0x0600a348);
        Matrix_Pop();
        CLOSE_DISPS();
        return;
    }
    if (limb != PLAYER_LIMB_R_HAND || combat->guardBlocked ||
        !(player->stateFlags1 & PLAYER_STATE1_SHIELDING) ||
        (form != ITEM_OOT_FORM_ZORA && form != ITEM_OOT_FORM_FIERCE_DEITY))
        return;
    Matrix_Get(&player->shieldMf);
    for (int i = 0; i < 4; ++i)
        Matrix_MultVec3f(&corners[i], &vertices[i]);
    Collider_SetQuadVertices(&player->shieldQuad, &vertices[0], &vertices[1], &vertices[2], &vertices[3]);
    player->shieldQuad.base.colMaterial = COL_MATERIAL_METAL;
    CollisionCheck_SetAC(play, &play->colChkCtx, &player->shieldQuad.base);
    CollisionCheck_SetAT(play, &play->colChkCtx, &player->shieldQuad.base);
}

static int Form_GuardDraw(FormCombatActor* combat, PlayState* play, Player* player)
{
    if (sGuardForm != ITEM_OOT_FORM_GORON || !sGoronObject || combat->guardBlocked ||
        OotForm_CutsceneFrame() || (player->stateFlags2 & PLAYER_STATE2_USING_OCARINA) ||
        !(player->stateFlags1 & PLAYER_STATE1_SHIELDING))
        return 0;
    player->actor.focus.pos = player->actor.world.pos;
    player->actor.focus.pos.y += 24.f;
    for (int i = 0; i < PLAYER_BODYPART_MAX; ++i)
        player->bodyPartsPos[i] = player->actor.world.pos;
    player->bodyPartsPos[PLAYER_BODYPART_HEAD].y += 24.f;
    player->bodyPartsPos[PLAYER_BODYPART_WAIST].y += 60.f;
    player->actor.shape.feetPos[0] = player->actor.shape.feetPos[1] = player->actor.world.pos;
    SkelAnime_DrawFlexOpa(play, sGoron.skeleton, sGoron.jointTable, sGoron.dListCount, NULL, NULL, NULL);
    return 1;
}

static void Form_GuardDestroy(FormCombatActor* combat, PlayState* play)
{
    Form_GuardReset(combat);
    if (sInitialized)
        Collider_DestroyCylinder(play, &sShield);
    sInitialized = 0;
    sGoronObject = NULL;
}

ASSERT_OFFSET(Camera, mode, 0x144);

enum
{
    FORM_CAM_NORMAL = 0,
    FORM_CAM_PARALLEL = 1,
    FORM_CAM_FRIENDLY = 2,
    FORM_CAM_TALK = 3,
    FORM_CAM_BATTLE = 4,
    FORM_CAM_FIRST_PERSON = 6,
    FORM_CAM_Z_AIM = 8,
    FORM_CAM_FIN_AIM = 10,
    FORM_CAM_DEKU_AIM = 11,
    FORM_CAM_FIN_FOLLOW = 20,
};

static int bubbleFreeAim(PlayState* play)
{
    Camera* camera = play->cameraPtrs[CAM_ID_MAIN];
    return play->activeCamId == CAM_ID_MAIN && camera && camera->focalActor == &GET_PLAYER(play)->actor &&
        (camera->mode == FORM_CAM_NORMAL || camera->mode == FORM_CAM_DEKU_AIM) &&
        camera->setting != CAM_SET_CS_C && camera->setting != CAM_SET_CS_ATTENTION &&
        play->roomCtx.curRoom.roomShape && Play_CamIsNotFixed(play) &&
        Camera_CheckValidMode(camera, FORM_CAM_FIRST_PERSON) &&
        Camera_CheckValidMode(camera, FORM_CAM_DEKU_AIM);
}

static int Form_DekuAimMode(PlayState* play, Player* player, Input* input, int previous)
{
    int z = input->cur.button & Z_TRIG;
    if (player->focusActor && player->focusActor->update &&
        (z || (player->stateFlags2 & PLAYER_STATE2_LOCK_ON_WITH_SWITCH) ||
         player->focusActor == player->autoLockOnActor))
        return FORM_BUBBLE_AIM_ACTOR;

    if (previous == FORM_BUBBLE_AIM_ACTOR)
        return FORM_BUBBLE_AIM_NONE;
    if (z && (!(player->stateFlags1 & PLAYER_STATE1_LOCK_ON_FORCED_TO_RELEASE) ||
              (input->press.button & Z_TRIG)))
        return FORM_BUBBLE_AIM_PARALLEL;
    if (previous == FORM_BUBBLE_AIM_PARALLEL)
        return FORM_BUBBLE_AIM_NONE;
    return bubbleFreeAim(play) ? FORM_BUBBLE_AIM_FREE : FORM_BUBBLE_AIM_NONE;
}

static void applyAim(FormCombatActor* combat, Player* player)
{
    player->actor.focus.rot.x = combat->aimPitch;
    player->actor.focus.rot.y = combat->aimYaw;
    player->upperLimbRot.x = combat->aimPitch;
    player->upperLimbRot.y = combat->action == FORM_ACTION_BUBBLE ? 0 :
        (s16)(combat->aimYaw - player->actor.shape.rot.y);
    player->upperLimbRot.z = 0;
    player->headLimbRot.x = player->headLimbRot.y = player->headLimbRot.z = 0;
    player->upperLimbYawSecondary = 0;
}

static void Form_UpdateAim(FormCombatActor* combat, Player* player, Input* input)
{
    int throwing = combat->action == FORM_ACTION_FIN_THROW;
    int aiming = throwing || (combat->action == FORM_ACTION_FIN_AIM &&
        combat->meleePose == &gPlayerAnim_pz_cutterwaitanim) ||
        combat->action == FORM_ACTION_BUBBLE;
    if (combat->action == FORM_ACTION_BUBBLE &&
        (input->press.button & (A_BUTTON | R_TRIG | U_CBUTTONS | D_CBUTTONS | L_CBUTTONS | R_CBUTTONS)))
        aiming = 0;
    int bubble = combat->action == FORM_ACTION_BUBBLE;
    int enteringFree = 0;
    if (bubble)
    {
        int previous = combat->bubbleAimMode;
        combat->bubbleAimMode = Form_DekuAimMode(gPlay, player, input, previous);
        enteringFree = combat->bubbleAimMode == FORM_BUBBLE_AIM_FREE &&
            (previous != FORM_BUBBLE_AIM_FREE || !combat->aiming);
        if (combat->bubbleAimMode == FORM_BUBBLE_AIM_NONE)
            aiming = 0;
    }
    if (!aiming)
    {
        combat->aiming = 0;
        combat->bubbleAimDelay = 0;
        return;
    }
    if (enteringFree)
    {
        combat->aimYaw = player->actor.focus.rot.y;
        combat->aimPitch = 0;
        combat->bubbleAimDelay = 13;
    }
    else if (!combat->aiming)
    {
        combat->aimYaw = player->actor.shape.rot.y;
        combat->aimPitch = player->actor.focus.rot.x;
    }
    if (!bubble || combat->bubbleAimMode != FORM_BUBBLE_AIM_FREE)
        combat->bubbleAimDelay = 0;
    else if (!enteringFree && combat->bubbleAimDelay)
        --combat->bubbleAimDelay;
    combat->aiming = 1;
    if (!throwing)
    {
        if (bubble && combat->bubbleAimMode == FORM_BUBBLE_AIM_ACTOR)
        {
            Vec3f head = player->actor.world.pos;
            head.y = player->bodyPartsPos[PLAYER_BODYPART_HEAD].y + 3.f;
            Vec3f* target = &player->focusActor->focus.pos;
            Math_SmoothStepToS(&combat->aimYaw, Math_Vec3f_Yaw(&head, target), 4, 0x2710, 0);
            Math_SmoothStepToS(&combat->aimPitch, Math_Vec3f_Pitch(&head, target), 4, 0x2710, 0);
        }
        else if (!bubble && player->focusActor)
        {
            combat->aimYaw = Math_Vec3f_Yaw(&player->actor.focus.pos, &player->focusActor->focus.pos);
            combat->aimPitch = Math_Vec3f_Pitch(&player->actor.focus.pos, &player->focusActor->focus.pos);
        }
        else if (bubble ? combat->bubbleAimMode == FORM_BUBBLE_AIM_PARALLEL : (input->cur.button & Z_TRIG))
        {
            combat->aimYaw = player->actor.shape.rot.y;
            Math_SmoothStepToS(&combat->aimPitch, input->rel.stick_y * 240, 14, 0xfa0, 30);
            input->rel.stick_y = input->cur.stick_y = 0;
        }
        else if (!bubble || !combat->bubbleAimDelay)
        {
            s16 x = input->rel.stick_x, y = input->rel.stick_y;
            s16 yaw = (s16)(combat->aimYaw - player->actor.shape.rot.y);
            yaw -= (x < 0 ? -1 : 1) * (s32)((1.f - Math_CosS(x * 200)) * 1500.f);
            combat->aimYaw = player->actor.shape.rot.y + CLAMP(yaw, -0x4aaa, 0x4aaa);
            s32 pitch = combat->aimPitch + (y < 0 ? -1 : 1) * (s32)((1.f - Math_CosS(y * 200)) * 1500.f);
            combat->aimPitch = CLAMP(pitch, -0x36b0, 0x36b0);
        }
    }
    if (bubble ? combat->bubbleAimMode == FORM_BUBBLE_AIM_FREE : (!player->focusActor && !(input->cur.button & Z_TRIG)))
    {
        player->yaw = player->actor.shape.rot.y = combat->aimYaw;
        player->actor.speed = player->speedXZ = 0.f;
        input->rel.stick_x = input->rel.stick_y = 0;
        input->cur.stick_x = input->cur.stick_y = 0;
    }
    applyAim(combat, player);
}

static void prepareDekuCamera(Camera* camera)
{
    if (FORM_MASK != ITEM_OOT_FORM_DEKU || camera->mode != FORM_CAM_DEKU_AIM ||
        !camera->focalActor || (camera->animState != 0 && camera->animState != 10 && camera->animState != 20))
        return;
    struct
    {
        f32 r;
        s16 yaw, pitch, timer;
    } *rw = (void*)((u8*)camera->unk_000 + 0x24);
    s16 yaw = camera->focalActor->focus.rot.y - 0x7fff;
    s16 pitch = camera->focalActor->focus.rot.x;
    rw->r = 50.f + (Math_Vec3f_DistXYZ(&camera->at, &camera->eye) - 50.f) * (2.f / 3.f);
    rw->yaw = yaw + (s16)((s16)(Math_Vec3f_Yaw(&camera->at, &camera->eye) - yaw) * (2.f / 3.f));
    rw->pitch = pitch + (s16)((s16)(-Math_Vec3f_Pitch(&camera->at, &camera->eye) - pitch) * (2.f / 3.f));
    rw->timer = 6;
    camera->animState++;
    camera->dist = 50.f;
    camera->rUpdateRateInv = 1.f;
}

static Actor* flyingFin(PlayState* play)
{
    Actor* fallback = NULL;
    for (Actor* actor = play->actorCtx.actors[ACTORCAT_ITEMACTION].first; actor; actor = actor->next)
    {
        if (actor->id == ACTOR_OOT_ZORA_FIN && actor->update)
        {
            if (!actor->params)
                return actor;
            fallback = actor;
        }
    }
    return fallback;
}

static s16 Form_AimCameraMode(FormCombatActor* combat, Camera* camera, s16 mode)
{
    PlayState* play = camera->play;
    Player* player = GET_PLAYER(play);
    if (camera->focalActor != &player->actor || mode > FORM_CAM_BATTLE || mode == FORM_CAM_TALK ||
        camera->setting == CAM_SET_CS_C || camera->setting == CAM_SET_CS_ATTENTION)
        return mode;

    if (combat->action == FORM_ACTION_BUBBLE && combat->bubbleAimMode == FORM_BUBBLE_AIM_ACTOR && !player->focusActor)
        return mode;
    if (combat->aiming)
        applyAim(combat, player);

    if (FORM_MASK == ITEM_OOT_FORM_ZORA && mode != FORM_CAM_BATTLE)
    {
        Actor* fin = flyingFin(play);
        if (fin)
        {
            camera->target = player->focusActor ? player->focusActor : fin;
            camera->viewFlags = (camera->viewFlags & ~(1 | 8 | 16)) | 8;
            return FORM_CAM_FIN_FOLLOW;
        }
    }

    if (combat->aiming)
    {
        if (combat->action == FORM_ACTION_BUBBLE &&
            (!play->roomCtx.curRoom.roomShape || !Play_CamIsNotFixed(play)))
            return mode;
        if (mode == FORM_CAM_NORMAL)
        {
            if (FORM_MASK == ITEM_OOT_FORM_ZORA)
            {
                gOotFormAimCamera = camera;
                return FORM_CAM_FIN_AIM;
            }
            if (combat->bubbleAimMode != FORM_BUBBLE_AIM_FREE)
                return Camera_CheckValidMode(camera, FORM_CAM_Z_AIM) ? FORM_CAM_Z_AIM : mode;
            if (camera != play->cameraPtrs[CAM_ID_MAIN] || !bubbleFreeAim(play))
                return mode;
            gOotFormAimCamera = camera;
            gFormAimCameraPrepare = prepareDekuCamera;
            return FORM_CAM_DEKU_AIM;
        }
        if (mode == FORM_CAM_PARALLEL &&
            (combat->action != FORM_ACTION_BUBBLE || Camera_CheckValidMode(camera, FORM_CAM_Z_AIM)))
            return FORM_CAM_Z_AIM;
    }
    return mode;
}

static void Form_AimLimb(FormCombatActor* combat, Player* player, int limb, Gfx** dList, Vec3f* pos, Vec3s* rot)
{
    static int dekuFirstPerson;
    Actor* bubble = combat->actor.child;
    int charging = combat->action == FORM_ACTION_BUBBLE && bubble &&
        bubble->update && bubble->parent == &combat->actor;
    if (limb == PLAYER_LIMB_ROOT)
    {
        PlayState* play = gPlay;
        Camera* camera = GET_ACTIVE_CAM(play);
        dekuFirstPerson = 0;
        if (combat->action == FORM_ACTION_BUBBLE && combat->aiming &&
            combat->bubbleAimMode == FORM_BUBBLE_AIM_FREE && FORM_MASK == ITEM_OOT_FORM_DEKU &&
            play->activeCamId == CAM_ID_MAIN && camera && camera->mode == FORM_CAM_DEKU_AIM &&
            camera->focalActor == &player->actor)
        {
            dekuFirstPerson = player->actor.projectedPos.z < -4.f ||
                Math_Vec3f_DistXYZ(&camera->eye, &player->actor.focus.pos) <= 60.f;
        }
    }
    if (dekuFirstPerson && limb != PLAYER_LIMB_L_FOREARM && limb != PLAYER_LIMB_L_HAND &&
        limb != PLAYER_LIMB_R_SHOULDER && limb != PLAYER_LIMB_R_HAND)
        *dList = NULL;
    if (limb == PLAYER_LIMB_HEAD)
    {
        rot->x += player->headLimbRot.z;
        rot->y -= player->headLimbRot.y;
        rot->z += player->headLimbRot.x;
        int releasing = combat->action == FORM_ACTION_BUBBLE && combat->meleePose == &gPlayerAnim_pn_tamahaki;
        if (charging || releasing)
        {
            Matrix_TranslateRotateZYX(pos, rot);
            Matrix_Push();
            pos->x = pos->y = pos->z = 0.f;
            rot->x = rot->y = 0;
            if (charging)
            {
                rot->z = combat->bubbleCharge * 320.f;
                Matrix_Scale(1.f - combat->bubbleCharge * 0.03f,
                             1.f - combat->bubbleCharge * 0.01f,
                             1.f - combat->bubbleCharge * 0.04f, MTXMODE_APPLY);
            }
            else
            {
                static const f32 scaleX[] = { 2.f, 1.45f, .9f };
                static const f32 scaleZ[] = { 1.1f, 1.05f, 1.f };
                unsigned frame = combat->meleeFrame;
                rot->z = 0;
                if (frame < ARRAY_COUNT(scaleX))
                    Matrix_Scale(scaleX[frame], 1.f, scaleZ[frame], MTXMODE_APPLY);
            }
        }
    }
    else if (limb == PLAYER_LIMB_UPPER)
    {
        if (combat->aiming)
            applyAim(combat, player);
        if (player->upperLimbYawSecondary)
        {
            Matrix_RotateZS(0x44c, MTXMODE_APPLY);
            Matrix_RotateYS(player->upperLimbYawSecondary, MTXMODE_APPLY);
        }
        Matrix_RotateYS(player->upperLimbRot.y, MTXMODE_APPLY);
        Matrix_RotateXS(player->upperLimbRot.x - (charging ? (s16)(combat->bubbleCharge * 470.f) : 0), MTXMODE_APPLY);
        Matrix_RotateZS(player->upperLimbRot.z, MTXMODE_APPLY);
    }
}

#endif
