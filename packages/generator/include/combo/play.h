#ifndef COMBO_PLAY_H
#define COMBO_PLAY_H

#if defined(GAME_OOT)
# include <combo/oot/play.h>
#else
# include <combo/mm/play.h>
#endif

typedef enum TransitionMode
{
    /*  0 */ TRANS_MODE_OFF,
    /*  1 */ TRANS_MODE_SETUP,
    /*  2 */ TRANS_MODE_INSTANCE_INIT,
    /*  3 */ TRANS_MODE_INSTANCE_RUNNING,
    /*  4 */ TRANS_MODE_FILL_WHITE_INIT,
    /*  5 */ TRANS_MODE_FILL_IN,
    /*  6 */ TRANS_MODE_FILL_OUT,
    /*  7 */ TRANS_MODE_FILL_BROWN_INIT,
    /*  8 */ TRANS_MODE_08, // unused
    /*  9 */ TRANS_MODE_09, // unused
    /* 10 */ TRANS_MODE_INSTANT,
    /* 11 */ TRANS_MODE_INSTANCE_WAIT,
    /* 12 */ TRANS_MODE_SANDSTORM_INIT,
    /* 13 */ TRANS_MODE_SANDSTORM,
    /* 14 */ TRANS_MODE_SANDSTORM_END_INIT,
    /* 15 */ TRANS_MODE_SANDSTORM_END,
    /* 16 */ TRANS_MODE_CS_BLACK_FILL_INIT,
    /* 17 */ TRANS_MODE_CS_BLACK_FILL
} TransitionMode;

#if defined(GAME_OOT)
int Play_ExpandMQ(PlayState* play, int sceneId);
#else
void Play_RememberCycleEntrance(void);
#endif
int Play_MergeMQ(int sceneId);

u32 Play_GrottoExitEntrance(PlayState* play);
u32 Play_ApplyCustomEntrance(u32 entrance);
u32 Play_EntranceForOverride(u32 entrance);
NORETURN void Play_GameSwitch(PlayState* play, u32 entrance);

#endif
