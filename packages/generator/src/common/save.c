#include <combo.h>
#include <combo/audio.h>
#include <combo/item.h>
#include <combo/time.h>
#include <combo/magic.h>
#include <combo/multi.h>
#include <combo/config.h>
#include <combo/context.h>
#include <combo/global.h>
#include <combo/save_flags.h>

#if !defined(GAME_OOT)
ALIGNED(16) OotSave gOotSave;
#endif

#if !defined(GAME_MM)
ALIGNED(16) MmSave gMmSave;
#endif

ALIGNED(16) SharedCustomSave gSharedCustomSave;

#if defined(GAME_MM)
# define GRACE 0x1e0

void gracePeriod(void)
{
    u32 linear;
    u32 moonCrash;
    u32 linearGrace;
    u8 d;
    u16 t;

    linear = Time_Game2Linear(gMmSave.day, gMmSave.time);
    moonCrash = Time_LinearMoonCrash();
    if (Time_IsMoonCrashLinear(linear) || (linear < moonCrash && linear + GRACE >= moonCrash))
    {
        linearGrace = moonCrash - GRACE;
        Time_Linear2Game(&d, &t, linearGrace);
        gMmSave.day = d;
        gMmSave.time = t;
    }
}
#endif

void Save_LoadOptions(void)
{
    u8 ootHeader[0x20];

    Flash_ReadWrite(0x00000, ootHeader, sizeof(ootHeader), OS_READ);

    if (ootHeader[0] > 3)
        ootHeader[0] = 0;

#if defined(GAME_OOT)
    gSaveContext.audioSetting = ootHeader[0];
    gSaveContext.zTargetSetting = ootHeader[1];
#endif

#if defined(GAME_MM)
    gSaveContext.options.optionId = 0xa51d;
    gSaveContext.options.language = 1;
    gSaveContext.options.audio = ootHeader[0];
    gSaveContext.options.unk_04 = 0;
    gSaveContext.options.zTarget = ootHeader[1];
#endif
    Audio_SetFileSelectSettings(ootHeader[0]);
}

void Save_OnLoad(void)
{
    Player_ClampHealth();

    if (!gComboCtx.valid)
    {
        Multi_ResetDamage();
        gSharedCustomSave.interiorEntrance.playerParams = 0;
    }

    /* Reset triggers */
    Triggers_Reset();

    /* Clear "next item" */
    g.itemQuery = NULL;
    g.itemQueryBox = NULL;

    comboWalletRefresh();
    Inventory_UpdateMaxBombchu();

#if defined(GAME_MM)
    gracePeriod();
    if (Config_Flag(CFG_ER_DOORS))
        memcpy(gSaveContext.masksGivenOnMoon, gSharedCustomSave.masksGivenOnMoon, sizeof(gSaveContext.masksGivenOnMoon));
#endif
}

static u16 computeChecksumOot(void* data, int len)
{
    u16 checksum;
    u16* p;

    checksum = 0;
    len = len / 2;
    p = (u16*)data;
    while (len > 0)
    {
        checksum += *p;
        ++p;
        len--;
    }
    return checksum;
}

static u16 computeChecksumMm(void* data, int len)
{
    u16 checksum;
    u8* p;

    checksum = 0;
    p = (u8*)data;
    while (len > 0)
    {
        checksum += *p;
        ++p;
        len--;
    }
    return checksum;
}

static void saveOot(void)
{
    u32 base;

    /* Set the checksum */
    gOotSave.info.checksum = 0;
    gOotSave.info.checksum = computeChecksumOot(&gOotSave, sizeof(gOotSave));

    /* Write the save data to flash */
    base = 0x20 + 0x1450 * gSaveContext.fileNum;
    Flash_ReadWrite(base, &gOotSave, sizeof(gOotSave), OS_WRITE);
    Flash_ReadWrite(base + 0x3cf0, &gOotSave, sizeof(gOotSave), OS_WRITE);
}

static void saveMm(void)
{
    u32 base;

    /* Compute save args */
    base = 0x8000 + 0x8000 * gSaveContext.fileNum;

    /* Set the checksum */
    gMmSave.info.checksum = 0;
    gMmSave.info.checksum = computeChecksumMm(&gMmSave, sizeof(gMmSave));

    /* Write the save data to flash */
    Flash_ReadWrite(base, &gMmSave, sizeof(gMmSave), OS_WRITE);
    Flash_ReadWrite(base + 0x4000, &gMmSave, sizeof(gMmSave), OS_WRITE);
}

void Save_ReadOwn(void)
{
    u32 fileIndex = gSaveContext.fileNum;

#if defined(GAME_OOT)
    Flash_ReadWrite(0x20 + 0x1450 * fileIndex, &gOotSave, sizeof(gOotSave), OS_READ);
#endif

#if defined(GAME_MM)
    Flash_ReadWrite(0x8000 + 0x8000 * fileIndex, &gMmSave, sizeof(gMmSave), OS_READ);
#endif
}

static void restoreFierceDeitySpellSlot(void)
{
    const u16 oldBit = 1u << 15;
    u8* items = gOotSave.info.inventory.items;
    u8* love = &items[ITS_OOT_SPELL_LOVE];
    u8* child = &items[ITS_OOT_TRADE_CHILD];
    if (!(gOotExtraTradeSave.child & oldBit) && *child != ITEM_OOT_FORM_FIERCE_DEITY)
        return;

    gOotExtraTradeSave.child &= ~oldBit;
    gOotExtraTrade.child &= ~oldBit;
    u8* flags = &gOotExtraAmmo.spellMaskSlots[XITEM_OOT_NAYRU_FIERCE >> 2];
    if (*love == ITEM_OOT_SPELL_LOVE)
        *flags |= 1;
    *flags |= 1 << (XITEM_OOT_NAYRU_FIERCE & 3);
    if (*love == ITEM_NONE || (*child == ITEM_OOT_FORM_FIERCE_DEITY && !isSlotEquippedAnyOot(ITS_OOT_SPELL_LOVE)))
        *love = ITEM_OOT_FORM_FIERCE_DEITY;

    if (*child == ITEM_OOT_FORM_FIERCE_DEITY)
    {
        *child = ITEM_NONE;
        for (int i = 0; i <= XITEM_OOT_CHILD_BOTTLE; ++i)
        {
            if (gOotExtraTrade.child & (1 << i))
            {
                *child = i == XITEM_OOT_CHILD_BOTTLE ? gOotExtraItems.bottleChildSlot : kOotTradeChild[i];
                break;
            }
        }
    }

    OotItemEquips* loadouts[] = { &gOotSave.info.equips, &gOotSave.info.childEquips, &gOotSave.info.adultEquips };
    for (int i = 0; i < ARRAY_COUNT(loadouts); ++i)
    {
        OotItemEquips* equips = loadouts[i];
        for (int j = 0; j < ARRAY_COUNT(equips->cButtonSlots); ++j)
        {
            if (equips->cButtonSlots[j] != ITS_OOT_TRADE_CHILD || equips->buttonItems[j + 1] != ITEM_OOT_FORM_FIERCE_DEITY)
                continue;
            if (*love == ITEM_OOT_FORM_FIERCE_DEITY && !isSlotEquippedOot(equips, ITS_OOT_SPELL_LOVE))
                equips->cButtonSlots[j] = ITS_OOT_SPELL_LOVE;
            else
            {
                equips->cButtonSlots[j] = ITEM_NONE;
                equips->buttonItems[j + 1] = ITEM_NONE;
            }
        }
    }
}

static void transferSharedSave(u32 fileIndex, s32 direction)
{
    enum { legacyDamageSize = 0xc1c };
    _Static_assert(sizeof(SharedCustomSave) + legacyDamageSize <= 0x4000, "Shared save exceeds file slot");
    u32 addr = 0x18000 + 0x4000 * fileIndex;
    u32 split = offsetof(SharedCustomSave, interiorEntrance);
    Flash_ReadWrite(addr, &gSharedCustomSave, split, direction);
    Flash_ReadWrite(addr + split + legacyDamageSize, (u8*)&gSharedCustomSave + split,
                    sizeof(gSharedCustomSave) - split, direction);
}

void Save_ReadForeign(void)
{
    u32 fileIndex = gSaveContext.fileNum;

#if !defined(GAME_OOT)
    Flash_ReadWrite(0x20 + 0x1450 * fileIndex, &gOotSave, sizeof(gOotSave), OS_READ);
#endif

#if !defined(GAME_MM)
    Flash_ReadWrite(0x8000 + 0x8000 * fileIndex, &gMmSave, sizeof(gMmSave), OS_READ);
#endif

    transferSharedSave(fileIndex, OS_READ);
    restoreFierceDeitySpellSlot();
}

static void saveFixup(void)
{
    /* Instantly fill the magic bar */
    if (gSaveContext.magicState == MAGIC_STATE_FILL)
        gSave.info.playerData.magic = gSaveContext.magicFillTarget;
#if defined(GAME_MM)
    if (Config_Flag(CFG_ER_DOORS))
        memcpy(gSharedCustomSave.masksGivenOnMoon, gSaveContext.masksGivenOnMoon, sizeof(gSaveContext.masksGivenOnMoon));
#endif
}

void Save_Write(void)
{
    if (gSaveContext.fileNum == 0xff)
        return;

    saveFixup();
    comboSyncItems();
    saveOot();
    saveMm();

    /* Write the custom save */
    transferSharedSave(gSaveContext.fileNum, OS_WRITE);
}

static void clearSaveRange(u32 addr, u32 size)
{
    ALIGNED(16) u8 zeros[0x100];

    bzero(zeros, sizeof(zeros));
    while (size)
    {
        u32 count = MIN(size, sizeof(zeros) - (addr & (sizeof(zeros) - 1)));
        Flash_ReadWrite(addr, zeros, count, OS_WRITE);
        addr += count;
        size -= count;
    }
}

static void saveDeathHealth(int mm, int capacity)
{
    u32 slot = gSaveContext.fileNum;
    u32 base = mm ? 0x8000 + 0x8000 * slot : 0x20 + 0x1450 * slot;
    u32 healthOffset = mm ? offsetof(MmSave, info.playerData.healthCapacity) : offsetof(OotSave, info.playerData.healthCapacity);
    u32 checksumOffset = mm ? offsetof(MmSave, info.checksum) : offsetof(OotSave, info.checksum);
    u16 (*sum)(void*, int) = mm ? computeChecksumMm : computeChecksumOot;

    for (int backup = 1; backup >= 0; --backup)
    {
        u32 addr = base + backup * (mm ? 0x4000 : 0x3cf0);
        struct { s16 capacity; s16 health; } saved;
        u16 checksum;

        Flash_ReadWrite(addr + healthOffset, &saved, sizeof(saved), OS_READ);
        if (saved.capacity <= capacity)
            continue;
        Flash_ReadWrite(addr + checksumOffset, &checksum, sizeof(checksum), OS_READ);
        checksum -= sum(&saved, sizeof(saved));
        saved.capacity = capacity;
        saved.health = MIN(saved.health, capacity);
        checksum += sum(&saved, sizeof(saved));
        Flash_ReadWrite(addr + healthOffset, &saved, sizeof(saved), OS_WRITE);
        Flash_ReadWrite(addr + checksumOffset, &checksum, sizeof(checksum), OS_WRITE);
    }
}

static void loseDeathHeart(void)
{
#if defined(GAME_MM)
    const int mm = 1;
#else
    const int mm = 0;
#endif
    int capacity = gSave.info.playerData.healthCapacity - 0x10;
    gSave.info.playerData.healthCapacity = capacity;
    saveDeathHealth(mm, capacity);
    if (Config_Flag(CFG_SHARED_HEALTH))
    {
        gForeignSave.info.playerData.healthCapacity = capacity;
        gForeignSave.info.playerData.health = MIN(gForeignSave.info.playerData.health, capacity);
        saveDeathHealth(!mm, capacity);
    }
}

int Save_TryPermadeath(PlayState* play)
{
    static int deathHandled;
    u32 slot = gSaveContext.fileNum;
    int state = play->gameOverCtx.state;

    Multi_CheckDeath(play);
    if (state == GAMEOVER_INACTIVE)
    {
        deathHandled = 0;
        return 0;
    }
    if (deathHandled || slot >= 2 || gSaveContext.gameMode != GAMEMODE_NORMAL || g.isCredits ||
        !play->state.running || gSave.info.playerData.health != 0)
        return 0;

    int death = state == GAMEOVER_DEATH_START || state == GAMEOVER_DEATH_WAIT_GROUND;
    int revive = state >= GAMEOVER_REVIVE_START && state <= GAMEOVER_REVIVE_WAIT_GROUND;
    int permadeath = Config_Flag(CFG_PERMADEATH) && (death || (revive && Config_Flag(CFG_PERMADEATH_IGNORE_FAIRIES)));
    if (!permadeath)
    {
        if (!Config_Flag(CFG_GLOOM_HEARTS_ON_DEATH) || gSave.info.playerData.healthCapacity <= 0)
            return 0;
        if (!death && !(revive && Config_Flag(CFG_GLOOM_HEARTS_ON_DEATH_IGNORE_FAIRIES)))
            return 0;
        if (gSave.info.playerData.healthCapacity > 0x10)
        {
            deathHandled = 1;
            loseDeathHeart();
            return 0;
        }
    }

    Multi_Disconnect();
    clearSaveRange(0x20 + 0x1450 * slot, 0x1450);
    clearSaveRange(0x20 + 0x1450 * slot + 0x3cf0, 0x1450);
    clearSaveRange(0x8000 + 0x8000 * slot, 0x8000);
    clearSaveRange(0x18000 + 0x4000 * slot, 0x4000);
    bzero(&gSharedCustomSave, sizeof(gSharedCustomSave));
    gSaveContext.fileNum = 0xff;
    return 1;
}

static void copyRawSave(u32 dst, u32 src, int size)
{
    ALIGNED(16) char buf[0x100];

    for (int i = 0; i < size / sizeof(buf); ++i)
    {
        Flash_ReadWrite(src, buf, sizeof(buf), OS_READ);
        Flash_ReadWrite(dst, buf, sizeof(buf), OS_WRITE);
        src += sizeof(buf);
        dst += sizeof(buf);
    }
}

void Save_CopyMM(int fileIndexDst, int fileIndexSrc)
{
    /* Copy the actual MM save */
    copyRawSave(0x8000 + 0x8000 * fileIndexDst, 0x8000 + 0x8000 * fileIndexSrc, 0x8000);

    /* Copy the custom save */
    copyRawSave(0x18000 + 0x4000 * fileIndexDst, 0x18000 + 0x4000 * fileIndexSrc, 0x4000);
}

int Time_InvertedSpeed(void)
{
    s32 invertSpeed;

    invertSpeed = -2;
    if(Config_Flag(CFG_MM_CLOCK_SPEED_VERYSLOW))
        invertSpeed = 0;
    if(Config_Flag(CFG_MM_CLOCK_SPEED_SLOW))
        invertSpeed = -1;
    if(Config_Flag(CFG_MM_CLOCK_SPEED_FAST))
        invertSpeed = -4;
    if(Config_Flag(CFG_MM_CLOCK_SPEED_VERYFAST))
        invertSpeed = -6;
    if(Config_Flag(CFG_MM_CLOCK_SPEED_SUPERFAST))
        invertSpeed = -12;

    return invertSpeed;
}

void comboHandleAutoInvertClockSpeed(void)
{
    if (Config_Flag(CFG_MM_AUTO_INVERT_ALWAYS) || (Config_Flag(CFG_MM_AUTO_INVERT_FIRST_CYCLE) && gMmSave.info.playerData.songOfTimeCount == 0))
        gMmSave.daySpeed = Time_InvertedSpeed();
}

void comboClearCustomRespawn(CustomRespawnMode customRespawnMode)
{
    bzero(&gSharedCustomSave.respawn[customRespawnMode], sizeof(RespawnData));
    if (customRespawnMode == CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE)
        gSharedCustomSave.interiorEntrance.playerParams = 0;
}
