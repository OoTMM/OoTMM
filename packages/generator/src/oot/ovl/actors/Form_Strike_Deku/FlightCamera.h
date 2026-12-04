#ifndef OOT_ACTORS_FORM_STRIKE_DEKU_FLIGHTCAMERA_H
#define OOT_ACTORS_FORM_STRIKE_DEKU_FLIGHTCAMERA_H

static s32 lineHit(Camera* camera, Vec3f* from, Vec3f* to) {
    CollisionContext* colCtx = &camera->play->colCtx;
    Vec3f intersect;
    s32 bgId;
    CollisionPoly* poly = NULL;

    if (BgCheck_CameraLineTest1(colCtx, from, to, &intersect, &poly, 1, 1, 1, -1, &bgId)) {
        *to = intersect;
        return 1;
    }

    return 0;
}

static FormCameraSwing sSwing;
static s16 sIdleTimer, sNormalFlags;
static f32 sPreviousSpeed;

static f32 quadraticAttenuation(f32 xRange, f32 x) {
    f32 y;
    f32 absX;
    f32 percent40 = 0.4f;
    f32 percent60;
    f32 xQuadratic;
    f32 xMaxQuadratic;

    absX = fabsf(x);

    if (absX > xRange) {
        y = 1.0f;
    } else {
        percent60 = 1.0f - percent40;

        if (absX < (xRange * percent60)) {
            xQuadratic = SQ(x) * (1.0f - percent40);
            xMaxQuadratic = SQ(xRange * percent60);

            y = xQuadratic / xMaxQuadratic;
        } else {
            xQuadratic = SQ(xRange - absX) * percent40;
            xMaxQuadratic = SQ(0.4f * xRange);

            y = 1.0f - (xQuadratic / xMaxQuadratic);
        }
    }
    return y;
}

static s32 atNormal(Camera* camera, f32 yOffset, f32 forwardDist) {
    typeof(camera->focalActorPosRot)* focalActorPosRot = &camera->focalActorPosRot;
    Vec3f playerToAtOffsetTarget;
    Vec3f atTarget;
    Vec3f collisionFromPos;

    f32 focalActorHeight = sHeight;

    playerToAtOffsetTarget.x = Math_SinS(focalActorPosRot->rot.y) * forwardDist;
    playerToAtOffsetTarget.z = Math_CosS(focalActorPosRot->rot.y) * forwardDist;
    playerToAtOffsetTarget.y = focalActorHeight + yOffset;

    stepVector(&playerToAtOffsetTarget, &camera->playerToAtOffset, camera->xzOffsetUpdateRate,
                                 camera->yOffsetUpdateRate, 0.1f);

    atTarget.x = focalActorPosRot->pos.x + camera->playerToAtOffset.x;
    atTarget.y = focalActorPosRot->pos.y + camera->playerToAtOffset.y;
    atTarget.z = focalActorPosRot->pos.z + camera->playerToAtOffset.z;

    collisionFromPos.x = focalActorPosRot->pos.x;
    collisionFromPos.y = atTarget.y;
    collisionFromPos.z = focalActorPosRot->pos.z;

    if (lineHit(camera, &collisionFromPos, &atTarget)) {
        atTarget.x -= camera->playerToAtOffset.x - (atTarget.x - collisionFromPos.x);
        atTarget.z -= camera->playerToAtOffset.z - (atTarget.z - collisionFromPos.z);
    }

    stepVector(&atTarget, &camera->at, camera->atLERPStepScale, camera->atLERPStepScale, 0.2f);

    return 1;
}

static f32 clampRadius(Camera* camera, f32 dist, f32 minDist, f32 maxDist, s16 timer) {
    f32 distTarget;

    if (timer == 0) {
        distTarget = ((maxDist * 0.25f) > 80.0f) ? maxDist * 0.25f : 80.0f;

        camera->rUpdateRateInv = stepF(1000.0f, camera->rUpdateRateInv, 0.5f, 0.1f);
    } else if ((dist / maxDist) > 1.2f) {
        distTarget = maxDist;

        camera->rUpdateRateInv = 20.0f / (dist / maxDist);
        if ((20.0f / (dist / maxDist)) < 10.0f) {
            camera->rUpdateRateInv = 10.0f;
        }
    } else if (dist < minDist) {
        distTarget = minDist;

        camera->rUpdateRateInv = stepF(20.0f, camera->rUpdateRateInv, 0.5f, 0.1f);
    } else if (maxDist < dist) {
        distTarget = maxDist;

        camera->rUpdateRateInv = stepF(20.0f, camera->rUpdateRateInv, 0.5f, 0.1f);
    } else {
        distTarget = dist;

        camera->rUpdateRateInv = stepF(1.0f, camera->rUpdateRateInv, 0.5f, 0.1f);
    }

    return stepF(distTarget, camera->dist, 1.0f / camera->rUpdateRateInv, 0.1f);
}

static s16 defaultPitch(Camera* camera, s16 pitch, s16 flatSurfacePitchTarget, s16 slopePitchAdj) {
    f32 attenuation;
    f32 pitchStepScale;
    f32 t;
    s16 slopePitchAdjAttenuated;
    s16 pitchMag = ABS(pitch);
    s16 pitchTarget;

    slopePitchAdjAttenuated =
        (slopePitchAdj > 0) ? TRUNCF_BINANG(Math_CosS(slopePitchAdj) * slopePitchAdj) : slopePitchAdj;
    pitchTarget = flatSurfacePitchTarget - slopePitchAdjAttenuated;

    if (ABS(pitchTarget) < pitchMag) {
        pitchStepScale = (1.0f / camera->pitchUpdateRateInv) * 3.0f;
    } else {
        t = pitchMag * (1.0f / DEG_TO_BINANG(79.655f));
        attenuation =
            quadraticAttenuation(0.8f, 1.0f - t);
        pitchStepScale = (1.0f / camera->pitchUpdateRateInv) * attenuation;
    }

    return stepS(pitchTarget, pitch, pitchStepScale, 5);
}

static s16 defaultYaw(Camera* camera, s16 yaw, s16 target, f32 attenuationYawDiffRange,
                          f32 attenuationYawDiffInterpParam) {
    f32 attenuationYawDiffAdj;
    f32 attenuationYawDiff;
    f32 attenuationYawDiffParam;
    f32 attenuationSpeedRatio;
    f32 yawUpdRate;
    s16 yawDiffToTarget;

    if (camera->xzSpeed > 0.001f) {
        yawDiffToTarget = target - BINANG_ROT180(yaw);
        attenuationYawDiffParam = BINANG_ROT180(yawDiffToTarget) / (f32)0x8000;
    } else {
        yawDiffToTarget = target - BINANG_ROT180(yaw);
        attenuationYawDiffParam = 0.3f;
    }

    attenuationYawDiff = quadraticAttenuation(attenuationYawDiffRange, attenuationYawDiffParam);
    attenuationYawDiffAdj = LERPIMP(attenuationYawDiff, 1.0f, attenuationYawDiffInterpParam);
    attenuationYawDiffAdj = MAX(attenuationYawDiffAdj, 0.0f);

    attenuationSpeedRatio = quadraticAttenuation(0.5f, camera->speedRatio);

    yawUpdRate = 1.0f / camera->yawUpdateRateInv;
    return yaw + TRUNCF_BINANG(yawDiffToTarget * attenuationYawDiffAdj * attenuationSpeedRatio * yawUpdRate);
}

static s32 updateNormal(Camera* cam)
{
    const f32 heightScale = sHeight * .01f * (.8f - (68.f / sHeight) * -.2f);
    const f32 minRadius = 280.f * heightScale;
    const f32 maxRadius = 320.f * heightScale;
    f32 y = -80.f * heightScale;
    VecSphGeo actual = OLib_Vec3fDiffToVecGeo(&cam->at, &cam->eye);
    VecSphGeo previous = OLib_Vec3fDiffToVecGeo(&cam->at, &cam->eyeNext);
    VecSphGeo next;
    Vec3f offset = cam->playerToAtOffset;
    f32 speed, acceleration, ratio, rate, swingRate, floor;
    s16 wobble;
    CollisionPoly* poly;
    s32 bgId;
    s32 critical = gSave.info.playerData.health <= 0x10;

    sCameraInterfaceField = 0x83;
    if (cam->animState == 20) {
        cam->rUpdateRateInv = cam->yawUpdateRateInv = 50.f;
        cam->pitchUpdateRateInv = 100.f;
        cam->yOffsetUpdateRate = cam->fovUpdateRate = .01f;
        cam->xzOffsetUpdateRate = .1f;
        cam->speedRatio = MIN(cam->speedRatio, 1.f);
    }
    if (cam->animState == 0 || cam->animState == 10 || cam->animState == 20) {
        sNormalFlags = cam->animState == 0 ? 0x1001 : cam->animState == 20;
        sSlopePitch = 0;
        sSwing.yaw = sSwing.pitch = sSwing.state = sSwing.timer = 0;
        sIdleTimer = 1300;
        sSwing.rate = 20.f;
        sPreviousSpeed = cam->xzSpeed;
    }
    cam->animState = 1;
    sUpdateCameraDirection = 1;
    if (cam->speedRatio < .01f || sIdleTimer > 1200) {
        if (sIdleTimer > -1200)
            sIdleTimer--;
    } else {
        sIdleTimer = 1200;
    }

    speed = (sNormalFlags & 0x1000) ? cam->speedRatio : (cam->speedRatio * 3.f + 1.f) * .25f;
    offset.y -= sHeight + y;
    ratio = sqrtf(SQ(offset.x) + SQ(offset.y) + SQ(offset.z)) / (minRadius + maxRadius);
    ratio = MIN(ratio, 1.f);
    acceleration = MAX((cam->xzSpeed - sPreviousSpeed) * .2f, 0.f);
    acceleration = MIN(SQ(acceleration), 1.f);
    rate = .5f * speed + .5f * ratio;
    cam->yOffsetUpdateRate = stepF(.05f, cam->yOffsetUpdateRate, rate, .0001f);
    cam->xzOffsetUpdateRate = stepF(.05f, cam->xzOffsetUpdateRate, rate, .0001f);
    cam->fovUpdateRate = stepF(.05f, cam->fovUpdateRate, rate, .0001f);
    swingRate = sSwing.state == 1 ? .5f : rate;
    sPreviousSpeed = cam->xzSpeed;
    if (sSwing.timer) {
        cam->yawUpdateRateInv = stepF(sSwing.rate + 2 * sSwing.timer, cam->yawUpdateRateInv, swingRate, .1f);
        cam->pitchUpdateRateInv = stepF(16.f + 2 * sSwing.timer, cam->pitchUpdateRateInv, .2f, .1f);
        sSwing.timer--;
    } else {
        cam->yawUpdateRateInv = stepF(sSwing.rate - sSwing.rate * .7f * acceleration, cam->yawUpdateRateInv, swingRate, .1f);
        cam->pitchUpdateRateInv = stepF(16.f, cam->pitchUpdateRateInv, .2f, .1f);
    }
    sSlopePitch = stepS(slopePitch(cam, BINANG_ROT180(actual.yaw), sNormalFlags & 1), sSlopePitch,
                        (1.f / 12.f) * .7f + (1.f / 12.f) * .3f * (1.f - cam->speedRatio), 5);
    if (sSwing.state == 1 && y > -40.f) {
        f32 sinPitch = Math_SinS(sSwing.pitch);
        y = -40.f * sinPitch + y * (1.f - sinPitch);
        cam->yawUpdateRateInv = cam->pitchUpdateRateInv = 80.f;
    }
    if (sIdleTimer < 0) {
        f32 idle = sIdleTimer / -1200.f;
        atNormal(cam, y - (y - (.8f - (68.f / sHeight) * -.2f) * sHeight * -.45f) * idle * .75f, 10.f * idle);
    } else {
        atDefault(cam, &previous, y, 1);
    }
    next = OLib_Vec3fDiffToVecGeo(&cam->at, &cam->eyeNext);
    cam->dist = next.r = sIdleTimer < 0 ? clampRadius(cam, next.r, 66.f, 66.f, 0)
                                         : clampRadius(cam, next.r, minRadius, maxRadius, 1);
    if (sSwing.state) {
        next.pitch = stepS(sSwing.pitch, previous.pitch, 1.f / cam->yawUpdateRateInv, 5);
        next.yaw = stepS(sSwing.yaw, previous.yaw, 1.f / cam->yawUpdateRateInv, 5);
    } else if (cam->speedRatio > .1f || sIdleTimer > 1200) {
        VecSphGeo travel = OLib_Vec3fToVecGeo(&cam->playerPosDelta);
        next.yaw = defaultYaw(cam, previous.yaw, travel.yaw, .4f, acceleration);
        next.pitch = defaultPitch(cam, previous.pitch, DEG_TO_CAMERA_ANGLE(40), sSlopePitch);
    } else {
        next.yaw = previous.yaw;
        next.pitch = previous.pitch;
    }
    next.pitch = CLAMP(next.pitch, -14000, 14000);
    cam->eyeNext = Camera_AddVecGeoToVec3f(&cam->at, &next);
    if (cam->status == 7 && ratio <= .9f) {
        Form_CameraSwingUpdate(cam, &next, &previous, minRadius, 20.f, &sSwing, &sNormalFlags);
        floor = BgCheck_CameraRaycastDown2(&cam->play->colCtx, &poly, &bgId, &cam->eye);
        if (floor != BGCHECK_Y_MIN && cam->eye.y - floor < 5.f)
            cam->eye.y = floor + 5.f;
        else if (cam->waterYPos != cam->playerGroundY && fabsf(cam->eye.y - cam->waterYPos) < 5.f)
            cam->eye.y = cam->waterYPos + 5.f;
        actual = OLib_Vec3fDiffToVecGeo(&cam->eye, &cam->at);
        cam->inputDir.x = actual.pitch;
        cam->inputDir.y = actual.yaw;
        cam->inputDir.z = 0;
        if (critical)
            cam->inputDir.y += ((s32)(cam->play->state.frameCount << 24) >> 21) & 0xfd68;
    } else {
        sSwing.rate = 20.f;
        sSwing.state = 0;
        sUpdateCameraDirection = 0;
        cam->eye = cam->eyeNext;
    }
    cam->fov = stepF(critical ? 64.f : 80.f, cam->fov, cam->fovUpdateRate, .1f);
    wobble = critical ? (Rand_ZeroOne() - .5f) * 100.f * cam->speedRatio : 0;
    cam->roll = stepS(wobble, cam->roll, .2f, 5);
    cam->atLERPStepScale = atLerp(cam, .8f);
    sNormalFlags &= ~1;
    return 1;
}

static s32 Form_UpdateFlowerCamera(Camera* cam, s16 view)
{
    sHeight = 36.f;
    return view == 1 ? updateNormal(cam) : updateParallel(cam, view);
}

#endif
