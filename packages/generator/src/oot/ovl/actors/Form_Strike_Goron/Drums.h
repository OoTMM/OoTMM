#ifndef OOT_ACTORS_FORM_STRIKE_GORON_DRUMS_H
#define OOT_ACTORS_FORM_STRIKE_GORON_DRUMS_H

extern void AnimTaskQueue_AddCopyUsingMap(PlayState*, s32, Vec3s*, Vec3s*, const u8*);

static void updateDrumPose(PlayState* play, FormInstrumentState* state, Vec3s* pose)
{
    static ALIGNED(16) Vec3s sDrumPose[2][23];
    static const ComboImportedPlayerAnimationHeader* const drumNotes[] = {
        &gPlayerAnim_pg_gakkiplayA, &gPlayerAnim_pg_gakkiplayL, &gPlayerAnim_pg_gakkiplayD,
        &gPlayerAnim_pg_gakkiplayU, &gPlayerAnim_pg_gakkiplayR,
    };
    static const u8 armMap[2][22] = {
        { [PLAYER_LIMB_L_SHOULDER] = 1, [PLAYER_LIMB_L_FOREARM] = 1, [PLAYER_LIMB_L_HAND] = 1 },
        { [PLAYER_LIMB_R_SHOULDER] = 1, [PLAYER_LIMB_R_FOREARM] = 1, [PLAYER_LIMB_R_HAND] = 1 },
    };

    for (unsigned arm = 0; arm < 2; ++arm) {
        int n = state->armNotes[arm];
        if (n < 0)
            continue;
        if (!state->noteTimers[n]) {
            state->armNotes[arm] = -1;
            continue;
        }
        AnimTaskQueue_AddLoadPlayerFrame(play, (PlayerAnimationHeader*)drumNotes[n],
            9 - state->noteTimers[n], 22, sDrumPose[arm]);
        AnimTaskQueue_AddCopyUsingMap(play, 22, pose, sDrumPose[arm], armMap[arm]);
    }
}

#endif
