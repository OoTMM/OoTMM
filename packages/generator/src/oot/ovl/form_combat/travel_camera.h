#ifndef OOT_FORM_COMBAT_TRAVEL_CAMERA_H
#define OOT_FORM_COMBAT_TRAVEL_CAMERA_H

typedef struct {
    const s16* data;
    s32 (*update)(Camera*, s16);
    s16 view;
    s16 engineMode;
    int swimAir;
    int aimResolved;
    s16 mode;
} FormTravelCamera;

#if FORM_MASK == ITEM_OOT_FORM_GORON
/* Only the Goron roll overrides the native Normal1 eye and bank. */
static s16 sTravelYawDelta;

static struct {
    int idle;
    f32 distance, speed, radialRate, pitchRate, yawRate;
    Vec3f at;
} sMovementView;

static s16 flowerCameraStep(s16 target, s16 current, f32 rate, int threshold)
{
    s16 diff = target - current;
    return ABS(diff) >= threshold ? current + (s16)(diff / rate + .5f) : target;
}

static f32 flowerAttenuation(f32 range, f32 x)
{
    f32 d = fabsf(x);
    if (d > range) return 1.f;
    if (d < .6f * range) return SQ(x) * .6f / SQ(.6f * range);
    return 1.f - SQ(range - d) * .4f / SQ(.4f * range);
}

static f32 flowerCameraLerp(f32 from, f32 to, f32 scale, f32 threshold)
{
    return fabsf(to - from) >= threshold ? from + (to - from) * scale : to;
}

static Vec3f formMovementNormalEye(Vec3f* at, VecSphGeo* eye, VecSphGeo* old)
{
    Camera* cam = gOotMovementCamera;
    f32 ratio = cam->speedRatio;
    f32 acceleration = MAX(0.f, (cam->xzSpeed - sMovementView.speed) * .2f);
    f32 accelWeight = MIN(1.f, SQ(acceleration));
    f32 normalized = Player_GetHeight((Player*)cam->focalActor) * .8f + 13.6f;
    const s16* data = gOotMovementCameraData;
    int jump = data == sGoronJumpCamera;
    f32 minDist = 1.6f * normalized;
    f32 maxDist = (jump ? 4.f : 2.55f) * normalized;
    sMovementView.speed = cam->xzSpeed;
    if (ratio < .01f || sMovementView.idle > 1200)
        sMovementView.idle = MAX(-1200, sMovementView.idle - 1);
    else
        sMovementView.idle = 1200;
    f32 minAt = flowerCameraLerp(sMovementView.at.y, cam->playerGroundY + 10.f, cam->atLERPStepScale, .2f);
    at->y = MAX(at->y, minAt);
    f32 actual = Math_Vec3f_DistXYZ(at, &cam->eyeNext);
    f32 target = CLAMP(actual, minDist, maxDist);
    if (sMovementView.idle < 0) {
        target = 115.f;
        sMovementView.radialRate = flowerCameraLerp(sMovementView.radialRate, 1000.f, .5f, .1f);
    } else if (actual > 1.2f * maxDist) {
        sMovementView.radialRate = MAX(10.f, 20.f * maxDist / actual);
    } else {
        sMovementView.radialRate = flowerCameraLerp(sMovementView.radialRate, target == actual ? 1.f : 20.f, .5f, .1f);
    }
    sMovementView.distance = flowerCameraLerp(sMovementView.distance, target, 1.f / sMovementView.radialRate, .1f);
    cam->dist = eye->r = sMovementView.distance;
    Vec3f offset = cam->playerToAtOffset;
    offset.y -= Player_GetHeight((Player*)cam->focalActor) + (jump ? -.1f : .5f) * normalized;
    f32 separation = sqrtf(SQ(offset.x) + SQ(offset.y) + SQ(offset.z));
    f32 smoothing = .5f * (ratio + MIN(1.f, separation / (minDist + maxDist)));
    sMovementView.yawRate = flowerCameraLerp(sMovementView.yawRate, data[8] * (1.f - .7f * accelWeight), smoothing, .1f);
    int movingJump = jump && ratio > .01f;
    sMovementView.pitchRate = flowerCameraLerp(sMovementView.pitchRate, movingJump ? 100.f : 16.f, movingJump ? .5f : .2f, .1f);

    eye->yaw = old->yaw;
    eye->pitch = old->pitch;
    if (ratio > .1f || sMovementView.idle > 1200) {
        s16 direction = Math_Atan2S(cam->playerPosDelta.z, cam->playerPosDelta.x);
        s16 diff = direction - (s16)(old->yaw + 0x8000);
        f32 x = cam->xzSpeed > .001f ? (s16)(diff + 0x8000) / 32768.f : .3f;
        f32 weight = flowerAttenuation(.4f, x);
        weight += (1.f - weight) * accelWeight;
        eye->yaw += (s16)(diff * weight * flowerAttenuation(.5f, ratio) / MAX(1.f, sMovementView.yawRate));
        s16 slope = *(s16*)(cam->unk_000 + 0x48);
        s16 pitch = (s16)(data[6] * (32768.f / 180.f) + .5f) - (slope > 0 ? (s16)(Math_CosS(slope) * slope) : slope);
        f32 step = ABS(pitch) < ABS(old->pitch) ? 3.f : flowerAttenuation(.8f, 1.f - ABS(old->pitch) / 14500.f);
        if (step > 0.f)
            eye->pitch = flowerCameraStep(pitch, old->pitch, MAX(1.f, sMovementView.pitchRate) / step, 5);
        eye->pitch = CLAMP(eye->pitch, -14000, 14000);
    }
    sTravelYawDelta = Math_Atan2S(cam->eye.z - sMovementView.at.z, cam->eye.x - sMovementView.at.x) - eye->yaw;
    return ((Vec3f (*)(Vec3f*, VecSphGeo*))0x800359a8)(at, eye);
}

static s16 travelAngle(Camera* camera, s16 previous, s16 pitchTarget, s16 geometryPitch)
{
    f32 turn = Math_SinS(sTravelYawDelta);
    s16 target = turn * turn * turn * 10000.f + (Rand_ZeroOne() - .5f) * 500.f * camera->speedRatio;
    return flowerCameraStep(target, camera->roll, 10.f, 5);
}
#endif

static s32 (*sTravelCameraAction)(Camera*, s16);

static u32 sTravelCameraFrame;

#if FORM_MASK != ITEM_OOT_FORM_GORON
static s32 runTravelCamera(Camera* camera, s16 view, s32 (*nativeUpdate)(Camera*))
{
    Player* player = GET_PLAYER(camera->play);
    if (sTravelCameraFrame != camera->play->gameplayFrames || player->csAction ||
        camera != GET_ACTIVE_CAM(camera->play) || camera->focalActor != &player->actor) {
        camera->animState = 0;
        gOotMovementCamera = NULL;
        gOotMovementCameraUpdate = NULL;
        return nativeUpdate(camera);
    }
    return Form_RunTravelCamera(camera, view, sTravelCameraAction);
}
#endif

static int fieldCamera(Camera* camera)
{
    return camera->setting == CAM_SET_NORMAL0 || camera->setting == CAM_SET_NORMAL1 ||
        camera->setting == CAM_SET_NORMAL2 || camera->setting == CAM_SET_NORMAL4 ||
        camera->setting == CAM_SET_DUNGEON0 || camera->setting == CAM_SET_DUNGEON1 || camera->setting == CAM_SET_DUNGEON2;
}

static int movementCameraMode(s16 mode)
{
    return mode == 0 || mode == 1 || mode == 13 || mode == 16 || mode == 18;
}

static int followCamera(Camera* camera, Player* p)
{
    return camera == GET_ACTIVE_CAM(camera->play) && camera->focalActor == &p->actor && !p->csAction;
}

static s16 applyTravelCamera(FormCombatActor* combat, Camera* camera, FormTravelCamera travel)
{
    int changed = gOotMovementCameraData != travel.data || sTravelCameraAction != travel.update ||
        gOotMovementView != travel.view || gOotMovementCameraSetting != camera->setting;
    if ((gOotMovementCamera == camera && changed) || ((travel.data || travel.update) && gOotMovementCamera != camera))
        camera->animState = 0;
#if FORM_MASK == ITEM_OOT_FORM_GORON
    if (travel.data && (changed || gOotMovementCamera != camera)) {
        sMovementView.idle = 1300;
        sMovementView.speed = camera->xzSpeed;
        sMovementView.pitchRate = MAX(1.f, camera->pitchUpdateRateInv);
        sMovementView.radialRate = MAX(1.f, camera->rUpdateRateInv);
        sMovementView.yawRate = MAX(1.f, camera->yawUpdateRateInv);
        sMovementView.distance = camera->dist;
    }
    sMovementView.at = camera->at;
    gOotTravelAngle = travel.data ? travelAngle : NULL;
    gOotMovementEye = travel.data ? formMovementNormalEye : NULL;
#else
    gOotTravelAngle = NULL;
    gOotMovementEye = NULL;
#endif
    gOotMovementCameraData = travel.data;
    sTravelCameraFrame = camera->play->gameplayFrames;
    sTravelCameraAction = travel.update;
#if FORM_MASK == ITEM_OOT_FORM_GORON
    gOotMovementCameraUpdate = NULL;
#else
    gOotMovementCameraUpdate = travel.update ? runTravelCamera : NULL;
#endif
    gOotMovementView = travel.view;
    gOotMovementCamera = travel.data || travel.update ? camera : NULL;
    if (gOotMovementCamera) {
        gOotMovementCameraSetting = camera->setting;
        gOotMovementCameraMode = travel.engineMode;
        return travel.engineMode;
    }
    if (travel.swimAir && Camera_CheckValidMode(camera, 16))
        return 16;
    return travel.aimResolved ? travel.mode : Form_AimCameraMode(combat, camera, travel.mode);
}

#endif
