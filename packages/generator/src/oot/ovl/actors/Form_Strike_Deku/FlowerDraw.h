#ifndef OOT_ACTORS_FORM_STRIKE_DEKU_FLOWERDRAW_H
#define OOT_ACTORS_FORM_STRIKE_DEKU_FLOWERDRAW_H

#include "form_combat/instrument_scale.h"

static const InstrumentScale sDeployHandle[] = {
    {0, 0, 0, 0}, {6, 0, 0, 0}, {8, 100, 100, 100}, {11, 100, 100, 100},
};
static const InstrumentScale sDeployPetals[] = {
    {0, 0, 0, 0}, {7, 1120, 112, 112}, {8, 140, 168, 168}, {11, 140, 140, 140},
};
static const InstrumentScale sCloseHandle[] = {
    {0, 100, 100, 100}, {7, 100, 100, 100}, {8, 70, 30, 70}, {10, 0, 0, 0}, {14, 0, 0, 0},
};
static const InstrumentScale sClosePetals[] = {
    {0, 140, 140, 140}, {1, 0, 0, 0}, {14, 0, 0, 0},
};
static const InstrumentScale sExpireHandle[] = {
    {0, 100, 100, 100}, {5, 100, 100, 100}, {6, 0, 0, 0}, {10, 0, 0, 0},
};
static const InstrumentScale sExpirePetals[] = {
    {0, 140, 140, 140}, {1, 0, 0, 0}, {10, 0, 0, 0},
};
static const InstrumentScale sFlapHandle[] = {
    {0, 100, 100, 100}, {13, 100, 100, 100},
};
static const InstrumentScale sFlapPetals[] = {
    {0, 140, 140, 140}, {13, 140, 140, 140},
};
static const InstrumentScale sBudEntry[] = {
    {0, 0, 0, 0}, {1, 80, 170, 80}, {3, 100, 80, 100}, {7, 100, 100, 100}, {8, 100, 100, 100},
};
static const InstrumentScale sBudHidden[] = {
    {0, 0, 0, 0}, {8, 0, 0, 0},
};
static const InstrumentScale sBudBase[] = {
    {0, 100, 100, 100}, {1, 100, 60, 100}, {3, 100, 140, 100}, {7, 100, 80, 100}, {9, 100, 100, 100},
};
static const InstrumentScale sBudLeaves[] = {
    {0, 100, 100, 100}, {1, 100, 70, 100}, {3, 100, 120, 100}, {6, 100, 80, 100}, {8, 100, 100, 100}, {9, 100, 100, 100},
};
static const InstrumentScale sBudTop[] = {
    {0, 0, 0, 0}, {1, 0, 0, 0}, {3, 100, 130, 100}, {5, 130, 130, 130}, {7, 80, 90, 80}, {9, 100, 100, 100},
};
static void Form_DrawFlowerBud(PlayState* play, f32 depth, int frames, int charge)
{
    static const u32 layers[] = { 0x06009c48, 0x06009ab8, 0x06009db8 };
    Vec3f scales[3];
    if (charge < 6) {
        scales[0] = scales[1] = SAMPLE(sBudEntry, frames);
        scales[2] = SAMPLE(sBudHidden, frames);
    } else {
        scales[0] = SAMPLE(sBudBase, charge - 6);
        scales[1] = SAMPLE(sBudLeaves, charge - 6);
        scales[2] = SAMPLE(sBudTop, charge - 6);
    }
    OPEN_DISPS(play->state.gfxCtx);
    Matrix_Push();
    Matrix_Translate(0.f, -depth, 0.f, MTXMODE_APPLY);
    for (int i = 0; i < 3; ++i) {
        Matrix_Push();
        Matrix_Scale(scales[i].x, scales[i].y, scales[i].z, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, layers[i]);
        Matrix_Pop();
    }
    Matrix_Pop();
    CLOSE_DISPS();
}

static void drawFormEquipment(PlayState* play, int limb, Player* player, const ComboImportedPlayerAnimationHeader* animation, const FormInstrumentState* state)
{
    if (limb == PLAYER_LIMB_L_HAND || limb == PLAYER_LIMB_R_HAND)
    {
        void* clip = player->skelAnime.animation;
        f32 frame = player->skelAnime.curFrame;
        Vec3f handle, petals;
        if (clip == (void*)&gPlayerAnim_pn_kakku) {
            handle = SAMPLE(sDeployHandle, frame);
            petals = SAMPLE(sDeployPetals, frame);
        } else if (clip == (void*)&gPlayerAnim_pn_kakkufinish) {
            handle = SAMPLE(sCloseHandle, frame);
            petals = SAMPLE(sClosePetals, frame);
        } else if (clip == (void*)&gPlayerAnim_pn_rakkafinish) {
            handle = SAMPLE(sExpireHandle, frame);
            petals = SAMPLE(sExpirePetals, frame);
        } else if (clip == (void*)&gPlayerAnim_pn_batabata) {
            handle = SAMPLE(sFlapHandle, frame);
            petals = SAMPLE(sFlapPetals, frame);
        } else return;
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (!combat) return;
        OPEN_DISPS(play->state.gfxCtx);
        Matrix_Push();
        Matrix_Translate(0.f, 150.f, 0.f, MTXMODE_APPLY);
        Matrix_Scale(handle.x, handle.y, handle.z, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, limb == PLAYER_LIMB_L_HAND ? 0x06008760 : 0x06008660);
        Matrix_Translate(2150.f, 0.f, 0.f, MTXMODE_APPLY);
        Matrix_RotateXS(combat->flowerPetalAngle, MTXMODE_APPLY);
        Matrix_Scale(petals.x, petals.y, petals.z, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, player->actor.velocity.y < -6.f ? 0x06008aa0 : 0x06008c50);
        Form_RecordFlowerTip(combat, limb == PLAYER_LIMB_R_HAND);
        Matrix_Pop();
        CLOSE_DISPS();
    }
}

#endif
