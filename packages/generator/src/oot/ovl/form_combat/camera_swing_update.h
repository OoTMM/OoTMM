#ifndef OOT_FORM_COMBAT_CAMERA_SWING_UPDATE_H
#define OOT_FORM_COMBAT_CAMERA_SWING_UPDATE_H

#include "camera_swing.h"

Vec3f OLib_Vec3fDistNormalize(Vec3f* from, Vec3f* to);
VecSphGeo OLib_Vec3fToVecGeo(Vec3f* vector);
Vec3f Camera_BGCheckCorner(Vec3f* a, Vec3f* b, FormCameraCollision* forward, FormCameraCollision* reverse);

static void readNormal(FormCameraCollision* hit)
{
    hit->normal.x = COLPOLY_GET_NORMAL(hit->poly->normal.x);
    hit->normal.y = COLPOLY_GET_NORMAL(hit->poly->normal.y);
    hit->normal.z = COLPOLY_GET_NORMAL(hit->poly->normal.z);
}

static s32 probe(Camera* camera, Vec3f* from, FormCameraCollision* hit, s32 flags, int reverse)
{
    CollisionContext* ctx = &camera->play->colCtx;
    Vec3f unit = OLib_Vec3fDistNormalize(from, &hit->pos);
    Vec3f end = hit->pos;
    Vec3f contact;
    if (!reverse)
        Math_Vec3f_Sum(&end, &unit, &end);
    if (!BgCheck_CameraLineTest1(ctx, from, &end, &contact, &hit->poly, !(flags & 1), 1, !(flags & 2), -1, &hit->bgId))
    {
        contact = hit->pos;
        contact.y += 5.f;
        f32 floor = hit->pos.y - 20.f;
        if (!reverse)
        {
            if (flags && camera->focalActor->floorPoly)
            {
                hit->poly = camera->focalActor->floorPoly;
                hit->bgId = camera->focalActor->floorBgId;
                readNormal(hit);
                if (Math3D_LineSegVsPlane(hit->normal.x, hit->normal.y, hit->normal.z,
                                          hit->poly->dist, from, &end, &contact, 1))
                {
                    contact.y += 5.f;
                    floor = hit->pos.y;
                }
            }
            else
            {
                floor = BgCheck_CameraRaycastDown2(ctx, &hit->poly, &hit->bgId, &contact);
            }
        }
        if (hit->pos.y - floor > 5.f || !hit->poly)
        {
            hit->normal = (Vec3f){ -unit.x, -unit.y, -unit.z };
            return 0;
        }
    }
    readNormal(hit);
    hit->pos = contact;
    if (!reverse)
        Math_Vec3f_Sum(&hit->pos, &hit->normal, &hit->pos);
    return hit->bgId + 1;
}

static inline void Form_CameraProbeEye(Camera* camera, Vec3f* from, Vec3f* to, s32 flags)
{
    FormCameraCollision hit;
    hit.pos = *to;
    probe(camera, from, &hit, flags, 0);
    *to = hit.pos;
}

static s32 classify(Camera* camera, VecSphGeo* direction, FormCameraSwing* swing, s16 flags)
{
    FormCameraCollision* a = &swing->forward;
    FormCameraCollision* b = &swing->reverse;
    a->pos = camera->eyeNext;
    s32 front = probe(camera, &camera->at, a, 0, 0);
    if (!front)
        return 0;
    a->direction = OLib_Vec3fToVecGeo(&a->normal);
    if (a->direction.pitch > 0x2ee0)
        a->direction.yaw = direction->yaw;
    b->pos = camera->at;
    s32 back = probe(camera, &camera->eye, b, 0, 1);
    if (!back || a->poly == b->poly || front != back)
        return 3;
    b->direction = OLib_Vec3fToVecGeo(&b->normal);
    if (b->direction.pitch > 0x2ee0)
        b->direction.yaw = direction->yaw + 0x8000;
    f32 cosine;
    Math3D_CosOut(&a->normal, &b->normal, &cosine);
    if (cosine < -.5f)
        return 6;
    return cosine > .5f || (flags & 2) ? 3 : 1;
}

static f32 planeDistance(FormCameraCollision* hit, Vec3f* pos)
{
    return hit->normal.x * pos->x + hit->normal.y * pos->y + hit->normal.z * pos->z + hit->poly->dist;
}

static int keepCorner(Camera* camera, FormCameraSwing* swing, f32 minDistance)
{
    if (minDistance < Math_Vec3f_DistXYZ(&camera->at, &swing->closePoint) ||
        planeDistance(&swing->reverse, &camera->at) > 0.f ||
        Math_Vec3f_DistXYZ(&camera->eye, &swing->reverse.pos) < 10.f ||
        planeDistance(&swing->forward, &camera->eye) > 0.f || swing->forward.normal.y > .5f)
        return 0;
    f32 cosine;
    Math3D_CosOut(&camera->playerPosDelta, &swing->reverse.normal, &cosine);
    return cosine <= 0.f;
}

static s16 interpolateAngle(s16 target, s16 start, f32 scale)
{
    return start + (s16)((s16)(target - start) * scale);
}

static void Form_CameraSwingUpdate(Camera* camera, VecSphGeo* next, VecSphGeo* previous, f32 minDistance,
                            f32 yawRate, FormCameraSwing* swing, s16* flags)
{
    s32 kind;
    if (swing->state == 1 && keepCorner(camera, swing, minDistance))
    {
        kind = 2;
    }
    else
    {
        swing->state = 0;
        kind = classify(camera, next, swing, *flags);
    }
    VecSphGeo direction;
    FormCameraCollision hit;
    if (kind == 1 || kind == 2)
    {
        if (kind == 1)
            swing->closePoint = Camera_BGCheckCorner(&camera->at, &camera->eyeNext, &swing->forward, &swing->reverse);
        Vec3f point;
        Math_Vec3f_Sum(&swing->forward.normal, &swing->reverse.normal, &point);
        Math_Vec3f_Sum(&point, &swing->closePoint, &point);
        direction = OLib_Vec3fDiffToVecGeo(&camera->at, &point);
        direction.r = next->r;
        swing->state = 1;
        swing->rate = 1.5f;
        hit.pos = Camera_AddVecGeoToVec3f(&camera->at, &direction);
        if (!probe(camera, &swing->reverse.pos, &hit, 0, 0))
        {
            f32 scale = camera->speedRatio * .5f + .5f;
            swing->yaw = swing->forward.direction.pitch < 0x2aa8 ? interpolateAngle(next->yaw, previous->yaw, scale) : next->yaw;
            swing->pitch = swing->forward.direction.pitch < 0x2aa8 ? interpolateAngle(next->pitch, previous->pitch, scale) : next->pitch;
        }
        camera->eye = camera->eyeNext = hit.pos;
    }
    else if (kind == 3 || kind == 6)
    {
        f32 distance = Math_Vec3f_DistXYZ(&camera->at, &swing->forward.pos);
        direction.yaw = interpolateAngle(next->yaw, previous->yaw, camera->speedRatio);
        if (distance < 60.f)
        {
            direction.pitch = (*flags & 0x1000) ? previous->pitch : Math_CosS(swing->forward.direction.pitch) * 0x3ffc;
            direction.r = 60.f - distance;
            hit.pos = Camera_AddVecGeoToVec3f(&swing->forward.pos, &direction);
        }
        else
        {
            direction.pitch = interpolateAngle(next->pitch, previous->pitch, camera->speedRatio);
            direction.r = next->r;
            hit.pos = Camera_AddVecGeoToVec3f(&camera->at, &direction);
        }
        probe(camera, &camera->at, &hit, 0, 0);
        camera->eye = hit.pos;
    }
    else
    {
        *flags &= ~0x1000;
        swing->rate = yawRate;
        camera->eye = swing->forward.pos;
    }
}

static Vec3f sFloorNormal;
static Camera* sTrackedCamera;
static Actor* sPlatform;
static Vec3f sPlatformPos;
static u32 sLastFrame;

static s32 Form_RunTravelCamera(Camera* camera, s16 view, s32 (*update)(Camera*, s16))
{
    Actor* player = camera->focalActor;
    CollisionPoly* floor = player->floorPoly;
    s16 engineBgId = camera->bgId;
    f32 engineGround = camera->playerGroundY;
    Vec3f engineNormal = camera->floorNorm;
    if (camera != sTrackedCamera || camera->play->gameplayFrames != sLastFrame + 1)
    {
        sFloorNormal = (Vec3f){ 0.f, 1.f, 0.f };
        sPlatform = NULL;
    }
    sTrackedCamera = camera;
    sLastFrame = camera->play->gameplayFrames;
    if (floor)
    {
        camera->bgId = player->floorBgId;
        camera->playerGroundY = player->floorHeight;
    }
    f32 previousY = camera->focalActorPosRot.pos.y - camera->playerPosDelta.y;
    if (floor && camera->bgId >= 0 && camera->bgId < BG_ACTOR_MAX &&
        fabsf(previousY - camera->playerGroundY) < 11.f)
    {
        DynaPolyActor* platform = DynaPoly_GetActor(&camera->play->colCtx, camera->bgId);
        if (platform)
        {
            Vec3f translation;
            Vec3f* current = &platform->actor.world.pos;
            Vec3f* prior = sPlatform == &platform->actor ? &sPlatformPos : &platform->actor.prevPos;
            Math_Vec3f_Diff(current, prior, &translation);
            Math_Vec3f_Diff(&camera->playerPosDelta, &translation, &camera->playerPosDelta);
            sPlatform = &platform->actor;
            sPlatformPos = *current;
            sFloorNormal = (Vec3f){ COLPOLY_GET_NORMAL(floor->normal.x), COLPOLY_GET_NORMAL(floor->normal.y),
                                    COLPOLY_GET_NORMAL(floor->normal.z) };
            f32 speed = sqrtf(SQ(camera->playerPosDelta.x) + SQ(camera->playerPosDelta.y) + SQ(camera->playerPosDelta.z));
            f32 limit = Player_CameraRunSpeedLimit((Player*)player) * 1.5f;
            camera->xzSpeed = MIN(speed, limit);
            camera->speedRatio = limit > 0.f ? MIN(speed / limit, 1.8f) : 0.f;
        }
    }
    else
    {
        sPlatform = NULL;
    }
    camera->floorNorm = sFloorNormal;
    s32 result = update(camera, view);
    camera->floorNorm = engineNormal;
    camera->playerGroundY = engineGround;
    camera->bgId = engineBgId;
    return result;
}

#endif
