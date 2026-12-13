#ifndef OOT_FORM_COMBAT_PARALLEL_CAMERA_H
#define OOT_FORM_COMBAT_PARALLEL_CAMERA_H

#include <combo/oot/form_combat.h>
#include <combo/camera.h>
#include "camera_swing.h"

#define DEG_TO_CAMERA_ANGLE(x) ((s16)((x) * (65535.f / 360.f) + .5f))

f32 Math_FTanF(f32 radians);
f32 Math_FAtan2F(f32 y, f32 x);
f32 OLib_Vec3fDistXZ(Vec3f* a, Vec3f* b);

Vec3f OLib_Vec3fDistNormalize(Vec3f* from, Vec3f* to);
VecSphGeo OLib_Vec3fToVecGeo(Vec3f* vector);
extern s32 sCameraInterfaceField;
extern s32 sUpdateCameraDirection;

static s16 sSlopePitch, sTurnTimer, sHoldTimer, sYaw;
static f32 sGroundY, sScreenLimit, sHeight;

static f32 clampDistance(f32 value, f32 limit)
{
    return CLAMP(value, -limit, limit);
}

static f32 stepF(f32 target, f32 cur, f32 stepScale, f32 minDiff)
{
    f32 diff = target - cur;
    f32 step = diff * stepScale;

    return (fabsf(diff) >= minDiff) ? cur + step : target;
}

static s16 stepS(s16 target, s16 cur, f32 stepScale, s16 minDiff)
{
    s16 diff = target - cur;
    s16 step = diff * stepScale + 0.5f;

    return (ABS(diff) >= minDiff) ? cur + step : target;
}

static void stepVector(Vec3f* target, Vec3f* cur, f32 xzStepScale, f32 yStepScale, f32 minDiff)
{
    cur->x = stepF(target->x, cur->x, xzStepScale, minDiff);
    cur->y = stepF(target->y, cur->y, yStepScale, minDiff);
    cur->z = stepF(target->z, cur->z, xzStepScale, minDiff);
}

static void setAtOffset(Camera* camera, Vec3f* focalActorPos)
{
    camera->playerToAtOffset.x = camera->at.x - focalActorPos->x;
    camera->playerToAtOffset.y = camera->at.y - focalActorPos->y;
    camera->playerToAtOffset.z = camera->at.z - focalActorPos->z;
}

static s32 lineInfo(Camera* camera, Vec3f* from, FormCameraCollision* to)
{
    CollisionPoly* floorPoly;
    Vec3f toNewPos;
    Vec3f fromToNorm;

    if (BgCheck_CameraLineTest1(&camera->play->colCtx, from, &to->pos, &toNewPos, &to->poly, 1, 1, 1, -1,
                                &to->bgId))
    {
        floorPoly = to->poly;
        to->normal.x = COLPOLY_GET_NORMAL(floorPoly->normal.x);
        to->normal.y = COLPOLY_GET_NORMAL(floorPoly->normal.y);
        to->normal.z = COLPOLY_GET_NORMAL(floorPoly->normal.z);
        to->pos = toNewPos;

        return to->bgId + 1;
    }

    fromToNorm = OLib_Vec3fDistNormalize(from, &to->pos);
    to->normal.x = -fromToNorm.x;
    to->normal.y = -fromToNorm.y;
    to->normal.z = -fromToNorm.z;

    return 0;
}

static f32 floorLayer(Camera* camera, Vec3f* norm, Vec3f* pos, s32* bgId)
{
    CollisionPoly* floorPoly;
    CollisionContext* colCtx = &camera->play->colCtx;
    f32 floorY;

    if (camera->focalActor != NULL)
    {
        floorY = BgCheck_EntityRaycastDown5(camera->play, &camera->play->colCtx, &floorPoly, bgId,
                                               camera->focalActor, pos);
    }
    else
    {
        floorY = BgCheck_CameraRaycastDown2(colCtx, &floorPoly, bgId, pos);
    }

    if ((floorY == BGCHECK_Y_MIN) ||
        ((camera->playerGroundY < floorY) && !(COLPOLY_GET_NORMAL(floorPoly->normal.y) > 0.5f)))
    {
        norm->x = 0.0f;
        norm->y = 1.0f;
        norm->z = 0.0f;
        floorY = BGCHECK_Y_MIN;
    }
    else
    {
        norm->x = COLPOLY_GET_NORMAL(floorPoly->normal.x);
        norm->y = COLPOLY_GET_NORMAL(floorPoly->normal.y);
        norm->z = COLPOLY_GET_NORMAL(floorPoly->normal.z);
    }

    return floorY;
}

static s16 slopePitch(Camera* camera, s16 viewYaw, s16 shouldInit)
{
    static f32 sFloorYNear;
    static f32 sFloorYFar;
    static FormCameraCollision sFarColChk;
    Vec3f focalActorPos;
    Vec3f nearPos;
    Vec3f floorNorm;
    f32 checkOffsetY;
    s16 pitchNear;
    s16 pitchFar;
    f32 floorYDiffFar;
    f32 viewForwardsUnitX = Math_SinS(viewYaw);
    f32 viewForwardsUnitZ = Math_CosS(viewYaw);
    s32 bgId;
    f32 nearDist;
    f32 farDist;
    f32 floorYDiffNear;
    f32 focalActorHeight = sHeight;

    checkOffsetY = focalActorHeight * 1.2f;
    nearDist = focalActorHeight * 1.0f;
    farDist = focalActorHeight * 2.5f;

    focalActorPos.x = camera->focalActorPosRot.pos.x;
    focalActorPos.y = camera->playerGroundY + checkOffsetY;
    focalActorPos.z = camera->focalActorPosRot.pos.z;

    nearPos.x = focalActorPos.x + (nearDist * viewForwardsUnitX);
    nearPos.y = focalActorPos.y;
    nearPos.z = focalActorPos.z + (nearDist * viewForwardsUnitZ);

    if (shouldInit || ((camera->play->state.frameCount % 2) == 0))
    {
        sFarColChk.pos.x = focalActorPos.x + (farDist * viewForwardsUnitX);
        sFarColChk.pos.y = focalActorPos.y;
        sFarColChk.pos.z = focalActorPos.z + (farDist * viewForwardsUnitZ);

        lineInfo(camera, &focalActorPos, &sFarColChk);

        if (shouldInit)
        {
            sFloorYNear = sFloorYFar = camera->playerGroundY;
        }
    }
    else
    {
        farDist = OLib_Vec3fDistXZ(&focalActorPos, &sFarColChk.pos);

        sFarColChk.pos.x += sFarColChk.normal.x * 5.0f;
        sFarColChk.pos.y += sFarColChk.normal.y * 5.0f;
        sFarColChk.pos.z += sFarColChk.normal.z * 5.0f;

        if (nearDist > farDist)
        {
            nearDist = farDist;
            sFloorYNear = sFloorYFar = floorLayer(camera, &floorNorm, &sFarColChk.pos, &bgId);
        }
        else
        {
            sFloorYNear = floorLayer(camera, &floorNorm, &nearPos, &bgId);
            sFloorYFar = floorLayer(camera, &floorNorm, &sFarColChk.pos, &bgId);
        }

        if (sFloorYNear == BGCHECK_Y_MIN)
        {
            sFloorYNear = camera->playerGroundY;
        }

        if (sFloorYFar == BGCHECK_Y_MIN)
        {
            sFloorYFar = sFloorYNear;
        }
    }

    floorYDiffNear = (sFloorYNear - camera->playerGroundY) * 0.8f;
    floorYDiffFar = (sFloorYFar - camera->playerGroundY) * (20.0f * 0.01f);

    pitchNear = DEG_TO_CAMERA_ANGLE(RAD_TO_DEG(Math_FAtan2F(floorYDiffNear, nearDist)));
    pitchFar = DEG_TO_CAMERA_ANGLE(RAD_TO_DEG(Math_FAtan2F(floorYDiffFar, farDist)));

    return pitchNear + pitchFar;
}

static f32 atLerp(Camera* camera, f32 maxLerpScale)
{
    f32 ret;

    if (camera->atLERPStepScale < 0.12f)
    {
        ret = 0.12f;
    }
    else if (camera->atLERPStepScale >= maxLerpScale)
    {
        ret = maxLerpScale;
    }
    else
    {
        ret = 1.1f * camera->atLERPStepScale;
    }

    return ret;
}

static f32 slopeY(Vec3f* floorNorm, s16 playerYRot, s16 eyeAtYaw, f32 adjAmt)
{
    f32 tmp;
    VecSphGeo floorNormGeo;

    floorNormGeo = OLib_Vec3fToVecGeo(floorNorm);

    tmp = Math_CosS(floorNormGeo.pitch) * Math_CosS(playerYRot - floorNormGeo.yaw);

    return (fabsf(tmp) * adjAmt) * Math_CosS(playerYRot - eyeAtYaw);
}

static s32 atDefault(Camera* camera, VecSphGeo* eyeAtDir, f32 yOffset, s16 calcSlope)
{
    Vec3f* at = &camera->at;
    Vec3f playerToAtOffsetTarget;
    Vec3f atTarget;

    typeof(camera->focalActorPosRot)* focalActorPosRot = &camera->focalActorPosRot;
    f32 focalActorHeight = sHeight;

    playerToAtOffsetTarget.y = focalActorHeight + yOffset;
    playerToAtOffsetTarget.x = 0.0f;
    playerToAtOffsetTarget.z = 0.0f;

    if (calcSlope)
    {
        playerToAtOffsetTarget.y -= clampDistance(
            slopeY(&camera->floorNorm, focalActorPosRot->rot.y, eyeAtDir->yaw, 25.0f), focalActorHeight);
    }

    stepVector(&playerToAtOffsetTarget, &camera->playerToAtOffset, camera->xzOffsetUpdateRate,
                                 camera->yOffsetUpdateRate, 0.1f);

    atTarget.x = focalActorPosRot->pos.x + camera->playerToAtOffset.x;
    atTarget.y = focalActorPosRot->pos.y + camera->playerToAtOffset.y;
    atTarget.z = focalActorPosRot->pos.z + camera->playerToAtOffset.z;

    if (atTarget.y < (camera->playerGroundY + 10.0f))
    {
        atTarget.y = camera->playerGroundY + 10.0f;
    }

    stepVector(&atTarget, at, camera->atLERPStepScale, camera->atLERPStepScale, 0.2f);

    return 1;
}

static s32 atScreen(Camera* camera, f32 yOffset, f32* focalActorPosY, f32 deltaYMax)
{
    f32 deltaY;
    Vec3f playerToAtOffsetTarget;
    Vec3f atTarget;

    f32 clampedDeltaY;
    f32 clampedAbsScreenY;
    s16 absScreenPosY;
    s16 screenPosY;
    typeof(camera->focalActorPosRot)* focalActorPosRot = &camera->focalActorPosRot;
    f32 focalActorHeight = sHeight;

    playerToAtOffsetTarget.y = focalActorHeight + yOffset;
    playerToAtOffsetTarget.x = 0.0f;
    playerToAtOffsetTarget.z = 0.0f;

    Actor_GetScreenPos(camera->play, camera->focalActor, &absScreenPosY, &screenPosY);
    screenPosY -= 240 / 2;
    absScreenPosY = ABS(screenPosY);

    deltaY = focalActorPosRot->pos.y - *focalActorPosY;
    clampedDeltaY = clampDistance(deltaY, deltaYMax);

    if (absScreenPosY > (240 / 4))
    {
        absScreenPosY = 240 / 4;
    }

    clampedAbsScreenY = clampDistance(absScreenPosY / (f32)(240 / 4), 1.0f);

    playerToAtOffsetTarget.y -= clampedDeltaY * clampedAbsScreenY * clampedAbsScreenY;
    stepVector(&playerToAtOffsetTarget, &camera->playerToAtOffset, camera->xzOffsetUpdateRate,
                                 camera->yOffsetUpdateRate, 0.1f);

    atTarget.x = focalActorPosRot->pos.x + camera->playerToAtOffset.x;
    atTarget.y = focalActorPosRot->pos.y + camera->playerToAtOffset.y;
    atTarget.z = focalActorPosRot->pos.z + camera->playerToAtOffset.z;
    atTarget.y = MAX(atTarget.y, camera->playerGroundY + 10.0f);

    stepVector(&atTarget, &camera->at, camera->atLERPStepScale, camera->atLERPStepScale, 0.1f);

    return 1;
}

typedef struct
{
    s16 offset, radius, xzLimit, pitch, yawRate, fov, groundLerp, airLerp, interface;
} ParallelPreset;

static const ParallelPreset sParallelPresets[] = {
    { -70, 350, 10, 10, 5, 70, 90, 90, 0x200e },
    { 100, 300, -20, 40, 4, 80, 60, 80, (s16)0xff22 },
    { -50, 280, 40, 10, 15, 60, 100, 80, 0x2003 },
};

static s32 updateParallel(Camera* cam, s16 view)
{
    const ParallelPreset* preset = &sParallelPresets[view - 2];
    Player* p = (Player*)cam->focalActor;
    f32 scale = .8f - (68.f / sHeight) * -.2f;
    f32 radius = preset->radius * .01f * sHeight * scale;
    f32 y = preset->offset * .01f * sHeight * scale;
    VecSphGeo actual = OLib_Vec3fDiffToVecGeo(&cam->at, &cam->eye);
    VecSphGeo previous = OLib_Vec3fDiffToVecGeo(&cam->at, &cam->eyeNext);
    VecSphGeo next;
    s16 pitch = DEG_TO_CAMERA_ANGLE(preset->pitch);
    s32 flight = view == 2, hide = view == 3;
    f32 xzRate = cam->speedRatio * .2f, yRate = cam->speedRatio * .5f;
    s32 nearGround = fabsf(cam->focalActorPosRot.pos.y - cam->playerGroundY) < 11.f ||
                     p->actor.gravity > -.1f || (p->stateFlags1 & PLAYER_STATE1_21);
    s32 airborne = !hide && !nearGround && !(p->stateFlags1 & PLAYER_STATE1_CHARGING_SPIN_ATTACK);
    s32 useWaist = p->stateFlags1 & (PLAYER_STATE1_14 | PLAYER_STATE1_2);
    Vec3f target;

    if (cam->animState == 0 || cam->animState == 10 || cam->animState == 20)
    {
        cam->yOffsetUpdateRate = cam->xzOffsetUpdateRate = .5f;
        sScreenLimit = 200.f;
        if (2.f * radius < cam->dist)
        {
            cam->dist = previous.r = actual.r = 2.f * radius;
            cam->eye = Camera_AddVecGeoToVec3f(&cam->at, &actual);
            cam->eyeNext = cam->eye;
        }
        sSlopePitch = 0;
        sTurnTimer = flight ? 20 : 6;
        sHoldTimer = hide ? 20 : 0;
        sGroundY = cam->focalActorPosRot.pos.y - cam->playerPosDelta.y;
        sCameraInterfaceField = preset->interface;
    }
    cam->animState = 1;
    if (sTurnTimer || hide)
        sYaw = BINANG_ROT180(cam->focalActorPosRot.rot.y);

    cam->rUpdateRateInv = stepF(20.f, cam->rUpdateRateInv, hide ? .5f : yRate, .1f);
    cam->yawUpdateRateInv = stepF(preset->yawRate, cam->yawUpdateRateInv, hide ? .5f : yRate, .1f);
    cam->pitchUpdateRateInv = stepF(hide ? 20.f : 2.f, cam->pitchUpdateRateInv, hide ? .5f : xzRate, .1f);
    cam->yOffsetUpdateRate = stepF(flight ? .1f : .05f, cam->yOffsetUpdateRate, yRate, .0001f);
    cam->xzOffsetUpdateRate = stepF(flight ? .1f : .05f, cam->xzOffsetUpdateRate, xzRate, .0001f);
    cam->fovUpdateRate = stepF(.05f, cam->fovUpdateRate, cam->speedRatio * .05f, .0001f);
    if (view == 4)
    {
        sSlopePitch = stepS(slopePitch(cam, BINANG_ROT180(actual.yaw), 1), sSlopePitch,
                            .2f * .6f + .2f * .4f * (1.f - cam->speedRatio), 5);
        pitch -= sSlopePitch;
    }
    if (!airborne)
        sGroundY = cam->focalActorPosRot.pos.y;
    if (useWaist || flight)
    {
        target = useWaist ? p->bodyPartsPos[PLAYER_BODYPART_WAIST] : cam->focalActorPosRot.pos;
        target.y += (useWaist ? sHeight * .6f : sHeight) + y;
        stepVector(&target, &cam->at, cam->xzOffsetUpdateRate, cam->yOffsetUpdateRate, .0001f);
        setAtOffset(cam, &cam->focalActorPosRot.pos);
    }
    else if (sTurnTimer)
    {
        atDefault(cam, &previous, y, 0);
        sScreenLimit = 200.f;
    }
    else if (!airborne)
    {
        Vec3f offset = cam->playerToAtOffset;
        f32 x = offset.x + cam->playerPosDelta.x;
        f32 z = offset.z + cam->playerPosDelta.z;
        if (sqrtf(SQ(x) + SQ(z)) < preset->xzLimit * .01f * sHeight * scale)
        {
            offset.x = x;
            offset.z = z;
        }
        offset.y = sHeight + y;
        if (nearGround)
        {
            sGroundY = stepF(cam->focalActorPosRot.pos.y, sGroundY, .4f, .1f);
            offset.y -= cam->focalActorPosRot.pos.y - sGroundY;
        }
        else
        {
            f32 delta = cam->focalActorPosRot.pos.y - sGroundY;
            f32 visibleHeight = Math_FTanF(DEG_TO_RAD(cam->fov * .4f)) * OLib_Vec3fDistXZ(&cam->at, &cam->eye);
            f32 adjusted = clampDistance(delta, visibleHeight);
            sGroundY += delta - adjusted;
            offset.y -= adjusted;
            cam->xzOffsetUpdateRate = .3f;
            cam->yOffsetUpdateRate = .2f;
        }
        stepVector(&offset, &cam->playerToAtOffset, cam->xzOffsetUpdateRate, cam->yOffsetUpdateRate, .1f);
        Math_Vec3f_Sum(&cam->focalActorPosRot.pos, &cam->playerToAtOffset, &target);
        stepVector(&target, &cam->at, cam->atLERPStepScale, cam->atLERPStepScale, .2f);
        sScreenLimit = 200.f;
    }
    else
    {
        atScreen(cam, y, &sGroundY, sScreenLimit);
        if (sScreenLimit > 10.f)
            sScreenLimit--;
    }
    cam->dist = stepF(radius, cam->dist, 1.f / cam->rUpdateRateInv, .1f);
    if (sTurnTimer)
    {
        next = actual;
        if (!sHoldTimer)
        {
            s16 triangle = (sTurnTimer + 1) * sTurnTimer / 2;
            cam->stateFlags |= 1 << 5;
            next.yaw += ((s16)(sYaw - actual.yaw) / triangle) * sTurnTimer;
            next.pitch += ((s16)(pitch - actual.pitch) / triangle) * sTurnTimer;
            sTurnTimer--;
        }
    }
    else
    {
        next = OLib_Vec3fDiffToVecGeo(&cam->at, &cam->eyeNext);
        next.yaw = stepS(sYaw, previous.yaw, 1.f / cam->yawUpdateRateInv, 200);
        if (flight)
        {
            f32 weight = MIN(cam->speedRatio, 1.f);
            pitch = next.pitch * weight + pitch * (1.f - weight);
        }
        next.pitch = stepS(pitch, previous.pitch, 1.f / cam->pitchUpdateRateInv, 5);
        next.pitch = CLAMP(next.pitch, -DEG_TO_BINANG(29.995f), DEG_TO_BINANG(79.655f));
    }
    if (sHoldTimer)
        sHoldTimer--;
    next.r = cam->dist;
    cam->eyeNext = Camera_AddVecGeoToVec3f(&cam->at, &next);
    if (cam->status == 7)
    {
        target = cam->at;
        if (!cam->play->envCtx.skyboxDisabled && useWaist)
            target.y += sHeight;
        cam->eye = cam->eyeNext;
        Form_CameraProbeEye(cam, &target, &cam->eye, cam->play->envCtx.skyboxDisabled ? 3 : 0);
        sUpdateCameraDirection = sTurnTimer != 0;
    }
    cam->fov = stepF(preset->fov, cam->fov, cam->fovUpdateRate, .1f);
    cam->roll = stepS(0, cam->roll, .5f, 5);
    cam->atLERPStepScale = atLerp(cam, (airborne ? preset->airLerp : preset->groundLerp) * .01f);
    return 1;
}

#endif
