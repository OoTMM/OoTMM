#define FORM_MASK ITEM_OOT_FORM_ZORA

#include <combo/config.h>
#include "form_combat/combat.h"

void Form_ZoraEffectsUpdate(PlayState* play, Player* player, FormCombatActor* combat);
void Form_ZoraEffectsDestroy(PlayState* play);
int Form_ZoraWaterOwnsAction(FormCombatActor* combat, PlayState* play, Player* player);
void Form_ZoraMeleeTrail(PlayState* play, Vec3f* tip, Vec3f* base);
static void updateZoraKickIdle(FormStrike* this, Player* p);
static void updateZoraKickAction(FormStrike* this, PlayState* play, Player* p);

#include "form_combat/combat_actions.h"
#include "form_combat/hud.h"
#include "form_combat/flower_placer.h"
#include "form_combat/punch_poses.h"
#include "form_combat/melee.h"
#include "form_combat/camera_swing_update.h"
#include "form_combat/travel_camera.h"
#include "form_combat/parallel_camera.h"

#include "form_combat/camera_swing.h"

f32 Camera_LERPCeilF(f32 target, f32 current, f32 scale, f32 threshold);
s16 Camera_LERPCeilS(s16 target, s16 current, f32 scale, s16 threshold);
void Camera_LERPCeilVec3f(Vec3f* target, Vec3f* current, f32 vertical, f32 planar, f32 threshold);
f32 Camera_CalcSlopeYAdj(Vec3f* normal, s16 playerYaw, s16 cameraYaw, f32 distance);
extern s32 sCameraInterfaceField;
extern s32 sUpdateCameraDirection;

enum
{
    SWIM_CAM_EYE_UNDERWATER = 1 << 8,
    SWIM_DISTORTION_WEAK = 1 << 1,
    SWIM_DISTORTION_FISHING = 1 << 4,
};

typedef enum
{
    SWIM_CAM_SURFACE,
    SWIM_CAM_DASH,
    SWIM_CAM_BREACH,
    SWIM_CAM_CEILING,
    SWIM_CAM_FLOOR,
    SWIM_CAM_DEEP
} SwimCameraMode;

typedef struct
{
    s16 offset, minDistance, maxDistance, pitch, yawRate, yawRange, fov, atScale, flags;
} SwimCameraPreset;

static const SwimCameraPreset sPresets[] = {
    [SWIM_CAM_SURFACE] = { -40, 280, 300, 20, 15, 40, 60, 100, 0x84 },
    [SWIM_CAM_DASH] = { -40, 180, 200, 5, 20, 40, 80, 35, 0x0c },
    [SWIM_CAM_BREACH] = { 0, 80, 100, 30, 10, 40, 80, 20, 0x04 },
    [SWIM_CAM_CEILING] = { -60, 150, 250, -15, 18, 60, 60, 40, 0x85 },
    [SWIM_CAM_FLOOR] = { -40, 150, 250, 10, 18, 60, 60, 60, 0x05 },
    [SWIM_CAM_DEEP] = { -40, 150, 240, -5, 18, 40, 70, 40, 0x0c },
};

static struct
{
    FormCameraSwing swing;
    SwimCameraMode mode;
    s16 distanceTimer;
    s16 ceilingTimer;
    s16 flags;
    s16 bank;
} sSwim;

static s16 swimCameraAngle(f32 degrees)
{
    return TRUNCF_BINANG(degrees * (65535.f / 360.f) + .5f);
}

static void swimDistortion(Camera* camera)
{
    gFormAttackDistortion = NULL;
    if (!(camera->stateFlags & SWIM_CAM_EYE_UNDERWATER))
        return;

    View* view = &camera->play->view;
    if (!(camera->distortionFlags & (SWIM_DISTORTION_WEAK | SWIM_DISTORTION_FISHING)))
    {
        int elapsed = 80 - camera->waterDistortionTimer;
        s16 depthPhase = 0x760 + elapsed * swimCameraAngle(248.f);
        s16 screenPhase = 0x1bc + elapsed * swimCameraAngle(-90.f);
        f32 amplitude = (camera->waterDistortionTimer + 1) / 80.f;
        view->distortionOrientation = (Vec3f){ 0.f, 0.f, 0.f };
        view->distortionScale = (Vec3f){
            1.f + Math_SinS(screenPhase) * (-.4f * amplitude),
            1.f + Math_CosS(screenPhase) * (.4f * amplitude),
            1.f + Math_CosS(depthPhase) * (.2f * amplitude),
        };
        view->distortionSpeed = .25f;
        return;
    }

    s16 depthPhase = 0x3f0 + swimCameraAngle(359.2f);
    s16 screenPhase = 0x156 + swimCameraAngle(-18.5f);
    f32 bank = (sSwim.bank + (sSwim.bank < 0 ? -0x4000 : 0x4000)) / (f32)0xc000;
    Actor* actor = camera->focalActor;
    CollisionPoly* floor = actor->floorPoly;
    int current = floor && !(floor->flags_vIB & 0x2000) &&
        SurfaceType_GetConveyorSpeed(&camera->play->colCtx, floor, actor->floorBgId);
    view->distortionOrientation = (Vec3f){ 0.f, 0.f, Math_SinS(screenPhase) * (DEG_TO_RAD(.3f) * -bank) };
    view->distortionScale = (Vec3f){
        1.f + Math_SinS(screenPhase) * (-.06f * bank),
        1.f + Math_CosS(screenPhase) * (.1f * bank),
        1.f + Math_CosS(depthPhase) * (.03f * -bank),
    };
    view->distortionSpeed = current ? .33f : .23f;
}

static f32 attenuation(f32 range, f32 value)
{
    f32 magnitude = fabsf(value);
    if (magnitude > range)
        return 1.f;
    if (magnitude < range * .6f)
        return SQ(value) * .6f / SQ(range * .6f);
    return 1.f - SQ(range - magnitude) * .4f / SQ(range * .4f);
}

static void updateAt(Camera* camera, s16 eyeYaw, f32 height, f32 yOffset, f32 surfaceY)
{
    f32 depth = surfaceY - camera->eye.y;
    Vec3f offset = { 0.f, height + yOffset, 0.f };
    if (depth < 50.f)
    {
        s16 x, y;
        Actor_GetScreenPos(camera->play, camera->focalActor, &x, &y);
        f32 screen = MIN(1.f, ABS(y - 120) / 60.f);
        f32 delta = camera->focalActor->focus.pos.y - surfaceY;
        f32 limit = depth < 0.f ? 50.f : (1.f - depth / 50.f) * 50.f;
        offset.y -= CLAMP(delta, -limit, limit) * screen * screen;
    }
    else
    {
        f32 adjust = Camera_CalcSlopeYAdj(&camera->floorNorm, camera->focalActorPosRot.rot.y, eyeYaw, 25.f);
        offset.y -= CLAMP(adjust, -height, height);
    }
    Camera_LERPCeilVec3f(&offset, &camera->playerToAtOffset, camera->yOffsetUpdateRate, camera->xzOffsetUpdateRate, .1f);
    Vec3f target;
    Math_Vec3f_Sum(&camera->focalActorPosRot.pos, &camera->playerToAtOffset, &target);
    target.y = MAX(target.y, camera->playerGroundY + 10.f);
    Camera_LERPCeilVec3f(&target, &camera->at, camera->atLERPStepScale, camera->atLERPStepScale, depth < 50.f ? .1f : .2f);
}

static f32 swimClampDistance(Camera* camera, f32 distance, f32 near, f32 far)
{
    f32 target = CLAMP(distance, near, far);
    if (distance / far > 1.2f)
    {
        camera->rUpdateRateInv = MAX(10.f, 20.f / (distance / far));
    }
    else
    {
        f32 rate = distance == target ? (sSwim.distanceTimer ? 20.f : 1.f) : (sSwim.distanceTimer ? 10.f : 20.f);
        camera->rUpdateRateInv = Camera_LERPCeilF(rate, camera->rUpdateRateInv, .5f, .1f);
    }
    return Camera_LERPCeilF(target, camera->dist, 1.f / camera->rUpdateRateInv, .1f);
}

static s32 Form_UpdateSwimCamera(Camera* camera, s16 view)
{
    Actor* actor = camera->focalActor;
    WaterBox* water;
    Vec3f* pos = &camera->focalActorPosRot.pos;
    f32 surfaceY = pos->y;
    if (!WaterBox_GetSurface1(camera->play, &camera->play->colCtx, pos->x, pos->z, &surfaceY, &water))
        surfaceY = pos->y;
    f32 depth = surfaceY - camera->eye.y;
    int reload = camera->animState == 0 || camera->animState == 10 || camera->animState == 20;
    if (reload)
    {
        sSwim.mode = view;
        sSwim.ceilingTimer = 0;
    }
    if (view == SWIM_CAM_SURFACE)
    {
        if ((actor->bgCheckFlags & BGCHECKFLAG_CEILING) || sSwim.ceilingTimer)
        {
            if (sSwim.mode != SWIM_CAM_CEILING)
            {
                sSwim.mode = SWIM_CAM_CEILING;
                sSwim.ceilingTimer = 10;
            }
        }
        else if (depth < 50.f)
        {
            sSwim.mode = SWIM_CAM_SURFACE;
        }
        else if (fabsf(camera->focalActorPosRot.pos.y - camera->playerGroundY) < 11.f)
        {
            sSwim.mode = SWIM_CAM_FLOOR;
        }
        else if (depth > 250.f)
        {
            sSwim.mode = SWIM_CAM_DEEP;
        }
    }
    if (sSwim.ceilingTimer)
        --sSwim.ceilingTimer;
    const SwimCameraPreset* preset = &sPresets[sSwim.mode];
    sCameraInterfaceField = preset->flags;
    if (reload)
    {
        if (!camera->animState)
            sSwim.flags = 0x1000;
        sSwim.swing = (FormCameraSwing){ .rate = preset->yawRate };
        sSwim.distanceTimer = 10;
        ++camera->animState;
    }
    else if (sSwim.distanceTimer)
    {
        --sSwim.distanceTimer;
    }

    f32 height = Player_GetHeight((Player*)actor);
    f32 units = height * .01f * (.8f + .2f * (68.f / height));
    VecSphGeo oldEye = OLib_Vec3fDiffToVecGeo(&camera->at, &camera->eye);
    VecSphGeo oldNext = OLib_Vec3fDiffToVecGeo(&camera->at, &camera->eyeNext);
    f32 yawScale = camera->speedRatio * .5f;
    f32 pitchScale = camera->speedRatio * .2f;
    s16 swingTimer = sSwim.swing.timer;
    f32 yawStep = !swingTimer && sSwim.swing.state == 1 ? .5f : yawScale;
    camera->yawUpdateRateInv = Camera_LERPCeilF(sSwim.swing.rate + swingTimer * 2, camera->yawUpdateRateInv, yawStep, .1f);
    camera->pitchUpdateRateInv = Camera_LERPCeilF(40.f + swingTimer * 2, camera->pitchUpdateRateInv, pitchScale, .1f);
    if (swingTimer)
        --sSwim.swing.timer;
    if (preset->flags & 0x80)
    {
        f32 limit = Player_CameraRunSpeedLimit((Player*)actor);
        f32 speed = sqrtf(SQ(camera->playerPosDelta.x) + SQ(camera->playerPosDelta.z));
        camera->yOffsetUpdateRate = Camera_LERPCeilF(.01f, camera->yOffsetUpdateRate, yawScale, .0001f);
        camera->speedRatio = limit > 0.f ? MIN(1.8f, (speed / limit) / limit) : 0.f;
        pitchScale = camera->speedRatio * .2f;
    }
    else
    {
        camera->yOffsetUpdateRate = Camera_LERPCeilF(.05f, camera->yOffsetUpdateRate, yawScale, .0001f);
    }
    camera->xzOffsetUpdateRate = Camera_LERPCeilF(.05f, camera->xzOffsetUpdateRate, pitchScale, .0001f);
    camera->fovUpdateRate = Camera_LERPCeilF(.05f, camera->fovUpdateRate, camera->speedRatio * .05f, .0001f);
    updateAt(camera, oldNext.yaw, height, units * preset->offset, surfaceY);

    VecSphGeo next = OLib_Vec3fDiffToVecGeo(&camera->at, &camera->eyeNext);
    camera->dist = next.r = swimClampDistance(camera, next.r, units * preset->minDistance, units * preset->maxDistance);
    if (fabsf(camera->focalActorPosRot.pos.y - camera->playerGroundY) >= 10.f &&
        fabsf(actor->focus.pos.y - surfaceY) >= 50.f)
        camera->pitchUpdateRateInv = 100.f;
    if (sSwim.swing.state == 1)
    {
        next.yaw = Camera_LERPCeilS(sSwim.swing.yaw, oldNext.yaw, 1.f / camera->yawUpdateRateInv, 5);
        next.pitch = Camera_LERPCeilS(sSwim.swing.pitch, oldNext.pitch, 1.f / camera->yawUpdateRateInv, 5);
    }
    else
    {
        s16 targetPitch = swimCameraAngle(preset->pitch);
        s16 yawDelta = camera->focalActorPosRot.rot.y - (s16)(oldNext.yaw + 0x8000);
        f32 turn = camera->xzSpeed > .001f ? (s16)(yawDelta + 0x8000) / 32768.f : .3f;
        f32 weight = attenuation(preset->yawRange * .01f, turn) * attenuation(.5f, camera->speedRatio);
        next.yaw = oldNext.yaw + (s16)(yawDelta * weight / camera->yawUpdateRateInv);
        if (preset->flags & 0x88)
        {
            f32 moving = MIN(1.f, camera->speedRatio * 1.3f);
            f32 step = 1.f / ((camera->pitchUpdateRateInv + 1.f) - camera->pitchUpdateRateInv * moving);
            next.pitch = Camera_LERPCeilS(next.pitch * moving + targetPitch * (1.f - moving), oldNext.pitch, step, 5);
        }
        else
        {
            f32 step = ABS(targetPitch) < ABS(oldNext.pitch) ? 3.f : attenuation(.8f, 1.f - ABS(oldNext.pitch) / 14500.f);
            next.pitch = Camera_LERPCeilS(targetPitch, oldNext.pitch, step / camera->pitchUpdateRateInv, 5);
        }
    }
    next.pitch = CLAMP(next.pitch, -5460, 14500);
    camera->eyeNext = Camera_AddVecGeoToVec3f(&camera->at, &next);
    if (camera->status == CAM_STATUS_ACTIVE)
    {
        Form_CameraSwingUpdate(camera, &next, &oldEye, units * preset->minDistance, preset->yawRate, &sSwim.swing, &sSwim.flags);
        camera->inputDir = (Vec3s){ -oldEye.pitch, oldEye.yaw + 0x8000, 0 };
        if (view == SWIM_CAM_DASH || view == SWIM_CAM_BREACH)
            gFormAttackDistortion = swimDistortion;
    }
    else
    {
        sSwim.swing.rate = preset->yawRate;
        sSwim.swing.state = 0;
        sUpdateCameraDirection = 0;
        camera->eye = camera->eyeNext;
    }
    camera->fov = Camera_LERPCeilF(preset->fov, camera->fov, camera->fovUpdateRate, .1f);
    camera->roll = Camera_LERPCeilS(0, camera->roll, .5f, 5);
    f32 maxScale = preset->atScale * .01f;
    camera->atLERPStepScale = camera->atLERPStepScale < .12f ? .12f :
        camera->atLERPStepScale >= maxScale ? maxScale : 1.1f * camera->atLERPStepScale;
    return 1;
}

#include "form_combat/instrument_scale.h"

static const InstrumentScale sGuitar[] = {
    { 0, 100, 100, 100 }, { 5, 100, 100, 100 }, { 6, 0, 0, 0 }, { 8, 100, 100, 100 },
    { 14, 100, 100, 100 },
};
static const InstrumentScale sGuitarPlaying[] = {
    { 0, 100, 100, 100 }, { 2, 95, 95, 100 }, { 3, 105, 105, 100 }, { 5, 102, 102, 102 },
    { 6, 100, 100, 100 },
};
static const InstrumentScale sGuitarFins[] = {
    { 0, 100, 100, 100 }, { 9, 100, 100, 100 }, { 10, 150, 150, 150 }, { 12, 0, 0, 0 },
    { 14, 0, 0, 0 },
};

static void updateGuitarPose(PlayState* play, FormInstrumentState* state, int playback, unsigned note)
{
    enum { FACE_NEUTRAL = 0x11, FACE_OPENING = 0x22, FACE_HURT = 0x38 };
    Player* player = GET_PLAYER(play);
    state->guitarFace = 0;
    if (!playback)
    {
        Input adjusted;
        s16 yaw = Form_AdjustZoraStick(&play->state.input[0], &adjusted);
        f32 stick = MIN(60.f, sqrtf(SQ((f32)adjusted.rel.stick_x) + SQ((f32)adjusted.rel.stick_y)));
        if (stick == 0.f)
            yaw = 0;
        if ((s16)(yaw + 0x4000) < 0)
        {
            yaw -= 0x8000;
            stick = -stick;
        }
        Math_SmoothStepToS(&player->upperLimbRot.x, MIN(4000.f, stick * -100.f), 4, 2000, 0);
        Math_SmoothStepToS(&player->upperLimbRot.y, CLAMP(yaw, -8000, 12000), 4, 2000, 0);
        player->headLimbRot.x = -player->upperLimbRot.x;
        player->limbRotFlags |= PLAYER_ROT_HEAD_X | PLAYER_ROT_UPPER_X | PLAYER_ROT_UPPER_Y;
        s16 bend = ABS(player->upperLimbRot.x);
        state->guitarFace = bend < 2000 ? FACE_NEUTRAL : bend < 4000 ? FACE_OPENING : FACE_HURT;
    }
    if (playback || note != 0xff)
        state->strumTimer = 8;
    if (state->strumTimer && --state->strumTimer)
    {
        state->handPhase[0] += (s16)(player->upperLimbRot.x * 2.5f);
        state->handPhase[1] += (s16)(player->upperLimbRot.y * 3.f);
    }
    else
    {
        state->handPhase[0] = state->handPhase[1] = 0;
    }
}

static void drawFormEquipment(PlayState* play, int limb, Player* player, const ComboImportedPlayerAnimationHeader* animation, const FormInstrumentState* state)
{
    if (state->instrumentFrame)
    {
        int starting = animation == &gPlayerAnim_pz_gakkistart;
        if (limb == PLAYER_LIMB_L_HAND && (!starting || state->displayFrame >= 6.f))
        {
            Vec3f scale = starting ? SAMPLE(sGuitar, state->displayFrame) : SAMPLE(sGuitarPlaying, state->displayFrame);
            OPEN_DISPS(play->state.gfxCtx);
            Matrix_Push();
            Matrix_Scale(scale.x, scale.y, scale.z, MTXMODE_APPLY);
            MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_OPA_DISP++, 0x0600e2a0);
            Matrix_RotateXS(Math_SinS(state->handPhase[0]) * ABS(player->upperLimbRot.x) * .2f, MTXMODE_APPLY);
            Matrix_RotateYS(Math_SinS(state->handPhase[1]) * ABS(player->upperLimbRot.y) * .15f, MTXMODE_APPLY);
            MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_OPA_DISP++, 0x0600e088);
            Matrix_Pop();
            CLOSE_DISPS();
        }
        if (starting && (limb == PLAYER_LIMB_L_FOREARM || limb == PLAYER_LIMB_R_FOREARM))
        {
            Vec3f scale = SAMPLE(sGuitarFins, state->displayFrame);
            OPEN_DISPS(play->state.gfxCtx);
            Matrix_Push();
            Matrix_Scale(scale.x, scale.y, scale.z, MTXMODE_APPLY);
            MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_OPA_DISP++, limb == PLAYER_LIMB_L_FOREARM ? 0x0600cc38 : 0x0600cda0);
            Matrix_Pop();
            CLOSE_DISPS();
        }
    }
}

#include "form_combat/instruments.h"

static ColliderCylinderInit sBarrierHitbox = {
    { COL_MATERIAL_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_TYPE_PLAYER, COLSHAPE_CYLINDER },
    { ELEM_MATERIAL_UNK2, { DMG_MAGIC_LIGHT, 0, 2 }, { 0, 0, 0 }, ATELEM_ON, ACELEM_NONE, OCELEM_NONE },
    { 50, 80, 0, { 0, 0, 0 } },
};

static void registerZoraBarrier(FormStrike* this, PlayState* play, Player* p)
{
    f32 feet = (p->bodyPartsPos[PLAYER_BODYPART_L_FOOT].y + p->bodyPartsPos[PLAYER_BODYPART_R_FOOT].y) * 0.5f;
    f32 head = p->bodyPartsPos[PLAYER_BODYPART_HEAD].y + 10.f;
    f32 deltaY = p->actor.world.pos.y - p->actor.prevPos.y;
    this->barrier.dim.yShift = (feet + head) * 0.5f + deltaY - 40.f - p->actor.world.pos.y;
    Collider_UpdateCylinder(&p->actor, &this->barrier);
    CollisionCheck_SetAT(play, &play->colChkCtx, &this->barrier.base);
}

static int throwFins(PlayState* play, Player* p)
{
    if ((p->stateFlags1 & PLAYER_STATE1_BOOMERANG_THROWN) || findItemAction(play, ACTOR_OOT_ZORA_FIN, -1))
        return 0;
    s16 offset = p->focusActor ? 0x36b0 : -0x190;
    Actor* fins[2];
    for (int i = 0; i < 2; ++i)
    {
        Vec3f pos = p->bodyPartsPos[i ? PLAYER_BODYPART_R_HAND : PLAYER_BODYPART_L_HAND];
        if (i == 0)
            pos.y = p->actor.world.pos.y + 50.f;
        fins[i] = spawnAtPlayer(play, p, ACTOR_OOT_ZORA_FIN, pos, p->actor.shape.rot.y + offset, i);
        offset = -offset;
    }
    if (fins[0] && fins[1])
    {
        fins[0]->child = fins[1];
        fins[1]->parent = fins[0];
    }
    Actor* fin = fins[0] ? fins[0] : fins[1];
    if (!fin)
        return 0;

    p->boomerangActor = fin;
    p->stateFlags1 |= PLAYER_STATE1_BOOMERANG_THROWN;
    if (!Player_CheckHostileLockOn(p))
    {
        void (*setParallel)(Player*) = OverlayAddr(0x8083365c);
        setParallel(p);
    }
    return 1;
}

void Form_CancelZoraAction(FormCombatActor* combat, PlayState* play, Player* player)
{
    FormStrike* this = (FormStrike*)combat;
    if (combat->action != FORM_ACTION_ZORA_BARRIER)
        finish(this, play, player);
    updateZoraKickIdle(this, player);
    updateZoraKickAction(this, play, player);
    combat->aiming = this->holdB = 0;
    player->upperLimbRot = player->headLimbRot = (Vec3s){0};
    player->upperLimbYawSecondary = 0;
}

#include "form_combat/punch.h"

static int zoraContextAction(PlayState* play, Player* p)
{
    return p->heldActor || p->doorType ||
        (p->interactRangeActor && (p->gi < 0 || play->interfaceCtx.unk_1f0 == DO_ACTION_GRAB)) ||
        (p->stateFlags2 & PLAYER_STATE2_CAN_ACCEPT_TALK_OFFER);
}

static int zoraTargeting(Player* p, Input* input)
{
    return (input->cur.button & Z_TRIG) || p->focusActor ||
        (p->stateFlags1 & (PLAYER_STATE1_Z_TARGETING | PLAYER_STATE1_PARALLEL | PLAYER_STATE1_HOSTILE_LOCK_ON));
}

#include "form_combat/jump_attack.h"

static int zoraKickWall(FormStrike* this, PlayState* play, Player* p)
{
    return Form_MeleeWall(this, play, p, &this->zoraKickSpeed, this->zoraKickFrame);
}

static struct
{
    FormStrike* owner;
    void* action;
    u32 frame;
    u8 grounded;
} sKickRequest;

static struct
{
    FormStrike* owner;
    void* animation;
} sKickIdle;

static FormStrike* sKickOwner;
static s8 sKickSpinAngles[4];

static void updateZoraKickAction(FormStrike* this, PlayState* play, Player* p)
{
    if (sKickOwner != this)
        return;
    int airborne = p->actionFunc == OverlayAddr(0x80842ba8);
    int landing = p->actionFunc == OverlayAddr(0x8084e104);
    int recoil = p->actionFunc == OverlayAddr(0x8084e414);
    if (Config_Flag(CFG_OOT_AIR_PHYSICS_MM) &&
        ((!this->recovering && ((airborne && this->base.action == FORM_ACTION_ZORA_JUMPKICK) ||
          (landing && this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND))) ||
         (recoil && this->recovering && (this->base.action == FORM_ACTION_ZORA_JUMPKICK ||
          this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND))))
        return;
    if (recoil)
    {
        landing = (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) != 0;
        airborne = !landing;
    }
    if (airborne || landing)
    {
        Player_SetupActionOoT(play, p, airborne ? OverlayAddr(0x808421c8) : Player_GetIdleActionOoT(), 1);
        if (landing)
            LinkAnimation_PlayOnce(play, &p->skelAnime, Player_GetIdleAnimOoT(p));
    }
    sKickOwner = NULL;
}

static void updateZoraKickIdle(FormStrike* this, Player* p)
{
    if (sKickIdle.owner != this)
        return;
    int ownsAnimation = p->actionFunc == (void*)Player_GetIdleActionOoT() &&
        p->skelAnime.animation == sKickIdle.animation;
    if (Config_Flag(CFG_OOT_AIR_PHYSICS_MM) && this->base.action == FORM_ACTION_IDLE &&
        this->base.meleeRootMotion == FORM_ROOT_MOTION_MM && ownsAnimation &&
        (p->skelAnime.moveFlags & 8))
        return;
    if (ownsAnimation && (p->skelAnime.moveFlags & 8))
    {
        this->base.meleeRootMotion = FORM_ROOT_MOTION_MM;
        ((void (*)(Player*))OverlayAddr(0x80830d94))(p);
    }
    if (this->base.meleeRootMotion == FORM_ROOT_MOTION_MM)
        this->base.meleeRootMotion = 0;
    p->state3 &= ~PLAYER_STATE3_3;
    sKickIdle.owner = NULL;
}

static void startZoraJumpKick(FormStrike* this, PlayState* play, Player* p, int grounded)
{
    Actor* actor = &p->actor;
    beginPunch(this, p, 1, 2);
    for (int i = 0; i < 2; ++i)
    {
        this->blade[i].elem.atDmgInfo.dmgFlags = DMG_JUMP_KOKIRI;
        this->blade[i].elem.atDmgInfo.damage = 2;
    }
    this->base.action = FORM_ACTION_ZORA_JUMPKICK;
    this->base.meleePose = &gPlayerAnim_pz_jumpAT;
    this->base.meleeRootMotion = 0;
    this->base.zoraFinArmed = 1;
    this->zoraKickFrame = this->zoraKickHitFrame = 0;
    if (Config_Flag(CFG_OOT_AIR_PHYSICS_MM))
    {
        memset(sKickSpinAngles, -1, sizeof(sKickSpinAngles));
        updateZoraKickIdle(this, p);
        Player_SetupActionOoT(play, p, OverlayAddr(0x80842ba8), 0);
        ((void (*)(PlayState*, Player*, const ComboImportedPlayerAnimationHeader*))OverlayAddr(0x80830294))(
            play, p, &gPlayerAnim_pz_jumpAT);
        p->meleeWeaponAnimation = PLAYER_MWA_JUMPSLASH_START;
        p->meleeWeaponState = 0;
        p->stateFlags2 &= ~PLAYER_STATE2_17;
        p->state3 |= PLAYER_STATE3_1;
        actor->bgCheckFlags &= ~BGCHECKFLAG_GROUND;
        ((void (*)(Player*))OverlayAddr(0x8083084c))(p);
        ((void (*)(Player*, u16))OverlayAddr(0x80830670))(p, 0x6801);
        sKickOwner = this;
    }
    else
    {
        actor->bgCheckFlags &= ~(BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH);
        ((void (*)(Player*, const ComboImportedPlayerAnimationHeader*, f32, PlayState*, u16))OverlayAddr(0x80836a40))(
            p, &gPlayerAnim_pz_jumpAT, grounded ? 4.5f : 4.05f, play, 0x6801);
    }
    actor->velocity.y = grounded ? 4.5f : 4.05f;
    this->zoraKickSpeed = grounded ? 5.5f : 3.3f;
    this->zoraKickYaw = actor->shape.rot.y;
    p->speedXZ = this->zoraKickSpeed;
    p->yaw = this->zoraKickYaw;
}

static int zoraJumpKick(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    Actor* actor = &p->actor;
    int grounded = (actor->bgCheckFlags & BGCHECKFLAG_GROUND) != 0;
    int mmAir = Config_Flag(CFG_OOT_AIR_PHYSICS_MM);
    if (this->base.action != FORM_ACTION_ZORA_JUMPKICK && this->base.action != FORM_ACTION_ZORA_JUMPKICK_LAND)
    {
        if (this->base.action != FORM_ACTION_IDLE || zoraContextAction(play, p))
            return 0;
        if (mmAir && !Form_CanQueueJumpAttack(p))
            return 0;
        if (grounded)
        {
            if (!(input->press.button & A_BUTTON) || !zoraTargeting(p, input) ||
                (!mmAir && ((p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) || stickDirection(play, p, input) > 0)))
                return 0;
            if (!mmAir)
                input->press.button &= ~A_BUTTON;
        }
        else if (this->finsInFlight || !(input->press.button & B_BUTTON) ||
            !Form_CanStartAirJumpAttack(p))
            return 0;
        if (mmAir)
        {
            sKickRequest.owner = this;
            sKickRequest.action = p->actionFunc;
            sKickRequest.frame = play->gameplayFrames;
            sKickRequest.grounded = grounded;
            return 1;
        }
        else
            startZoraJumpKick(this, play, p, grounded);
    }
    if (!mmAir)
    {
        if (this->base.action == FORM_ACTION_ZORA_JUMPKICK && this->zoraKickHitFrame >= 8)
            zoraKickWall(this, play, p);
        else if (this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND && this->zoraKickHitFrame == 2)
            zoraKickWall(this, play, p);
        if (this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND)
            Math_StepToF(&this->zoraKickSpeed, 0.f, 5.f);
        else if (this->zoraKickSpeed < 0.f)
            Math_StepToF(&this->zoraKickSpeed, 0.f, 0.05f);
        p->yaw = actor->world.rot.y = actor->shape.rot.y = this->zoraKickYaw;
        p->speedXZ = actor->speed = this->zoraKickSpeed;
        input->cur.stick_x = input->cur.stick_y = input->rel.stick_x = input->rel.stick_y = 0;
        if (this->base.action == FORM_ACTION_ZORA_JUMPKICK)
            actor->gravity = -0.8f;
    }
    input->cur.button &= ~A_BUTTON;
    input->press.button &= ~A_BUTTON;
    input->rel.button &= ~A_BUTTON;
    return 1;
}

static void finishZoraJumpKick(FormStrike* this, PlayState* play, Player* p)
{
    FormCombatActor* combat = &this->base;
    LinkAnimationHeader* animation = Player_CheckHostileLockOn(p) ? (void*)0x04003230 : (void*)Player_GetIdleAnimOoT(p);
    p->skelAnime.moveFlags = 0;
    Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 1);
    LinkAnimation_PlayOnceSetSpeed(play, &p->skelAnime, animation,
        (p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) ? 0.5f : 1.f);
    p->skelAnime.prevTransl = combat->rootMotion.prevTransl;
    p->skelAnime.baseTransl = combat->rootMotion.baseTransl;
    p->skelAnime.prevRot = combat->rootMotion.prevRot;
    p->skelAnime.moveFlags = 9 | (combat->rootMotion.moveFlags & 0x10);
    p->meleeWeaponState = 0;
    p->stateFlags2 &= ~PLAYER_STATE2_17;
    for (int i = 0; i < 3; ++i)
        this->sweep[i].active = 0;
    finish(this, play, p);
    combat->meleeRootMotion = FORM_ROOT_MOTION_MM;
    p->state3 |= PLAYER_STATE3_3;
    p->yaw = p->actor.shape.rot.y;
    sKickIdle.owner = this;
    sKickIdle.animation = p->skelAnime.animation;
}

static void advanceZoraKickPose(FormStrike* this, PlayState* play, Player* p)
{
    FormCombatActor* combat = &this->base;
    f32 previous = this->zoraKickFrame;
    f32 last = combat->meleePose->frameCount - 1.f;
    this->zoraKickFrame = MIN(previous + R_UPDATE_RATE / 3.f, last);
    combat->meleeFrame = combat->zoraFinFrame = this->zoraKickFrame;
    if (this->recovering)
        return;
    if (combat->action == FORM_ACTION_ZORA_JUMPKICK && previous < 6.f && this->zoraKickFrame >= 6.f)
        Player_PlaySfx(p, NA_SE_IT_SWORD_SWING);
    if (combat->action == FORM_ACTION_ZORA_JUMPKICK_LAND && previous == 0.f && this->zoraKickSpeed >= 0.f)
        Player_PlaySfx(p, NA_SE_IT_SWORD_SWING_HARD);
    this->zoraKickHitFrame = combat->action == FORM_ACTION_ZORA_JUMPKICK ? this->zoraKickFrame : previous;
    if (combat->action == FORM_ACTION_ZORA_JUMPKICK_LAND &&
        (previous >= last || (Config_Flag(CFG_OOT_AIR_PHYSICS_MM) &&
         this->zoraKickFrame > 2.f && Form_CanCancelJumpLanding(p, sKickSpinAngles))))
    {
        if (Config_Flag(CFG_OOT_AIR_PHYSICS_MM))
            finishZoraJumpKick(this, play, p);
        else
            finish(this, play, p);
    }
}

static void landZoraJumpKick(FormStrike* this, PlayState* play, Player* p)
{
    FormCombatActor* combat = &this->base;
    u8 pendingMovement = p->skelAnime.moveFlags & 8;
    if (Config_Flag(CFG_OOT_AIR_PHYSICS_MM))
    {
        Player_SetupActionOoT(play, p, OverlayAddr(0x8084e104), 0);
        ((void (*)(PlayState*, Player*, const ComboImportedPlayerAnimationHeader*))OverlayAddr(0x80830294))(
            play, p, &gPlayerAnim_pz_jumpATend);
        p->meleeWeaponAnimation = PLAYER_MWA_JUMPSLASH_FINISH;
        p->yaw = p->actor.shape.rot.y;
    }
    else
    {
        Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 0);
        LinkAnimation_PlayOnce(play, &p->skelAnime, Player_GetIdleAnimOoT(p));
    }
    p->skelAnime.moveFlags = pendingMovement ? 0x10 : 0;
    combat->action = FORM_ACTION_ZORA_JUMPKICK_LAND;
    combat->meleePose = &gPlayerAnim_pz_jumpATend;
    combat->meleeFrame = combat->zoraFinFrame = this->zoraKickHitFrame = 0;
    this->zoraKickFrame = 0.f;
    combat->meleeRootMotion = Config_Flag(CFG_OOT_AIR_PHYSICS_MM) ? FORM_ROOT_MOTION_MM : 1;
    if (Config_Flag(CFG_OOT_AIR_PHYSICS_MM))
    {
        this->zoraKickSpeed = p->speedXZ = p->actor.speed = 0.f;
        ((void (*)(PlayState*))0x8008b464)(play);
    }
}

static void updateZoraKickWeapon(FormStrike* this, Player* p, int landing)
{
    if (landing && p->speedXZ < 0.f)
        return;
    if (landing && this->zoraKickFrame > 2.f)
    {
        p->meleeWeaponState = 0;
        p->stateFlags2 &= ~PLAYER_STATE2_17;
        for (int i = 0; i < 3; ++i)
            this->sweep[i].active = 0;
    }
    else if (this->zoraKickFrame >= (landing ? 0.f : 6.f))
        p->meleeWeaponState = this->zoraKickFrame >= (landing ? 1.f : 8.f) ? 1 : -1;
}

static void recoilZoraJumpKick(FormStrike* this, PlayState* play, Player* p)
{
    ((void (*)(PlayState*, Player*))OverlayAddr(0x8083040c))(play, p);
    u8 movement = p->skelAnime.moveFlags;
    p->skelAnime.moveFlags = 0;
    Player_SetupActionOoT(play, p, OverlayAddr(0x8084e414), 0);
    p->skelAnime.moveFlags = movement;
    p->actor.shape.rot.z = 0;
    this->recovering = 1;
    p->speedXZ = this->zoraKickSpeed;
    p->meleeWeaponState = 0;
    for (int i = 0; i < 3; ++i)
        this->sweep[i].active = 0;
    this->zoraKickHitFrame = 0;
}

static int Form_RunZoraJumpKick(FormCombatActor* combat, PlayState* play, Player* p)
{
    FormStrike* this = (FormStrike*)combat;
    updateZoraKickIdle(this, p);
    updateZoraKickAction(this, play, p);
    if (!Config_Flag(CFG_OOT_AIR_PHYSICS_MM))
        return 0;
    if (sKickRequest.owner == this && sKickRequest.frame == play->gameplayFrames)
    {
        sKickRequest.owner = NULL;
        if (combat->action != FORM_ACTION_IDLE || combatInterrupted(this, play, p) ||
            p->actionFunc != sKickRequest.action || zoraContextAction(play, p) ||
            sKickRequest.grounded != !!(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
            *(s32*)OverlayAddr(0x808514a4) == 7)
            return 0;
        if (sKickRequest.grounded)
        {
            if (play->roomCtx.curRoom.behaviorType1 == 2 ||
                ((u32 (*)(CollisionContext*, CollisionPoly*, s32))0x80034624)(
                    &play->colCtx, p->actor.floorPoly, p->actor.floorBgId) == 1)
                return 0;
            s8 direction = OotForm_GetAirStickDirection(p, play);
            if (direction > 0)
            {
                s8* nativeDirection = &p->controlStickDirections[p->controlStickDataIndex];
                s8 savedDirection = *nativeDirection;
                *nativeDirection = direction;
                ((void (*)(Player*, PlayState*))p->actionFunc)(p, play);
                *nativeDirection = savedDirection;
                return 1;
            }
            if ((p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) ||
                !((s32 (*)(Player*))OverlayAddr(0x80831c24))(p) ||
                !((s32 (*)(Player*))OverlayAddr(0x80834688))(p))
                return 0;
        }
        else if (!Form_CanStartAirJumpAttack(p))
            return 0;
        Input* input = *(Input**)OverlayAddr(0x80856734);
        input->cur.button &= ~A_BUTTON;
        input->press.button &= ~A_BUTTON;
        input->rel.button &= ~A_BUTTON;
        if (!sKickRequest.grounded && Player_CheckHostileLockOn(p))
            p->actor.gravity = -1.2f;
        startZoraJumpKick(this, play, p, sKickRequest.grounded);
        return 1;
    }
    int landing = combat->action == FORM_ACTION_ZORA_JUMPKICK_LAND;
    if (combat->action != FORM_ACTION_ZORA_JUMPKICK && !landing)
        return 0;
    if (combatInterrupted(this, play, p) || p->actionFunc !=
        OverlayAddr(this->recovering ? 0x8084e414 : landing ? 0x8084e104 : 0x80842ba8))
    {
        finish(this, play, p);
        updateZoraKickAction(this, play, p);
        return 0;
    }
    Form_RecordJumpSpin(p, sKickSpinAngles);

    if (this->recovering)
    {
        LinkAnimation_Update(play, &p->skelAnime);
        advanceZoraKickPose(this, play, p);
        Math_StepToF(&p->speedXZ, 0.f, R_DECELERATE_RATE / 100.f);
        if (this->zoraKickFrame >= 6.f)
        {
            finish(this, play, p);
            ((void (*)(Player*, PlayState*))OverlayAddr(0x808380a4))(p, play);
        }
        return 1;
    }

    if (!landing || this->zoraKickFrame < combat->meleePose->frameCount - 7.f)
        p->stateFlags2 |= PLAYER_STATE2_5;
    int collision = p->meleeWeaponState >= 1;
    if (!landing)
    {
        p->actor.gravity = -0.8f;
        LinkAnimation_Update(play, &p->skelAnime);
        advanceZoraKickPose(this, play, p);
    }
    this->zoraKickSpeed = p->speedXZ;
    if (collision && zoraKickWall(this, play, p))
    {
        recoilZoraJumpKick(this, play, p);
        return 1;
    }
    p->speedXZ = this->zoraKickSpeed;
    if (collision && Form_MeleeHit(this, play, p))
    {
        finish(this, play, p);
        return 1;
    }
    updateZoraKickWeapon(this, p, landing);
    if (landing)
    {
        Math_StepToF(&p->speedXZ, 0.f, 5.f);
        LinkAnimation_Update(play, &p->skelAnime);
        advanceZoraKickPose(this, play, p);
    }
    else if (!(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND))
    {
        f32 target = 0.f;
        ((void (*)(Player*, f32*, s16*))OverlayAddr(0x8083c0a4))(p, &target, &p->yaw);
    }
    else
    {
        s32 impact = ((s32 (*)(PlayState*, Player*))OverlayAddr(0x80841f08))(play, p);
        if (impact < 0 || combatInterrupted(this, play, p) || p->actionFunc != OverlayAddr(0x80842ba8))
            finish(this, play, p);
        else
        {
            p->meleeWeaponState = 0;
            landZoraJumpKick(this, play, p);
        }
    }
    return 1;
}

static int zoraFinChange(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    if (this->base.action != FORM_ACTION_FIN_CHANGE)
    {
        if (this->base.action != FORM_ACTION_IDLE || this->finsInFlight || OotForm_NativeRolling(p) ||
            !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) || zoraContextAction(play, p) || (input->cur.button & R_TRIG))
            return 0;
        int away = this->base.zoraFinArmed && (input->press.button & A_BUTTON) &&
            !(input->cur.button & Z_TRIG) && !p->focusActor &&
            ABS(input->rel.stick_x) < 20 && ABS(input->rel.stick_y) < 20;
        if (!away)
        {
            if (input->press.button & B_BUTTON)
                this->base.zoraFinArmed = 1;
            return 0;
        }
        finish(this, play, p);
        this->base.action = FORM_ACTION_FIN_CHANGE;
        this->base.meleePose = &gPlayerAnim_pz_bladeon;
        this->finChangeFrame = gPlayerAnim_pz_bladeon.frameCount - 1.f;
    }
    f32 previous = this->finChangeFrame;
    this->finChangeFrame = MAX(previous - 1.2f * R_UPDATE_RATE * 0.5f, 0.f);
    this->base.meleeFrame = this->finChangeFrame;
    this->base.zoraFinFrame = this->finChangeFrame;
    if (previous > 3.f && this->finChangeFrame <= 3.f)
    {
        this->base.zoraFinArmed = 0;
        Actor_PlaySfx(&p->actor, NA_SE_PL_CHANGE_ARMS);
    }
    input->cur.button &= ~A_BUTTON;
    input->press.button &= ~A_BUTTON;
    input->rel.button &= ~A_BUTTON;
    if (this->finChangeFrame == 0.f)
        finish(this, play, p);
    return 1;
}

static int zoraFins(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    int held = (input->cur.button & B_BUTTON) != 0;
    if (this->finsInFlight && !findItemAction(play, ACTOR_OOT_ZORA_FIN, -1))
    {
        if (this->base.action == FORM_ACTION_ZORA_JUMPKICK ||
            this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND)
            return 0;
        this->finsInFlight = 0;
        finish(this, play, p);
        this->base.action = FORM_ACTION_FIN_CATCH;
        this->base.meleePose = &gPlayerAnim_pz_cuttercatch;
        this->base.meleeFrame = this->poseTime = 0;
        this->finChangeFrame = 0.f;
        Actor_PlaySfx(&p->actor, NA_SE_PL_CATCH_BOOMERANG);
        comboEnemySfxActor(&p->actor, 0x68a0);
        return 1;
    }
    if (this->base.action == FORM_ACTION_FIN_AIM)
    {
        if (this->base.meleePose != &gPlayerAnim_pz_cutterwaitanim)
        {
            if (this->finChangeFrame < this->base.meleePose->frameCount - 1.f)
            {
                this->finChangeFrame = MIN(this->finChangeFrame + R_UPDATE_RATE * 0.5f, this->base.meleePose->frameCount - 1.f);
                this->base.meleeFrame = this->finChangeFrame;
            }
            else
            {
                this->base.meleePose = &gPlayerAnim_pz_cutterwaitanim;
                this->finChangeFrame = this->base.meleeFrame = 0;
                Form_UpdateAim(&this->base, p, input);
            }
        }
        else
        {
            this->finChangeFrame += R_UPDATE_RATE * 0.5f;
            if (this->finChangeFrame >= gPlayerAnim_pz_cutterwaitanim.frameCount)
                this->finChangeFrame -= gPlayerAnim_pz_cutterwaitanim.frameCount;
            this->base.meleeFrame = this->finChangeFrame;
            if (!held)
            {
                this->base.action = FORM_ACTION_FIN_THROW;
                this->base.meleePose = &gPlayerAnim_pz_cutterattack;
                this->base.meleeFrame = this->poseTime = 0;
                this->finChangeFrame = 0.f;
            }
        }
        this->base.zoraFinFrame = this->finChangeFrame;
        return 1;
    }
    if (this->base.action == FORM_ACTION_FIN_THROW || this->base.action == FORM_ACTION_FIN_CATCH)
    {
        f32 previous = this->finChangeFrame;
        this->finChangeFrame = MIN(previous + R_UPDATE_RATE * 0.5f, this->base.meleePose->frameCount - 1.f);
        this->base.zoraFinFrame = this->finChangeFrame;
        if (this->base.action == FORM_ACTION_FIN_THROW && previous < 6.f && this->finChangeFrame >= 6.f)
        {
            p->actor.focus.rot.x = this->base.aimPitch;
            if (!p->focusActor)
                p->actor.shape.rot.y = this->base.aimYaw;
            this->finsInFlight = throwFins(play, p);
            if (this->finsInFlight)
            {
                Actor_PlaySfx(&p->actor, NA_SE_IT_BOOMERANG_THROW);
                comboEnemySfxActor(&p->actor, 0x68a0);
            }
        }
        if (previous < this->base.meleePose->frameCount - 1.f)
            this->base.meleeFrame = this->finChangeFrame;
        else
            finish(this, play, p);
        return 1;
    }
    if (OotForm_NativeRolling(p))
        return 1;
    if (!held || this->holdB < 7 || this->finsInFlight ||
        (input->cur.button & R_TRIG) || !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) || p->heldActor)
        return 0;
    int punching = this->base.action >= FORM_ACTION_PUNCH_LEFT && this->base.action <= FORM_ACTION_FINISHER;
    if (punching && (this->queuedPunch || (input->press.button & B_BUTTON)))
        return 0;
    if (this->base.action != FORM_ACTION_IDLE &&
        !(punching && (this->recovering || this->poseTime >= kPunches[1][this->combo].swing->frameCount)))
        return 0;
    static const ComboImportedPlayerAnimationHeader* const ready[] = {
        &gPlayerAnim_pz_cutterwaitA, &gPlayerAnim_pz_cutterwaitB, &gPlayerAnim_pz_cutterwaitC,
    };
    const ComboImportedPlayerAnimationHeader* pose = punching ? ready[this->combo] : &gPlayerAnim_pz_cutterwaitanim;
    finish(this, play, p);
    this->base.action = FORM_ACTION_FIN_AIM;
    p->upperLimbRot = p->headLimbRot = (Vec3s){0};
    p->upperLimbYawSecondary = 0;
    p->actor.focus.rot.x = 0;
    p->actor.focus.rot.y = p->actor.shape.rot.y;
    this->base.aiming = 0;
    this->base.aimYaw = p->actor.shape.rot.y;
    this->base.aimPitch = 0;
    this->base.meleePose = pose;
    this->base.meleeFrame = this->poseTime = 0;
    this->finChangeFrame = 0.f;
    this->base.zoraFinFrame = 0.f;
    this->base.zoraFinArmed = 1;
    return 1;
}

static int zoraBarrier(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    int swimming = OotForm_ZoraSwimming() || ((p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
        !(gOotFormZoraSink && (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND)));
    int active = (input->cur.button & R_TRIG) && (swimming || (input->cur.button & B_BUTTON));
    s16 available = comboIsChateauActive() ? 16 : gSave.info.playerData.magic;
    s16 target = active && gSave.info.playerData.isMagicAcquired && gSaveContext.magicState == MAGIC_STATE_IDLE ?
        MIN(available, 16) * 255 / 16 : 0;
    int previousAlpha = this->base.barrierAlpha;
    Math_StepToS(&this->base.barrierAlpha, target, 50);
    u16 barrierSfx;
    if ((previousAlpha || this->base.barrierAlpha) && comboEnemySfxId(0x09af - SFX_FLAG, &barrierSfx))
        Player_PlaySfx(p, barrierSfx);
    if (target && this->base.action != FORM_ACTION_ZORA_BARRIER)
    {
        finish(this, play, p);
        this->base.action = FORM_ACTION_ZORA_BARRIER;
        this->holdB = 0;
    }
    else if (!target && this->base.action == FORM_ACTION_ZORA_BARRIER)
    {
        finish(this, play, p);
    }
    if (this->base.barrierAlpha)
    {
        if (!previousAlpha)
        {
            for (unsigned i = 0; i < 2 && gSave.info.playerData.magic > 0; ++i)
                Magic_Decrement();
            this->barrierMagicTimer = 10;
        }
        if (--this->barrierMagicTimer == 0)
        {
            if (gSave.info.playerData.magic > 0)
                Magic_Decrement();
            this->barrierMagicTimer = 10;
        }
        flashFormMagic(this);
    }
    else if (previousAlpha)
        resetFormMagic(this, play);
    return target != 0;
}

void Form_SweepArmFin(FormCombatActor* combat, PlayState* play, Player* p, int right)
{
    static Vec3f tips[3] = { {-2500,1400,1100}, {-2900,1000,1500}, {-2100,1800,700} };
    static Vec3f bases[3] = { {900,300,100}, {1300,700,-300}, {500,-100,500} };
    FormStrike* this = (FormStrike*)combat;
    if (combat->action == FORM_ACTION_PUNCH_LEFT + right && !this->recovering &&
        this->punchHitFrame <= kPunches[1][right].lastHit)
        sweepMelee(this, play, p, tips, bases);
}

static void drawZoraBarrier(FormCombatActor* combat, PlayState* play, u8* object, u32 oldSegment, int swimming)
{
    if (!combat->barrierAlpha)
        return;
    FormZoraSwimState* state = combat->swimState;
    if (!swimming && state && (state->phase == FORM_SWIM_FAST || state->phase == FORM_SWIM_AIR ||
        (state->phase == FORM_SWIM_START && state->frame >= 13.f)))
        return;
    int alpha = combat->barrierAlpha;
    Vtx* vertices = (Vtx*)(object + 0x11210);
    const u8* vertexAlpha = object + 0x11710;
    for (int i = 0; i < 80; ++i)
        vertices[i].v.cn[3] = (vertexAlpha[i] * alpha) >> 8;

    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_XLU_DISP++, 6, object);
    AnimatedMat_DrawXlu(play, (AnimatedMaterial*)(object + 0x12a80));
    Matrix_Push();
    Matrix_RotateXS(swimming ? -0x8000 : -0x4000, MTXMODE_APPLY);
    Matrix_Translate(0.f, 0.f, swimming ? -4000.f : -1800.f, MTXMODE_APPLY);
    f32 scale = alpha * (10.f / 51.f);
    Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
    gSPDisplayList(POLY_XLU_DISP++, 0x06011760);
    gSPSegment(POLY_XLU_DISP++, 6, oldSegment);
    Matrix_Pop();
    CLOSE_DISPS();
}

#include "form_combat/punch_draw.h"
#include "form_combat/player_actions.h"

static void updateFormInput(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    if (findItemAction(play, ACTOR_OOT_ZORA_FIN, -1))
        this->finsInFlight = 1;
    if (input->cur.button & B_BUTTON)
    {
        if (this->holdB < 30)
            ++this->holdB;
    }
    else
        this->holdB = 0;
    int onFloor = !OotForm_ZoraSwimming() &&
        (!(p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) ||
         (gOotFormZoraSink && (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND)));
    int kick = this->base.action == FORM_ACTION_ZORA_JUMPKICK ||
        this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND ||
        (!OotForm_ZoraSwimming() && gOotFormZoraSink &&
         p->actionFunc == OverlayAddr(0x808421c8));
    if (!zoraBarrier(this, play, p, input))
    {
        if ((input->cur.button & R_TRIG) && onFloor)
        {
            finish(this, play, p);
            this->base.aiming = 0;
        }
        else
        {
            int finAction = this->finsInFlight || this->base.action == FORM_ACTION_FIN_AIM ||
                this->base.action == FORM_ACTION_FIN_THROW || this->base.action == FORM_ACTION_FIN_CATCH;
            int fins = (onFloor || finAction) && zoraFins(this, play, p, input);
            if (!fins && (onFloor || kick) && !zoraJumpKick(this, play, p, input) &&
                !this->finsInFlight && !zoraFinChange(this, play, p, input))
                punch(this, play, p, input);
        }
    }
}

static void afterFormMovement(FormStrike* this, PlayState* play, Player* p)
{
    updateZoraKickIdle(this, p);
    updateZoraKickAction(this, play, p);
    FormCombatActor* combat = &this->base;
    if (combat->barrierAlpha)
        registerZoraBarrier(this, play, p);
    if (p->equippedItemAction != PLAYER_IA_NONE)
        combat->zoraFinArmed = 0;
    if (combat->action == FORM_ACTION_ZORA_JUMPKICK || combat->action == FORM_ACTION_ZORA_JUMPKICK_LAND)
    {
        if (Config_Flag(CFG_OOT_AIR_PHYSICS_MM))
        {
            this->zoraKickSpeed = p->speedXZ;
            return;
        }
        if (combat->action == FORM_ACTION_ZORA_JUMPKICK && (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND))
            landZoraJumpKick(this, play, p);
        else
            advanceZoraKickPose(this, play, p);
        p->yaw = p->actor.world.rot.y = p->actor.shape.rot.y = this->zoraKickYaw;
        p->speedXZ = p->actor.speed = this->zoraKickSpeed;
        if (combat->action == FORM_ACTION_ZORA_JUMPKICK)
            p->actor.gravity = -0.8f;
    }
}

static s32 zoraParallelCamera(Camera* camera, s16 view)
{
    sHeight = 68.f;
    return updateParallel(camera, view);
}

static s16 formMovementCameraMode(FormCombatActor* combat, Camera* camera, s16 mode)
{
    Player* p = GET_PLAYER(camera->play);
    FormTravelCamera travel = { .mode = mode };
    int field = fieldCamera(camera);
    int water = camera->setting == CAM_SET_NORMAL3;
    int active = followCamera(camera, p);
    int moving = movementCameraMode(mode);
    if (active && (field || water) && (moving || travel.mode == 2 || travel.mode == 4))
    {
        if (combat->swimState)
        {
            const FormZoraSwimState* swim = combat->swimState;
            travel.swimAir = swim->phase == FORM_SWIM_AIR;
            int dash = swim->phase == FORM_SWIM_FAST || (swim->phase == FORM_SWIM_START && swim->frame >= 13.f);
            if (dash || (water && travel.swimAir))
            {
                travel.update = Form_UpdateSwimCamera;
                travel.view = dash ? SWIM_CAM_DASH : SWIM_CAM_BREACH;
                sSwim.bank = swim->bank;
            }
            else if (water && !p->focusActor && moving && !combat->aiming)
            {
                s16 aimMode = Form_AimCameraMode(combat, camera, travel.mode);
                travel.aimResolved = 1;
                if (aimMode == travel.mode)
                {
                    travel.engineMode = !!(p->stateFlags1 & (PLAYER_STATE1_PARALLEL | PLAYER_STATE1_LOCK_ON_FORCED_TO_RELEASE));
                    travel.update = travel.engineMode ? zoraParallelCamera : Form_UpdateSwimCamera;
                    travel.view = travel.engineMode ? 4 : SWIM_CAM_SURFACE;
                }
                else
                {
                    travel.mode = aimMode;
                }
            }
        }
    }
    return applyTravelCamera(combat, camera, travel);
}

static void combatLimb(FormCombatActor* combat, Player* p, int limb, Gfx** dl, Vec3f* pos, Vec3s* rot)
{
    Form_AimLimb(combat, p, limb, dl, pos, rot);
    Form_ZoraLimb(combat, p, limb, dl, pos, rot);
}

static void drawFormAttack(FormStrike* this, PlayState* play, Player* p, int limb)
{
    Form_DrawZoraFins(&this->base, play, p, limb);
    drawPunch(this, play, p, limb);
}

static void combatInput(Actor* actor, PlayState* play, Player* p, Input* input);

static void zoraCombatInput(Actor* actor, PlayState* play, Player* p, Input* input)
{
    FormStrike* this = (FormStrike*)actor;
    updateZoraKickIdle(this, p);
    updateZoraKickAction(this, play, p);
    combatInput(actor, play, p, input);
    updateZoraKickIdle(this, p);
    updateZoraKickAction(this, play, p);
}

static void initForm(FormStrike* this)
{
    this->base.input = zoraCombatInput;
    this->base.waterOwnsAction = Form_ZoraWaterOwnsAction;
    this->base.waterEffects = Form_ZoraWaterEffects;
    this->base.drawBarrier = drawZoraBarrier;
    this->base.updateZoraSwim = Form_UpdateZoraSwim;
    this->base.afterZoraSwim = Form_AfterZoraSwim;
    this->base.cameraMode = formMovementCameraMode;
    this->base.aimLimb = combatLimb;
}

static void updateFormEffects(FormStrike* this, PlayState* play)
{
    Form_ZoraEffectsUpdate(play, GET_PLAYER(play), &this->base);
}

#include "form_combat/controller.h"
