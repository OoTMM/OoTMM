#include <combo.h>

extern s32 BgCheck_MovingTriangle(CollisionPoly*, Vec3s*, Vec3f*, Vec3f*, Vec3f*, s32, float);
extern s16 CollisionPoly_GetMinY(CollisionPoly*, Vec3s*);
extern u8 gBgCheckPolyEpoch;

static int BgCheck_StaticLine(SSList* list, CollisionContext* c, u16 flags, u16 require,
    Vec3f* a, Vec3f* b, Vec3f* out, CollisionPoly** poly, float* distance, float tolerance, int check)
{
    u32 remaining = c->polyNodes.count;
    if (remaining > c->polyNodes.max)
        return 0;
    u32 limit = remaining;
    SSNode* nodes = c->polyNodes.tbl;
    CollisionPoly* base = c->colHeader->polyList;
    Vec3s* v = c->colHeader->vtxList;
    u32 size = c->colHeader->numPolygons;
    u32 ignore = (flags & 7) << 13;
    int hit = 0;
    CollisionPoly* miss = NULL;
    for (unsigned h = list->head; h != 0xffff && h < limit; )
    {
        SSNode node = nodes[h];
        u16 id = node.polyId;
        if (id >= size || !remaining--)
            break;
        h = node.next;
        CollisionPoly* p = base + id;
        if ((p->flags_vIA & ignore) || (require && !(p->flags_vIA & ((require & 7) << 13))))
            continue;
        {
            u8* mark = &c->polyNodes.polyCheckTbl[id];
            if (*mark == gBgCheckPolyEpoch)
                continue;
            *mark = gBgCheckPolyEpoch;
            float y = CollisionPoly_GetMinY(p, v);
            if (a->y < y && b->y < y)
                break;
        }
        if (miss && miss->normal.x == p->normal.x && miss->normal.y == p->normal.y &&
            miss->normal.z == p->normal.z && miss->dist == p->dist)
            continue;
        Vec3f point;
        int r = BgCheck_MovingTriangle(p, v, a, b, &point, !!(check & 8), tolerance);
        if (r == 2)
            miss = p;
        else if (r)
        {
            float dist = Math3D_Vec3fDistSq(a, &point);
            if (dist < *distance)
            {
                *distance = dist;
                *out = point;
                *b = point;
                *poly = p;
                miss = NULL;
                hit = 1;
            }
        }
    }
    return hit;
}

PATCH_FUNC(0x8002d180, BgCheck_StaticLine);

extern int Math3D_TriChkPointParaYImpl(Vec3f*,Vec3f*,Vec3f*,float,float,float,float,float);
static int BgCheck_FloorY(CollisionPoly* p, Vec3s* verts, float x, float z, float* y, float radius)
{
    float ny = p->normal.y * (1.f/32767.f);
    if (fabsf(ny) < .008f)
        return 0;
    Vec3s *a=verts+(p->flags_vIA&8191), *b=verts+(p->flags_vIB&8191), *c=verts+p->vIC;
    Vec3f va={a->x,0,a->z}, vb={b->x,0,b->z}, vc={c->x,0,c->z};
    if (!Math3D_TriChkPointParaYImpl(&va,&vb,&vc,z,x,0.f,radius,ny))
        return 0;
    float nx = p->normal.x * (1.f/32767.f);
    float nz = p->normal.z * (1.f/32767.f);
    *y = ((-nx*x - nz*z) - p->dist)/ny;
    return 1;
}

PATCH_FUNC(0x8002ba78, BgCheck_FloorY);

extern int Math3D_PointDistSqToLine2D(f32, f32, f32, f32, f32, f32, f32*);

int BgCheck_ProjectEdges(Vec3f* a, Vec3f* b, Vec3f* c, float x, float y, float tol, float r, float n, int axis)
{
    if (!(fabsf(n) > .5f))
        return 0;
    float u[4], v[4];
    Vec3f* p[3] = { a, b, c };
    for (int i = 0; i < 3; ++i)
    {
        u[i] = axis == 0 ? p[i]->x : axis == 1 ? p[i]->y : p[i]->z;
        v[i] = axis == 0 ? p[i]->y : axis == 1 ? p[i]->z : p[i]->x;
    }
    u[3] = u[0];
    v[3] = v[0];
    for (int i = 0; i < 3; ++i)
    {
        float d;
        if (Math3D_PointDistSqToLine2D(x, y, u[i], v[i], u[i+1], v[i+1], &d) && d < r*r)
            return 1;
    }
    return 0;
}

static int BgCheck_EdgeDistance(float x, float y, float a, float b, float c, float d, float* out)
{
    float dx = c - a, dy = d - b;
    float len = dx * dx + dy * dy;
    if (len < .008f)
    {
        *out = 0;
        return 0;
    }
    float t = ((x - a) * dx + (y - b) * dy) / len;
    float u = (dx * t + a) - x, v = (dy * t + b) - y;
    *out = u * u + v * v;
    return t >= 0.f && t <= 1.f;
}

PATCH_FUNC(0x800a8334, BgCheck_EdgeDistance);
