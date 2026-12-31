#include <combo.h>
#include <combo/actor_ovl.h>
#include <combo/custom.h>
#include <combo/math.h>
#include <combo/matrix.h>

typedef struct
{
    Vec3f pos, velocity, accel;
    f32 scale, length;
    f32 rotX, rotY, rotZ;
    s16 alpha, fade;
} LightRay;

typedef struct
{
    Actor actor;
    LightRay rays[54];
    f32 targetLength;
    s16 timer;
    u8 color;
#if defined(GAME_MM)
    u8 held;
#endif
} LightRays;

#if defined(GAME_MM)
extern void Actor_FreeOverlay(ActorOvl*);
# define RAY_OBJECT 1
# define RAY_ATAN Math_Atan2F_XY
# define ROTATE_X(angle) Matrix_RotateXFApply(angle)
#else
# define RAY_OBJECT CUSTOM_OBJECT_ID_CLEAR_TAG
# define RAY_ATAN Math_Atan2F
# define ROTATE_X(angle) Matrix_RotateXF(angle, MTXMODE_APPLY)
#endif

static void LightRays_Init(Actor* actor, PlayState* play)
{
    LightRays* self = (LightRays*)actor;
    const int large = actor->params == 4;
    const f32 speed = large ? 32.f : 20.f;
    const f32 width = large ? 1300.f : 800.f;
#if defined(GAME_MM)
    if (!Actor_LoadOverlay(&play->actorCtx, ACTOR_EN_CLEAR_TAG))
    {
        Actor_Kill(actor);
        return;
    }
    ++gActorOvl[ACTOR_EN_CLEAR_TAG].count;
    self->held = 1;
#endif
    actor->flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
    self->timer = 70;
    self->targetLength = large ? 20.f : 10.f;
    self->color = actor->world.rot.z & 3;
    for (int i = 0; i < ARRAY_COUNT(self->rays); ++i)
    {
        LightRay* ray = &self->rays[i];
        f32 magnitude = speed + Rand_ZeroFloat(speed);
        Matrix_RotateYF(Rand_ZeroFloat(M_PIf * 2), MTXMODE_NEW);
        ROTATE_X(Rand_ZeroFloat(M_PIf * 2));
        Matrix_MultVecZ(magnitude, &ray->velocity);
        ray->pos = actor->world.pos;
        ray->accel.x = ray->velocity.x * -0.03f;
        ray->accel.y = ray->velocity.y * -0.03f;
        ray->accel.z = ray->velocity.z * -0.03f;
        ray->scale = (width + Rand_ZeroFloat(width * 0.5f)) / 1000.f;
        ray->length = 1.f;
        ray->fade = Rand_ZeroFloat(10.f) + 20.f;
        ray->alpha = Rand_ZeroFloat(100.f) + 200.f;
        Rand_ZeroFloat(10.f);
        ray->rotY = RAY_ATAN(ray->velocity.z, ray->velocity.x);
        ray->rotX = -RAY_ATAN(sqrtf(SQXZ(ray->velocity)), ray->velocity.y);
    }
}

static void LightRays_Destroy(Actor* actor, PlayState* play)
{
#if defined(GAME_MM)
    ActorOvl* ovl = &gActorOvl[ACTOR_EN_CLEAR_TAG];
    if (!((LightRays*)actor)->held)
        return;
    --ovl->count;
    Actor_FreeOverlay(ovl);
#endif
}

static void LightRays_Update(Actor* actor, PlayState* play)
{
    LightRays* self = (LightRays*)actor;
    if (--self->timer == 0)
    {
        Actor_Kill(actor);
        return;
    }
    for (int i = 0; i < ARRAY_COUNT(self->rays); ++i)
    {
        LightRay* ray = &self->rays[i];
        if (ray->alpha <= 0)
            continue;
        ray->pos.x += ray->velocity.x;
        ray->pos.y += ray->velocity.y;
        ray->pos.z += ray->velocity.z;
        ray->velocity.x += ray->accel.x;
        ray->velocity.y += ray->accel.y;
        ray->velocity.z += ray->accel.z;
        ray->rotZ += Rand_ZeroFloat(M_PIf / 2) + (M_PIf / 2);
        ray->alpha -= ray->fade;
        Math_ApproachF(&ray->length, self->targetLength, 1.f, (self->targetLength / 15.f) * 4.f);
    }
}

static void LightRays_Draw(Actor* actor, PlayState* play)
{
    static const u8 colors[][3] = {
        {255, 255, 0}, {255, 100, 100}, {100, 255, 100}, {100, 100, 255},
    };
    LightRays* self = (LightRays*)actor;
    GraphicsContext* gfxCtx = play->state.gfxCtx;
    int applied = 0;
#if defined(GAME_MM)
    u8* data = gActorOvl[ACTOR_EN_CLEAR_TAG].data;
    Gfx* material = (Gfx*)(data + 0x5c78);
    Gfx* model = (Gfx*)(data + 0x5ce8);
#else
    Gfx* material = (Gfx*)CUSTOM_OBJECT_CLEAR_TAG_6;
    Gfx* model = (Gfx*)CUSTOM_OBJECT_CLEAR_TAG_7;
#endif
    OPEN_DISPS(gfxCtx);
    Gfx_SetupDL25_Opa(gfxCtx);
    Gfx_SetupDL25_Xlu(gfxCtx);
    for (int i = 0; i < ARRAY_COUNT(self->rays); ++i)
    {
        LightRay* ray = &self->rays[i];
        if (ray->alpha <= 0)
            continue;
        if (!applied)
        {
            const u8* color = colors[self->color];
            gDPPipeSync(POLY_XLU_DISP++);
            gDPSetEnvColor(POLY_XLU_DISP++, color[0], color[1], color[2], 0);
            gSPDisplayList(POLY_XLU_DISP++, material);
            applied = 1;
        }
        u8 alpha = self->timer == 70 ? 0 : MIN(ray->alpha, 255);
        gDPSetPrimColor(POLY_XLU_DISP++, 0, 0, 255, 255, 255, alpha);
        Matrix_Translate(ray->pos.x, ray->pos.y, ray->pos.z, MTXMODE_NEW);
        Matrix_RotateYF(ray->rotY, MTXMODE_APPLY);
        ROTATE_X(ray->rotX);
        Matrix_RotateZF(ray->rotZ, MTXMODE_APPLY);
        Matrix_Scale(ray->scale * 0.5f, ray->scale * 0.5f, ray->length * ray->scale, MTXMODE_APPLY);
        ROTATE_X(M_PIf / 2);
        MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, gfxCtx);
        gSPDisplayList(POLY_XLU_DISP++, model);
    }
    CLOSE_DISPS();
}

static ActorProfile sProfile = {
    ACTOR_ENEMY_LIGHT_RAYS, ACTORCAT_ITEMACTION,
    ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_HOSTILE | ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_DRAW_CULLING_DISABLED,
    RAY_OBJECT, sizeof(LightRays), LightRays_Init, LightRays_Destroy, LightRays_Update, LightRays_Draw,
};
OVL_INFO_ACTOR(ACTOR_ENEMY_LIGHT_RAYS, sProfile);
EXPORT_SYMBOL(ENEMY_COMPACT_LIGHT_RAYS_V1, LightRays_Init);
