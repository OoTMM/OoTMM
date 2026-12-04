#ifndef OOT_ACTORS_FORM_STRIKE_ZORA_GUITAR_H
#define OOT_ACTORS_FORM_STRIKE_ZORA_GUITAR_H

#include "form_combat/instrument_scale.h"

static const InstrumentScale sGuitar[] = {
    { 0, 100, 100, 100 }, { 5, 100, 100, 100 }, { 6, 0, 0, 0 }, { 8, 100, 100, 100 },
    { 14, 100, 100, 100 },
};
static const InstrumentScale sGuitarPlaying[] = {
    { 0, 100, 100, 100 }, { 2, 95, 95, 100 }, { 3, 105, 105, 100 }, { 5, 102, 102, 102 },
    { 6, 100, 100, 100 },
};
static const InstrumentScale sGuitarFins[] = {
    { 0, 100, 100, 100 }, { 9, 100, 100, 100 }, { 10, 150, 150, 150 }, { 12, 0, 0, 0 },
    { 14, 0, 0, 0 },
};

static void updateGuitarPose(PlayState* play, FormInstrumentState* state, int playback, unsigned note)
{
    Player* player = GET_PLAYER(play);
    if (!playback) {
        Input* input = &play->state.input[0];
        f32 stick = MIN(60.f, sqrtf(SQ((f32)input->rel.stick_x) + SQ((f32)input->rel.stick_y)));
        s16 yaw = stick ? Math_Atan2S(input->cur.stick_y, -input->cur.stick_x) : 0;
        if ((s16)(yaw + 0x4000) < 0) {
            yaw -= 0x8000;
            stick = -stick;
        }
        Math_SmoothStepToS(&player->upperLimbRot.x, MIN(4000.f, stick * -100.f), 4, 2000, 0);
        Math_SmoothStepToS(&player->upperLimbRot.y, CLAMP(yaw, -8000, 12000), 4, 2000, 0);
        player->headLimbRot.x = -player->upperLimbRot.x;
    }
    if (playback || note != 0xff)
        state->strumTimer = 8;
    if (state->strumTimer && --state->strumTimer) {
        state->handPhase[0] += (s16)(player->upperLimbRot.x * 2.5f);
        state->handPhase[1] += (s16)(player->upperLimbRot.y * 3.f);
    } else {
        state->handPhase[0] = state->handPhase[1] = 0;
    }
}

static void drawFormEquipment(PlayState* play, int limb, Player* player, const ComboImportedPlayerAnimationHeader* animation, const FormInstrumentState* state)
{
    if (state->instrumentFrame) {
        int starting = animation == &gPlayerAnim_pz_gakkistart;
        if (limb == PLAYER_LIMB_L_HAND && (!starting || state->displayFrame >= 6.f)) {
            Vec3f scale = starting ? SAMPLE(sGuitar, state->displayFrame) : SAMPLE(sGuitarPlaying, state->displayFrame);
            OPEN_DISPS(play->state.gfxCtx);
            Matrix_Push();
            Matrix_Scale(scale.x, scale.y, scale.z, MTXMODE_APPLY);
            MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_OPA_DISP++, 0x0600e2a0);
            Matrix_RotateXS(Math_SinS(state->handPhase[0]) * ABS(player->upperLimbRot.x) * .2f, MTXMODE_APPLY);
            Matrix_RotateYS(Math_SinS(state->handPhase[1]) * ABS(player->upperLimbRot.y) * .15f, MTXMODE_APPLY);
            MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_OPA_DISP++, 0x0600e088);
            Matrix_Pop();
            CLOSE_DISPS();
        }
        if (starting && (limb == PLAYER_LIMB_L_FOREARM || limb == PLAYER_LIMB_R_FOREARM)) {
            Vec3f scale = SAMPLE(sGuitarFins, state->displayFrame);
            OPEN_DISPS(play->state.gfxCtx);
            Matrix_Push();
            Matrix_Scale(scale.x, scale.y, scale.z, MTXMODE_APPLY);
            MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_OPA_DISP++, limb == PLAYER_LIMB_L_FOREARM ? 0x0600cc38 : 0x0600cda0);
            Matrix_Pop();
            CLOSE_DISPS();
        }
    }
}

#endif
