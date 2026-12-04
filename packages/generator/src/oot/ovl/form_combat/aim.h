#ifndef OOT_FORM_COMBAT_AIM_H
#define OOT_FORM_COMBAT_AIM_H

#include <combo/oot/form_combat.h>
#include <combo/camera.h>

ASSERT_OFFSET(Camera, mode, 0x144);

enum {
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
    struct {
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
