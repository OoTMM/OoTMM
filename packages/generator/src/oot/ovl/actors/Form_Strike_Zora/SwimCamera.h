#ifndef OOT_ACTORS_FORM_STRIKE_ZORA_SWIMCAMERA_H
#define OOT_ACTORS_FORM_STRIKE_ZORA_SWIMCAMERA_H

#include "form_combat/camera_swing.h"

f32 Camera_LERPCeilF(f32 target, f32 current, f32 scale, f32 threshold);
s16 Camera_LERPCeilS(s16 target, s16 current, f32 scale, s16 threshold);
void Camera_LERPCeilVec3f(Vec3f* target, Vec3f* current, f32 vertical, f32 planar, f32 threshold);
f32 Camera_CalcSlopeYAdj(Vec3f* normal, s16 playerYaw, s16 cameraYaw, f32 distance);
extern s32 sCameraInterfaceField;
extern s32 sUpdateCameraDirection;

enum {
    SWIM_CAM_EYE_UNDERWATER = 1 << 8,
    SWIM_DISTORTION_WEAK = 1 << 1,
    SWIM_DISTORTION_FISHING = 1 << 4,
};

typedef enum {
    SWIM_CAM_SURFACE,
    SWIM_CAM_DASH,
    SWIM_CAM_BREACH,
    SWIM_CAM_CEILING,
    SWIM_CAM_FLOOR,
    SWIM_CAM_DEEP
} SwimCameraMode;

typedef struct {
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

static struct {
    FormCameraSwing swing;
    SwimCameraMode mode;
    s16 distanceTimer;
    s16 ceilingTimer;
    s16 flags;
    s16 bank;
} sSwim;

/* MM's camera angle conversion rounds before truncating to a binary angle. */
static s16 swimCameraAngle(f32 degrees)
{
    return TRUNCF_BINANG(degrees * (65535.f / 360.f) + .5f);
}

/* Play_UpdateWaterCamera / Distortion_Update. OoT sets its own view targets
 * inside Camera_Update, so supply MM's targets after that update. */
static void swimDistortion(Camera* camera)
{
    gFormAttackDistortion = NULL;
    if (!(camera->stateFlags & SWIM_CAM_EYE_UNDERWATER))
        return;

    View* view = &camera->play->view;
    if (!(camera->distortionFlags & (SWIM_DISTORTION_WEAK | SWIM_DISTORTION_FISHING))) {
        /* OoT decrements the timer before dispatch and sets the steady
         * underwater flag on the frame after the timer reaches zero. */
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

    /* MM restarts both phases every frame. The signed swim bank controls
     * the direction and amplitude of the distortion during a turn. */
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
    if (depth < 50.f) {
        s16 x, y;
        Actor_GetScreenPos(camera->play, camera->focalActor, &x, &y);
        f32 screen = MIN(1.f, ABS(y - 120) / 60.f);
        f32 delta = camera->focalActor->focus.pos.y - surfaceY;
        f32 limit = depth < 0.f ? 50.f : (1.f - depth / 50.f) * 50.f;
        offset.y -= CLAMP(delta, -limit, limit) * screen * screen;
    } else {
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
    if (distance / far > 1.2f) {
        camera->rUpdateRateInv = MAX(10.f, 20.f / (distance / far));
    } else {
        f32 rate = distance == target ? (sSwim.distanceTimer ? 20.f : 1.f) : (sSwim.distanceTimer ? 10.f : 20.f);
        camera->rUpdateRateInv = Camera_LERPCeilF(rate, camera->rUpdateRateInv, .5f, .1f);
    }
    return Camera_LERPCeilF(target, camera->dist, 1.f / camera->rUpdateRateInv, .1f);
}

static s32 Form_UpdateSwimCamera(Camera* camera, s16 view)
{
    Actor* actor = camera->focalActor;
    /* MM's Jump3 measures against the water box at the player. OoT's
     * waterYPos can instead come from the water box containing the eye. */
    WaterBox* water;
    Vec3f* pos = &camera->focalActorPosRot.pos;
    f32 surfaceY = pos->y;
    if (!WaterBox_GetSurface1(camera->play, &camera->play->colCtx, pos->x, pos->z, &surfaceY, &water))
        surfaceY = pos->y;
    f32 depth = surfaceY - camera->eye.y;
    int reload = camera->animState == 0 || camera->animState == 10 || camera->animState == 20;
    if (reload) {
        sSwim.mode = view;
        sSwim.ceilingTimer = 0;
    }
    if (view == SWIM_CAM_SURFACE) {
        if ((actor->bgCheckFlags & BGCHECKFLAG_CEILING) || sSwim.ceilingTimer) {
            if (sSwim.mode != SWIM_CAM_CEILING) {
                sSwim.mode = SWIM_CAM_CEILING;
                sSwim.ceilingTimer = 10;
            }
        } else if (depth < 50.f) {
            sSwim.mode = SWIM_CAM_SURFACE;
        } else if (fabsf(camera->focalActorPosRot.pos.y - camera->playerGroundY) < 11.f) {
            sSwim.mode = SWIM_CAM_FLOOR;
        } else if (depth > 250.f) {
            sSwim.mode = SWIM_CAM_DEEP;
        }
    }
    if (sSwim.ceilingTimer)
        --sSwim.ceilingTimer;
    const SwimCameraPreset* preset = &sPresets[sSwim.mode];
    sCameraInterfaceField = preset->flags;
    if (reload) {
        if (!camera->animState)
            sSwim.flags = 0x1000;
        sSwim.swing = (FormCameraSwing){ .rate = preset->yawRate };
        sSwim.distanceTimer = 10;
        ++camera->animState;
    } else if (sSwim.distanceTimer) {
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
    if (preset->flags & 0x80) {
        f32 limit = Player_CameraRunSpeedLimit((Player*)actor);
        f32 speed = sqrtf(SQ(camera->playerPosDelta.x) + SQ(camera->playerPosDelta.z));
        camera->yOffsetUpdateRate = Camera_LERPCeilF(.01f, camera->yOffsetUpdateRate, yawScale, .0001f);
        camera->speedRatio = limit > 0.f ? MIN(1.8f, (speed / limit) / limit) : 0.f;
        pitchScale = camera->speedRatio * .2f;
    } else {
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
    if (sSwim.swing.state == 1) {
        next.yaw = Camera_LERPCeilS(sSwim.swing.yaw, oldNext.yaw, 1.f / camera->yawUpdateRateInv, 5);
        next.pitch = Camera_LERPCeilS(sSwim.swing.pitch, oldNext.pitch, 1.f / camera->yawUpdateRateInv, 5);
    } else {
        s16 targetPitch = swimCameraAngle(preset->pitch);
        s16 yawDelta = camera->focalActorPosRot.rot.y - (s16)(oldNext.yaw + 0x8000);
        f32 turn = camera->xzSpeed > .001f ? (s16)(yawDelta + 0x8000) / 32768.f : .3f;
        f32 weight = attenuation(preset->yawRange * .01f, turn) * attenuation(.5f, camera->speedRatio);
        next.yaw = oldNext.yaw + (s16)(yawDelta * weight / camera->yawUpdateRateInv);
        if (preset->flags & 0x88) {
            f32 moving = MIN(1.f, camera->speedRatio * 1.3f);
            f32 step = 1.f / ((camera->pitchUpdateRateInv + 1.f) - camera->pitchUpdateRateInv * moving);
            next.pitch = Camera_LERPCeilS(next.pitch * moving + targetPitch * (1.f - moving), oldNext.pitch, step, 5);
        } else {
            f32 step = ABS(targetPitch) < ABS(oldNext.pitch) ? 3.f : attenuation(.8f, 1.f - ABS(oldNext.pitch) / 14500.f);
            next.pitch = Camera_LERPCeilS(targetPitch, oldNext.pitch, step / camera->pitchUpdateRateInv, 5);
        }
    }
    next.pitch = CLAMP(next.pitch, -5460, 14500);
    camera->eyeNext = Camera_AddVecGeoToVec3f(&camera->at, &next);
    if (camera->status == CAM_STATUS_ACTIVE) {
        Form_CameraSwingUpdate(camera, &next, &oldEye, units * preset->minDistance, preset->yawRate, &sSwim.swing, &sSwim.flags);
        camera->inputDir = (Vec3s){ -oldEye.pitch, oldEye.yaw + 0x8000, 0 };
        if (view == SWIM_CAM_DASH || view == SWIM_CAM_BREACH)
            gFormAttackDistortion = swimDistortion;
    } else {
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

#endif
