#ifndef COMBO_SAVE_H
#define COMBO_SAVE_H

#define BTN_ENABLED     0x00
#define BTN_DISABLED    0xff

#define GAMEMODE_NORMAL         0
#define GAMEMODE_TITLE_SCREEN   1
#define GAMEMODE_FILE_SELECT    2
#define GAMEMODE_END_CREDIT     3
#if defined(GAME_MM)
# define GAMEMODE_OWL_SAVE      4
#endif

#if !defined(__ASSEMBLER__)
# include <combo/traps.h>
# include <combo/oot/save.h>
# include <combo/mm/save.h>
# include <combo/notes.h>
# include <combo/doors.h>
# include <combo/save_flags.h>
# include <combo/sr.h>
# include <combo/xflags.h>
# include <combo/data/xflags.h>

typedef struct
{
    u32     walIndex;
    u32     ackToken;
    char    sendBuffer[32];
    u32     sendBufferToken;
    u8      sendBufferSize;
    s16     giSkip[16];
}
MultiSave;

typedef struct
{
    u16 hit;
    u16 force;
}
MultiDamageHit;

typedef struct
{
    MultiDamageHit hits[128];
    u8 head;
    u8 count;
}
MultiDamageQueue;

typedef struct
{
    u32 eventId;
    u8 from;
    u8 playerName[8];
    u8 blocked;
}
MultiDamageForce;

typedef struct
{
    u32 outgoing;
    u32 nextSequence;
    u32 eventId;
    u32 token;
    u16 incoming;
    u8  incomingGloom;
    u8  outgoingGloom;
    MultiDamageQueue send;
    MultiDamageQueue receive;
    MultiDamageForce pendingForce[128];
    u8 sentForce;
    u8 sendDeath;
    u8 receiveDeath;
}
MultiDamageSave;

ASSERT_SIZE(MultiDamageSave, 0xc1c);

typedef struct ALIGNED(16)
{
    OotCustomSave   oot;
    MmCustomSave    mm;
    MultiSave       multi;
    u8              xflags[(XFLAGS_COUNT + 7) / 8];
    u32             cows;
    u16             coins[4];
    u16             triforcePieces;
    u8              silverRupees[(SR_MAX + 1) / 2];
    u16             ocarinaButtonMaskOot;
    u16             ocarinaButtonMaskMm;
    u8              soulsEnemyOot[8];
    u8              soulsEnemyMm[8];
    u8              soulsBossOot[2];
    u8              soulsBossMm[1];
    u8              soulsNpcOot[8];
    u8              soulsNpcMm[8];
    u8              soulsAnimalsOot[2];
    u8              soulsAnimalsMm[2];
    u8              soulsMiscOot[1];
    u8              soulsMiscMm[1];
    u8              caughtChildFishWeight[20]; /* first item is length. should this be in OotCustomSave? */
    u8              caughtAdultFishWeight[20]; /* first item is length. should this be in OotCustomSave? */
    u8              caughtFishFlags[5];
    RespawnData     respawn[1];
    u8              foundMasterSword:1;
    u8              storedSirloin:1;
    u8              extraSwordsOot:3;
    u8              ootChildShields:2;
    u8              bombchuBagOot:2;
    u8              bombchuBagMm:2;
    u8              mmProgressiveShields:2;
    u8              bronzeScaleOot:1;
    u8              bronzeScaleMm:1;
    u8              traps[TRAP_MAX];
    u8              notes[NOTES_MAX];
    u8              rustyKeysOot[(DOORID_OOT_MAX + 7) / 8];
    u8              rustyKeysMm[(DOORID_MM_MAX + 7) / 8];
    u8              saveFlags[(SAVE_FLAG_MAX + 7) / 8];
#if defined(DEBUG)
    u8              cheats[4];
#endif
    u8              soulsEnemyOotOverflow[8];
    u8              soulsEnemyMmOverflow[8];
    u8              spiritMirrorPuzzleFlags;
    u8              masksGivenOnMoon[27];
    u8              heldStick;
    u8              storedRuto;
    s16             stickTimer;
    u8              homeLocks[16];
    MultiDamageSave damage;
    RespawnData     interiorEntrance;
    u16             dungeonControls;
}
SharedCustomSave;

extern SharedCustomSave gSharedCustomSave;

#define SF_OWL          0x01
#define SF_NOCOMMIT     0x02
#define SF_PASSIVE      0x04

void Save_LoadOptions(void);
void Save_ReadOwn(void);
void Save_ReadForeign(void);
void Save_Write(void);
void Save_CreateMM(void);
void Save_CopyMM(int dst, int src);
void Save_OnLoad(void);
int Save_TryPermadeath(PlayState* play);
void Save_DoSave(PlayState* play, int saveFlags);

void Flash_ReadWrite(u32 devAddr, void* dramAddr, u32 size, s32 direction);

inline static void SaveFlag_Set(int saveFlag)
{
    BITMAP8_SET(gSharedCustomSave.saveFlags, saveFlag);
}

inline static int SaveFlag_Get(int saveFlag)
{
    return BITMAP8_GET(gSharedCustomSave.saveFlags, saveFlag);
}

# if defined(GAME_OOT)
#  define gCustomSave gSharedCustomSave.oot
# else
#  define gCustomSave gSharedCustomSave.mm
# endif
#endif

#define SAVE_OFFSET_MM_1            0x08000
#define SAVE_OFFSET_MM_1_BACKUP     0x0c000
#define SAVE_OFFSET_MM_2            0x10000
#define SAVE_OFFSET_MM_2_BACKUP     0x14000
#define SAVE_OFFSET_MM_3            0x18000
#define SAVE_OFFSET_MM_3_BACKUP     0x1c000

#if defined(__ASSEMBLER__)
# if defined(GAME_OOT)
#  define gOotSave gSaveContext
# else
#  define gMmSave gSaveContext
# endif
# define SAVE_EXTRA_RECORD(type, index) (gOotSave + 0xd4 + 0x1c * (index) + 0x10)
#else
# define SAVE_EXTRA_RECORD(type, index) (*((type*)(gOotSave.info.perm[index].raw + 0x10)))
#endif

#if !defined(__ASSEMBLER__)
ASSERT_SIZE(OotExtraTrade,  sizeof(u32));
ASSERT_SIZE(OotExtraItems,  sizeof(u32));
ASSERT_SIZE(OotExtraFlags,  sizeof(u32));
ASSERT_SIZE(MmExtraBoss,    sizeof(u32));
ASSERT_SIZE(MmExtraItems,   sizeof(u32));
ASSERT_SIZE(MmExtraTrade,   sizeof(u32));
ASSERT_SIZE(MmExtraFlags,   sizeof(u32));
ASSERT_SIZE(MmExtraFlags2,  sizeof(u32));
ASSERT_SIZE(OotExtraTrade,  sizeof(u32));
ASSERT_SIZE(MmExtraFlags3,  sizeof(u32));
ASSERT_SIZE(OotExtraAmmo,   sizeof(u32));
ASSERT_SIZE(MmExtraAmmo,    sizeof(u32));
#endif

/* Deprecated, use gSharedCustomSave instead */
#define gOotExtraTrade              SAVE_EXTRA_RECORD(OotExtraTrade,     0)
#define gOotExtraItems              SAVE_EXTRA_RECORD(OotExtraItems,     1)
#define gOotExtraFlags              SAVE_EXTRA_RECORD(OotExtraFlags,     2)
#define gMmExtraBoss                SAVE_EXTRA_RECORD(MmExtraBoss,       3)
#define gMmExtraItems               SAVE_EXTRA_RECORD(MmExtraItems,      4)
#define gMmExtraTrade               SAVE_EXTRA_RECORD(MmExtraTrade,      5)
#define gMmExtraFlags               SAVE_EXTRA_RECORD(MmExtraFlags,      6)
#define gMmExtraFlags2              SAVE_EXTRA_RECORD(MmExtraFlags2,     7)
#define gOotExtraTradeSave          SAVE_EXTRA_RECORD(OotExtraTrade,     8)
#define gMmOwlFlags                 SAVE_EXTRA_RECORD(u32,               9)
#define gMmExtraFlags3              SAVE_EXTRA_RECORD(MmExtraFlags3,    10)
#define gOotExtraAmmo               SAVE_EXTRA_RECORD(OotExtraAmmo,     11)
#define gMmExtraAmmo                SAVE_EXTRA_RECORD(MmExtraAmmo,      12)

#endif
