#include <combo.h>
#include <combo/clear_tag.h>

StaticLookup* BgCheck_GetStaticLookup(CollisionContext*, StaticLookup*, Vec3f*);
s32 CollisionPoly_SphVsPoly(CollisionPoly*, Vec3s*, Vec3f*, f32);
s32 BgCheck_SphVsFirstDynaPoly(CollisionContext*, u16, CollisionPoly**, s32*, Vec3f*, f32, Actor*, u16);

#define DEBRIS_RADIUS 11
#define DEBRIS_REGION_RADIUS 176

typedef struct {
    Vec3s min;
    Vec3s max;
    s16 cutoff;
    s16 polyId;
} DebrisPoly;

typedef struct {
    StaticLookup* cell;
    Vec3s origin;
    s8 count;
    u8 radius;
    DebrisPoly polys[32];
} DebrisRegion;

static DebrisRegion sRegions[12];
static unsigned sNext;

void ClearTag_ResetCollision(void)
{
    for (unsigned i = 0; i < ARRAY_COUNT(sRegions); ++i)
        sRegions[i].cell = NULL;
    sNext = 0;
}

static inline int outside(Vec3s pos, Vec3s min, Vec3s max, int radius)
{
    return pos.y > max.y + radius || pos.y < min.y - radius ||
           pos.x > max.x + radius || pos.x < min.x - radius ||
           pos.z > max.z + radius || pos.z < min.z - radius;
}

static int addList(DebrisRegion* region, CollisionContext* ctx, u16 index)
{
    Vec3s* v = ctx->colHeader->vtxList;
    s16 cutoff = -32768;

    while (index != 0xffff)
    {
        SSNode* node = &ctx->polyNodes.tbl[index];
        CollisionPoly* p = &ctx->colHeader->polyList[node->polyId];
        index = node->next;
#ifdef GAME_MM
        if (p->flags_vIB & 0x8000)
            continue;
#endif
        Vec3s* a = &v[p->flags_vIA & 0x1fff];
        Vec3s* b = &v[p->flags_vIB & 0x1fff];
        Vec3s* c = &v[p->vIC];
        Vec3s min = {
            MIN(a->x, MIN(b->x, c->x)),
            MIN(a->y, MIN(b->y, c->y)),
            MIN(a->z, MIN(b->z, c->z)),
        };
        Vec3s max = {
            MAX(a->x, MAX(b->x, c->x)),
            MAX(a->y, MAX(b->y, c->y)),
            MAX(a->z, MAX(b->z, c->z)),
        };

        cutoff = MAX(cutoff, min.y);
        if (outside(region->origin, min, max, region->radius + DEBRIS_RADIUS))
            continue;
        if (region->count == ARRAY_COUNT(region->polys))
            return 0;
        region->polys[region->count++] = (DebrisPoly){ min, max, cutoff, node->polyId };
    }
    return 1;
}

static DebrisRegion* getRegion(CollisionContext* ctx, StaticLookup* cell, Vec3s pos)
{
    DebrisRegion* r;
    for (unsigned i = 0; i < ARRAY_COUNT(sRegions); ++i)
    {
        r = &sRegions[i];
        if (r->cell == cell && ABS(pos.x - r->origin.x) <= r->radius &&
            ABS(pos.z - r->origin.z) <= r->radius && ABS(pos.y - r->origin.y) <= r->radius)
            return r;
    }
    r = &sRegions[sNext++ % ARRAY_COUNT(sRegions)];
    r->cell = cell;
    r->origin = pos;

    for (int radius = DEBRIS_REGION_RADIUS; radius >= 44; radius /= 2)
    {
        r->radius = radius;
        r->count = 0;
        if (addList(r, ctx, cell->floor.head) && addList(r, ctx, cell->wall.head) &&
            addList(r, ctx, cell->ceiling.head))
            return r;
    }
    r->count = -1;
    return r;
}

s32 ClearTag_DebrisCollision(CollisionContext* ctx, Vec3f* center, f32 radius)
{
    if (radius != DEBRIS_RADIUS)
        return BgCheck_SphVsFirstPoly(ctx, center, radius);
    StaticLookup* cell = BgCheck_GetStaticLookup(ctx, ctx->lookupTbl, center);
    if (!cell)
        return 0;

    Vec3s pos = { (s16)center->x, (s16)center->y, (s16)center->z };
    DebrisRegion* r = getRegion(ctx, cell, pos);
    if (r->count < 0)
        return BgCheck_SphVsFirstPoly(ctx, center, radius);

    for (int i = 0; i < r->count; ++i)
    {
        DebrisPoly* p = &r->polys[i];
        if (outside(pos, p->min, p->max, DEBRIS_RADIUS) || center->y + radius < p->cutoff)
            continue;
        if (CollisionPoly_SphVsPoly(&ctx->colHeader->polyList[p->polyId], ctx->colHeader->vtxList, center, radius))
            return 1;
    }

    for (int i = 0; i < BG_ACTOR_MAX; ++i)
    {
        if (!(ctx->dyna.bgActorFlags[i] & 1))
            continue;
        Sphere16* s = &ctx->dyna.bgActors[i].boundingSphere;
        int reach = DEBRIS_RADIUS + s->radius;
        if (ABS(pos.x - s->center.x) <= reach && ABS(pos.z - s->center.z) <= reach &&
            ABS(pos.y - s->center.y) <= reach)
        {
            CollisionPoly* poly;
            s32 bgId = BGCHECK_SCENE;
            return BgCheck_SphVsFirstDynaPoly(ctx, 0, &poly, &bgId, center, radius, NULL, 0);
        }
    }
    return 0;
}

#ifdef GAME_MM
PATCH_CALL(0x80949740, ClearTag_DebrisCollision);
#endif

static inline void rotationX(f32 x, f32* sx, f32* cx)
{
#ifdef GAME_MM
    s16 angle = (s16)(s32)(x * (0x8000 / M_PIf));
    *sx = Math_SinS(angle);
    *cx = Math_CosS(angle);
#else
    *sx = sinf(x);
    *cx = cosf(x);
#endif
}

static inline MtxF* particleMatrix(EnClearTagEffect* effect)
{
    MtxF* m = Matrix_GetCurrent();
    m->xw = effect->pos.x;
    m->yw = effect->pos.y;
    m->zw = effect->pos.z;
    m->wx = m->wy = m->wz = 0.0f;
    m->ww = 1.0f;
    return m;
}

void ClearTag_DebrisMatrix(EnClearTagEffect* effect)
{
    MtxF* m = particleMatrix(effect);
    f32 scale = effect->scale;
    f32 sy = scale * sinf(effect->rotationY);
    f32 cy = scale * cosf(effect->rotationY);
    f32 sx, cx;
    rotationX(effect->rotationX, &sx, &cx);

    m->xx = cy;
    m->yx = 0.0f;
    m->zx = -sy;
    m->xy = sy * sx;
    m->yy = scale * cx;
    m->zy = cy * sx;
    m->xz = sy * cx;
    m->yz = -scale * sx;
    m->zz = cy * cx;
}

void ClearTag_RayMatrix(EnClearTagEffect* effect)
{
    MtxF* m = particleMatrix(effect);
    f32 sy = sinf(effect->rotationY);
    f32 cy = cosf(effect->rotationY);
    f32 sx, cx;
    rotationX(effect->rotationX, &sx, &cx);
    f32 sz = sinf(effect->rotationZ);
    f32 cz = cosf(effect->rotationZ);
    f32 width = effect->scale * 0.5f;
    f32 length = effect->maxScale * effect->scale;

    m->xx = (cy * cz + sy * sx * sz) * width;
    m->yx = cx * sz * width;
    m->zx = (cy * sx * sz - sy * cz) * width;
    m->xy = (sy * sx * cz - cy * sz) * width;
    m->yy = cx * cz * width;
    m->zy = (cy * sx * cz + sy * sz) * width;
    m->xz = sy * cx * length;
    m->yz = -sx * length;
    m->zz = cy * cx * length;
#ifdef GAME_MM
    Matrix_RotateXFApply(M_PIf / 2);
#else
    Matrix_RotateXF(M_PIf / 2, MTXMODE_APPLY);
#endif
}

#ifdef GAME_MM
PATCH_CALL(0x80949c9c, ClearTag_DebrisMatrix);
PATCH_CALL(0x8094a9f4, ClearTag_RayMatrix);
#endif

Actor* ClearTag_SpawnBomb(ActorContext* ctx, PlayState* play, s16 id, f32 x, f32 y, f32 z,
                          s16 rx, s16 ry, s16 rz, u16 params)
{
    Actor* burst = Actor_Spawn(ctx, play, id, x, y, z, rx, ry, rz, params);
    if (!burst || !burst->update || id != ACTOR_EN_CLEAR_TAG || params != 0)
        return burst;

    ((EnClearTag*)burst)->effect[0].bombBurst = 1;
    int kept = 1;
    Actor* older = burst;
    while (older)
    {

#ifdef GAME_MM
        older = older->prev;
#else
        older = older->next;
#endif
        if (older && older->id == ACTOR_EN_CLEAR_TAG && older->update &&
            ((EnClearTag*)older)->effect[0].bombBurst && ++kept > 2)
            Actor_Kill(older);
    }
    return burst;
}

#ifdef GAME_MM
PATCH_CALL(0x80871fbc, ClearTag_SpawnBomb);
#endif
