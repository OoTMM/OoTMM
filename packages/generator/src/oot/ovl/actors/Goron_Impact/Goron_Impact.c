#include <combo.h>
#include <combo/custom.h>
#include <combo/common/z_anim_mat.h>

void AnimatedMat_DrawStepXlu(PlayState* play, AnimatedMaterial* matAnim, u32 step);
u32 SurfaceType_GetMaterial(CollisionContext* colCtx, CollisionPoly* poly, s32 bgId);

typedef struct
{
    Vec3f pos, velocity;
    Vec3s rotation, spin;
    f32 scale;
} Fragment;

typedef struct
{
    Actor actor;
    Fragment debris[20];
    s16 age;
    u8 snow;
} GoronImpact;

static void Impact_Init(GoronImpact* this, PlayState* play)
{
    Actor* a = &this->actor;
    Actor* p = &GET_PLAYER(play)->actor;
    MtxF floor;
    if (a->params > 0)
    {
        Actor_SetScale(a, a->params / 100000.f);
    }
    else
    {
        if (!p->floorPoly)
        {
            Actor_Kill(a);
            return;
        }
        func_80038A28(p->floorPoly, a->world.pos.x, a->world.pos.y, a->world.pos.z, &floor);
        Matrix_MtxFToYXZRotS(&floor, &a->shape.rot, 1);
        this->snow = SurfaceType_GetMaterial(&play->colCtx, p->floorPoly, p->floorBgId) == 14;
        Actor_SetScale(a, 0.01f);
    }
    this->age = -1;
    for (int i = 0; i < ARRAY_COUNT(this->debris); ++i)
    {
        Fragment* f = &this->debris[i];
        s16 angle = Rand_ZeroFloat(65535.f);
        f32 x = Math_CosS(angle), z = Math_SinS(angle);
        f32 speed = Rand_ZeroFloat(13.f);
        f->pos = a->world.pos;
        f->pos.x += x * 20.f;
        f->pos.z += z * 20.f;
        f->velocity.x = x * speed;
        f->velocity.y = 8.f + Rand_ZeroFloat(5.f);
        f->velocity.z = z * speed;
        f->scale = 0.0004f + Rand_ZeroFloat(0.0004f);
        for (int j = 0; j < 3; ++j)
            ((s16*)&f->rotation)[j] = Rand_ZeroFloat(32766.f);
        for (int j = 0; j < 3; ++j)
            ((s16*)&f->spin)[j] = Rand_ZeroFloat(8192.f);
    }
}

static void Impact_Update(GoronImpact* this, PlayState* play)
{
    if (++this->age >= 41)
    {
        Actor_Kill(&this->actor);
        return;
    }
    if (this->age >= 10)
        return;
    for (int i = 0; i < ARRAY_COUNT(this->debris); ++i)
    {
        Fragment* f = &this->debris[i];
        f->pos.x += f->velocity.x;
        f->pos.y += f->velocity.y;
        f->pos.z += f->velocity.z;
        f->velocity.y -= 2.f;
        f->rotation.x += f->spin.x;
        f->rotation.y += f->spin.y;
        f->rotation.z += f->spin.z;
    }
}

static void Impact_Draw(GoronImpact* this, PlayState* play)
{
    static const u32 limbs[] = { CUSTOM_OBJECT_GORON_IMPACT_1, CUSTOM_OBJECT_GORON_IMPACT_2, CUSTOM_OBJECT_GORON_IMPACT_3 };
    if (this->age < 0)
        return;
    u8* obj = comboGetObject(CUSTOM_OBJECT_ID_GORON_IMPACT);
    if (!obj)
        return;
    u32 saved = gSegments[6];
    gSegments[6] = (u32)obj & 0x1fffffff;
    AnimatedMaterial* mat = SEGMENTED_TO_VIRTUAL(this->snow ? CUSTOM_OBJECT_GORON_IMPACT_5 : CUSTOM_OBJECT_GORON_IMPACT_4);
    s16* scales = SEGMENTED_TO_VIRTUAL(CUSTOM_OBJECT_GORON_IMPACT_6);
    scales += MIN(22, this->age) * 9;
    AnimatedMat_DrawStepXlu(play, mat, MIN(29, 8 + (this->age * 3) / 2));
    gSegments[6] = saved;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL25_Xlu(play->state.gfxCtx);
    gSPSegment(POLY_XLU_DISP++, 6, obj);
    for (int i = 0; i < ARRAY_COUNT(limbs); ++i)
    {
        if (i == 2)
        {
            s32 alpha = MIN(20, 40 - this->age) * 255 / 20;
            gDPSetPrimColor(POLY_XLU_DISP++, 0, 0x80, 0, 0, 0, alpha);
            gDPSetEnvColor(POLY_XLU_DISP++, 0, 0, 0, alpha);
        }
        Matrix_Push();
        Matrix_Scale(scales[0] * 0.01f, scales[1] * 0.01f, scales[2] * 0.01f, MTXMODE_APPLY);
        scales += 3;
        gSPMatrix(POLY_XLU_DISP++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPDisplayList(POLY_XLU_DISP++, limbs[i]);
        Matrix_Pop();
    }
    gSPSegment(POLY_XLU_DISP++, 6, saved);
    if (this->age < 10)
    {
        Gfx_SetupDL25_Opa(play->state.gfxCtx);
        gSPSegment(POLY_OPA_DISP++, 6, obj);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0x80, 255, 255, 255, 255);
        gDPSetEnvColor(POLY_OPA_DISP++, 255, 255, 255, 255);
        for (int i = 0; i < ARRAY_COUNT(this->debris); ++i)
        {
            Fragment* f = &this->debris[i];
            Matrix_Translate(f->pos.x, f->pos.y, f->pos.z, MTXMODE_NEW);
            Matrix_RotateZYX(f->rotation.x, f->rotation.y, f->rotation.z, MTXMODE_APPLY);
            Matrix_Scale(f->scale, f->scale, f->scale, MTXMODE_APPLY);
            gSPMatrix(POLY_OPA_DISP++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
            gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_GORON_IMPACT_0);
        }
        gSPSegment(POLY_OPA_DISP++, 6, saved);
    }
    CLOSE_DISPS();
}

ActorProfile GoronImpact_Profile = {
    ACTOR_OOT_GORON_IMPACT, ACTORCAT_ITEMACTION, ACTOR_FLAG_UPDATE_CULLING_DISABLED,
    OBJECT_GAMEPLAY_KEEP, sizeof(GoronImpact), (ActorFunc)Impact_Init, NULL,
    (ActorFunc)Impact_Update, (ActorFunc)Impact_Draw,
};
OVL_INFO_ACTOR(ACTOR_OOT_GORON_IMPACT, GoronImpact_Profile);
