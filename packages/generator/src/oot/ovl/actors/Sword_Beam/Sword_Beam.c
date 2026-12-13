#include <combo.h>
#include <combo/custom.h>

typedef struct
{
    Actor actor;
    ColliderCylinder attack;
    LightInfo light;
    LightNode* lightNode;
    f32 intensity;
    f32 alpha;
    f32 scroll;
    f32 lighting;
    u8 great;
} SwordBeam;

static ColliderCylinderInit sBeamAttack = {
    { COL_MATERIAL_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_TYPE_PLAYER, COLSHAPE_CYLINDER },
    { ELEM_MATERIAL_UNK2, { DMG_SLASH_GIANT, 0, 3 }, { 0, 0, 0 }, ATELEM_ON | ATELEM_SFX_NONE, ACELEM_NONE, OCELEM_NONE },
    { 0, 40, -20, { 0, 0, 0 } },
};

static void Beam_Init(SwordBeam* beam, PlayState* play)
{
    Actor_SetScale(&beam->actor, 0.1f);
    beam->intensity = beam->alpha = 1.f;
    beam->great = gOotExtraFlags.spinUpgrade;
    beam->actor.room = -1;
    beam->actor.shape.rot.y = beam->actor.world.rot.y + 0x8000;
    beam->actor.shape.rot.x = -beam->actor.world.rot.x;
    Lights_PointNoGlowSetInfo(&beam->light, beam->actor.world.pos.x, beam->actor.world.pos.y,
        beam->actor.world.pos.z, 255, 255, 255, 0);
    beam->lightNode = LightContext_InsertLight(play, &play->lightCtx, &beam->light);
    Actor_PlaySfx(&GET_PLAYER(play)->actor, NA_SE_IT_ROLLING_CUT_LV1);
    Collider_InitCylinder(play, &beam->attack);
    Collider_SetCylinder(play, &beam->attack, &beam->actor, &sBeamAttack);
}

static void Beam_Destroy(SwordBeam* beam, PlayState* play)
{
    if (beam->lightNode)
        LightContext_RemoveLight(play, &play->lightCtx, beam->lightNode);
    Environment_AdjustLights(play, 0.f, 850.f, 0.2f, 0.f);
    Collider_DestroyCylinder(play, &beam->attack);
}

static void Beam_Update(SwordBeam* beam, PlayState* play)
{
    Actor* a = &beam->actor;
    beam->alpha = MIN(1.f, beam->intensity / 0.9f);
    beam->scroll += 2.f * beam->alpha;
    if (Math_StepToF(&beam->intensity, 0.f, 0.05f) || Play_InCsMode(play))
    {
        Actor_Kill(a);
        return;
    }
    f32 flat = 80.f * Math_CosS(a->world.rot.x);
    a->world.pos.x += flat * Math_SinS(a->world.rot.y);
    a->world.pos.z += flat * Math_CosS(a->world.rot.y);
    a->world.pos.y -= 80.f * Math_SinS(a->world.rot.x);
    Math_SmoothStepToF(&a->scale.x, 12.f, 0.6f, 2.f, 0.f);
    Actor_SetScale(a, a->scale.x);
    beam->attack.dim.radius = a->scale.x * 5.f;
    Collider_UpdateCylinder(a, &beam->attack);
    beam->attack.dim.pos.x += Math_SinS(a->world.rot.y) * beam->attack.dim.radius;
    beam->attack.dim.pos.z += Math_CosS(a->world.rot.y) * beam->attack.dim.radius;
    if (beam->lighting < beam->intensity)
        beam->lighting += (beam->intensity - beam->lighting) * 0.1f;
    else
        beam->lighting = beam->intensity;
    Environment_AdjustLights(play, beam->lighting, 850.f, 0.2f, 0.f);
    Lights_PointNoGlowSetInfo(&beam->light, a->world.pos.x, a->world.pos.y, a->world.pos.z,
        (u8)(beam->intensity * 255.f), (u8)(beam->intensity * 255.f), (u8)(beam->intensity * 100.f),
        beam->intensity * 800.f);
    CollisionCheck_SetAT(play, &play->colChkCtx, &beam->attack.base);
}

static void Beam_Draw(SwordBeam* beam, PlayState* play)
{
    void* obj = comboGetObject(CUSTOM_OBJECT_ID_FORM_PROJECTILES);
    if (!obj)
        return;
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL25_Xlu(play->state.gfxCtx);
    Matrix_Scale(0.02f, 0.02f, 0.02f, MTXMODE_APPLY);
    gSPSegment(POLY_XLU_DISP++, 6, obj);
    gSPSegment(POLY_XLU_DISP++, 8, Gfx_TwoTexScroll(play->state.gfxCtx,
        0, 0, 0, 16, 64, 1, 0, 0x1ff - ((s32)(beam->scroll * 10.f) & 0x1ff), 32, 128));
    gSPMatrix(POLY_XLU_DISP++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    if (beam->great)
    {
        gDPSetPrimColor(POLY_XLU_DISP++, 0, 0x80, 0, 255, 255, (u8)(255.f * beam->alpha));
        gDPSetEnvColor(POLY_XLU_DISP++, 200, 200, 200, 128);
    }
    else
    {
        gDPSetPrimColor(POLY_XLU_DISP++, 0, 0x80, 170, 255, 255, (u8)(255.f * beam->alpha));
        gDPSetEnvColor(POLY_XLU_DISP++, 0, 100, 255, 128);
    }
    gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_FORM_PROJECTILES_7);
    CLOSE_DISPS();
}

ActorProfile SwordBeam_Profile = {
    ACTOR_OOT_SWORD_BEAM, ACTORCAT_ITEMACTION, ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_DRAW_CULLING_DISABLED,
    OBJECT_GAMEPLAY_KEEP, sizeof(SwordBeam), (ActorFunc)Beam_Init, (ActorFunc)Beam_Destroy,
    (ActorFunc)Beam_Update, (ActorFunc)Beam_Draw
};
OVL_INFO_ACTOR(ACTOR_OOT_SWORD_BEAM, SwordBeam_Profile);
