#include <combo.h>

extern float Math3D_DistPlaneToPos(float, float, float, float, Vec3f*);
extern int CollisionPoly_CheckXIntersectApprox(CollisionPoly*, Vec3s*, float, float, float*);
extern int CollisionPoly_CheckZIntersectApprox(CollisionPoly*, Vec3s*, float, float, float*);
extern int BgCheck_ComputeWallDisplacement(CollisionContext*, CollisionPoly*, float*, float*, float, float, float, float, float, float, CollisionPoly**);

static int BgCheck_TestMovingWalls(CollisionContext* c, u16 flags, DynaCollisionContext* d, SSList* list,
    f32* x, f32* z, CollisionPoly** out, int* bgId, Vec3f* pos, f32 radius, int id)
{
    if (list->head == 0xffff)
        return 0;
    Vec3f a = *pos;
    int hit = 0;
    u16 candidates[32];
    int count = 0;
    Vec3s* v = d->vtxList;
    for (int axis = 0; axis < 2; axis++)
    {
        CollisionPoly* last = NULL;
        int cursor = 0;
        int reuse = axis && !hit && count < ARRAY_COUNT(candidates);
        for (u16 h = list->head; h != 0xffff;)
        {
            if (reuse)
            {
                if (cursor == count)
                    break;
                h = candidates[cursor++];
            }
            if (h >= d->polyNodes.count || h >= d->polyNodes.max)
                break;
            SSNode node = d->polyNodes.tbl[h];
            if ((node.next != 0xffff && node.next >= h) || (u16)node.polyId >= d->polyListMax)
                break;
            u16 current = h;
            h = node.next;
            CollisionPoly* p = &d->polyList[node.polyId];
            if (p->flags_vIA & ((flags & 7) << 13))
                continue;
            if (last && last->normal.x == p->normal.x && last->normal.y == p->normal.y &&
                last->normal.z == p->normal.z && last->dist == p->dist)
                continue;
            const float scale = 1.f / 32767.f;
            float nx = p->normal.x * scale, ny = p->normal.y * scale, nz = p->normal.z * scale;
            float dist = Math3D_DistPlaneToPos(nx, ny, nz, p->dist, &a);
            if (radius < fabsf(dist))
            {
                last = p;
                continue;
            }
            if (!axis && count < ARRAY_COUNT(candidates))
                candidates[count++] = current;
            float inv = 1.f / sqrtf(nx * nx + nz * nz);
            float f = axis ? nx : nz;
            float s = fabsf(f) * inv;
            if (s < .4f)
                continue;

            Vec3s* va = v + (p->flags_vIA & 8191);
            Vec3s* vb = v + (p->flags_vIB & 8191);
            Vec3s* vc = v + p->vIC;
            int i = axis ? va->x : va->z, j = axis ? vb->x : vb->z, k = axis ? vc->x : vc->z;
            float coord = axis ? a.x : a.z;
            if (coord < MIN(i, MIN(j, k)) - radius || coord > MAX(i, MAX(j, k)) + radius)
                continue;
            float at;
            if (axis ? !CollisionPoly_CheckXIntersectApprox(p, v, pos->y, a.z, &at)
                     : !CollisionPoly_CheckZIntersectApprox(p, v, a.x, pos->y, &at))
                continue;
            float delta = at - coord;
            if (fabsf(delta) <= radius / s && delta * f <= 4.f)
            {
                if (BgCheck_ComputeWallDisplacement(c, p, &a.x, &a.z, nx, ny, nz, inv, dist, radius, out))
                    *bgId = id;
                reuse = 0;
                hit = 1;
                last = NULL;
            }
        }
    }
    *x = a.x;
    *z = a.z;
    return hit;
}

PATCH_FUNC(0x80032948, BgCheck_TestMovingWalls);
