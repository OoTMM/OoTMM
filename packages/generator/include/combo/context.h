#ifndef COMBO_CONTEXT_H
#define COMBO_CONTEXT_H

#include <combo/util.h>

typedef struct PACKED ALIGNED(4)
{
    char    magic[8];
    u32     valid;
    u32     saveIndex;
    u32     entrance;
    u32     multiSeqGame;
    u32     multiSeqNet;
    u32     isDungeonEntranceSpawn:1;
    u32     isFwSpawn:1;
    u32     fwSpawnAge:1;
    u32     isMultiConnected:1;
    u32     musicDungeon:5;
    u32     musicBuffered:1;
    u32     hasLinkState:1;
    u32     pendingMoonCrash:1;
    u32     pendingCycleReset:1;
    u32     mmInitialEntrancePlusOne:19;
    u32     waterReturn ALIGNED(4);
    u16     jinxTimer;
    u8      entranceReturnReason;
}
ComboContext;

extern ComboContext gComboCtx;

void Context_Init(void);
void Context_Export(void);

#endif
