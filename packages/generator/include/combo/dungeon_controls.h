#ifndef COMBO_DUNGEON_CONTROLS_H
#define COMBO_DUNGEON_CONTROLS_H

#include <combo/types.h>

typedef struct PlayState PlayState;

typedef struct
{
    const char* name;
    const char* value;
    int unlocked;
    int current;
}
DungeonOption;

typedef struct
{
    const char* title;
    const char* note;
    int toggle;
    int count;
    DungeonOption options[3];
}
DungeonControls;

#if defined(GAME_OOT)
int DungeonControls_ForestWellDrained(void);
int DungeonControls_HallFlag(int east);
#endif
int DungeonControls_Available(PlayState* play);
void DungeonControls_QueuePassage(u8 end);
void DungeonControls_Init(PlayState* play);
void DungeonControls_Update(PlayState* play);
void DungeonControls_Get(PlayState* play, DungeonControls* controls);
int DungeonControls_Select(PlayState* play, int index);

#if defined(GAME_OOT)
void DungeonControls_LearnWater(int flag);
#endif

#endif
