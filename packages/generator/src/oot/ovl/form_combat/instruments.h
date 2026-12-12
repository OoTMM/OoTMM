#ifndef OOT_FORM_COMBAT_INSTRUMENTS_H
#define OOT_FORM_COMBAT_INSTRUMENTS_H

#include <combo/oot/form_combat.h>
#include <combo/common/animation.h>
#include <combo/custom.h>

#if FORM_MASK == ITEM_OOT_FORM_DEKU || FORM_MASK == ITEM_OOT_FORM_GORON
#include "instrument_scale.h"
#endif

static unsigned instrumentLength(const ComboImportedPlayerAnimationHeader* animation)
{
    return Animation_GetLastFrame((void*)animation) + 1;
}

static const ComboImportedPlayerAnimationHeader* Form_InstrumentPose(PlayState* play, u8 item, FormInstrumentState* state, Vec3s* pose)
{
    static const ComboImportedPlayerAnimationHeader* const start[] = {
        &gPlayerAnim_pn_gakkistart, &gPlayerAnim_pg_gakkistart, &gPlayerAnim_pz_gakkistart, OOT_ANIM_OCARINA_START,
    };
    static const ComboImportedPlayerAnimationHeader* const playing[] = {
        &gPlayerAnim_pn_gakkiplay, &gPlayerAnim_pg_gakkiplay, &gPlayerAnim_pz_gakkiplay, OOT_ANIM_OCARINA_SWING,
    };
    static const u8 noteArms[] = { 1, 1, 1, 0, 0 };
    item = FORM_MASK;
    unsigned index = item - ITEM_OOT_FORM_DEKU;
    const ComboImportedPlayerAnimationHeader* anim = start[index];
    unsigned length = instrumentLength(anim);
    unsigned frame;
    Player* player = GET_PLAYER(play);
    SkelAnime* native = &player->skelAnime;
    if (native->animation == OOT_ANIM_OCARINA_END && !state->closing)
    {
        LinkAnimation_Change(play, native, (LinkAnimationHeader*)anim, -2.f / 3.f,
                             length - 1.f, 0.f, ANIMMODE_ONCE, 0.f);
        state->closing = 1;
    }
    if (state->closing)
    {
        state->displayFrame = native->curFrame;
        AnimTaskQueue_AddLoadPlayerFrame(play, (PlayerAnimationHeader*)anim, native->curFrame, 22, pose);
        if (native->curFrame <= 0.f)
            state->closing = 0;
        return anim;
    }
    if (!state->instrumentFrame)
    {
        memset(state, 0, sizeof(*state));
        state->armNotes[0] = state->armNotes[1] = -1;
        state->instrumentFrame = 1;
        if (native->animation == OOT_ANIM_OCARINA_START && !player->csAction && item != ITEM_OOT_FORM_FIERCE_DEITY)
            LinkAnimation_Change(play, native, (LinkAnimationHeader*)anim, 2.f / 3.f, 0.f, length - 1.f, ANIMMODE_ONCE, 0.f);
    }
    if (state->instrumentFrame <= length + 3)
    {
        state->displayFrame = MIN(state->poseFrame, length - 1.f);
        frame = state->displayFrame;
        state->poseFrame += R_UPDATE_RATE / 3.f;
        state->instrumentFrame = MIN((unsigned)state->poseFrame + 1, length + 4);
        if (state->instrumentFrame > length + 3)
            state->poseFrame = 0.f;
        AnimTaskQueue_AddLoadPlayerFrame(play, (PlayerAnimationHeader*)anim, frame, 22, pose);
        return anim;
    }

    MessageContext* msg = &play->msgCtx;
    int playback = (player->csAction && native->animation == OOT_ANIM_OCARINA_SWING) ||
        msg->msgMode == MSGMODE_OCARINA_CORRECT_PLAYBACK || msg->msgMode == MSGMODE_SONG_PLAYBACK_SUCCESS ||
        (msg->msgMode >= MSGMODE_SONG_PLAYED && msg->msgMode <= MSGMODE_SONG_PLAYED_ACT) ||
        (state->playback && (msg->ocarinaAction == OCARINA_ACTION_FREE_PLAY_DONE ||
                             msg->ocarinaAction == OCARINA_ACTION_CHECK_NOWARP_DONE ||
                             msg->ocarinaMode == OCARINA_MODE_03));
    OcarinaStaff* staff = msg->ocarinaStaff;
    unsigned note = 0xff;
    if (!playback && staff && staff->pos != state->staffPosition)
    {
        if (staff->pos && staff->buttonIndex < ARRAY_COUNT(state->noteTimers))
            note = staff->buttonIndex;
        state->staffPosition = staff->pos;
    }
    if (playback != state->playback || (note != 0xff && item != ITEM_OOT_FORM_GORON && item != ITEM_OOT_FORM_FIERCE_DEITY))
        state->poseFrame = 0.f;
    state->playback = playback;
    for (unsigned i = 0; i < ARRAY_COUNT(state->noteTimers); ++i)
        if (state->noteTimers[i])
            --state->noteTimers[i];
    if (note != 0xff)
    {
        state->noteTimers[note] = 6;
        state->armNotes[noteArms[note]] = note;
    }

    anim = playing[index];
    if (!playback && item == ITEM_OOT_FORM_GORON)
        anim = &gPlayerAnim_pg_gakkiwait;
    length = instrumentLength(anim);
    int loop = playback || item == ITEM_OOT_FORM_GORON || item == ITEM_OOT_FORM_FIERCE_DEITY;
    state->displayFrame = MIN(state->poseFrame, length - 1.f);
    frame = state->displayFrame;
    AnimTaskQueue_AddLoadPlayerFrame(play, (PlayerAnimationHeader*)anim, frame, 22, pose);
    if (loop || state->poseFrame > 0.f || note != 0xff)
        state->poseFrame += R_UPDATE_RATE / 3.f;
    if (loop && state->poseFrame >= length)
        state->poseFrame -= length;

#if FORM_MASK == ITEM_OOT_FORM_GORON
    if (!playback)
        updateDrumPose(play, state, pose);
#elif FORM_MASK == ITEM_OOT_FORM_ZORA
    updateGuitarPose(play, state, playback, note);
#endif
    return anim;
}

#if FORM_MASK == ITEM_OOT_FORM_DEKU || FORM_MASK == ITEM_OOT_FORM_GORON
static const InstrumentScale sPipeBase[] = {
    { 0, 0, 0, 0 }, { 5, 0, 0, 0 }, { 7, 100, 100, 100 }, { 9, 110, 110, 110 },
    { 11, 100, 100, 100 },
};
static const InstrumentScale sPipes[] = {
    { 0, 0, 0, 0 }, { 4, 0, 0, 0 }, { 6, 120, 150, 60 }, { 8, 130, 80, 160 },
    { 9, 100, 100, 100 }, { 10, 90, 100, 90 }, { 11, 100, 100, 100 },
};
static const InstrumentScale sPipesPlaying[] = {
    { 0, 100, 100, 100 }, { 2, 120, 120, 120 }, { 6, 90, 90, 90 }, { 7, 93, 93, 93 },
};
static const InstrumentScale sDrums[] = {
    { 0, 0, 0, 0 }, { 6, 0, 0, 0 }, { 7, 60, 60, 50 }, { 8, 120, 130, 100 },
    { 9, 100, 120, 80 }, { 11, 100, 100, 100 }, { 13, 100, 100, 100 },
};
static const InstrumentScale sDrumsPlaying[] = {
    { 0, 100, 100, 100 }, { 1, 100, 100, 100 }, { 2, 90, 100, 105 }, { 4, 110, 100, 100 },
    { 5, 90, 100, 105 }, { 6, 100, 100, 100 }, { 7, 90, 100, 105 }, { 8, 100, 100, 100 },
    { 9, 90, 100, 105 }, { 10, 100, 100, 100 }, { 11, 90, 100, 105 }, { 12, 110, 100, 100 },
    { 13, 100, 100, 100 }, { 14, 90, 100, 105 }, { 15, 90, 100, 105 }, { 17, 100, 100, 100 },
};
static const InstrumentScale sDrumStrike[] = {
    { 0, 100, 100, 100 }, { 4, 100, 100, 100 }, { 5, 90, 110, 100 }, { 6, 110, 105, 100 },
    { 8, 100, 100, 100 },
};
#endif

static void drawBottle(PlayState* play, Player* player, u8 form)
{
    static const Vec3s grip[] = { {0,20,-60}, {300,300,-230}, {0,90,-50}, {0,0,0} };
    static const Color_RGB8 native[] = {
        {255,255,255}, {80,80,255}, {255,100,255}, {0,0,255}, {255,0,255},
        {255,0,255}, {200,200,100}, {255,0,0}, {0,0,255}, {0,255,0},
        {255,255,255}, {255,255,255}, {80,80,255},
    };
    static const Color_RGB8 imported[] = {
        {131,0,174}, {255,255,255}, {248,200,0}, {252,238,0},
        {255,180,0}, {136,192,255}, {136,192,255}, {184,232,232},
    };
    const Color_RGB8* liquid = NULL;
    int action = player->itemAction;
    if (action > PLAYER_IA_BOTTLE && action <= PLAYER_IA_BOTTLE_FAIRY)
        liquid = &native[action - PLAYER_IA_BOTTLE];
    else if (action >= PLAYER_CUSTOM_IA_MAGIC_MUSHROOM && action <= PLAYER_CUSTOM_IA_ZORA_EGG)
        liquid = &imported[action - PLAYER_CUSTOM_IA_MAGIC_MUSHROOM];
    void* object = comboGetObject(CUSTOM_OBJECT_ID_FORM_PROJECTILES);
    if (!object)
        return;
    const Vec3s* offset = &grip[form - ITEM_OOT_FORM_DEKU];
    OPEN_DISPS(play->state.gfxCtx);
    Matrix_Push();
    Matrix_Translate(offset->x, offset->y, offset->z, MTXMODE_APPLY);
    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
    gSPSegment(POLY_XLU_DISP++, 6, object);
    if (liquid)
    {
        gDPSetEnvColor(POLY_XLU_DISP++, liquid->r, liquid->g, liquid->b, 0);
        gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_FORM_PROJECTILES_13);
    }
    gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_FORM_PROJECTILES_14);
    gSPSegment(POLY_XLU_DISP++, 6, gSegments[6]);
    Matrix_Pop();
    CLOSE_DISPS();
}

static void Form_DrawAppendage(PlayState* play, int limb, Player* player, const ComboImportedPlayerAnimationHeader* animation, const FormInstrumentState* state)
{
    u8 item = FORM_MASK;
    if (limb == PLAYER_LIMB_L_HAND && player->leftHandType == PLAYER_MODELTYPE_LH_BOTTLE)
        drawBottle(play, player, item);
#if FORM_MASK == ITEM_OOT_FORM_ZORA || FORM_MASK == ITEM_OOT_FORM_DEKU
    drawFormEquipment(play, limb, player, animation, state);
#endif
#if FORM_MASK == ITEM_OOT_FORM_DEKU || FORM_MASK == ITEM_OOT_FORM_GORON
    if (state->instrumentFrame && ((item == ITEM_OOT_FORM_DEKU && limb == PLAYER_LIMB_HEAD) ||
        (item == ITEM_OOT_FORM_GORON && limb == PLAYER_LIMB_TORSO)))
    {
        static const u32 instruments[2][6] = {
            { 0x06007390, 0x06007a28, 0x060077d0, 0x06007548, 0x06007900, 0x060076a0 },
            { 0x0600fc18, 0x06010590, 0x06010368, 0x06010140, 0x0600ff18, 0x0600fcf0 },
        };
        unsigned goron = item == ITEM_OOT_FORM_GORON;
        OPEN_DISPS(play->state.gfxCtx);
        for (unsigned i = 0; i < 6; i++)
        {
            Vec3f scale = {1.f, 1.f, 1.f};
            if (animation == &gPlayerAnim_pg_gakkistart)
                scale = SAMPLE(sDrums, state->displayFrame);
            else if (animation == &gPlayerAnim_pn_gakkistart)
                scale = i ? SAMPLE(sPipes, state->displayFrame) : SAMPLE(sPipeBase, state->displayFrame);
            else if (goron && state->playback)
                scale = SAMPLE(sDrumsPlaying, state->displayFrame);
            else if (goron && i)
                scale = SAMPLE(sDrumStrike, MIN(8, 10 - state->noteTimers[i - 1]));
            else if (!goron && i && state->playback)
                scale = SAMPLE(sPipesPlaying, state->displayFrame);
            else if (!goron && i && state->noteTimers[i - 1])
                scale.x = scale.y = scale.z = 1.f + (state->noteTimers[i - 1] - 1) * .04f;
            Matrix_Push();
            Matrix_Scale(scale.x, scale.y, scale.z, MTXMODE_APPLY);
            MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
            gSPDisplayList(POLY_OPA_DISP++, instruments[goron][i]);
            Matrix_Pop();
        }
        CLOSE_DISPS();
    }
#endif
}

#endif
