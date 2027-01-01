#ifndef COMBO_ENTRANCE_H
#define COMBO_ENTRANCE_H

#include <combo/types.h>
#include <combo/defs.h>

#define ENTR_EXTENDED      0xfffe
#define ENTR_FW_CROSS      0xfffd
#define ENTR_CROSS_RESPAWN 0xfffc
#define ENTR_INVALID       0xffffffff

#define ENTR_OOT_DOOR_BASE    0x100000
#define ENTR_OOT_MQ_DOOR_BASE 0x200000

typedef struct PlayState PlayState;

void Door_DrawArrival(PlayState* play);
int Door_RoomHome(PlayState* play);
u32 Door_DecodeEntrance(u32 entrance);
int Door_IsCrawlspace(u32 entrance);
#if defined(GAME_OOT)
int Door_Respawn(PlayState* play);
int Door_IsGuardTunnelArrival(void);
int Door_IsSiloCrawlArrival(void);
void Door_StartCrawl(PlayState* play);
int Door_IsShaftLaunch(void);
void Door_UpdatePlayerArrival(PlayState* play);
int Door_SkipHammerTotem(PlayState* play, u16 params);
#endif
enum
{
    ENTR_RETURN_NONE,
    ENTR_RETURN_CRAWL,
    ENTR_RETURN_SWIM_OOT,
    ENTR_RETURN_SWIM_MM,
};

void Entrance_DrawReturnReason(PlayState* play);
void Entrance_InitWaterReturn(PlayState* play);
int Entrance_TryWaterReturn(PlayState* play);
void Entrance_TrackInterior(void);
void Entrance_TrackDungeon(void);
void Entrance_RestoreDungeonRespawn(void);
int Entrance_TryReturnToDungeon(PlayState* play);
int  comboIsEntranceValidEpona(u32 entranceId);
void comboTransitionOverride(PlayState* play, u32 entranceId);
void comboTransition(PlayState* play, u32 entranceId);

static inline u32 Entrance_ToRelative(u32 entranceId)
{
#if defined(GAME_MM)
    entranceId ^= MASK_FOREIGN_ENTRANCE;
#endif
    return entranceId;
}

static inline u32 Entrance_ToAbsolute(u32 entranceId)
{
    /* Symmetric function */
    return Entrance_ToRelative(entranceId);
}

extern const u16 kEntrancesSongs[];
extern const u16 kEntrancesOwls[];

#endif
