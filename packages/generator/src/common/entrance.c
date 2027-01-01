#include <combo.h>
#include <combo/entrance.h>
#include <combo/audio.h>
#include <combo/dma.h>
#include <combo/mask.h>
#include <combo/config.h>
#include <combo/context.h>
#include <combo/global.h>
#include <combo/draw.h>
#include <combo/play.h>

#if defined(GAME_OOT)
# define ENTRANCES_ADDR 0x03ff4000
#else
# define ENTRANCES_ADDR 0x03ff5000
#endif

const u16 kEntrancesSongs[] = {
    ENTR_OOT_WARP_SONG_MEADOW,
    ENTR_OOT_WARP_SONG_CRATER,
    ENTR_OOT_WARP_SONG_LAKE,
    ENTR_OOT_WARP_SONG_DESERT,
    ENTR_OOT_WARP_SONG_GRAVE,
    ENTR_OOT_WARP_SONG_TEMPLE,
};

const u16 kEntrancesOwls[] = {
    ENTR_MM_WARP_OWL_GREAT_BAY,
    ENTR_MM_WARP_OWL_ZORA_CAPE,
    ENTR_MM_WARP_OWL_SNOWHEAD,
    ENTR_MM_WARP_OWL_MOUNTAIN_VILLAGE,
    ENTR_MM_WARP_OWL_CLOCK_TOWN,
    ENTR_MM_WARP_OWL_MILK_ROAD,
    ENTR_MM_WARP_OWL_WOODFALL,
    ENTR_MM_WARP_OWL_SOUTHERN_SWAMP,
    ENTR_MM_WARP_OWL_IKANA_CANYON,
    ENTR_MM_WARP_OWL_STONE_TOWER,
};

s8  gIsEntranceOverride;
s32 gLastEntrance;
s32 gLastScene;

static void captureEntrance(RespawnData* dest)
{
#if defined(GAME_OOT)
    memcpy(dest, &gSaveContext.respawn[RESPAWN_MODE_DOWN], sizeof(OotRespawnData));
    dest->data &= 0x7f;
#else
    *dest = gSaveContext.respawn[RESPAWN_MODE_DOWN];
    dest->data |= 0x80;
#endif
}

void Entrance_TrackInterior(void)
{
    if (Door_RoomHome(gPlay) >= 0)
    {
        Entrance_TrackDungeon();
        return;
    }
    if (!Config_Flag(CFG_ER_DOORS))
    {
        comboClearCustomRespawn(CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE);
        return;
    }

    if (!gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE].playerParams &&
        !gSharedCustomSave.interiorEntrance.playerParams)
        captureEntrance(&gSharedCustomSave.interiorEntrance);
}

void Entrance_TrackDungeon(void)
{
    RespawnData* dungeon = &gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE];
    if (dungeon->playerParams)
        return;

    if (gSharedCustomSave.interiorEntrance.playerParams)
    {
        *dungeon = gSharedCustomSave.interiorEntrance;
        gSharedCustomSave.interiorEntrance.playerParams = 0;
        return;
    }

    captureEntrance(dungeon);
#if defined(GAME_OOT)
    if (gSave.entrance == 0x3f0 || gSave.entrance == 0x3f4)
    {
        static const OotRespawnData kSpiritTempleMainEntrance = {
            { -5.0f, -150.f, 754.0f }, DEG_TO_BINANG(180), 0xdff, ENTR_OOT_TEMPLE_SPIRIT,
        };
        memcpy(dungeon, &kSpiritTempleMainEntrance, sizeof(kSpiritTempleMainEntrance));
    }
#endif
}

void Entrance_RestoreDungeonRespawn(void)
{
    const RespawnData* dungeon = &gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE];
    if (!dungeon->playerParams)
        return;

#if defined(GAME_OOT)
    memcpy(&gSaveContext.respawn[RESPAWN_MODE_RETURN], dungeon, sizeof(OotRespawnData));
    memcpy(&gSaveContext.respawn[RESPAWN_MODE_DOWN], dungeon, sizeof(OotRespawnData));
    gSaveContext.respawnFlag = RESPAWN_MODE_RETURN + 1;
#else
    gSaveContext.respawn[RESPAWN_MODE_TOP] = *dungeon;
    gSaveContext.respawn[RESPAWN_MODE_TOP].data &= 0x7f;
    gSaveContext.respawnFlag = -6;
#endif
}

int Entrance_TryReturnToDungeon(PlayState* play)
{
    const RespawnData* dungeon = &gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE];
    if (!dungeon->playerParams || (u16)dungeon->entrance == 0xffff)
        return 0;
    gIsEntranceOverride = 0;
    play->transitionTrigger = TRANS_TRIGGER_START;
    play->transitionType = TRANS_TYPE_FADE_BLACK;
#if defined(GAME_MM)
    if (!Config_Flag(CFG_MM_FD_ANYWHERE) && gSave.playerForm == MM_PLAYER_FORM_FIERCE_DEITY)
    {
        gSave.playerForm = MM_PLAYER_FORM_HUMAN;
        gSave.equippedMask = MASK_NONE;
    }
    int foreign = !(dungeon->data & 0x80);
#else
    int foreign = dungeon->data & 0x80;
#endif
    if (foreign)
        play->nextEntrance = ENTR_CROSS_RESPAWN;
    else
    {
        Entrance_RestoreDungeonRespawn();
        play->nextEntrance = dungeon->entrance;
    }
    return 1;
}

static u32 sWaterReturn = ENTR_INVALID;
static s8 sArrivalRoom;
static u8 sReturnFrames;
static u8 sReturnReason;

void Entrance_DrawReturnReason(PlayState* play)
{
    if (!sReturnFrames || !play->state.running || play->pauseCtx.state || play->msgCtx.msgMode ||
        play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != TRANS_MODE_OFF)
        return;

    --sReturnFrames;
    const int water = sReturnReason == ENTR_RETURN_SWIM_OOT || sReturnReason == ENTR_RETURN_SWIM_MM;
    const char* badge = sReturnReason == ENTR_RETURN_SWIM_OOT ? "OoT" : "MM";
    const char* text = water ? "The water is too deep" : "The passage is too narrow for you...";
    int badgeWidth = water ? 7 * ((int)strlen(badge) + 2) + 8 : 0;
    int x = (320 - badgeWidth - 7 * (int)strlen(text)) / 2;
    int y = water ? 160 : 167;
    int bottom = y + (water ? 29 : 15);
    OPEN_DISPS(play->state.gfxCtx);
    Gfx* start = POLY_OPA_DISP;
    Gfx* dl = Gfx_Open(start);
    gSPDisplayList(OVERLAY_DISP++, dl);
    gDPPipeSync(dl++);
    Draw_Init2D(&dl);
    gDPSetCombineMode(dl++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(dl++, 0, 0, 0, 0, 0, 192);
    gSPTextureRectangle(dl++, (x - 5) * 4, (y - 3) * 4, (325 - x) * 4, bottom * 4, 0, 0, 0, 0, 0);
    gDPPipeSync(dl++);
    gDPSetCombineMode(dl++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(dl++, 0, 0, 255, 255, 255, 255);
    if (water)
    {
        FontCustom_DrawChar(&dl, x, 167, '(');
        gDPPipeSync(dl++);
        if (sReturnReason == ENTR_RETURN_SWIM_OOT)
        {
            gDPSetPrimColor(dl++, 0, 0, 96, 255, 240, 255);
        }
        else
        {
            gDPSetPrimColor(dl++, 0, 0, 255, 144, 208, 255);
        }
        FontCustom_DrawStr(&dl, x + 7, 167, badge);
        gDPPipeSync(dl++);
        gDPSetPrimColor(dl++, 0, 0, 255, 255, 255, 255);
        FontCustom_DrawChar(&dl, x + badgeWidth - 15, 167, ')');
        x += badgeWidth;
    }
    FontCustom_DrawStr(&dl, x, y, text);
    if (water)
        FontCustom_DrawStr(&dl, x, y + 14, "for you to swim...");
    gSPEndDisplayList(dl++);
    Gfx_Close(start, dl);
    POLY_OPA_DISP = dl;
    CLOSE_DISPS();
}

void Entrance_InitWaterReturn(PlayState* play)
{
    sReturnReason = gComboCtx.entranceReturnReason;
    gComboCtx.entranceReturnReason = ENTR_RETURN_NONE;
    sReturnFrames = sReturnReason ? 80 : 0;
    sWaterReturn = gComboCtx.waterReturn;
    gComboCtx.waterReturn = ENTR_INVALID;
    sArrivalRoom = play->roomCtx.curRoom.num;
}

int Entrance_TryWaterReturn(PlayState* play)
{
    if (sWaterReturn == ENTR_INVALID || sArrivalRoom < 0 || play->roomCtx.curRoom.num != sArrivalRoom)
        return 0;
    gIsEntranceOverride = 0;
    gSaveContext.respawnFlag = 0;
    comboTransition(play, Entrance_ToRelative(sWaterReturn));
    sWaterReturn = ENTR_INVALID;
    return 1;
}

typedef struct PACKED ALIGNED(4)
{
    u32 key;
    u32 value;
}
Entrance;

static Entrance sEntranceCache[16];
static u16 sEntranceCount;
static u8 sEntranceCacheCursor;

static u32 comboEntranceOverrideRaw(u32 entranceId);

void comboInitEntrances(void)
{
    memset(sEntranceCache, 0xff, sizeof(sEntranceCache));
    sEntranceCacheCursor = 0;
    sEntranceCount = (u16)(comboDmaLoadFile(NULL, COMBO_VROM_ENTRANCES) / sizeof(Entrance));
    if (Config_Flag(CFG_ER_DOORS_MIX_ROOMS))
    {
        Audio_InitRoomMusic();
        for (int i = 0; i <= SCE_OOT_INSIDE_GANON_CASTLE; ++i)
        {
            if (i == SCE_OOT_THIEVES_HIDEOUT)
                continue;
            u32 count = comboEntranceOverrideRaw(0x30000000 | i);
            g.maxKeysOot[i] = count == ENTR_INVALID ? 0 : count;
        }
        for (int i = 0; i < ARRAY_COUNT(g.maxKeysMm); ++i)
        {
            u32 count = comboEntranceOverrideRaw(0x30000080 | i);
            g.maxKeysMm[i] = count == ENTR_INVALID ? 0 : count;
        }
    }
}

static u32 comboEntranceOverrideRaw(u32 entranceId)
{
    ALIGNED(8) Entrance tmp;
    u32 value = ENTR_INVALID;
    u32 min;
    u32 max;
    u32 target;

    /* Check the cache */
    for (const Entrance* e = sEntranceCache; e != sEntranceCache + ARRAY_COUNT(sEntranceCache); ++e)
    {
        if (e->key == entranceId)
            return e->value;
    }

    /* Check the main entrance table */
    min = 0;
    max = sEntranceCount;

    while (min < max)
    {
        target = (min + max) / 2;
        comboDmaLoadFilePartial(&tmp, COMBO_VROM_ENTRANCES, target * sizeof(Entrance), sizeof(Entrance));

        if (tmp.key == entranceId)
        {
            value = tmp.value;
            break;
        }
        if (tmp.key < entranceId)
            min = target + 1;
        else
            max = target;
    }

    /* Cache both overrides and misses. */
    sEntranceCache[sEntranceCacheCursor].key = entranceId;
    sEntranceCache[sEntranceCacheCursor].value = value;
    sEntranceCacheCursor = (sEntranceCacheCursor + 1) % ARRAY_COUNT(sEntranceCache);

    return value;
}

u32 comboEntranceOverride(u32 entranceId)
{
    u32 override;

    entranceId = Entrance_ToAbsolute(entranceId);
    override = comboEntranceOverrideRaw(entranceId);
    if (override == ENTR_INVALID)
        return ENTR_INVALID;
    return Entrance_ToRelative(override);
}


static int isFierceDeityArena(s16 sceneId)
{
#if defined(GAME_OOT)
    return (sceneId >= SCE_OOT_LAIR_GOHMA && sceneId <= SCE_OOT_LAIR_GANONDORF) ||
        sceneId == SCE_OOT_GANON_BATTLE_ARENA;
#else
    switch (sceneId)
    {
    case SCE_MM_LAIR_ODOLWA:
    case SCE_MM_LAIR_GOHT:
    case SCE_MM_LAIR_GYORG:
    case SCE_MM_LAIR_TWINMOLD:
    case SCE_MM_LAIR_MAJORA:
        return 1;
    default:
        return 0;
    }
#endif
}

int comboFierceDeitySceneAllowed(s16 sceneId)
{
    return Config_Flag(CFG_MM_FD_ANYWHERE) || isFierceDeityArena(sceneId);
}

EntranceTableEntry* Entrance_GetTableEntryCustom(u16 entrance);

s32 Entrance_GetTransitionFlags(u16 entrance)
{
    int flags = Entrance_GetTableEntryCustom(entrance)->flags;
    Audio_SetRoomMusicDestination(ENTR_INVALID);
#if defined(GAME_OOT)
    int door = g.nextEntrance >= ENTR_OOT_DOOR_BASE && g.nextEntrance < 0x300000;
#else
    int door = g.nextEntrance >= 0x20000 && g.nextEntrance < 0x30000;
#endif
    if (door && gIsEntranceOverride && gPlay->nextEntrance == ENTR_EXTENDED && Audio_RoomMusicPlaying())
    {
        u32 dest = comboEntranceOverrideRaw(Entrance_ToAbsolute(g.nextEntrance));
        if (dest != ENTR_INVALID)
        {
            u32 home = comboEntranceOverrideRaw(0x20000000 | (dest ^ 1));
            if (home != ENTR_INVALID && home == Door_RoomHome(gPlay))
            {
                flags |= 0x8000;
                Audio_SetRoomMusicDestination(Entrance_ToRelative(dest));
            }
        }
    }
    if (!(flags & 0x8000))
        Audio_SaveRoomMusic();
    return flags;
}

#if defined(GAME_MM)
PATCH_CALL(0x80166bd8, Entrance_GetTransitionFlags);
#endif

void comboTransitionOverride(PlayState* play, u32 entrance)
{
#if defined(GAME_OOT)
    g.nextEntrance = entrance;
    play->nextEntrance = ENTR_EXTENDED;
#endif

#if defined(GAME_MM)
    if (gSave.playerForm == MM_PLAYER_FORM_FIERCE_DEITY && !Config_Flag(CFG_MM_FD_ANYWHERE) &&
        isFierceDeityArena(play->sceneId))
    {
        gSave.playerForm = MM_PLAYER_FORM_HUMAN;
        gSave.equippedMask = MASK_NONE;
    }

    g.nextEntrance = entrance;
    g.isNextEntranceInitialSong = (entrance == ENTR_MM_CLOCK_TOWN_FROM_CLOCK_TOWER) && (entrance != gSave.entrance);
    play->nextEntrance = ENTR_EXTENDED;
#endif
}


void comboTransition(PlayState* play, u32 entrance)
{
    play->transitionTrigger = TRANS_TRIGGER_START;

#if defined(GAME_OOT)
    play->transitionType = TRANS_GFX_BLACK;
#endif

#if defined(GAME_MM)
    play->transitionType = TRANS_TYPE_FADE_BLACK;
#endif

    comboTransitionOverride(play, entrance);
}
