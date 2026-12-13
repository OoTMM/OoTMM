#include <combo.h>
#include <combo/custom.h>

void Door_DrawRustyLock(PlayState* play)
{
    void* obj;
    s32 i;
    MtxF baseMtxF;
    f32 chainRotZ;
    f32 rotZStep;

    obj = comboGetObject(CUSTOM_OBJECT_ID_DOOR_LOCK);
    if (!obj)
        return;

    chainRotZ = 0.f;
    OPEN_DISPS(play->state.gfxCtx);

    gSPSegment(POLY_OPA_DISP++, 0x06, ((u32)obj & 0x00ffffff));
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 140, 64, 255);
    Matrix_Translate(0.0f, 5000.f, 500.0f, MTXMODE_APPLY);
    Matrix_Get(&baseMtxF);

    for (i = 0; i < 4; i++) {

        Matrix_Put(&baseMtxF);
        Matrix_RotateZ(chainRotZ, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_DOOR_LOCK_1);

        if (i % 2) {
            rotZStep = 2.0f *  0.54f;
        } else {
            rotZStep = M_PI - (2.0f *  0.54f);
        }

        chainRotZ += rotZStep;
    }

    Matrix_Put(&baseMtxF);
    MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
    gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_DOOR_LOCK_0);

    CLOSE_DISPS();
}

void Door_DrawShutterLock(PlayState* play, int timer, float halfWidth, float halfHeight, float centerY, float depth)
{
    static const f32 angles[] = { 0.f, 2.f * M_PI / 3.f, M_PI, 5.f * M_PI / 3.f };
#if defined(GAME_OOT)
    const u32 chainDL = 0x050011f0;
    const u32 lockDL = 0x05001100;
#else
    const u32 chainDL = 0x05000230;
    const u32 lockDL = 0x05000140;
#endif
    MtxF center;
    f32 closed = timer * 0.1f;

    OPEN_DISPS(play->state.gfxCtx);
    Matrix_Translate(0.f, centerY, depth, MTXMODE_APPLY);
    Matrix_Get(&center);
    for (int i = 0; i < ARRAY_COUNT(angles); ++i)
    {
        Matrix_Put(&center);
        Matrix_Scale(halfWidth / 2800.f, halfHeight / 4850.f, 1.f, MTXMODE_APPLY);
        Matrix_RotateZ(angles[i], MTXMODE_APPLY);
        Matrix_Translate(-2800.f * (1.f - closed), 4850.f * (1.f - closed), 0.f, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, chainDL);
    }
    Matrix_Put(&center);
    Matrix_Scale(closed, closed, closed, MTXMODE_APPLY);
    MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
    gSPDisplayList(POLY_OPA_DISP++, lockDL);
    CLOSE_DISPS();
}
