#ifndef COMBO_GLOBAL_H
#define COMBO_GLOBAL_H

#include <combo/types.h>
#include <combo/xflags.h>

typedef struct ComboItemQuery ComboItemQuery;

typedef struct
{
    void*                   customKeep;
    u32                     initialEntrance;
    u8                      inGrotto;
    u8                      isCreditWarp;
    u8                      isCredits;
    const ComboItemQuery*   itemQuery;
    const ComboItemQuery*   itemQueryBox;
    u8                      silverRupee;
    u8                      roomEnemyLackSoul:1;
    u8                      xflagOverride:1;
    u8                      isNextEntranceInitialSong:1;
    u8                      bronzeScaleSolidGround:1;
    u8                      blockingMessage:1;
    u8                      doorArrival:1;
    u8                      bronzeScaleTimer;
    u8                      decoysCount;
    u8                      menuScreen;
    u8                      menuCursor;
    u8                      menuCursorMax;
    u8                      maxKeysOot[0x11];
    u8                      maxKeysMm[9];
    u8                      sceneSetupId;
    u32                     nextEntrance;
    s8                      prevRoom;
    XflagID                 xflagId;
#if defined(GAME_OOT)
    u8                      triggerWeirdEgg:1;
    u8                      triggerPocketEgg:1;
#endif
    u8                      sharedTrapActive:1;
    u8                      sharedTrapBurning:1;
    void*                   sharedTrapAction;
}
ComboGlobal;

extern ComboGlobal g;

#endif
