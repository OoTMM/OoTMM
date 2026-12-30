#include <combo.h>

void EnemyDinofos_UpdateSphere(s32 limb, ColliderJntSph* collider)
{
    static const u8 sphereByLimb[21] = {
        [1] = 1,
        [8] = 2,
        [16] = 3,
        [15] = 4,
        [2] = 5,
        [5] = 6,
    };
    int index = sphereByLimb[limb];
    if (!index)
        return;

    ColliderJntSph body;
    body.count = 1;
    body.elements = &collider->elements[index - 1];
    Collider_UpdateSpheres(limb, &body);
}

#if defined(GAME_OOT)
void EnemyDinofos_GetBodyPos(Vec3f* pos)
{
    MtxF* matrix = Matrix_GetCurrent();
    pos->x = matrix->xw;
    pos->y = matrix->yw;
    pos->z = matrix->zw;
}
#endif
