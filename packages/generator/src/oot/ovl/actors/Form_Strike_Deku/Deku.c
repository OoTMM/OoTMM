#define FORM_MASK ITEM_OOT_FORM_DEKU

#include "form_combat/combat.h"
#include "form_combat/combat_actions.h"
#include "form_combat/hud.h"
#include "form_combat/flower_placer.h"
#include "form_combat/ground_effects.h"

static void Form_DekuUpdateAirPose(FormCombatActor* combat, Player* player)
{
    static const struct
    {
        u32 native;
        const ComboImportedPlayerAnimationHeader* donor;
    } poses[] = {
        { 0x04002fe0, &gPlayerAnim_form_deku_jump },
        { 0x04003148, &gPlayerAnim_form_deku_run_jump },
        { 0x04003020, &gPlayerAnim_form_deku_landing },
        { 0x04003028, &gPlayerAnim_form_deku_land },
        { 0x04003040, &gPlayerAnim_form_deku_fall_wait },
        { 0x04003150, &gPlayerAnim_form_deku_run_land },
        { 0x04003168, &gPlayerAnim_form_deku_short_land },
        { 0x04003170, &gPlayerAnim_form_deku_short_land },
    };
    combat->waterPose = NULL;
    if (player->actionFunc == OverlayAddr(0x8083f588))
        return;
    for (unsigned i = 0; i < ARRAY_COUNT(poses); ++i)
    {
        if ((u32)player->skelAnime.animation == poses[i].native)
        {
            combat->waterPose = poses[i].donor;
            combat->waterFrame = MIN(player->skelAnime.curFrame, poses[i].donor->frameCount - 1.f);
            return;
        }
    }
}

static void Form_DekuEffectsLimb(FormCombatActor* combat, PlayState* play, int limb)
{
    if (limb != PLAYER_LIMB_HAT || !(combat->spinEffects & 2))
        return;
    EffectBlure* blur = sHatEffect >= 0 ? Effect_GetByIndex(sHatEffect) : NULL;
    if (!blur)
        return;
    Vec3f tipOffset = { 3000.f, 0.f, 0.f }, baseOffset = { 2300.f, 0.f, 0.f };
    Vec3f tip, base;
    Matrix_MultVec3f(&tipOffset, &tip);
    Matrix_MultVec3f(&baseOffset, &base);
    if (sHat.active && tip.x == sHat.tip.x && tip.y == sHat.tip.y && tip.z == sHat.tip.z &&
        base.x == sHat.base.x && base.y == sHat.base.y && base.z == sHat.base.z)
        return;
    sHat.tip = tip;
    sHat.base = base;
    sHat.active = 1;
    EffectBlure_AddVertex(blur, &tip, &base);
}

#include "form_combat/camera_swing_update.h"
#include "form_combat/travel_camera.h"
#include "form_combat/parallel_camera.h"

static s32 lineHit(Camera* camera, Vec3f* from, Vec3f* to)
{
    CollisionContext* colCtx = &camera->play->colCtx;
    Vec3f intersect;
    s32 bgId;
    CollisionPoly* poly = NULL;

    if (BgCheck_CameraLineTest1(colCtx, from, to, &intersect, &poly, 1, 1, 1, -1, &bgId))
    {
        *to = intersect;
        return 1;
    }

    return 0;
}

static FormCameraSwing sSwing;
static s16 sIdleTimer, sNormalFlags;
static f32 sPreviousSpeed;

static f32 quadraticAttenuation(f32 xRange, f32 x)
{
    f32 y;
    f32 absX;
    f32 percent40 = 0.4f;
    f32 percent60;
    f32 xQuadratic;
    f32 xMaxQuadratic;

    absX = fabsf(x);

    if (absX > xRange)
    {
        y = 1.0f;
    }
    else
    {
        percent60 = 1.0f - percent40;

        if (absX < (xRange * percent60))
        {
            xQuadratic = SQ(x) * (1.0f - percent40);
            xMaxQuadratic = SQ(xRange * percent60);

            y = xQuadratic / xMaxQuadratic;
        }
        else
        {
            xQuadratic = SQ(xRange - absX) * percent40;
            xMaxQuadratic = SQ(0.4f * xRange);

            y = 1.0f - (xQuadratic / xMaxQuadratic);
        }
    }
    return y;
}

static s32 atNormal(Camera* camera, f32 yOffset, f32 forwardDist)
{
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

    if (lineHit(camera, &collisionFromPos, &atTarget))
    {
        atTarget.x -= camera->playerToAtOffset.x - (atTarget.x - collisionFromPos.x);
        atTarget.z -= camera->playerToAtOffset.z - (atTarget.z - collisionFromPos.z);
    }

    stepVector(&atTarget, &camera->at, camera->atLERPStepScale, camera->atLERPStepScale, 0.2f);

    return 1;
}

static f32 clampRadius(Camera* camera, f32 dist, f32 minDist, f32 maxDist, s16 timer)
{
    f32 distTarget;

    if (timer == 0)
    {
        distTarget = ((maxDist * 0.25f) > 80.0f) ? maxDist * 0.25f : 80.0f;

        camera->rUpdateRateInv = stepF(1000.0f, camera->rUpdateRateInv, 0.5f, 0.1f);
    }
    else if ((dist / maxDist) > 1.2f)
    {
        distTarget = maxDist;

        camera->rUpdateRateInv = 20.0f / (dist / maxDist);
        if ((20.0f / (dist / maxDist)) < 10.0f)
        {
            camera->rUpdateRateInv = 10.0f;
        }
    }
    else if (dist < minDist)
    {
        distTarget = minDist;

        camera->rUpdateRateInv = stepF(20.0f, camera->rUpdateRateInv, 0.5f, 0.1f);
    }
    else if (maxDist < dist)
    {
        distTarget = maxDist;

        camera->rUpdateRateInv = stepF(20.0f, camera->rUpdateRateInv, 0.5f, 0.1f);
    }
    else
    {
        distTarget = dist;

        camera->rUpdateRateInv = stepF(1.0f, camera->rUpdateRateInv, 0.5f, 0.1f);
    }

    return stepF(distTarget, camera->dist, 1.0f / camera->rUpdateRateInv, 0.1f);
}

static s16 defaultPitch(Camera* camera, s16 pitch, s16 flatSurfacePitchTarget, s16 slopePitchAdj)
{
    f32 attenuation;
    f32 pitchStepScale;
    f32 t;
    s16 slopePitchAdjAttenuated;
    s16 pitchMag = ABS(pitch);
    s16 pitchTarget;

    slopePitchAdjAttenuated =
        (slopePitchAdj > 0) ? TRUNCF_BINANG(Math_CosS(slopePitchAdj) * slopePitchAdj) : slopePitchAdj;
    pitchTarget = flatSurfacePitchTarget - slopePitchAdjAttenuated;

    if (ABS(pitchTarget) < pitchMag)
    {
        pitchStepScale = (1.0f / camera->pitchUpdateRateInv) * 3.0f;
    }
    else
    {
        t = pitchMag * (1.0f / DEG_TO_BINANG(79.655f));
        attenuation =
            quadraticAttenuation(0.8f, 1.0f - t);
        pitchStepScale = (1.0f / camera->pitchUpdateRateInv) * attenuation;
    }

    return stepS(pitchTarget, pitch, pitchStepScale, 5);
}

static s16 defaultYaw(Camera* camera, s16 yaw, s16 target, f32 attenuationYawDiffRange,
                          f32 attenuationYawDiffInterpParam)
{
    f32 attenuationYawDiffAdj;
    f32 attenuationYawDiff;
    f32 attenuationYawDiffParam;
    f32 attenuationSpeedRatio;
    f32 yawUpdRate;
    s16 yawDiffToTarget;

    if (camera->xzSpeed > 0.001f)
    {
        yawDiffToTarget = target - BINANG_ROT180(yaw);
        attenuationYawDiffParam = BINANG_ROT180(yawDiffToTarget) / (f32)0x8000;
    }
    else
    {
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
    if (cam->animState == 20)
    {
        cam->rUpdateRateInv = cam->yawUpdateRateInv = 50.f;
        cam->pitchUpdateRateInv = 100.f;
        cam->yOffsetUpdateRate = cam->fovUpdateRate = .01f;
        cam->xzOffsetUpdateRate = .1f;
        cam->speedRatio = MIN(cam->speedRatio, 1.f);
    }
    if (cam->animState == 0 || cam->animState == 10 || cam->animState == 20)
    {
        sNormalFlags = cam->animState == 0 ? 0x1001 : cam->animState == 20;
        sSlopePitch = 0;
        sSwing.yaw = sSwing.pitch = sSwing.state = sSwing.timer = 0;
        sIdleTimer = 1300;
        sSwing.rate = 20.f;
        sPreviousSpeed = cam->xzSpeed;
    }
    cam->animState = 1;
    sUpdateCameraDirection = 1;
    if (cam->speedRatio < .01f || sIdleTimer > 1200)
    {
        if (sIdleTimer > -1200)
            sIdleTimer--;
    }
    else
    {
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
    if (sSwing.timer)
    {
        cam->yawUpdateRateInv = stepF(sSwing.rate + 2 * sSwing.timer, cam->yawUpdateRateInv, swingRate, .1f);
        cam->pitchUpdateRateInv = stepF(16.f + 2 * sSwing.timer, cam->pitchUpdateRateInv, .2f, .1f);
        sSwing.timer--;
    }
    else
    {
        cam->yawUpdateRateInv = stepF(sSwing.rate - sSwing.rate * .7f * acceleration, cam->yawUpdateRateInv, swingRate, .1f);
        cam->pitchUpdateRateInv = stepF(16.f, cam->pitchUpdateRateInv, .2f, .1f);
    }
    sSlopePitch = stepS(slopePitch(cam, BINANG_ROT180(actual.yaw), sNormalFlags & 1), sSlopePitch,
                        (1.f / 12.f) * .7f + (1.f / 12.f) * .3f * (1.f - cam->speedRatio), 5);
    if (sSwing.state == 1 && y > -40.f)
    {
        f32 sinPitch = Math_SinS(sSwing.pitch);
        y = -40.f * sinPitch + y * (1.f - sinPitch);
        cam->yawUpdateRateInv = cam->pitchUpdateRateInv = 80.f;
    }
    if (sIdleTimer < 0)
    {
        f32 idle = sIdleTimer / -1200.f;
        atNormal(cam, y - (y - (.8f - (68.f / sHeight) * -.2f) * sHeight * -.45f) * idle * .75f, 10.f * idle);
    }
    else
    {
        atDefault(cam, &previous, y, 1);
    }
    next = OLib_Vec3fDiffToVecGeo(&cam->at, &cam->eyeNext);
    cam->dist = next.r = sIdleTimer < 0 ? clampRadius(cam, next.r, 66.f, 66.f, 0)
                                         : clampRadius(cam, next.r, minRadius, maxRadius, 1);
    if (sSwing.state)
    {
        next.pitch = stepS(sSwing.pitch, previous.pitch, 1.f / cam->yawUpdateRateInv, 5);
        next.yaw = stepS(sSwing.yaw, previous.yaw, 1.f / cam->yawUpdateRateInv, 5);
    }
    else if (cam->speedRatio > .1f || sIdleTimer > 1200)
    {
        VecSphGeo travel = OLib_Vec3fToVecGeo(&cam->playerPosDelta);
        next.yaw = defaultYaw(cam, previous.yaw, travel.yaw, .4f, acceleration);
        next.pitch = defaultPitch(cam, previous.pitch, DEG_TO_CAMERA_ANGLE(40), sSlopePitch);
    }
    else
    {
        next.yaw = previous.yaw;
        next.pitch = previous.pitch;
    }
    next.pitch = CLAMP(next.pitch, -14000, 14000);
    cam->eyeNext = Camera_AddVecGeoToVec3f(&cam->at, &next);
    if (cam->status == 7 && ratio <= .9f)
    {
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
    }
    else
    {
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

static void Form_RecordFlowerTip(FormCombatActor* combat, int right);

#include "form_combat/instrument_scale.h"

static const InstrumentScale sDeployHandle[] = {
    {0, 0, 0, 0}, {6, 0, 0, 0}, {8, 100, 100, 100}, {11, 100, 100, 100},
};
static const InstrumentScale sDeployPetals[] = {
    {0, 0, 0, 0}, {7, 1120, 112, 112}, {8, 140, 168, 168}, {11, 140, 140, 140},
};
static const InstrumentScale sCloseHandle[] = {
    {0, 100, 100, 100}, {7, 100, 100, 100}, {8, 70, 30, 70}, {10, 0, 0, 0}, {14, 0, 0, 0},
};
static const InstrumentScale sClosePetals[] = {
    {0, 140, 140, 140}, {1, 0, 0, 0}, {14, 0, 0, 0},
};
static const InstrumentScale sExpireHandle[] = {
    {0, 100, 100, 100}, {5, 100, 100, 100}, {6, 0, 0, 0}, {10, 0, 0, 0},
};
static const InstrumentScale sExpirePetals[] = {
    {0, 140, 140, 140}, {1, 0, 0, 0}, {10, 0, 0, 0},
};
static const InstrumentScale sFlapHandle[] = {
    {0, 100, 100, 100}, {13, 100, 100, 100},
};
static const InstrumentScale sFlapPetals[] = {
    {0, 140, 140, 140}, {13, 140, 140, 140},
};
static const InstrumentScale sBudEntry[] = {
    {0, 0, 0, 0}, {1, 80, 170, 80}, {3, 100, 80, 100}, {7, 100, 100, 100}, {8, 100, 100, 100},
};
static const InstrumentScale sBudHidden[] = {
    {0, 0, 0, 0}, {8, 0, 0, 0},
};
static const InstrumentScale sBudBase[] = {
    {0, 100, 100, 100}, {1, 100, 60, 100}, {3, 100, 140, 100}, {7, 100, 80, 100}, {9, 100, 100, 100},
};
static const InstrumentScale sBudLeaves[] = {
    {0, 100, 100, 100}, {1, 100, 70, 100}, {3, 100, 120, 100}, {6, 100, 80, 100}, {8, 100, 100, 100}, {9, 100, 100, 100},
};
static const InstrumentScale sBudTop[] = {
    {0, 0, 0, 0}, {1, 0, 0, 0}, {3, 100, 130, 100}, {5, 130, 130, 130}, {7, 80, 90, 80}, {9, 100, 100, 100},
};
static void Form_DrawFlowerBud(PlayState* play, f32 depth, int frames, int charge)
{
    static const u32 layers[] = { 0x06009c48, 0x06009ab8, 0x06009db8 };
    Vec3f scales[3];
    if (charge < 6)
    {
        scales[0] = scales[1] = SAMPLE(sBudEntry, frames);
        scales[2] = SAMPLE(sBudHidden, frames);
    }
    else
    {
        scales[0] = SAMPLE(sBudBase, charge - 6);
        scales[1] = SAMPLE(sBudLeaves, charge - 6);
        scales[2] = SAMPLE(sBudTop, charge - 6);
    }
    OPEN_DISPS(play->state.gfxCtx);
    Matrix_Push();
    Matrix_Translate(0.f, -depth, 0.f, MTXMODE_APPLY);
    for (int i = 0; i < 3; ++i)
    {
        Matrix_Push();
        Matrix_Scale(scales[i].x, scales[i].y, scales[i].z, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, layers[i]);
        Matrix_Pop();
    }
    Matrix_Pop();
    CLOSE_DISPS();
}

static void drawFormEquipment(PlayState* play, int limb, Player* player, const ComboImportedPlayerAnimationHeader* animation, const FormInstrumentState* state)
{
    if (limb == PLAYER_LIMB_L_HAND || limb == PLAYER_LIMB_R_HAND)
    {
        void* clip = player->skelAnime.animation;
        f32 frame = player->skelAnime.curFrame;
        Vec3f handle, petals;
        if (clip == (void*)&gPlayerAnim_pn_kakku)
        {
            handle = SAMPLE(sDeployHandle, frame);
            petals = SAMPLE(sDeployPetals, frame);
        }
        else if (clip == (void*)&gPlayerAnim_pn_kakkufinish)
        {
            handle = SAMPLE(sCloseHandle, frame);
            petals = SAMPLE(sClosePetals, frame);
        }
        else if (clip == (void*)&gPlayerAnim_pn_rakkafinish)
        {
            handle = SAMPLE(sExpireHandle, frame);
            petals = SAMPLE(sExpirePetals, frame);
        }
        else if (clip == (void*)&gPlayerAnim_pn_batabata)
        {
            handle = SAMPLE(sFlapHandle, frame);
            petals = SAMPLE(sFlapPetals, frame);
        }
        else
            return;
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (!combat)
            return;
        OPEN_DISPS(play->state.gfxCtx);
        Matrix_Push();
        Matrix_Translate(0.f, 150.f, 0.f, MTXMODE_APPLY);
        Matrix_Scale(handle.x, handle.y, handle.z, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, limb == PLAYER_LIMB_L_HAND ? 0x06008760 : 0x06008660);
        Matrix_Translate(2150.f, 0.f, 0.f, MTXMODE_APPLY);
        Matrix_RotateXS(combat->flowerPetalAngle, MTXMODE_APPLY);
        Matrix_Scale(petals.x, petals.y, petals.z, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, player->actor.velocity.y < -6.f ? 0x06008aa0 : 0x06008c50);
        Form_RecordFlowerTip(combat, limb == PLAYER_LIMB_R_HAND);
        Matrix_Pop();
        CLOSE_DISPS();
    }
}

#include "form_combat/instruments.h"

static void flowerRotor(FormStrike* this, Actor* a, s16 target)
{
    Math_StepToS(&this->petalSpeed, target, 400);
    this->base.flowerPetalAngle += this->petalSpeed;
    if (--this->rotorSoundTimer == 0)
    {
        comboEnemySfxPosition(&a->projectedPos, 0x1851);
        f32 factor = 2.f * (this->petalSpeed * (1.f / 6000.f));
        this->rotorSoundTimer = 4 + (s8)(2.f * (1.f - MIN(factor, 2.f)));
    }
}

static void Form_RecordFlowerTip(FormCombatActor* combat, int right)
{
    FormStrike* this = (FormStrike*)combat;
    Vec3f origin = {0};
    Matrix_MultVec3f(&origin, &this->flowerTips[right]);
}

static void flowerLanding(FormStrike* this)
{
    this->flowerFragmentAge = 1;
    for (unsigned i = 0; i < ARRAY_COUNT(this->flowerFragments); ++i)
    {
        this->flowerFragments[i].pos = this->flowerTips[i / 4];
        this->flowerFragments[i].velocity.x = Rand_CenteredFloat(4.f);
        this->flowerFragments[i].velocity.y = Rand_ZeroFloat(2.f);
        this->flowerFragments[i].velocity.z = Rand_CenteredFloat(4.f);
        this->flowerFragments[i].pitch = Rand_ZeroFloat(314.f);
        this->flowerFragments[i].yaw = Rand_ZeroFloat(314.f);
    }
}

static void flowerFragmentUpdate(FormStrike* this, Player* p)
{
    if (!this->flowerFragmentAge)
        return;
    int alive = 0;
    for (unsigned i = 0; i < ARRAY_COUNT(this->flowerFragments); ++i)
    {
        if (this->flowerFragments[i].pitch < 0)
            continue;
        Vec3f* v = &this->flowerFragments[i].velocity;
        Vec3f* pos = &this->flowerFragments[i].pos;
        v->y -= .2f;
        pos->x += v->x;
        pos->y += v->y;
        pos->z += v->z;
        this->flowerFragments[i].pitch += 55;
        this->flowerFragments[i].yaw += 10;
        if (this->flowerFragmentAge > 16 && pos->y <= p->actor.floorHeight)
            this->flowerFragments[i].pitch = -1;
        else
            alive = 1;
    }
    this->flowerFragmentAge = alive && this->flowerFragmentAge < 200 ? this->flowerFragmentAge + 1 : 0;
}

static void flowerFragmentDraw(FormStrike* this, PlayState* play)
{
    if (!this->flowerFragmentAge)
        return;
    void* obj = comboGetObject(0x154 | MASK_FOREIGN_OBJECT);
    if (!obj)
        return;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 6, obj);
    for (unsigned i = 0; i < ARRAY_COUNT(this->flowerFragments); ++i)
    {
        if (this->flowerFragments[i].pitch < 0)
            continue;
        Vec3f* pos = &this->flowerFragments[i].pos;
        Matrix_Translate(pos->x, pos->y, pos->z, MTXMODE_NEW);
        Matrix_RotateYF(this->flowerFragments[i].yaw * .01f, MTXMODE_APPLY);
        Matrix_RotateXF(this->flowerFragments[i].pitch * .01f, MTXMODE_APPLY);
        Matrix_Scale(.01f, .01f, .01f, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, 0x06008860);
    }
    CLOSE_DISPS();
}

static void beginFlower(FormStrike* this, PlayState* play, Player* p, DynaPolyActor* dyna)
{
    Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 0);
    this->base.action = FORM_ACTION_BURROW;
    this->flowerInputFrame = play->gameplayFrames;
    this->entryFrame = play->gameplayFrames;
    this->charge = this->budFrames = 0;
    this->burrowVelocity = 0.f;
    comboEnemySfxActor(&p->actor, 0x08e2);
    this->burrowDepth = 0.f;
    this->base.flowerPetalAngle = this->bank = this->tilt = 0;
    memset(this->bodyPitch, 0, sizeof(this->bodyPitch));
    memset(this->pitchVelocity, 0, sizeof(this->pitchVelocity));
    this->flowerShadow = p->actor.shape.shadowDraw;
    this->flowerShadowScale = p->actor.shape.shadowScale;
    this->flowerShadowOwned = 1;
    p->actor.shape.shadowDraw = ActorShadow_DrawCircle;
    p->actor.shape.shadowScale = 13.f;
    p->stateFlags1 &= ~(PLAYER_STATE1_PARALLEL | PLAYER_STATE1_LOCK_ON_FORCED_TO_RELEASE |
                        PLAYER_STATE1_18 | PLAYER_STATE1_19);
    p->actor.focus.rot.x = p->actor.focus.rot.z = 0;
    p->headLimbRot = p->upperLimbRot = (Vec3s){0};
    p->yaw = p->actor.shape.rot.y = p->actor.focus.rot.y;
    p->speedXZ = p->actor.speed = 0.f;
    LinkAnimation_Change(play, &p->skelAnime, (void*)&gPlayerAnim_pn_attack, 1.f, 0.f,
        gPlayerAnim_pn_attack.frameCount - 1.f, ANIMMODE_ONCE, -6.f);
    this->gold = !!(dyna->actor.params & 0x100);
}

static void flowerSparkles(PlayState* play, Vec3f* hand, f32 minimum, f32 drag, int life)
{
    Color_RGBA8 prim = {255, 200, 200, 0}, env = {255, 255, 0, 0};
    Vec3f pos = *hand, velocity, accel;
    f32 sign = Rand_ZeroOne() < .5f ? -1.f : 1.f;
    velocity.x = (Rand_ZeroFloat(1.f) + minimum) * sign;
    accel.x = drag * sign;
    sign = Rand_ZeroOne() < .5f ? -1.f : 1.f;
    velocity.z = (Rand_ZeroFloat(1.f) + minimum) * sign;
    accel.z = drag * sign;
    velocity.y = .3f;
    accel.y = -.025f;
    pos.y += Rand_ZeroFloat(15.f);
    EffectSsKiraKira_SpawnDispersed(play, &pos, &velocity, &accel, &prim, &env,
        Rand_ZeroOne() < .5f ? 2000 : -150, life);
}

static void closeFlowerGlide(FormStrike* this, PlayState* play, Player* p, int cancel)
{
    ((void (*)(Player*, PlayState*))OverlayAddr(0x80835c98))(p, play);
    p->av2.actionVar2 = -2;
    this->base.action = cancel ? FORM_ACTION_GLIDE_CANCEL : FORM_ACTION_GLIDE_EXPIRE;
    this->base.flowerPetalAngle = this->petalSpeed = this->bank = this->tilt = 0;
    p->upperLimbRot.x = 0;
    const ComboImportedPlayerAnimationHeader* anim = cancel ? &gPlayerAnim_pn_kakkufinish : &gPlayerAnim_pn_rakkafinish;
    LinkAnimation_Change(play, &p->skelAnime, (void*)anim, 2.f / 3.f, 0.f, 0.f, ANIMMODE_ONCE, 0.f);
    comboEnemySfxActor(&p->actor, 0x1852);
}

static void glide(FormStrike* this, PlayState* play, Player* p, Input* input, int cancel)
{
    Actor* a = &p->actor;
    int mmAir = Config_Flag(CFG_OOT_AIR_PHYSICS_MM);
    f32 remaining = (this->gold ? 960.f : 600.f) - Math_Vec3f_DistXZ(&a->world.pos, &this->launchOrigin);
    if (cancel)
    {
        closeFlowerGlide(this, play, p, 1);
        return;
    }
    if (this->timer)
        --this->timer;
    int exhausted = !this->timer || remaining < 0.f;
    LinkAnimation_Update(play, &p->skelAnime);
    if (exhausted)
    {
        closeFlowerGlide(this, play, p, 0);
    }
    else if (remaining <= 300.f && p->skelAnime.animation != (void*)&gPlayerAnim_pn_batabata)
        LinkAnimation_Change(play, &p->skelAnime, (void*)&gPlayerAnim_pn_batabata, 2.f / 3.f, 0.f,
            gPlayerAnim_pn_batabata.frameCount - 1.f, ANIMMODE_LOOP, -6.f);
    else if (remaining > 300.f && p->skelAnime.animation != (void*)&gPlayerAnim_pn_kakku)
        LinkAnimation_Change(play, &p->skelAnime, (void*)&gPlayerAnim_pn_kakkufinish, 2.f / 3.f, 0.f, 0.f, ANIMMODE_ONCE, 0.f);
    else if (remaining > 300.f && LinkAnimation_OnFrame(&p->skelAnime, 8.f))
    {
        for (int side = 0; side < 2; ++side)
        {
            f32 x = side ? 30.f : -30.f;
            Vec3f hand = {a->world.pos.x + x * Math_CosS(a->shape.rot.y),
                          a->world.pos.y + 50.f, a->world.pos.z - x * Math_SinS(a->shape.rot.y)};
            for (int i = 0; i < 13; ++i)
                flowerSparkles(play, &hand, .6f, .8f, 17);
        }
    }
    else if (remaining <= 300.f && LinkAnimation_OnFrame(&p->skelAnime, 6.f))
        comboEnemySfxActor(a, 0x09a6);
    s16 spin = 0;
    if (!exhausted)
    {
        this->base.action = remaining > 300.f ? FORM_ACTION_GLIDE : FORM_ACTION_GLIDE_STRUGGLE;
        spin = remaining > 300.f ? 6000 : 6000 - (s32)((300.f - remaining) * 10.f);
    }
    flowerRotor(this, a, spin);
    if (this->petalSpeed > 4000)
        this->flowerSparkleTimer += (u8)(this->petalSpeed * .01f);
    if (this->flowerSparkleTimer > 200)
    {
        this->flowerSparkleTimer -= 200;
        flowerSparkles(play, &p->bodyPartsPos[PLAYER_BODYPART_L_HAND], 0.f, 0.f, 32);
        flowerSparkles(play, &p->bodyPartsPos[PLAYER_BODYPART_R_HAND], 0.f, 0.f, 32);
    }
    if ((input->press.button & B_BUTTON) && !findItemAction(play, ACTOR_OOT_DEKU_BUBBLE, 2))
    {
        if (gSave.info.inventory.ammo[ITS_OOT_NUTS])
        {
            Actor* nut = spawnAtPlayer(play, p, ACTOR_OOT_DEKU_BUBBLE, p->bodyPartsPos[PLAYER_BODYPART_WAIST], 0, 2);
            if (nut)
            {
                nut->velocity.x = a->velocity.x * 1.5f;
                nut->velocity.z = a->velocity.z * 1.5f;
                Inventory_ChangeAmmo(ITEM_OOT_NUT, -1);
                comboEnemySfxActor(nut, 0x09ac);
            }
        }
        else
            PlaySound(NA_SE_SY_ERROR);
    }

    if (a->velocity.y < 0.f)
    {
        a->minVelocityY = exhausted ? this->petalSpeed * .0033f - 20.f : -.38f;
        a->gravity = exhausted ? this->petalSpeed * .00004f + REG(68) * .01f : -.2f;
    }
    p->fallStartHeight = a->world.pos.y;
    f32 target;
    s16 yaw;
    OotForm_GetAirMovement(p, &target, &yaw, play);
    this->glideSpeed = sqrtf(SQ(a->velocity.x) + SQ(a->velocity.z));
    if (mmAir)
        this->glideYaw = p->yaw;
    if (this->glideSpeed != 0.f)
    {
        this->glideYaw = mmAir ? Player_MmAtan2S(a->velocity.z, a->velocity.x) :
            Math_Atan2S(a->velocity.z, a->velocity.x);
        if (ABS((s16)(a->shape.rot.y - this->glideYaw)) > 0x4000)
        {
            this->glideSpeed = -this->glideSpeed;
            this->glideYaw += 0x8000;
        }
    }
    if (target > 0.f && ABS((s16)(this->glideYaw - yaw)) > 0x4000)
    {
        yaw += 0x8000;
        target = -target;
    }
    Math_SmoothStepToS(&this->tilt, target * 600.f, 8, 4000, 100);
    Math_ScaledStepToS(&this->glideYaw, yaw, 250);
    s16 bank = (s16)(yaw - this->glideYaw) * -2;
    Math_SmoothStepToS(&this->bank, CLAMP(bank, -8000, 8000), 20, 800, 20);
    f32 accel = target == 0.f ? 0.1f : 0.25f;
    target *= this->petalSpeed * 0.0004f * fabsf(Math_SinS(this->tilt));
    Math_StepToF(&this->glideSpeed, target, accel);
    f32 speed = sqrtf(SQ(this->glideSpeed) + SQ(a->velocity.y));
    if (speed > 8.f)
    {
        this->glideSpeed *= 8.f / speed;
        a->velocity.y *= 8.f / speed;
    }
    p->yaw = this->glideYaw;
    p->speedXZ = this->glideSpeed;
    if (!mmAir)
    {
        a->world.rot.y = a->shape.rot.y = this->glideYaw;
        a->speed = this->glideSpeed;
    }
}

static void flowerDust(PlayState* play, Player* p, int launch)
{
    Vec3f pos = p->actor.world.pos;
    Vec3f velocity = { 0, launch ? 0.f : 3.8f, 0 };
    Vec3f accel = { 0, launch ? -1.f : -.1f, 0 };
    Color_RGBA8 prim = {255,255,55,255}, env = {100,50,0,0};
    if (!launch)
        pos.y += 20.f;
    EffectSsDust_Spawn(play, 0, &pos, &velocity, &accel, &prim, &env,
                       launch ? 500 : 140, launch ? 0 : 23, launch ? 8 : 15, 0);
}

static void dekuBodyAttack(FormStrike* this, PlayState* play, Player* p, u32 flags, u8 mmAttack, s16 radius, u8 power)
{
    if (p->invincibilityTimer > 0 || (p->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_26)) ||
        (p->stateFlags2 & PLAYER_STATE2_14))
        return;
    f32 feet = .5f * (p->bodyPartsPos[PLAYER_BODYPART_L_FOOT].y + p->bodyPartsPos[PLAYER_BODYPART_R_FOOT].y);
    f32 head = p->bodyPartsPos[PLAYER_BODYPART_HEAD].y + 10.f;
    f32 dy = p->actor.world.pos.y - p->actor.prevPos.y;
    hit(this, play, p, flags, mmAttack, radius, fabsf(head - feet), 0.f, power);
    this->attack.dim.pos.y = dy + MIN(head, feet);
}

static void flower(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    Actor* a = &p->actor;
    int held = !!(input->cur.button & A_BUTTON);
    int pressed = !!(input->press.button & A_BUTTON);
    input->press.button &= ~A_BUTTON;
    if (this->base.action == FORM_ACTION_GLIDE || this->base.action == FORM_ACTION_GLIDE_STRUGGLE)
    {
        glide(this, play, p, input, pressed);
        return;
    }
    if (this->base.action == FORM_ACTION_LAUNCH)
    {
        if ((a->bgCheckFlags & BGCHECKFLAG_CEILING) || (a->velocity.y <= 0.f && this->charge < 10))
        {
            a->velocity.y = MIN(0.f, a->velocity.y);
            ((void (*)(Player*, PlayState*))OverlayAddr(0x80835c98))(p, play);
            finish(this, play, p);
        }
        else if (a->velocity.y > 0.f)
        {
            a->minVelocityY = -20.f;
            a->gravity = -5.5f;
            flowerDust(play, p, 1);
            dekuBodyAttack(this, play, p, DMG_HAMMER_JUMP, 17, 20, 2);
        }
        else
        {
            a->minVelocityY = -10.f;
            a->gravity = -0.5f;
            if (a->velocity.y < 0.f)
                LinkAnimation_Update(play, &p->skelAnime);
            if (p->skelAnime.curFrame > 6.f)
            {
                this->base.action = FORM_ACTION_GLIDE;
                this->timer = 9999;
                this->rotorSoundTimer = 1;
                this->base.flowerPetalAngle = this->bank = this->tilt = this->petalSpeed = 0;
                this->glideSpeed = 0.f;
                this->glideYaw = a->shape.rot.y;
                a->velocity.y = 6.f;
                comboEnemySfxActor(a, 0x1850);
            }
        }
        return;
    }

    input->cur.button &= ~A_BUTTON;
    LinkAnimation_Update(play, &p->skelAnime);
    p->speedXZ = a->speed = 0.f;
    DynaPolyActor* floor = DynaPoly_GetActor(&play->colCtx, a->floorBgId);
    if (!floor || floor->actor.id != ACTOR_OOT_DEKU_FLOWER)
    {
        finish(this, play, p);
        return;
    }
    int buried = this->burrowDepth == -3900.f && this->burrowVelocity <= 0.f;
    if (this->burrowVelocity > 0.f)
    {
        this->burrowDepth += this->burrowVelocity;
        if (this->burrowDepth >= 0.f)
        {
            this->launchOrigin = a->world.pos;
            a->shape.yOffset = 0.f;
            a->bgCheckFlags &= ~(BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH);
            a->world.pos.y += this->burrowDepth * 0.01f;
            f32 launch = this->burrowVelocity * (this->gold ? 0.0174f : 0.01f);
            ((void (*)(Player*, void*, f32, PlayState*, u16))OverlayAddr(0x80836a40))(
                p, (void*)&gPlayerAnim_pn_kakku, launch, play, 0x6800);
            p->fallStartHeight = a->world.pos.y;
            a->shape.shadowDraw = this->flowerShadow;
            a->shape.shadowScale = this->flowerShadowScale;
            this->flowerShadowOwned = 0;
            Actor_SetScale(a, .01f);
            this->base.action = FORM_ACTION_LAUNCH;
            this->timer = 0;
            dekuBodyAttack(this, play, p, DMG_HAMMER_JUMP, 17, 20, 2);
            return;
        }
    }
    else if (this->burrowDepth > -1000.f)
    {
        this->burrowDepth = -1000.f;
        this->burrowVelocity = 0.f;
    }
    else if (this->burrowDepth > -3900.f)
    {
        this->burrowVelocity = MAX(this->burrowVelocity - 22.f, -170.f);
        this->burrowDepth = MAX(this->burrowDepth + this->burrowVelocity, -3900.f);
        if (this->burrowDepth == -3900.f)
        {
            a->world.pos.x = floor->actor.world.pos.x;
            a->world.pos.z = floor->actor.world.pos.z;
            a->scale.y = 0.01f;
            p->yaw = a->shape.rot.y = a->world.rot.y = Camera_GetInputDirYaw(GET_ACTIVE_CAM(play));
        }
        else
        {
            a->scale.y = 0.01f + Math_SinS((1000.f + this->burrowDepth) * -30.f) * 0.004f;
            a->scale.x = a->scale.z = 0.01f + this->burrowVelocity * 0.000015f;
            a->shape.rot.y += (s16)(this->burrowVelocity * 130.f);
            f32 dist = Math_Vec3f_DistXZ(&a->world.pos, &floor->actor.world.pos);
            if (dist > 0.f)
            {
                f32 step = 1.f / MAX(1.f, dist);
                a->world.pos.x += (floor->actor.world.pos.x - a->world.pos.x) * step;
                a->world.pos.z += (floor->actor.world.pos.z - a->world.pos.z) * step;
            }
        }
    }
    else if (held)
    {
        if (this->charge < 15 && ++this->charge == 10)
            flowerDust(play, p, 0);
    }
    else
    {
        Vec3f pos = a->world.pos;
        f32 ceiling;
        CollisionPoly* poly;
        s32 bgId;
        pos.y -= 20.f;
        if (BgCheck_EntityCheckCeiling(&play->colCtx, &ceiling, &pos, 30.f, &poly, &bgId, a))
            this->charge = 0;
        else
        {
            this->burrowVelocity = this->charge >= 10 ? 2700.f : 1450.f;
            comboEnemySfxActor(a, 0x08e3);
        }
    }
    if (buried)
    {
        s16 yaw;
        f32 speed;
        ((s32 (*)(Player*, f32*, s16*, f32, PlayState*))OverlayAddr(0x80835338))(p, &speed, &yaw, .018f, play);
        Math_ScaledStepToS(&p->yaw, yaw, 600);
        a->world.rot.y = a->shape.rot.y = p->yaw;
    }
    if (this->burrowDepth > -3900.f && (p->floorSfxOffset == 0 || p->floorSfxOffset == 1))
    {
        Actor_SpawnFloorDustRing(play, a, &a->world.pos, 12.f, 4, 0.f, 10, 50, 1);
        EffectSsHahen_SpawnBurst(play, &a->world.pos, 3.f, 0, 4, 8, 2, -1, 10, NULL);
    }
    a->shape.yOffset = this->burrowDepth;
    if (this->burrowDepth < -1500.f && this->budFrames < 8 && ++this->budFrames == 8)
        comboEnemySfxActor(a, 0x09a0);
}

static int dekuWaterIsDeep(PlayState* play, Player* p)
{
    Actor* actor = &p->actor;
    if (actor->depthInWater <= 0.f)
        return 0;
    f32 surfaceY = actor->world.pos.y + actor->depthInWater;
    Vec3f probe = { actor->world.pos.x, surfaceY + 30.f, actor->world.pos.z };
    CollisionPoly* floorPoly = NULL;
    s32 floorBgId;
    f32 floorY = BgCheck_EntityRaycastDown4(&play->colCtx, &floorPoly, &floorBgId, actor, &probe);
    return !floorPoly || floorY > surfaceY ||
        surfaceY - floorY > ((f32*)p->ageProperties)[0x2c / sizeof(f32)];
}

static void dekuLandingImpact(PlayState* play, Player* p, int closedPetals)
{
    s32 impact = 0;
    if (closedPetals)
        ((void (*)(Player*))OverlayAddr(0x80830898))(p);
    else
        impact = ((s32 (*)(PlayState*, Player*))OverlayAddr(0x80841f08))(play, p);
    if (impact >= 0)
    {
        const ComboImportedPlayerAnimationHeader* anim = (p->modelAnimType == 1 || p->modelAnimType == 2) ?
            &gPlayerAnim_form_deku_landing : &gPlayerAnim_form_deku_land;
        void (*land)(Player*, const ComboImportedPlayerAnimationHeader*, PlayState*) = OverlayAddr(0x808381b4);
        land(p, anim, play);
        if (impact > 0)
        {
            p->skelAnime.endFrame = 8.f;
            p->av2.actionVar2 = impact == 1 ? 10 : 20;
        }
    }
}

static int landOnFlowerOrFloor(FormStrike* this, PlayState* play, Player* p, int flying)
{
    int closedPetals = p->skelAnime.animation == (void*)&gPlayerAnim_pn_kakkufinish ||
                       p->skelAnime.animation == (void*)&gPlayerAnim_pn_rakkafinish;
    if (flying)
    {
        if (closedPetals)
            flowerLanding(this);
        finish(this, play, p);
        p->upperLimbRot.x = 0;
        p->stateFlags1 &= ~(PLAYER_STATE1_18 | PLAYER_STATE1_19);
    }
    if (!p->actor.parent && ((play->state.input[0].cur.button & A_BUTTON) ||
        (this->flowerInputFrame == play->gameplayFrames && (this->flowerInput.cur.button & A_BUTTON))))
    {
        DynaPolyActor* floor = dekuFlowerForEntry(play, p);
        if (floor)
        {
            beginFlower(this, play, p, floor);
            return 1;
        }
    }
    if (!flying)
        return 0;

    dekuLandingImpact(play, p, closedPetals);
    return 1;
}

static int Form_RunDekuFlower(FormCombatActor* combat, PlayState* play, Player* p)
{
    FormStrike* this = (FormStrike*)combat;
    int closing = combat->action == FORM_ACTION_GLIDE_EXPIRE || combat->action == FORM_ACTION_GLIDE_CANCEL;
    int flying = closing || combat->action == FORM_ACTION_LAUNCH || combat->action == FORM_ACTION_GLIDE ||
                 combat->action == FORM_ACTION_GLIDE_STRUGGLE;
    int touchedGround = combat->action == FORM_ACTION_IDLE && (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH);
    if (!flying && !touchedGround && combat->action != FORM_ACTION_BURROW)
        return 0;
    if (flying && p->actionFunc != OverlayAddr(0x808421c8))
    {
        finish(this, play, p);
        return 0;
    }
    if (Player_HasItemActionOoT(p) || p->csAction || Play_InCsMode(play) ||
        play->transitionTrigger || OotForm_IsClimbing(p) ||
        (p->stateFlags1 & (PLAYER_STATE1_26 | PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING |
                          PLAYER_ACTOR_STATE_HOLD_ITEM | PLAYER_ACTOR_STATE_GET_ITEM)))
        return 0;
    if ((p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && (flying || touchedGround))
        return landOnFlowerOrFloor(this, play, p, flying);
    if (closing || touchedGround || this->flowerInputFrame != play->gameplayFrames)
        return 0;
    if (combat->action == FORM_ACTION_BURROW && this->burrowDepth == 0.f && this->entryFrame == play->gameplayFrames)
        return 1;
    flower(this, play, p, &this->flowerInput);
    if (flying && Config_Flag(CFG_OOT_AIR_PHYSICS_MM) &&
        !((s32 (*)(Player*))OverlayAddr(0x80831c60))(p))
        p->stateFlags2 |= PLAYER_STATE2_5;
    Actor* a = &p->actor;
    if (combat->action != FORM_ACTION_BURROW && a->velocity.y < 0.f &&
        dekuWaterIsDeep(play, p) && gOotFormRemainingHops && gSave.info.playerData.health &&
        (!p->talkActor || !(p->talkActor->flags & ACTOR_FLAG_TALK_OFFER_AUTO_ACCEPTED)))
    {
        combat->waterHop(&combat->actor, play, p, &gOotFormRemainingHops);
        return 1;
    }
    return combat->action != FORM_ACTION_IDLE;
}

static int Form_RunDekuLanding(FormCombatActor* combat, PlayState* play, Player* p)
{
    if (p != GET_PLAYER(play) || OotPlayerForm() != ITEM_OOT_FORM_DEKU ||
        p->actionFunc != OverlayAddr(0x808421c8) || !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
        Player_HasItemActionOoT(p) || p->csAction || Play_InCsMode(play) ||
        play->transitionTrigger || OotForm_IsClimbing(p) ||
        (p->stateFlags1 & (PLAYER_STATE1_26 | PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING |
                          PLAYER_ACTOR_STATE_HOLD_ITEM | PLAYER_ACTOR_STATE_GET_ITEM)))
        return 0;

    if (!Config_Flag(CFG_OOT_AIR_PHYSICS_MM) &&
        ((p->stateFlags2 & PLAYER_STATE2_19) ||
         (p->stateFlags1 & (PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_ACTOR_CARRY)) ||
         p->skelAnime.animation == (void*)0x04003148 || p->fallDistance <= 80 || p->fallDistance >= 800 ||
         p->controlStickDirections[p->controlStickDataIndex] != 0))
        return 0;

    FormStrike* this = (FormStrike*)combat;
    int closedPetals = p->skelAnime.animation == (void*)&gPlayerAnim_pn_kakkufinish ||
                       p->skelAnime.animation == (void*)&gPlayerAnim_pn_rakkafinish;
    p->stateFlags1 &= ~(PLAYER_STATE1_18 | PLAYER_STATE1_19);
    if (closedPetals)
        flowerLanding(this);
    if (combat->action == FORM_ACTION_DEKU_HOP_SPIN)
        finish(this, play, p);
    if (landOnFlowerOrFloor(this, play, p, 0))
        return 1;
    dekuLandingImpact(play, p, closedPetals);
    return 1;
}

static void beginDekuSpin(FormStrike* this, PlayState* play, Player* p, int hop)
{
    if (!hop)
    {
        Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 0);
        p->stateFlags1 &= ~(PLAYER_STATE1_PARALLEL | PLAYER_STATE1_LOCK_ON_FORCED_TO_RELEASE);
    }
    this->spinModelYaw = p->actor.shape.rot.y - p->yaw;
    p->actor.shape.rot.y = p->yaw;
    this->spinNativeAction = p->actionFunc;
    this->base.action = hop ? FORM_ACTION_DEKU_HOP_SPIN : FORM_ACTION_DEKU_SPIN;
    this->spinSpeed = 20000;
    this->spinRemaining = 0x30000;
    this->entryFrame = play->gameplayFrames;
    LinkAnimation_Change(play, &p->skelAnime, (void*)&gPlayerAnim_pn_attack, 1.f, 0.f,
                         gPlayerAnim_pn_attack.frameCount - 1.f, ANIMMODE_ONCE, -6.f);
    if (this->base.drawPose && this->base.drawPose != p->skelAnime.jointTable && p->skelAnime.morphWeight > 0.f)
        memcpy(p->skelAnime.morphTable, this->base.drawPose, p->skelAnime.limbCount * sizeof(Vec3s));
    comboEnemySfxActor(&p->actor, 0x09a9);
}

static int Form_RunDekuSpin(FormCombatActor* combat, PlayState* play, Player* p)
{
    FormStrike* this = (FormStrike*)combat;
    int hop = combat->action == FORM_ACTION_DEKU_HOP_SPIN;
    if (!hop && combat->action != FORM_ACTION_DEKU_SPIN)
        return 0;
    if (p->actionFunc != this->spinNativeAction || p->csAction ||
        (!hop && !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND)))
    {
        finish(this, play, p);
        return 0;
    }
    if (this->entryFrame == play->gameplayFrames)
        return 1;
    if (hop)
        return 0;

    p->stateFlags2 |= PLAYER_STATE2_5 | PLAYER_STATE2_6;
    LinkAnimation_Update(play, &p->skelAnime);
    s16 yaw;
    f32 target;
    ((s32 (*)(Player*, f32*, s16*, f32, PlayState*))OverlayAddr(0x80835338))(p, &target, &yaw, .018f, play);
    target *= 1.f - .9f * ((11100.f - this->spinSpeed) / 11100.f);
    int opposite = ABS((s16)(p->yaw - yaw)) > 0x6000;
    if (!opposite || Math_StepToF(&p->speedXZ, 0.f, R_DECELERATE_RATE * .01f))
    {
        if (opposite)
        {
            target = 0.f; yaw = p->yaw;
        }
        Math_AsymStepToF(&p->speedXZ, target, REG(19) * .01f, 1.5f);
        Math_ScaledStepToS(&p->yaw, yaw, REG(27));
    }
    this->spinSpeed -= 800;
    this->spinModelYaw += this->spinSpeed;
    p->actor.shape.rot.y = p->yaw;
    this->spinRemaining -= this->spinSpeed;
    combat->spinEffects = 3;
    if (this->spinSpeed > 9500 && p->floorSfxOffset <= 1)
        Actor_SpawnFloorDustRing(play, &p->actor, &p->actor.world.pos, 2.f, 1, 2.5f, 10, 18, 1);
    if (this->spinRemaining <= 0)
    {
        p->actor.shape.rot.y = p->yaw;
        finish(this, play, p);
        ((void (*)(Player*, PlayState*))OverlayAddr(0x8083b004))(p, play);
        combat->spinEffects = 1;
    }
    else
    {
        dekuBodyAttack(this, play, p, DMG_DEKU_STICK, FORM_MM_ATTACK_DEKU_SPIN, 30, 1);
    }
    return 1;
}

static void Form_AfterDekuHopSpin(FormCombatActor* combat, Player* p)
{
    if (combat->action != FORM_ACTION_DEKU_HOP_SPIN ||
        p->skelAnime.animation != (void*)&gPlayerAnim_pn_attack || (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND))
        return;
    FormStrike* this = (FormStrike*)combat;
    p->stateFlags2 |= PLAYER_STATE2_5 | PLAYER_STATE2_6;
    this->spinSpeed -= 800;
    this->spinModelYaw += this->spinSpeed;
    p->actor.shape.rot.y = p->yaw;
}

static void updateFormInput(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    int spinPressed = (input->press.button & A_BUTTON) != 0;
    if (this->base.action == FORM_ACTION_GLIDE_CANCEL || this->base.action == FORM_ACTION_GLIDE_EXPIRE)
    {
        if (p->skelAnime.animation != (void*)&gPlayerAnim_pn_kakkufinish &&
            p->skelAnime.animation != (void*)&gPlayerAnim_pn_rakkafinish)
            finish(this, play, p);
        return;
    }
    if ((this->base.action >= FORM_ACTION_BURROW && this->base.action <= FORM_ACTION_GLIDE) ||
        this->base.action == FORM_ACTION_GLIDE_STRUGGLE)
    {
        this->flowerInput = *input;
        this->flowerInputFrame = play->gameplayFrames;
        input->cur.button &= ~A_BUTTON;
        input->press.button &= ~A_BUTTON;
        input->rel.button &= ~A_BUTTON;
        return;
    }
    if (this->base.action == FORM_ACTION_DEKU_SPIN || this->base.action == FORM_ACTION_DEKU_HOP_SPIN)
    {
        input->cur.button &= ~A_BUTTON;
        input->press.button &= ~A_BUTTON;
        input->rel.button &= ~A_BUTTON;
        return;
    }
    Actor* bubble = this->base.actor.child;
    if (bubble && (!bubble->update || bubble->parent != &this->base.actor))
    {
        if (bubble->parent == &this->base.actor)
            bubble->parent = NULL;
        bubble = this->base.actor.child = NULL;
        this->base.bubbleCharge = 0.f;
    }
    if (this->base.action == FORM_ACTION_BUBBLE)
    {
        if (this->base.bubbleAimMode == FORM_BUBBLE_AIM_NONE)
        {
            finish(this, play, p);
            return;
        }
        if (input->press.button & (A_BUTTON | R_TRIG | U_CBUTTONS | D_CBUTTONS | L_CBUTTONS | R_CBUTTONS))
        {
            finish(this, play, p);
            input->cur.button &= ~A_BUTTON;
            input->press.button &= ~A_BUTTON;
            input->rel.button &= ~A_BUTTON;
            return;
        }
        if (bubble)
        {
            flashFormMagic(this);
            if (this->poseTime < 2)
                ++this->poseTime;
            if (this->poseTime >= 2 && !(input->cur.button & B_BUTTON))
            {
                bubble->params = 1;
                bubble->parent = NULL;
                this->base.actor.child = NULL;
                this->base.bubbleCharge = 0.f;
                this->base.meleePose = &gPlayerAnim_pn_tamahaki;
                this->base.meleeFrame = 0;
                this->poseTime = 1;
                resetFormMagic(this, play);
            }
            return;
        }
        resetFormMagic(this, play);
        if (this->base.meleePose)
        {
            if (this->poseTime < this->base.meleePose->frameCount)
            {
                this->base.meleeFrame = this->poseTime++;
                return;
            }
            this->base.meleePose = NULL;
        }
        if (this->poseTime < gPlayerAnim_pn_tamahakidf.frameCount)
        {
            ++this->poseTime;
            return;
        }
        if (((input->press.button & B_BUTTON) || (this->holdB && (input->cur.button & B_BUTTON))) &&
            p->doorType == PLAYER_DOORTYPE_NONE)
        {
            this->holdB = 0;
            if (gSaveContext.magicState != MAGIC_STATE_IDLE ||
                (!comboIsChateauActive() && gSave.info.playerData.magic < 2))
            {
                PlaySound(NA_SE_SY_ERROR);
                return;
            }
            bubble = spawnAtPlayer(play, p, ACTOR_OOT_DEKU_BUBBLE, p->actor.focus.pos, p->actor.shape.rot.y, 0);
            if (bubble && bubble->update)
            {
                Magic_Decrement();
                Magic_Decrement();
                this->base.actor.child = bubble;
                bubble->parent = &this->base.actor;
                this->base.bubbleCharge = 0.f;
                this->poseTime = 0;
                flashFormMagic(this);
            }
        }
        return;
    }
    else if (spinPressed && (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND))
    {
        int wallAction = (p->actor.bgCheckFlags & BGCHECKFLAG_PLAYER_WALL_INTERACT) &&
            (p->stateFlags2 & (PLAYER_STATE2_0 | PLAYER_STATE2_2));
        if (p->doorType != PLAYER_DOORTYPE_NONE || (p->interactRangeActor && p->gi != 0) ||
            (((input->cur.button & Z_TRIG) ||
              (p->stateFlags1 & (PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS | PLAYER_STATE1_PARALLEL))) &&
             stickDirection(play, p, input) > 0) ||
            (p->stateFlags1 & (PLAYER_STATE1_ACTOR_CARRY | PLAYER_STATE1_SHIELDING | PLAYER_STATE1_20)) ||
            ((p->stateFlags2 & PLAYER_STATE2_CAN_ACCEPT_TALK_OFFER) && p->talkActor) ||
            (p->stateFlags2 & PLAYER_STATE2_DO_ACTION_ENTER) || wallAction)
            return;
        DynaPolyActor* dyna = dekuFlowerForEntry(play, p);
        input->cur.button &= ~A_BUTTON;
        input->press.button &= ~A_BUTTON;
        input->rel.button &= ~A_BUTTON;
        if (dyna)
        {
            beginFlower(this, play, p, dyna);
        }
        else
        {
            beginDekuSpin(this, play, p, 0);
        }
        return;
    }
    if ((input->press.button & B_BUTTON) && !bubble && gSave.info.playerData.isMagicAcquired &&
        p->doorType == PLAYER_DOORTYPE_NONE)
    {
        if (Form_DekuAimMode(play, p, input, FORM_BUBBLE_AIM_NONE) == FORM_BUBBLE_AIM_NONE)
            return;
        this->base.action = FORM_ACTION_BUBBLE;
        this->base.meleePose = NULL;
        this->base.bubbleCharge = 0.f;
        this->poseTime = 0;
        this->holdB = 1;
        this->base.aimPitch = p->actor.focus.rot.x;
        this->base.aimYaw = p->actor.shape.rot.y;
    }
}

static void flowerPitch(Vec3f* anchor, const Vec3f* previous, s16 axis, s16 yaw,
                        f32 bias, s16* pitch, f32* velocity)
{
    f32 radius = 20.f * Math_SinS(axis);
    anchor->x += Math_SinS(yaw) * radius;
    anchor->z += Math_CosS(yaw) * radius;
    anchor->y -= 20.f * Math_CosS(axis);
    f32 dx = anchor->x - previous->x, dz = anchor->z - previous->z;
    f32 distance = sqrtf(dx * dx + dz * dz);
    s16 direction = distance <= 1.f ? yaw : Math_Atan2S(dz, dx);
    s16 target = Math_Atan2S(anchor->y - previous->y, Math_CosS(direction - yaw) * distance + bias);
    target = CLAMP(target, -8000, 8000);
    *velocity += *pitch < target ? 20.f : -20.f;
    *velocity = CLAMP(*velocity, -2000.f, 2000.f);
    *pitch += (s16)*velocity;
    if ((target - *pitch) * (s16)*velocity < 0)
        *pitch = target;
}

static void flowerLimb(FormStrike* this, Player* p, int limb, Gfx** dl, Vec3f* pos, Vec3s* rot)
{
    if (this->base.action == FORM_ACTION_BURROW)
    {
        if (limb == PLAYER_LIMB_ROOT && this->budFrames)
            Form_DrawFlowerBud(gPlay, this->burrowDepth, this->budFrames, this->charge);
        if (this->burrowDepth <= -3900.f)
            *dl = NULL;
        return;
    }
    if (this->base.action != FORM_ACTION_GLIDE && this->base.action != FORM_ACTION_GLIDE_STRUGGLE &&
        !(this->base.action == FORM_ACTION_LAUNCH && this->charge >= 10))
        return;
    if (limb == PLAYER_LIMB_ROOT)
    {
        Vec3f anchor = p->actor.world.pos;
        Vec3f* left = &p->bodyPartsPos[PLAYER_BODYPART_L_FOOT];
        Vec3f* right = &p->bodyPartsPos[PLAYER_BODYPART_R_FOOT];
        Vec3f feet = { (left->x + right->x) * .5f, (left->y + right->y) * .5f, (left->z + right->z) * .5f };
        anchor.y += 60.f;
        flowerPitch(&anchor, &p->bodyPartsPos[PLAYER_BODYPART_WAIST], this->tilt, p->actor.shape.rot.y,
                    0.f, &this->bodyPitch[0], &this->pitchVelocity[0]);
        flowerPitch(&anchor, &feet, this->bodyPitch[0], p->actor.shape.rot.y,
                    -1.9f, &this->bodyPitch[1], &this->pitchVelocity[1]);
        Matrix_Translate(pos->x + (anchor.x - p->actor.world.pos.x), pos->y + (anchor.y - p->actor.world.pos.y),
                         pos->z + (anchor.z - p->actor.world.pos.z), MTXMODE_APPLY);
        Matrix_RotateXS(this->bodyPitch[1], MTXMODE_APPLY);
        Matrix_RotateZS(this->bank, MTXMODE_APPLY);
        Matrix_RotateZYX(rot->x, rot->y, rot->z, MTXMODE_APPLY);
        p->upperLimbRot.x = this->bodyPitch[0] - this->bodyPitch[1];
        *pos = (Vec3f){0};
        *rot = (Vec3s){0};
    }
    else if (limb == PLAYER_LIMB_L_HAND || limb == PLAYER_LIMB_R_HAND)
    {
        rot->z -= this->tilt;
    }
}

static void skipOnWater(FormStrike* this, PlayState* play, Player* p, u8* hops)
{
    Actor* link = &p->actor;
    if (link->depthInWater <= 0.f)
    {
        if (link->bgCheckFlags & BGCHECKFLAG_GROUND)
        {
            *hops = 5;
            gOotFormWaterHopActive = 0;
        }
        return;
    }
    if ((link->bgCheckFlags & BGCHECKFLAG_GROUND) && link->depthInWater <= 24.f)
    {
        *hops = 5;
        gOotFormWaterHopActive = 0;
        this->base.waterPose = NULL;
        return;
    }
    if (!*hops || link->velocity.y > 0.f)
        return;
    if ((this->base.action >= FORM_ACTION_BURROW && this->base.action <= FORM_ACTION_GLIDE) ||
        (this->base.action >= FORM_ACTION_GLIDE_STRUGGLE && this->base.action <= FORM_ACTION_GLIDE_EXPIRE))
        finish(this, play, p);
    unsigned index = 5 - *hops;
    gOotFormWaterHopActive = 1;
    f32 speedXZ = p->speedXZ;
    if (!Config_Flag(CFG_OOT_AIR_PHYSICS_MM) && p->meleeWeaponState == 0)
        speedXZ = CLAMP(speedXZ, -(R_RUN_SPEED_LIMIT / 100.f), R_RUN_SPEED_LIMIT / 100.f);
    f32 speed = OotForm_DekuJumpVelocity(speedXZ, *hops, 1);
    int running = speedXZ > 4.f && ABS((s16)(p->yaw - link->shape.rot.y)) < 0x1000;
    void* pose = running ? (void*)0x04003148 : (void*)0x04002fe0;
    this->base.waterPose = running ? &gPlayerAnim_form_deku_run_jump : &gPlayerAnim_form_deku_jump;
    this->base.waterFrame = this->waterLanding = 0;
    if (index == 4)
        pose = (void*)this->base.waterPose;
    link->world.pos.y += link->depthInWater;
    link->depthInWater = 0.f;
    p->stateFlags1 &= ~PLAYER_ACTOR_STATE_WATER;
    link->bgCheckFlags &= ~(BGCHECKFLAG_WATER | BGCHECKFLAG_WATER_TOUCH | BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH);
    ((void (*)(Player*, void*, f32, PlayState*, u16))OverlayAddr(0x80836a40))(p, pose, speed, play, 0x6814);
    if (Config_Flag(CFG_OOT_AIR_PHYSICS_MM))
        p->av2.actionVar2 = 1;
    p->speedXZ = speedXZ;
    link->velocity.y = speed;
    p->fallStartHeight = link->world.pos.y;
    EffectSsGSplash_Spawn(play, &link->world.pos, NULL, NULL, 1, speed * 50.f);
    comboEnemySfxActor(link, 0x9b0 + index);
    if (!--*hops)
    {
        finish(this, play, p);
        p->av2.actionVar2 = 1;
        beginDekuSpin(this, play, p, 1);
    }
}

#include "form_combat/water.h"
#include "form_combat/player_actions.h"

static s16 formMovementCameraMode(FormCombatActor* combat, Camera* camera, s16 mode)
{
    FormStrike* this = (FormStrike*)combat;
    Player* p = GET_PLAYER(camera->play);
    FormTravelCamera travel = { .mode = mode };
    int field = fieldCamera(camera);
    int active = followCamera(camera, p);
    int moving = movementCameraMode(mode);
    if (active && field && moving && !p->focusActor)
    {
        if (combat->action == FORM_ACTION_BURROW && this->burrowDepth < -1500.f)
        {
            travel.update = Form_UpdateFlowerCamera;
            travel.view = 3;
            travel.engineMode = 1;
        }
        else if ((combat->action == FORM_ACTION_GLIDE || combat->action == FORM_ACTION_GLIDE_STRUGGLE ||
                    (combat->action == FORM_ACTION_LAUNCH && this->charge >= 10)) && p->actor.velocity.y < 0.f)
        {
            travel.update = Form_UpdateFlowerCamera;
            travel.engineMode = !!(p->stateFlags1 & (PLAYER_STATE1_PARALLEL | PLAYER_STATE1_LOCK_ON_FORCED_TO_RELEASE));
            travel.view = travel.engineMode ? 2 : 1;
        }
    }
    return applyTravelCamera(combat, camera, travel);
}

static void combatLimb(FormCombatActor* combat, Player* p, int limb, Gfx** dl, Vec3f* pos, Vec3s* rot)
{
    if (limb == PLAYER_LIMB_ROOT &&
        (combat->action == FORM_ACTION_DEKU_SPIN || combat->action == FORM_ACTION_DEKU_HOP_SPIN))
        Matrix_RotateYS(((FormStrike*)combat)->spinModelYaw, MTXMODE_APPLY);
    flowerLimb((FormStrike*)combat, p, limb, dl, pos, rot);
    Form_AimLimb(combat, p, limb, dl, pos, rot);
}

static void drawFormAttack(FormStrike* this, PlayState* play, Player* p, int limb)
{
    Form_DekuEffectsLimb(&this->base, play, limb);
    if (this->base.action == FORM_ACTION_BUBBLE && limb == PLAYER_LIMB_HEAD)
    {
        Vec3f head = { 1800.f, -300.f, 0.f };
        Matrix_MultVec3f(&head, &p->bodyPartsPos[PLAYER_BODYPART_HEAD]);
        Actor* bubble = this->base.actor.child;
        if (bubble && bubble->update && bubble->parent == &this->base.actor)
        {
            Vec3f mouth = { 1300.f, -400.f, 0.f };
            Matrix_MultVec3f(&mouth, &bubble->world.pos);
            Matrix_RotateYS(0x4000, MTXMODE_APPLY);
            Matrix_MtxFToYXZRotS(Matrix_GetCurrent(), &bubble->world.rot, 0);
            bubble->shape.rot = bubble->world.rot;
            Matrix_Pop();
        }
        else if (this->base.meleePose == &gPlayerAnim_pn_tamahaki)
        {
            Matrix_Pop();
        }
        return;
    }
}

static int skipBodyCollision(FormCombatActor* combat, PlayState* play, Player* p, int overlap)
{
    return combat->action == FORM_ACTION_BURROW || (overlap && combat->action == FORM_ACTION_WATER_FAIL);
}

static void dekuBgCheck(PlayState* play, Actor* actor, f32 wallHeight, f32 wallRadius, f32 ceilingHeight, u32 flags)
{
    if (actor == &GET_PLAYER(play)->actor && OotForm_CombatAction(play) == FORM_ACTION_BURROW)
    {
        f32 prevY = actor->prevPos.y;
        actor->prevPos.y -= 40.f;
        actor->bgCheckFlags &= ~(BGCHECKFLAG_WALL | BGCHECKFLAG_PLAYER_WALL_INTERACT | BGCHECKFLAG_CEILING);
        Actor_UpdateBgCheckInfo(play, actor, wallHeight, wallRadius, ceilingHeight,
                                flags & (UPDBGCHECKINFO_FLAG_FLOOR | 0x10));
        actor->prevPos.y = prevY;
        return;
    }
    Actor_UpdateBgCheckInfo(play, actor, wallHeight, wallRadius, ceilingHeight, flags);
}

static void dekuMove(Actor* actor)
{
    if (actor == &GET_PLAYER(gPlay)->actor && actor->shape.yOffset < -1500.f &&
        ((Player*)actor)->pushedSpeed != 0.f && OotForm_CombatAction(gPlay) == FORM_ACTION_BURROW)
    {
        actor->velocity.x = actor->speed * Math_SinS(actor->world.rot.y);
        actor->velocity.z = actor->speed * Math_CosS(actor->world.rot.y);
    }
    Actor_UpdatePos(actor);
}

static void initForm(FormStrike* this)
{
    Form_GroundEffectsInit();
    gFormPlayerBgCheck = dekuBgCheck;
    gFormPlayerMove = dekuMove;
    this->base.skipBodyCollision = skipBodyCollision;
    this->base.waterHop = waterHop;
    this->base.waterOwnsAction = waterOwnsAction;
    this->base.cameraMode = formMovementCameraMode;
    this->base.aimLimb = combatLimb;
}

static void updateFormEffects(FormStrike* this, PlayState* play)
{
    flowerFragmentUpdate(this, GET_PLAYER(play));
    Form_GroundEffectsUpdate(&this->base, play, GET_PLAYER(play));
}

static void Strike_Draw(FormStrike* this, PlayState* play)
{
    if (OotPlayerForm() != FORM_MASK)
        return;
    flowerFragmentDraw(this, play);
    Form_GroundEffectsDraw(play);
}

#include "form_combat/controller.h"
