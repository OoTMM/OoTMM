#ifndef OOT_FORM_COMBAT_GROUND_EFFECTS_H
#define OOT_FORM_COMBAT_GROUND_EFFECTS_H

#include <combo/oot/form_combat.h>
#include <combo/custom.h>
#include <combo/effect.h>
#include <combo/object.h>

typedef struct
{
    Vec3s p[2];
    CollisionPoly* poly;
    u8 life;
    u8 connect;
} FormTireMark;

static FormTireMark sMarks[64];
static u8 sMarkCount;
static u8 sMarkBreak;
static u8 sMarkForm;
static s32 sHatEffect;
static WeaponInfo sHat;

enum
{
    OOT_MATERIAL_DIRT, OOT_MATERIAL_SAND
};
s32 SurfaceType_GetMaterial(CollisionContext* colCtx, CollisionPoly* poly, s32 bgId);

static EffectBlureInit2 sHatInit = {
    0, 8, 0,
    { 255, 255, 255, 255 }, { 255, 255, 255, 64 },
    { 255, 255, 255, 0 }, { 255, 255, 255, 0 },
    8, 0, 2, 0,
    { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
};

static void Form_GroundEffectsInit(void)
{
    sMarkCount = sMarkBreak = 0;
    sHatEffect = -1;
    sHat.active = 0;
}

static void markPoint(Vec3s* dst, CollisionPoly* poly, f32 x, f32 z)
{
    dst->x = x;
    dst->z = z;
    dst->y = -(poly->normal.x * (f32)dst->x + poly->normal.z * (f32)dst->z +
               poly->dist * 32767.f) / poly->normal.y + 2.f;
}

static int sharedEdge(CollisionPoly* a, CollisionPoly* b, u16* edge)
{
    int count = 0;
    for (int i = 0; i < 3; ++i)
    {
        u16 index = a->vtxData[i] & 0x1fff;
        for (int j = 0; j < 3; ++j)
        {
            if (index == (b->vtxData[j] & 0x1fff))
            {
                if (count < 2)
                    edge[count] = index;
                ++count;
                break;
            }
        }
    }
    return count == 2;
}

static int edgePoint(Vec3s* dst, Vec3s* a, Vec3s* b, Vec3s* prev, Vec3s* next)
{
    Vec3f line = { b->x - a->x, b->y - a->y, b->z - a->z };
    Vec3f travel = { next->x - prev->x, next->y - prev->y, next->z - prev->z };
    Vec3f delta = { a->x - prev->x, a->y - prev->y, a->z - prev->z };
    f32 mag = SQ(travel.x) + SQ(travel.y) + SQ(travel.z);
    if (mag < 0.008f)
        return 0;
    f32 along = (line.x * travel.x + line.y * travel.y + line.z * travel.z) / mag;
    f32 offset = (delta.x * travel.x + delta.y * travel.y + delta.z * travel.z) / mag;
    line.x -= travel.x * along;
    line.y -= travel.y * along;
    line.z -= travel.z * along;
    delta.x -= travel.x * offset;
    delta.y -= travel.y * offset;
    delta.z -= travel.z * offset;
    mag = SQ(line.x) + SQ(line.y) + SQ(line.z);
    if (mag < 0.008f)
        return 0;
    f32 t = -(line.x * delta.x + line.y * delta.y + line.z * delta.z) / mag;
    dst->x = a->x + (b->x - a->x) * t;
    dst->y = a->y + (b->y - a->y) * t;
    dst->z = a->z + (b->z - a->z) * t;
    return 1;
}

static void addMark(PlayState* play, Player* player, f32 halfWidth, s16 yaw)
{
    Actor* actor = &player->actor;
    CollisionPoly* poly = actor->floorPoly;
    FormTireMark mark = { 0 };
    if (actor->floorBgId != BGCHECK_SCENE || !poly || !poly->normal.y || sMarkCount >= 63)
    {
        sMarkBreak = 1;
        return;
    }
    f32 x = Math_CosS(yaw) * halfWidth;
    f32 z = -Math_SinS(yaw) * halfWidth;
    markPoint(&mark.p[0], poly, actor->world.pos.x + x, actor->world.pos.z + z);
    markPoint(&mark.p[1], poly, actor->world.pos.x - x, actor->world.pos.z - z);
    mark.poly = poly;
    mark.life = 62;
    mark.connect = sMarkCount && !sMarkBreak;
    if (mark.connect)
    {
        FormTireMark* prev = &sMarks[sMarkCount - 1];
        u16 edge[2];
        if (prev->poly && prev->poly != poly && sharedEdge(prev->poly, poly, edge))
        {
            Vec3s* vertices = play->colCtx.colHeader->vtxList;
            FormTireMark splice = { 0 };
            if (edgePoint(&splice.p[0], &vertices[edge[0]], &vertices[edge[1]], &prev->p[0], &mark.p[0]) &&
                edgePoint(&splice.p[1], &vertices[edge[0]], &vertices[edge[1]], &prev->p[1], &mark.p[1]))
            {
                splice.life = 62;
                splice.connect = 1;
                sMarks[sMarkCount++] = splice;
            }
        }
    }
    sMarks[sMarkCount++] = mark;
    sMarkBreak = 0;
}

static void Form_GroundEffectsUpdate(FormCombatActor* combat, PlayState* play, Player* player)
{
    Actor* a = &player->actor;
    u8 form = FORM_MASK;
    int dekuSpin = form == ITEM_OOT_FORM_DEKU && (combat->spinEffects & 1) && (a->bgCheckFlags & BGCHECKFLAG_GROUND);
    unsigned out = 0;
    for (unsigned i = 0; i < sMarkCount; ++i)
    {
        if (sMarks[i].life && --sMarks[i].life)
            sMarks[out++] = sMarks[i];
    }
    sMarkCount = out;
    if (sMarkCount)
        sMarks[0].connect = 0;

    if (sMarkForm != form)
    {
        sMarkBreak = 1;
        sMarkForm = form;
    }
    if (dekuSpin)
    {
        addMark(play, player, 2.f, player->yaw);
    }
    else if (form == ITEM_OOT_FORM_GORON && OotForm_GoronRolling() &&
               combat->action != FORM_ACTION_GORON_POUND && (a->bgCheckFlags & BGCHECKFLAG_GROUND) &&
               a->floorPoly && a->floorBgId == BGCHECK_SCENE)
    {
        s32 material = SurfaceType_GetMaterial(&play->colCtx, a->floorPoly, a->floorBgId);
        if (OotForm_GoronSpikes() || material == OOT_MATERIAL_DIRT || material == OOT_MATERIAL_SAND)
            addMark(play, player, 15.f, a->shape.rot.y);
        else
            sMarkBreak = 1;
    }
    else
    {
        sMarkBreak = 1;
    }

    if (dekuSpin)
    {
        if (sHatEffect < 0 || !Effect_GetByIndex(sHatEffect))
            Effect_Add(play, &sHatEffect, EFFECT_BLURE2, 0, 0, &sHatInit);

        static Color_RGBA8 prim = { 255, 200, 200, 0 };
        static Color_RGBA8 env = { 255, 255, 0, 0 };
        Vec3f pos = player->bodyPartsPos[PLAYER_BODYPART_WAIST];
        Vec3f velocity = { 0.f, 0.3f, 0.f };
        Vec3f accel = { 0.f, -0.025f, 0.f };
        velocity.x = (Rand_ZeroFloat(0.5f) + 1.f) * (Rand_ZeroOne() < 0.5f ? -1.f : 1.f);
        velocity.z = (Rand_ZeroFloat(0.5f) + 1.f) * (Rand_ZeroOne() < 0.5f ? -1.f : 1.f);
        pos.y += Rand_ZeroFloat(15.f);
        EffectSsKiraKira_SpawnDispersed(play, &pos, &velocity, &accel, &prim, &env,
            Rand_ZeroOne() < 0.5f ? 2000 : -150, 32);
        Actor_PlaySfx_Flagged2(&player->actor, NA_SE_PL_SLIP_LEVEL + player->floorSfxOffset - SFX_FLAG);
    }
    else
    {
        if (sHat.active)
        {
            EffectBlure* blur = sHatEffect >= 0 ? Effect_GetByIndex(sHatEffect) : NULL;
            if (blur)
                EffectBlure_AddSpace(blur);
            sHat.active = 0;
        }
    }
}

static void Form_GroundEffectsDraw(PlayState* play)
{
    if (sMarkCount < 2)
        return;
    void* texture = comboGetObject(CUSTOM_OBJECT_ID_FORM_TIRE_MARK);
    if (!texture)
        return;
    Vtx* vtx = GRAPH_ALLOC(play->state.gfxCtx, sMarkCount * 2 * sizeof(Vtx));
    if (!vtx)
        return;
    for (unsigned i = 0; i < sMarkCount; ++i)
    {
        int cap = !sMarks[i].connect || i + 1 == sMarkCount || !sMarks[i + 1].connect;
        for (unsigned side = 0; side < 2; ++side)
        {
            Vtx* vertex = &vtx[i * 2 + side];
            vertex->v.ob[0] = sMarks[i].p[side].x;
            vertex->v.ob[1] = sMarks[i].p[side].y;
            vertex->v.ob[2] = sMarks[i].p[side].z;
            vertex->v.flag = 0;
            vertex->v.tc[0] = cap ? 0 : 2048;
            vertex->v.tc[1] = side * 1024;
            vertex->v.cn[0] = vertex->v.cn[1] = vertex->v.cn[2] = vertex->v.cn[3] = 255;
        }
    }
    OPEN_DISPS(play->state.gfxCtx);
    gSPMatrix(POLY_OPA_DISP++, &gIdentityMtx, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    POLY_OPA_DISP = Gfx_SetupDL(POLY_OPA_DISP, 44);
    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_PASS, G_RM_ZB_CLD_SURF2);
    gDPLoadTextureBlock(POLY_OPA_DISP++, texture, G_IM_FMT_I, G_IM_SIZ_8b, 64, 32, 0,
        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_WRAP, 6, 5, G_TX_NOLOD, G_TX_NOLOD);
    gDPSetCombineLERP(POLY_OPA_DISP++, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0,
        0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
    gSPSetGeometryMode(POLY_OPA_DISP++, G_SHADE | G_SHADING_SMOOTH);
    gSPClearGeometryMode(POLY_OPA_DISP++, G_CULL_BACK | G_LIGHTING);
    int goron = FORM_MASK == ITEM_OOT_FORM_GORON;
    for (unsigned i = 1; i < sMarkCount; ++i)
    {
        if (!sMarks[i].connect)
            continue;
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, goron ? 15 : 0, sMarks[i].life * (goron ? 100 : 150) / 62);
        gSPVertex(POLY_OPA_DISP++, &vtx[i * 2 - 2], 4, 0);
        gSP2Triangles(POLY_OPA_DISP++, 0, 1, 3, 0, 0, 3, 2, 0);
    }
    CLOSE_DISPS();
}

static void Form_GroundEffectsDestroy(PlayState* play)
{
    if (sHatEffect >= 0)
        Effect_Delete(play, sHatEffect);
    Form_GroundEffectsInit();
}

#endif
