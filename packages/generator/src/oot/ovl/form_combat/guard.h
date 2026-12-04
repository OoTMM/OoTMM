#ifndef OOT_FORM_COMBAT_GUARD_H
#define OOT_FORM_COMBAT_GUARD_H

#include <combo/oot/form_combat.h>
#include <combo/oot/regs.h>
#include <combo/object.h>
#include <combo/common/animation.h>
#include <combo/oot/player_action.h>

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
    if (form == ITEM_OOT_FORM_ZORA) {
        switch ((u32)skel->animation) {
        case 0x04002ea0:
        case 0x04002eb8: pose = &gPlayerAnim_form_zora_guard; break;
        case 0x04002ed0:
        case 0x04002ed8: pose = &gPlayerAnim_form_zora_guard_wait; break;
        case 0x04002ea8:
        case 0x04002eb0: pose = &gPlayerAnim_form_zora_guard_end; break;
        case 0x04002ec0: pose = &gPlayerAnim_form_zora_guard_hit; break;
        }
    }
    if (!pose) {
        upper = 1;
        skel = &player->upperSkelAnime;
        if (form == ITEM_OOT_FORM_ZORA) {
            switch ((u32)skel->animation) {
            case 0x040025c0: pose = &gPlayerAnim_form_zora_guard_right; break;
            case 0x04002580: pose = &gPlayerAnim_form_zora_guard_left; break;
            case 0x04002510: pose = &gPlayerAnim_form_zora_guard_target_hit; break;
            }
        } else if (form == ITEM_OOT_FORM_FIERCE_DEITY && player->equippedItemAction == PLAYER_IA_NONE) {
            switch ((u32)skel->animation) {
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
    if (combat->meleePose == &gPlayerAnim_pn_gurd || (sGuardPose && combat->meleePose == sGuardPose)) {
        combat->meleePose = NULL;
        combat->meleeRootMotion = 0;
        combat->poseUpperBody = 0;
    }
    sGuardPose = NULL;
}

static void Form_GuardBefore(FormCombatActor* combat, PlayState* play, Player* player)
{
    if (!sInitialized) {
        Collider_InitCylinder(play, &sShield);
        Collider_SetCylinder(play, &sShield, &player->actor, &sShieldInit);
        sInitialized = 1;
        sGuardForm = ITEM_NONE;
    }
    if (sShield.base.acFlags & AC_BOUNCED) {
        player->shieldQuad.base.acFlags |= sShield.base.acFlags & (AC_HIT | AC_BOUNCED);
        player->shieldQuad.base.ac = sShield.base.ac;
        player->shieldQuad.elem.acElemFlags |= sShield.elem.acElemFlags & ACELEM_HIT;
        player->shieldQuad.elem.acHit = sShield.elem.acHit;
        player->shieldQuad.elem.acHitElem = sShield.elem.acHitElem;
        player->shieldQuad.elem.acDmgInfo.hitPos = sShield.elem.acDmgInfo.hitPos;
        if (!(player->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_13 | PLAYER_STATE1_14 | PLAYER_STATE1_21))) {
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
        (form == ITEM_OOT_FORM_ZORA && OotForm_ZoraSwimming())) {
        Form_GuardReset(combat);
        return;
    }
    if ((form == ITEM_OOT_FORM_ZORA || form == ITEM_OOT_FORM_FIERCE_DEITY) &&
        combat->action != FORM_ACTION_IDLE && combat->action != FORM_ACTION_ZORA_BARRIER) {
        Form_GuardReset(combat);
        return;
    }
    if (!(player->stateFlags1 & PLAYER_STATE1_SHIELDING) || combat->guardBlocked) {
        if ((form == ITEM_OOT_FORM_FIERCE_DEITY || form == ITEM_OOT_FORM_ZORA) && !combat->guardBlocked &&
            player->upperActionFunc == OverlayAddr(0x80832bc0) && formGuardPose(combat, player, form)) {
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
        if (form == ITEM_OOT_FORM_DEKU && !combat->guardBlocked) {
            SkelAnime* skel = &player->skelAnime;
            if (previous == form && skel->animation == (void*)0x04002400 && skel->endFrame == 0.f) {
                ((void (*)(PlayState*, SkelAnime*, LinkAnimationHeader*))0x8008c178)(
                    play, skel, (LinkAnimationHeader*)&gPlayerAnim_pn_gurd);
                skel->startFrame = skel->curFrame = gPlayerAnim_pn_gurd.frameCount - 1.f;
                skel->endFrame = 0.f;
            }
            if (skel->animation == (void*)&gPlayerAnim_pn_gurd) {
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
    if (form != ITEM_OOT_FORM_DEKU && form != ITEM_OOT_FORM_GORON) {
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

    if (form == ITEM_OOT_FORM_DEKU) {
        if (player->skelAnime.animation != (void*)&gPlayerAnim_pn_gurd) {
            ((void (*)(PlayState*, SkelAnime*, LinkAnimationHeader*))0x8008c178)(
                play, &player->skelAnime, (LinkAnimationHeader*)&gPlayerAnim_pn_gurd);
            player->skelAnime.playSpeed = 2.f / 3.f;
        }
        combat->meleePose = &gPlayerAnim_pn_gurd;
        combat->meleeFrame = player->skelAnime.curFrame;
        combat->meleeRootMotion = 0;
    } else {
        void* object = comboGetObject(0x14c | MASK_FOREIGN_OBJECT);
        if (object) {
            u32 previousSegment = gSegments[6];
            gSegments[6] = (u32)object & 0x1fffffff;
            if (object != sGoronObject) {
                SkelAnime_InitFlex(play, &sGoron, (FlexSkeletonHeader*)0x060177b8,
                    (AnimationHeader*)0x060178d0, sGoronJoints, sGoronMorph, 5);
                sGoronObject = object;
            } else if (previous == form) {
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
        combat->meleePose == &gPlayerAnim_pn_gurd) {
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

#endif
