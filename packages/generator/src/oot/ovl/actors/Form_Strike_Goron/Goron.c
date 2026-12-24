#define FORM_MASK ITEM_OOT_FORM_GORON

#include "form_combat/combat.h"

int Form_GoronTransition(PlayState* play);
int Form_GoronRollHitActive(PlayState* play);
void Form_AfterGoronRoll(FormCombatActor* combat, PlayState* play, Player* player);

#include "form_combat/combat_actions.h"
#include "form_combat/hud.h"
#include "form_combat/flower_placer.h"
#include "form_combat/ground_effects.h"
#include "form_combat/punch_poses.h"
#include "form_combat/melee.h"
#include "form_combat/camera_swing.h"
#define GORON_CAMERA_UNITS(x) ((s16)((x) * (40.8f / 37.4f) + ((x) >= 0 ? .5f : -.5f)))
static const s16 sGoronDashCamera[] = {
    GORON_CAMERA_UNITS(50),0, GORON_CAMERA_UNITS(160),1, GORON_CAMERA_UNITS(255),2,
    -2,3, 12,4, 10,5, 40,6, 92,7, 88,8, 1,9,
};
static const s16 sGoronJumpCamera[] = {
    GORON_CAMERA_UNITS(-10),0, GORON_CAMERA_UNITS(160),1, GORON_CAMERA_UNITS(400),2,
    0,3, 18,4, 12,5, 40,6, 80,7, 60,8, 0x81,9,
};

#include "form_combat/travel_camera.h"

extern void AnimTaskQueue_AddCopyUsingMap(PlayState*, s32, Vec3s*, Vec3s*, const u8*);

static void updateDrumPose(PlayState* play, FormInstrumentState* state, Vec3s* pose)
{
    static ALIGNED(16) Vec3s sDrumPose[2][23];
    static const ComboImportedPlayerAnimationHeader* const drumNotes[] = {
        &gPlayerAnim_pg_gakkiplayA, &gPlayerAnim_pg_gakkiplayL, &gPlayerAnim_pg_gakkiplayD,
        &gPlayerAnim_pg_gakkiplayU, &gPlayerAnim_pg_gakkiplayR,
    };
    static const u8 armMap[2][22] = {
        { [PLAYER_LIMB_L_SHOULDER] = 1, [PLAYER_LIMB_L_FOREARM] = 1, [PLAYER_LIMB_L_HAND] = 1 },
        { [PLAYER_LIMB_R_SHOULDER] = 1, [PLAYER_LIMB_R_FOREARM] = 1, [PLAYER_LIMB_R_HAND] = 1 },
    };

    for (unsigned arm = 0; arm < 2; ++arm)
    {
        int n = state->armNotes[arm];
        if (n < 0)
            continue;
        if (!state->noteTimers[n])
        {
            state->armNotes[arm] = -1;
            continue;
        }
        AnimTaskQueue_AddLoadPlayerFrame(play, (PlayerAnimationHeader*)drumNotes[n],
            9 - state->noteTimers[n], 22, sDrumPose[arm]);
        AnimTaskQueue_AddCopyUsingMap(play, 22, pose, sDrumPose[arm], armMap[arm]);
    }
}

#include "form_combat/instruments.h"

static s8 sGoronDistortionTimer = -1;

static void clearGoronDistortion(Camera* camera)
{
    if (sGoronDistortionTimer >= 0 && !camera->distortionFlags)
    {
        View* view = &camera->play->view;
        view->distortionOrientation = (Vec3f){ 0.f, 0.f, 0.f };
        view->distortionScale = (Vec3f){ 1.f, 1.f, 1.f };
        view->distortionSpeed = 1.f;
    }
    sGoronDistortionTimer = -1;
}

static void goronFinisherDistortion(Camera* camera)
{
    PlayState* play = camera->play;
    FormStrike* this = (FormStrike*)OotForm_CombatActor(play);
    int swinging = this && this->base.action == FORM_ACTION_FINISHER && !this->recovering &&
        FORM_MASK == ITEM_OOT_FORM_GORON;
    if (swinging && this->punchHitFrame >= 5 && this->punchHitFrame <= kPunches[0][2].lastHit &&
        play->mainCamera.focalActor == &GET_PLAYER(play)->actor && sGoronDistortionTimer <= 0)
        sGoronDistortionTimer = 15;
    if (sGoronDistortionTimer <= 0)
    {
        clearGoronDistortion(camera);
        if (!swinging)
            gFormAttackDistortion = NULL;
        return;
    }
    int remaining = sGoronDistortionTimer--;
    f32 amplitude = remaining < 5 ? (15 - remaining) / 15.f : 0.f;
    s16 phase = 0x3e8 + (16 - remaining) * 27306;
    f32 sine = Math_SinS(phase), cosine = Math_CosS(phase);
    View* view = &camera->play->view;
    view->distortionOrientation = (Vec3f){ 0.f, 0.f, sine * (DEG_TO_RAD(0.2f) * amplitude) };
    view->distortionScale = (Vec3f){
        1.f + sine * (0.025f * amplitude), 1.f + cosine * (0.02f * amplitude),
        1.f + Math_CosS(0x2710) * (0.01f * amplitude)
    };
    view->distortionSpeed = 1.5f;
}

static void goronPunchImpact(PlayState* play, Player* p, Vec3f* pos, Vec3s rotation, int totem)
{
    if (!play->actorCtx.freezeFlashTimer)
        play->actorCtx.freezeFlashTimer = 1;
    Rumble_Request(0.f, 255, 20, 150);
    ((void (*)(PlayState*, s32, s32, s32))OverlayAddr(0x80840a6c))(play, 27767, 7, 20);
    if (!totem)
        Actor_PlaySfx(&p->actor, NA_SE_IT_HAMMER_HIT);
    Actor_Spawn(&play->actorCtx, play, ACTOR_OOT_GORON_IMPACT,
        pos->x, pos->y, pos->z, rotation.x, rotation.y, rotation.z, 500);
}

static int goronPunchRecoil(FormStrike* this, PlayState* play, Player* p)
{
    if (this->base.action < FORM_ACTION_PUNCH_LEFT || this->base.action > FORM_ACTION_FINISHER ||
        !this->base.meleePose || this->recovering || !this->sweep[0].active || this->base.punchImpacted)
        return 0;
    const PunchAnimation* sequence = &kPunches[0][this->combo];
    if (this->punchHitFrame < sequence->firstHit || this->punchHitFrame > sequence->lastHit)
        return 0;
    if (this->base.punchTargetId)
    {
        Vec3f pos;
        Math_Vec3s_ToVec3f(&pos, &this->base.punchContact);
        goronPunchImpact(play, p, &pos, (Vec3s){ -0x4000, this->punchYaw, 0 },
            this->base.punchTargetId == ACTOR_BG_HIDAN_DALM);
        this->base.punchImpacted = 1;
        return 0;
    }
    int bounced = 0;
    for (int i = 0; i < 2; ++i)
    {
        Collider* blade = &this->blade[i].base;
        if (blade->atFlags & AT_BOUNCED)
            bounced = 1;
    }
    if (!bounced)
    {
        Vec3f from, diff, pos;
        Vec3f* tip = &this->sweep[0].tip;
        CollisionPoly* poly;
        s32 bgId;
        f32 length = Math_Vec3f_DistXYZAndStoreDiff(tip, &this->punchBase, &diff);
        if (!length || p->speedXZ < 0.f)
            return 0;
        length = (length + 10.f) / length;
        from.x = tip->x + diff.x * length;
        from.y = tip->y + diff.y * length;
        from.z = tip->z + diff.z * length;
        if (!BgCheck_EntityLineTest1(&play->colCtx, &from, tip, &pos, &poly, 1, 0, 0, 1, &bgId))
            return 0;
        int floorType = SurfaceType_GetFloorType(&play->colCtx, poly, bgId);
        if (floorType == 6 || floorType == 8)
            return 0;
        DynaPolyActor* wallActor = bgId != BG_ACTOR_MAX ? DynaPoly_GetActor(&play->colCtx, bgId) : NULL;
        int wallHit = 0;
        for (int i = 0; wallActor && i < 2; ++i)
        {
            if ((this->blade[i].base.atFlags & AT_HIT) && this->blade[i].base.at == &wallActor->actor)
                wallHit = 1;
        }
        if (!wallHit && wallActor && OotForm_IsPunchBreakable(&wallActor->actor) &&
            this->punchHitFrame < sequence->lastHit)
            return 0;
        MtxF wall;
        Vec3s rotation;
        func_80038A28(poly, pos.x, pos.y, pos.z, &wall);
        Matrix_MtxFToYXZRotS(&wall, &rotation, 1);
        goronPunchImpact(play, p, &pos, rotation, 0);
        if (wallHit)
            return 0;
    }
    this->base.action = FORM_ACTION_PUNCH_RECOIL;
    this->timer = bounced ? 1 : 2;
    this->base.meleeRootMotion = 0;
    this->queuedPunch = 0;
    this->recovering = 1;
    for (int i = 0; i < 3; ++i)
        this->sweep[i].active = 0;
    for (int i = 0; i < 2; ++i)
        this->blade[i].base.atFlags &= ~(AT_HIT | AT_BOUNCED);
    if (!play->actorCtx.unk_02)
        play->actorCtx.unk_02 = 1;
    Rumble_Request(0.f, 180, 20, 100);
    return 1;
}

int Form_RunGoronPunch(FormCombatActor* combat, PlayState* play, Player* p)
{
    FormStrike* this = (FormStrike*)combat;
    int swinging = !this->recovering && combat->action >= FORM_ACTION_PUNCH_LEFT &&
        combat->action <= FORM_ACTION_FINISHER;
    if (!swinging && combat->action != FORM_ACTION_PUNCH_RECOIL)
        return 0;
    if (p->csAction || Play_InCsMode(play) || !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
        (p->stateFlags1 & (PLAYER_STATE1_26 | PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING |
                          PLAYER_ACTOR_STATE_HOLD_ITEM | PLAYER_ACTOR_STATE_GET_ITEM)))
    {
        finish(this, play, p);
        return 0;
    }
    if (swinging)
    {
        p->speedXZ = p->actor.speed = 0.f;
        p->actor.shape.rot.y = p->actor.world.rot.y = p->yaw = this->punchYaw;
        if (combat->meleeFrame < combat->meleePose->frameCount - 7)
            p->stateFlags2 |= PLAYER_STATE2_5;
        return 1;
    }
    if (this->timer)
    {
        p->speedXZ = this->timer == 1 ? -18.f : -13.f;
        if (this->timer == 2)
            combat->meleeFrame = this->poseTime++;
        this->timer = 0;
    }
    else
    {
        combat->meleeFrame = this->poseTime++;
        Math_StepToF(&p->speedXZ, 0.f, R_DECELERATE_RATE / 100.f);
        if (combat->meleeFrame >= 6)
        {
            PlayerAnimationHeader* swing = (PlayerAnimationHeader*)combat->meleePose;
            int frame = combat->meleeFrame;
            finish(this, play, p);
            Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 1);
            LinkAnimationHeader* idle = Player_GetIdleAnimOoT(p);
            p->skelAnime.animation = (void*)swing;
            LinkAnimation_Change(play, &p->skelAnime, idle, 1.f, 0.f, Animation_GetLastFrame(idle), ANIMMODE_ONCE, -6.f);
            AnimTaskQueue_AddLoadPlayerFrame(play, swing, frame, p->skelAnime.limbCount, p->skelAnime.morphTable);
        }
    }
    p->actor.speed = p->speedXZ;
    p->yaw = p->actor.world.rot.y = p->actor.shape.rot.y;
    return 1;
}

#include "form_combat/punch.h"

static void setShellBody(Player* player, int curled)
{
    player->cylinder.dim.radius = curled ? 25 : 12;
    player->cylinder.base.colMaterial = curled ? COL_MATERIAL_NONE : COL_MATERIAL_HIT5;
}

static int skipBodyCollision(FormCombatActor* combat, PlayState* play, Player* p, int overlap)
{
    int curled = OotForm_GoronRolling() && !combatInterrupted((FormStrike*)combat, play, p) &&
        !(p->stateFlags1 & PLAYER_ACTOR_STATE_WATER);
    setShellBody(p, curled);
    if (curled && combat->action == FORM_ACTION_GORON_POUND)
    {
        return !overlap || combat->roll->poundPhase == GORON_POUND_IMPACT;
    }
    return !overlap && combat->action == FORM_ACTION_WATER_FAIL;
}

static int canAttackWithShell(Player* player)
{
    return player->invincibilityTimer <= 0 && !(player->stateFlags2 & PLAYER_STATE2_14);
}

static ColliderCylinderInit sPoundHitbox = {
    { COL_MATERIAL_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_TYPE_PLAYER, COLSHAPE_CYLINDER },
    { ELEM_MATERIAL_UNK2, { DMG_HAMMER, 0, 4 }, { 0, 0, 0 }, ATELEM_ON | ATELEM_NEAREST, ACELEM_NONE, OCELEM_NONE },
    { 60, 34, 0, { 0, 0, 0 } },
};

static int goronRoll(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    Actor* a = &p->actor;
    if (!OotForm_GoronRolling())
    {
        if (this->base.action == FORM_ACTION_GORON_POUND)
            finish(this, play, p);
        return 0;
    }
    if (this->base.action != FORM_ACTION_GORON_POUND)
    {
        if (!(input->press.button & B_BUTTON) || !(a->bgCheckFlags & BGCHECKFLAG_GROUND) || OotForm_GoronSpikes())
        {
            finish(this, play, p);
            return 1;
        }
        this->base.action = FORM_ACTION_GORON_POUND;
        this->base.roll->poundPhase = GORON_POUND_START;
        Actor_PlaySfx(a, NA_SE_PL_JUMP + (p->floorSfxOffset & 15));
        comboEnemySfxActor(a, 0x68c0);
        comboEnemySfxActor(a, 0x08e1);
    }
    return 1;
}

static void drawGoronRoll(FormCombatActor* combat, PlayState* play, Player* p, const FormGoronRollState* roll)
{
    Actor* actor = &p->actor;
    f32 vertical = 1.f + roll->squash;
    f32 horizontal = 1.f - 0.5f * roll->squash;
    actor->focus.pos = actor->world.pos;
    actor->focus.pos.y += 24.f;
    for (unsigned i = 0; i < PLAYER_BODYPART_MAX; ++i)
        p->bodyPartsPos[i] = actor->world.pos;
    p->bodyPartsPos[PLAYER_BODYPART_HEAD].y += 24.f;
    p->bodyPartsPos[PLAYER_BODYPART_WAIST].y += 60.f;
    actor->shape.feetPos[0] = actor->shape.feetPos[1] = actor->world.pos;

    OPEN_DISPS(play->state.gfxCtx);
    Matrix_Push();
    Matrix_Translate(actor->world.pos.x, actor->world.pos.y + 1200.f * actor->scale.y * vertical,
                     actor->world.pos.z, MTXMODE_NEW);
    if (roll->driftAngle)
    {
        Matrix_RotateYS(roll->driftYaw, MTXMODE_APPLY);
        Matrix_RotateXS(roll->driftAngle, MTXMODE_APPLY);
        Matrix_RotateYS(-roll->driftYaw, MTXMODE_APPLY);
    }
    Matrix_RotateYS(actor->shape.rot.y, MTXMODE_APPLY);
    Matrix_RotateZS(actor->shape.rot.z, MTXMODE_APPLY);
    Matrix_Scale(actor->scale.x * horizontal * 1.15f, actor->scale.y * vertical * 1.15f,
                 actor->scale.z * MAX(horizontal, vertical) * 1.15f, MTXMODE_APPLY);
    Matrix_RotateXS(roll->angle, MTXMODE_APPLY);
    Scene_SetRenderModeXlu(play, 0, 1);
    u8 red = 255.f - 175.f * roll->poundTint;
    u8 blue = 255.f - 55.f * roll->poundTint;
    gDPSetEnvColor(POLY_OPA_DISP++, red, red, blue, 255);
    MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
    gSPDisplayList(POLY_OPA_DISP++, 0x0600bdd8);
    if (roll->spikes)
    {
        f32 scale = MIN(1.f, roll->spikes * 0.5f);
        Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, 0x0600c540);
    }
    if (roll->poundEcho)
    {
        FormStrike* strike = (FormStrike*)combat;
        strike->poundEchoIndex = (strike->poundEchoIndex + 3) & 3;
        Matrix_Get(&strike->poundEcho[strike->poundEchoIndex].matrix);
        strike->poundEcho[strike->poundEchoIndex].frame = play->gameplayFrames;
        strike->poundEcho[strike->poundEchoIndex].active = 1;
        combat->roll->poundEcho = 0;
    }
    if (roll->spikeCharge && roll->spikes < 3)
    {
        f32 scale = roll->spikes ? 0.65f : MIN(1.f, roll->spikeCharge * 0.02f);
        u8 alpha = roll->spikes ? 255 - roll->spikes * 85 : 200.f * scale;
        Gfx_SetupDL25_Xlu(play->state.gfxCtx);
        Matrix_Scale(1.f, scale, scale, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
        AnimatedMat_DrawXlu(play, SEGMENTED_TO_VIRTUAL(0x06013138));
        gDPSetEnvColor(POLY_XLU_DISP++, 155, 0, 0, alpha);
        gSPDisplayList(POLY_XLU_DISP++, 0x060127b0);
        AnimatedMat_DrawXlu(play, SEGMENTED_TO_VIRTUAL(0x06014684));
        gSPDisplayList(POLY_XLU_DISP++, 0x060134d0);
    }
    Matrix_Pop();
    CLOSE_DISPS();
}

static void goronRollSurface(FormStrike* this, PlayState* play, Player* p)
{
    if (!this->base.roll || !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) || p->actor.depthInWater > 0.f ||
        this->base.action == FORM_ACTION_GORON_POUND)
        return;
    f32 travel = p->actor.velocity.z * Math_CosS(p->yaw) + p->actor.velocity.x * Math_SinS(p->yaw);
    int slip = ABS((s32)(travel * 800.f) - this->base.roll->velocity);
    if (slip <= 0x7d0)
        return;
    if (slip > 0x1770)
        comboEnemySfxFlagged(&p->actor, 0x9ad - SFX_FLAG);
    static Color_RGBA8 white = { 255, 255, 255, 255 };
    Vec3f accel = { 0.f, 0.04f, 0.f };
    unsigned count = MIN(4, 1 + (slip >> 12));
    for (unsigned i = 0; i < count; ++i)
    {
        Vec3f pos = p->actor.world.pos;
        Vec3f velocity = { Rand_CenteredFloat(3.f), 0.f, Rand_CenteredFloat(3.f) };
        pos.x += Rand_CenteredFloat(40.f);
        pos.y += Rand_CenteredFloat(10.f);
        pos.z += Rand_CenteredFloat(40.f);
        EffectSsDust_Spawn(play, 0, &pos, &velocity, &accel, &white, &white,
                          (slip >> 7) + 160, 20, 42, 0);
    }
    comboEnemySfxFlagged(&p->actor, ((p->floorSfxOffset & 15) == 14 ? 0x9ae : 0x8c1) - SFX_FLAG);
}

static void drawPoundEchoes(FormStrike* this, PlayState* play)
{
    int started = 0;
    OPEN_DISPS(play->state.gfxCtx);
    for (unsigned i = 0; i < ARRAY_COUNT(this->poundEcho); ++i)
    {
        if (!this->poundEcho[i].active)
            continue;
        u32 age = play->gameplayFrames - this->poundEcho[i].frame;
        if (age >= 5)
            this->poundEcho[i].active = 0;
        else if (age)
        {
            if (!started)
            {
                void* object = comboGetObject(0x14c | MASK_FOREIGN_OBJECT);
                if (!object)
                    break;
                Matrix_Push();
                Gfx_SetupDL25_Xlu(play->state.gfxCtx);
                gSPSegment(POLY_XLU_DISP++, 6, object);
                Scene_SetRenderModeXlu(play, 1, 2);
                started = 1;
            }
            Matrix_Put(&this->poundEcho[i].matrix);
            gDPPipeSync(POLY_XLU_DISP++);
            gDPSetEnvColor(POLY_XLU_DISP++, 180, 200, 255, 255 - age * 51);
            MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_XLU_DISP++, 0x0600bdd8);
        }
    }
    if (started)
    {
        gSPSegment(POLY_XLU_DISP++, 6, gSegments[6]);
        Matrix_Pop();
    }
    CLOSE_DISPS();
}

#include "form_combat/water.h"
#include "form_combat/punch_draw.h"
#include "form_combat/player_actions.h"

static void updateFormInput(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    if (Form_GoronTransition(play))
    {
        const ComboImportedPlayerAnimationHeader* pose = this->base.meleePose;
        u8 frame = this->base.meleeFrame;
        finish(this, play, p);
        this->base.meleePose = pose;
        this->base.meleeFrame = frame;
    }
    else if (!goronRoll(this, play, p, input))
    {
        if (p->interactRangeActor && p->gi > GI_NONE && p->gi != GI_OOT_UNK_7E)
            finish(this, play, p);
        else
            punch(this, play, p, input);
    }
}

static void afterFormMovement(FormStrike* this, PlayState* play, Player* p)
{
    FormCombatActor* combat = &this->base;
    Form_AfterGoronRoll(combat, play, p);
    if (!Form_GoronRollHitActive(play) || !canAttackWithShell(p))
        return;
    if (combat->action == FORM_ACTION_GORON_POUND)
    {
        p->meleeWeaponAnimation = PLAYER_MWA_HAMMER_FORWARD;
        combat->mmAttack = FORM_MM_ATTACK_GORON_POUND;
        Collider_UpdateCylinder(&p->actor, &this->pound);
        CollisionCheck_SetAT(play, &play->colChkCtx, &this->pound.base);
    }
    else if (combat->action == FORM_ACTION_IDLE)
    {
        u8 attack = OotForm_GoronSpikes() ? FORM_MM_ATTACK_GORON_SPIKES : FORM_MM_ATTACK_NORMAL_ROLL;
        hit(this, play, p, DMG_SLASH_KOKIRI, attack, 25, p->cylinder.dim.height, 0.f, 1);
        this->attack.dim.yShift = p->cylinder.dim.yShift;
    }
}

static s16 formMovementCameraMode(FormCombatActor* combat, Camera* camera, s16 mode)
{
    Player* p = GET_PLAYER(camera->play);
    FormTravelCamera travel = { .mode = mode };
    if (followCamera(camera, p) && fieldCamera(camera) && OotForm_GoronSpikes() &&
        (movementCameraMode(mode) || mode == 2 || mode == 4))
        travel.data = p->actor.bgCheckFlags & BGCHECKFLAG_GROUND ? sGoronDashCamera : sGoronJumpCamera;
    return applyTravelCamera(combat, camera, travel);
}

static u8 sGoronTorsoScaled;

static void combatLimb(FormCombatActor* combat, Player* p, int limb, Gfx** dl, Vec3f* pos, Vec3s* rot)
{
    Form_AimLimb(combat, p, limb, dl, pos, rot);
    if (combat->action >= FORM_ACTION_PUNCH_LEFT && combat->action <= FORM_ACTION_FINISHER &&
        combat->drawPose && (limb == PLAYER_LIMB_L_HAND || limb == PLAYER_LIMB_R_HAND))
    {
        u16 appearance = combat->drawPose[22].x;
        int left = limb == PLAYER_LIMB_L_HAND;
        int hand = (appearance >> (left ? 12 : 8)) & 0xf;
        if (hand)
            *dl = left ? (hand == 2 ? (Gfx*)0x0600a500 : (Gfx*)0x0600de68) :
                         (hand == 2 ? (Gfx*)0x06009ef8 : (Gfx*)0x0600e7e8);
        unsigned frame = combat->meleeFrame;
        f32 scale = 1.f;
        if (left && combat->meleePose == &gPlayerAnim_pg_punchA && frame >= 6 && frame <= 10)
            scale = 2.f;
        if (!left && combat->meleePose == &gPlayerAnim_pg_punchB && frame >= 15 && frame <= 17)
            scale = frame == 17 ? 1.5f : 2.f;
        if (scale != 1.f)
        {
            Matrix_TranslateRotateZYX(pos, rot);
            pos->x = pos->y = pos->z = 0.f;
            rot->x = rot->y = rot->z = 0;
            Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
        }
    }
    if (limb == PLAYER_LIMB_TORSO &&
        combat->meleePose == &gPlayerAnim_pg_punchC)
    {
        f32 frame = combat->meleeFrame;
        f32 scale = frame <= 10.f || frame >= 14.f ? 1.f :
            frame < 11.f ? 1.f + (frame - 10.f) * 0.2f :
            frame <= 12.f ? 1.2f : 1.2f - (frame - 12.f) * 0.1f;
        Matrix_TranslateRotateZYX(pos, rot);
        Matrix_Push();
        pos->x = pos->y = pos->z = 0.f;
        rot->x = rot->y = rot->z = 0;
        Matrix_Scale(1.f, scale, scale, MTXMODE_APPLY);
        sGoronTorsoScaled = 1;
    }
}

static void drawFormAttack(FormStrike* this, PlayState* play, Player* p, int limb)
{
    drawPunch(this, play, p, limb);
}

static s32 goronBodyHit(Player* player, s32* invincibilityTimer)
{
    if (!player->actor.colChkInfo.damage)
        *invincibilityTimer = 0;
    switch (player->actor.colChkInfo.acHitEffect)
    {
    case HIT_SPECIAL_EFFECT_ICE:
    case HIT_SPECIAL_EFFECT_ELECTRIC:
        player->actor.velocity.y = 0.f;
        return player->actor.colChkInfo.acHitEffect == HIT_SPECIAL_EFFECT_ICE ?
            PLAYER_HIT_RESPONSE_FROZEN : PLAYER_HIT_RESPONSE_ELECTRIFIED;
    case HIT_SPECIAL_EFFECT_7:
        player->bodyShockTimer = 40;
        break;
    case HIT_SPECIAL_EFFECT_9:
        ((void (*)(Player*))OverlayAddr(0x8083631c))(player);
        break;
    }
    return PLAYER_HIT_RESPONSE_KNOCKBACK_LARGE;
}

static void initForm(FormStrike* this)
{
    gFormGoronBodyHit = goronBodyHit;
    Form_GroundEffectsInit();
    this->base.waterHop = waterHop;
    this->base.waterOwnsAction = waterOwnsAction;
    this->base.skipBodyCollision = skipBodyCollision;
    this->base.drawGoronRoll = drawGoronRoll;
    this->base.updateGoronRoll = Form_UpdateGoronRoll;
    this->base.cameraMode = formMovementCameraMode;
    this->base.aimLimb = combatLimb;
}

static void updateSpikeMagic(FormCombatActor* combat, PlayState* play)
{
    FormGoronRollState* roll = combat->roll;
    if (!roll || !roll->spikes || !Form_GoronRollHitActive(play) || gSaveContext.magicState != MAGIC_STATE_IDLE)
        return;

    if (!roll->magicTimer)
    {
        for (int i = 0; i < 2 && gSave.info.playerData.magic > 0; ++i)
            Magic_Decrement();
        roll->magicTimer = 10;
    }
    if (--roll->magicTimer == 0)
    {
        if (gSave.info.playerData.magic > 0)
            Magic_Decrement();
        roll->magicTimer = 10;
    }
    if (!comboIsChateauActive())
    {
        Magic_FlashMeterBorder();
        combat->goronMagicFlash = 1;
    }
}

static void updateFormEffects(FormStrike* this, PlayState* play)
{
    updateSpikeMagic(&this->base, play);
    Form_GroundEffectsUpdate(&this->base, play, GET_PLAYER(play));
    if (OotForm_GoronRolling())
        goronRollSurface(this, play, GET_PLAYER(play));
}

static void Strike_Draw(FormStrike* this, PlayState* play)
{
    if (OotPlayerForm() != FORM_MASK)
        return;
    drawPoundEchoes(this, play);
    Form_GroundEffectsDraw(play);
}

#include "form_combat/controller.h"
