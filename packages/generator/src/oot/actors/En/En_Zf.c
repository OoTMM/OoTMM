#include <combo.h>

void EnZf_SetLeftFoot(Vec3f* offset, Actor* actor)
{
    Matrix_MultVec3f(offset, &actor->shape.feetPos[0]);
    *(Vec3f*)((u8*)actor + 0x4e0) = actor->shape.feetPos[0];
}

void EnZf_SetRightFoot(Vec3f* offset, Actor* actor)
{
    Matrix_MultVec3f(offset, &actor->shape.feetPos[1]);
    *(Vec3f*)((u8*)actor + 0x4d4) = actor->shape.feetPos[1];
}
