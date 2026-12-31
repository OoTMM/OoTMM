#ifndef COMBO_CONFIG_H
#define COMBO_CONFIG_H

#include <combo/generated_config.h>
#include <combo/control_checks.h>
#include <combo/prices.h>
#include <combo/types.h>

#define BOMBCHU_BEHAVIOR_FREE           0
#define BOMBCHU_BEHAVIOR_BOMB_BAG       1
#define BOMBCHU_BEHAVIOR_BAG_FIRST      2
#define BOMBCHU_BEHAVIOR_BAG_SEPARATE   3

typedef struct
{
    u8 region;
    u8 world;
}
ItemHint;

typedef struct
{
    ItemHint dungeonRewards[13];
    ItemHint lightArrows;
    ItemHint oathToOrder[6];
    ItemHint ganonBossKey;
}
ComboDataHints;

typedef struct
{
    u32 flags;
    u16 count;
    u16 zero;
}
SpecialCond;

typedef struct
{
    u32             dungeonWarps[12];
    u32             dungeonEntrances[26];
    u32             mq;
    u32             preCompleted;
    u32             entrancesSpawns[2];
    u8              config[0x40];
    SpecialCond     special[5];
    u16             maxCoins[4];
    u16             prices[PRICES_MAX];
    u16             triforcePieces;
    u16             triforceGoal;
    ComboDataHints  hints;
    u16             giZoraSapphire;
    s8              staticHintsImportance[21];
    u8              boss[12];
    u8              strayFairyRewardCount;
    u8              bombchuBehaviorOot;
    u8              bombchuBehaviorMm;
    u8              songEventsOot[0x12];
    u8              songEventsMm[0xd];
    u8              giantsKnifeDurabilityOot;
    u8              giantsKnifeDurabilityMm;
    u8              mmStrengthAgeRequirement;
    u8              mmAgeRequirements[0x40];
    u8              poeDungeons[3];
    u8              parasiteDungeons[3];
    u8              valveDungeons[6];
    u8              spiritLightDungeons[2];
    u8              forestHallDungeons[2];
    u8              waterLevelDungeons[2];
    u8              waterHighDoorRegion;
    u8              snowheadPillarDoorRegion;
    u8              dungeonControls[DC_SIZE];
    u8              ganonTrialMask;
    u8              ganonTrialDungeons[6];
    u8              rutoDungeon;
    u8              moonChildDungeons[3];
    u16             totalChecks;
    u16             dungeonChecks[26];
    u16             regionChecks[256];
}
ComboConfig;

extern ComboConfig gComboConfig;

void Config_Init(void);
int Config_Flag(int flag);
int Config_IsGoal(void);
int Config_IsMq(int dungeonId);

#endif
