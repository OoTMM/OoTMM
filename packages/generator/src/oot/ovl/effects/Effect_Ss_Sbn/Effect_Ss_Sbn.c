#include <combo.h>
#include <combo/custom.h>
#include <combo/effect.h>
#include <combo/oot/effect_ss.h>

#define rScrollStep regs[0]
#define rScroll     regs[1]
#define rFrame      regs[2]
#define rAlpha      regs[3]
#define rRotation   regs[4]
#define rScale      regs[5]
#define rSliding    regs[6]

static void surfaceMatrix(EffectSs* effect, MtxF* m)
{
    Vec3f n = effect->vec;
    f32 length = sqrtf(SQ(n.y) + SQ(n.z));
    f32 y = length > 0.0001f ? n.y / length : 1.f;
    f32 z = length > 0.0001f ? n.z / length : 0.f;
    m->xz = m->wx = m->wy = m->wz = 0.f;
    m->ww = 1.f;
    m->xx = length;
    m->yx = -n.x * y;
    m->zx = -n.x * z;
    m->xy = n.x;
    m->yy = n.y;
    m->zy = n.z;
    m->yz = -z;
    m->zz = y;
    m->xw = effect->pos.x;
    m->yw = effect->pos.y;
    m->zw = effect->pos.z;
}

static void Splash_Update(PlayState* play, u32 index, EffectSs* effect)
{
    if (effect->life < 10)
        effect->rAlpha = MAX(0, effect->rAlpha - 20);
}

static void Splash_Draw(PlayState* play, u32 index, EffectSs* effect)
{
    u8* object = comboGetObject(CUSTOM_OBJECT_ID_DEKU_BUBBLE_SPLASH);
    if (!object)
        return;
    MtxF matrix;
    surfaceMatrix(effect, &matrix);
    Matrix_Mult(&matrix, MTXMODE_NEW);
    Matrix_RotateYS(effect->rRotation, MTXMODE_APPLY);
    f32 scale = effect->rScale * 0.00005f;
    Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);

    OPEN_DISPS(play->state.gfxCtx);
    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
    Gfx_SetupDL25_Xlu(play->state.gfxCtx);
    gDPSetRenderMode(POLY_XLU_DISP++, G_RM_FOG_SHADE_A, G_RM_ZB_XLU_DECAL2);
    gDPSetPrimColor(POLY_XLU_DISP++, 0, 0x80, 255, 255, 255, effect->rAlpha);
    gSPSegment(POLY_XLU_DISP++, 6, object);
    u32 frames = effect->rSliding ? CUSTOM_OBJECT_DEKU_BUBBLE_SPLASH_2 : CUSTOM_OBJECT_DEKU_BUBBLE_SPLASH_3;
    int count = effect->rSliding ? 12 : 5;
    gSPSegment(POLY_XLU_DISP++, 8, object + (frames & 0xffffff) + MIN(effect->rFrame, count - 1) * 0x400);
    if (effect->rSliding)
    {
        if (effect->rFrame == count && effect->rScrollStep >= 2 && !(play->state.frameCount & 1))
            --effect->rScrollStep;
        effect->rScroll += effect->rScrollStep;
        gSPSegment(POLY_XLU_DISP++, 9, Gfx_TwoTexScroll(play->state.gfxCtx,
            0, 0, 0, 32, 64, 1, 0, effect->rScroll, 32, 32));
    }
    if (effect->rFrame < count)
        ++effect->rFrame;
    gSPDisplayList(POLY_XLU_DISP++, effect->rSliding ? CUSTOM_OBJECT_DEKU_BUBBLE_SPLASH_0 : CUSTOM_OBJECT_DEKU_BUBBLE_SPLASH_1);
    CLOSE_DISPS();
}

static u32 Splash_Init(PlayState* play, u32 index, EffectSs* effect, void* data)
{
    DekuBubbleSplashParams* params = data;
    CollisionPoly* poly = params->poly;
    if (!poly)
        return 0;
    effect->pos = params->pos;
    effect->vec.x = COLPOLY_GET_NORMAL(poly->normal.x);
    effect->vec.y = COLPOLY_GET_NORMAL(poly->normal.y);
    effect->vec.z = COLPOLY_GET_NORMAL(poly->normal.z);
    effect->life = 93;
    effect->rFrame = effect->rScroll = effect->rRotation = 0;
    effect->rScrollStep = 7;
    effect->rAlpha = 200;
    effect->rScale = CLAMP((s32)(Rand_CenteredFloat(100.f) + params->charge * 120.f), 600, 1500);
    effect->rSliding = fabsf(effect->vec.y) <= 0.95f;
    if (effect->rSliding)
    {
        Vec3f n = effect->vec;
        Vec3f downhill = { 0.f, -10.f, 0.f };
        if (fabsf(n.y) > 0.05f)
        {
            f32 direction = n.y > 0.f ? 10.f : -10.f;
            downhill.x = direction * n.x;
            downhill.y = -10.f * (SQ(n.x) + SQ(n.z)) / fabsf(n.y);
            downhill.z = direction * n.z;
        }
        MtxF m;
        surfaceMatrix(effect, &m);
        Vec3f axis = { -10.f * m.xz, -10.f * m.yz, -10.f * m.zz };
        f32 cosine;
        Math3D_CosOut(&downhill, &axis, &cosine);
        s16 angle = Math_Atan2S(cosine, sqrtf(MAX(0.f, 1.f - SQ(cosine))));
        effect->rRotation = m.xx * downhill.x + m.yx * downhill.y + m.zx * downhill.z < 0.f ? angle : -angle;
    }
    effect->update = Splash_Update;
    effect->draw = Splash_Draw;
    return 1;
}

EffectSsProfile Effect_Ss_Sbn_Profile = { EFFECT_SS_DEKU_BUBBLE_SPLASH, Splash_Init };
OVL_INFO_EFFECT_SS(EFFECT_SS_DEKU_BUBBLE_SPLASH, Effect_Ss_Sbn_Profile);
