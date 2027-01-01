#include <combo.h>
#include <combo/clear_tag.h>
#include <combo/enemy.h>
#include <combo/enemy_room_models.h>
#include <combo/audio.h>
#include <combo/checks.h>
#include <combo/config.h>
#include <combo/context.h>
#include <combo/custom.h>
#include <combo/debug.h>
#include <combo/draw.h>
#include <combo/entrance.h>
#include <combo/global.h>
#include <combo/inventory.h>
#include <combo/item.h>
#include <combo/mark.h>
#include <combo/mask.h>
#include <combo/menu.h>
#include <combo/dungeon_controls.h>
#include <combo/dungeon.h>
#include <combo/interface.h>
#include <combo/message.h>
#include <combo/mm/ocarina.h>
#include <combo/multi.h>
#include <combo/player.h>
#include <combo/time.h>
#include <actors/Obj_Grass/Obj_Grass.h>

#include "combo/age.h"

static u8 sNeedsScreenClear;
static u8 sFreezeDungeonClock;

PlayState* gPlay;

void Picto_PrepareDraw(void);

u32 Play_EntranceForOverride(u32 entrance)
{
    u32 entranceKey;

    entranceKey = (entrance >> 9);
    switch (entranceKey)
    {
    case 0x06: entranceKey = 0x42; break;
    case 0x57: entranceKey = 0x4d; break;
    case 0x45: entranceKey = 0x4a; break;
    case 0x5b: entranceKey = 0x5a; break;
    }
    entrance = (entranceKey << 9) | (entrance & 0x1ff);

    switch (entrance)
    {
    case ENTR_MM_PIRATE_FORTRESS_MINE_CURRENT:
        if (gPlay->sceneId == SCE_MM_PIRATE_FORTRESS_INTERIOR &&
            GET_PLAYER(gPlay)->actor.world.pos.x > 1385.f)
            return ENTR_MM_PIRATE_FORTRESS_GATE_CURRENT;
        return entrance;
    case ENTR_MM_GROTTO_TYPE_GENERIC:
        switch (gGrottoData & 0x1f)
        {
        case 0x13: return ENTR_MM_GROTTO_GENERIC_PATH_SNOWHEAD;
        case 0x14: return ENTR_MM_GROTTO_GENERIC_VALLEY;
        case 0x15: return ENTR_MM_GROTTO_GENERIC_ZORA_CAPE;
        case 0x16: return ENTR_MM_GROTTO_GENERIC_PATH_IKANA;
        case 0x17: return ENTR_MM_GROTTO_GENERIC_GREAT_BAY_COAST;
        case 0x18: return ENTR_MM_GROTTO_GENERIC_GRAVEYARD;
        case 0x19: return ENTR_MM_GROTTO_GENERIC_TWIN_ISLANDS;
        case 0x1a: return ENTR_MM_GROTTO_GENERIC_FIELD_PILLAR;
        case 0x1b: return ENTR_MM_GROTTO_GENERIC_MOUNTAIN_VILLAGE;
        case 0x1c: return ENTR_MM_GROTTO_GENERIC_WOODS;
        case 0x1d: return ENTR_MM_GROTTO_GENERIC_SWAMP;
        case 0x1e: return ENTR_MM_GROTTO_GENERIC_PATH_SWAMP;
        case 0x1f: return ENTR_MM_GROTTO_GENERIC_GRASS;
        }
        UNREACHABLE();
    case ENTR_MM_GROTTO_TYPE_COW:
        switch (gLastScene)
        {
        case SCE_MM_TERMINA_FIELD: return ENTR_MM_GROTTO_COW_FIELD;
        case SCE_MM_GREAT_BAY_COAST: return ENTR_MM_GROTTO_COW_COAST;
        }
        UNREACHABLE();
    default:
        return entrance;
    }
}

static void sendSelfMajorasMask(void)
{
    int npc;
    s16 gi;

    gi = GI_MM_MASK_MAJORA;
    npc = NPC_MM_MAJORA;

    if (BITMAP8_GET(gSharedCustomSave.mm.npc, npc))
        return;

    Multi_SendSelfItem(gi, 0, Checks_MakeNpcOverrideKey(npc));
    Multi_InfoItem(gPlay, 0, gi, 0x01);

    /* Mark the NPC as obtained */
    BITMAP8_SET(gSharedCustomSave.mm.npc, npc);
}

void fixupOriginalSceneSetup(void)
{
    u32 entranceKey;
    u32 entrance;

    entrance = gSave.entrance;
    entranceKey = (entrance >> 9);

    /* Swamp State */
    if (MM_GET_EVENT_WEEK(EV_MM_WEEK_DUNGEON_WF))
    {
        switch (entranceKey)
        {
        case 0x42: /* Swamp */
            entranceKey = 0x06;
            break;
        case 0x43: /* Woodfall */
            gSaveContext.nextCutscene = 0xfff0;
            break;
        }
    }

    /* Snowhead State */
    if (MM_GET_EVENT_WEEK(EV_MM_WEEK_DUNGEON_SH))
    {
        switch (entranceKey)
        {
        case 0x4d: /* Mountain Village */
            entranceKey = 0x57;
            break;
        case 0x5a: /* Twin Island */
            entranceKey = 0x5b;
            break;
        case 0x4a: /* Goron Village */
            entranceKey = 0x45;
            break;
        case 0x59: /* Snowhead */
            gSaveContext.nextCutscene = 0xfff0;
            break;
        case 0x19: /* Path to Mountain Village */
            gSaveContext.nextCutscene = 0xfff0;
            break;
        case 0x58: /* Path to Snowhead */
            gSaveContext.nextCutscene = 0xfff0;
            break;
        }
    }

    /* Great Bay */
    if (MM_GET_EVENT_WEEK(EV_MM_WEEK_DUNGEON_GB))
    {
        switch (entranceKey)
        {
        case 0x34: /* Great Bay */
            gSaveContext.nextCutscene = 0xfff0;
            break;
        case 0x35: /* Zora Cape */
            gSaveContext.nextCutscene = 0xfff0;
            break;
        }
    }

    /* Ikana */
    if (MM_GET_EVENT_WEEK(EV_MM_WEEK_DUNGEON_ST))
    {
        switch (entranceKey)
        {
        case 0x10: /* Ikana Canyon */
            gSaveContext.nextCutscene = 0xfff0;
            break;
        }
    }

    gSave.entrance = (entranceKey << 9) | (entrance & 0x1ff);
}


typedef struct
{
    u16 entrance;
    u8  room;
    s16 pos[3];
}
GrottoExit;

static const GrottoExit kGrottoExits[] = {
    /* Generic grottos */
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_EAST, 0, { 2367, 315, -192 } },
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_SOUTH, 0, { 1012, -221, 3642 } },
    { ENTR_MM_SWAMP_ROAD_FROM_FIELD, 0, { 104, -182, 2202 } },
    { ENTR_MM_MYSTERY_WOODS, 2, { 2, 0, -889 } },
    { ENTR_MM_SWAMP_FROM_SPIDER_HOUSE, 1, { -1700, 38, 1800 } },
    { ENTR_MM_WARP_OWL_MOUNTAIN_VILLAGE, 1, { 2406, 1168, -1197 } },
    { ENTR_MM_TWIN_ISLANDS_FROM_MOUNTAIN_VILLAGE, 0, { -1309, 320, 143 } },
    { ENTR_MM_PATH_SNOWHEAD_FROM_SNOWHEAD, 0, { -987, 360, -2339 } },
    { ENTR_MM_GREAT_BAY_COAST_FROM_FISHER_HUT, 0, { 1359, 80, 5018 } },
    { ENTR_MM_ZORA_CAPE_FROM_GREAT_BAY_COAST, 0, { -562, 80, 2707 } },
    { ENTR_MM_IKANA_ROAD_FROM_FIELD, 0, { -428, 200, -335 } },
    { ENTR_MM_IKANA_GRAVEYARD_FROM_DAMPE, 1, { 106, 314, -1777 } },
    { ENTR_MM_IKANA_VALLEY_FROM_ROAD, 2, { -2475, -505, 2475 } },

    /* Cow grottos */
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_SOUTH, 0, { -375, -222, 3976 } },
    { ENTR_MM_GREAT_BAY_COAST_FROM_LABORATORY, 0, { 2077, 333, -215 } },

    /* Gossip grottos */
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_NORTH, 0, { 192, 48, -3138 } },
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_EAST,  0, { 4450, 254, 925 } },
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_WEST,  0, { -2782, 48, -1654 } },
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_SOUTH, 0, { -1592, -222, 4622 } },

    /* Normal grottos */
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_NORTH, 0, { -2425, -281, -3291 } },
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_EAST,  0, { 3223, 219, 1417 } },
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_SOUTH, 0, { -2317, -221, 3418 } },
    { ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_WEST,  0, { -5159, -281, -571 } },
    { ENTR_MM_TWIN_ISLANDS_FROM_MOUNTAIN_VILLAGE, 0, { 589, 195, 53 } },
};

static const GrottoExit kGrottoExitMountainWinter = { ENTR_MM_WARP_OWL_MOUNTAIN_VILLAGE, 0, { 345, 8, -150 } };

static u32 applyGrottoExit(const GrottoExit* ge)
{
    RespawnData* rs;

    /* Set the grotto exit */
    rs = &gSaveContext.respawn[3];
    rs->pos.x = ge->pos[0];
    rs->pos.y = ge->pos[1];
    rs->pos.z = ge->pos[2];
    rs->yaw = 0;
    rs->entrance = ge->entrance;
    rs->playerParams = 0x04ff;
    rs->data = 0;
    rs->roomIndex = ge->room;
    rs->tempSwitchFlags = 0;
    rs->unk_18 = 0;
    rs->tempCollectFlags = 0;

    /* Copy to the void and death respawn */
    memcpy(&gSaveContext.respawn[0], rs, sizeof(RespawnData));
    memcpy(&gSaveContext.respawn[2], rs, sizeof(RespawnData));

    /* Set the respawn flags */
    gSaveContext.respawnFlag = 4;
    return rs->entrance;
}

u32 Play_GrottoExitEntrance(PlayState* play)
{
    switch (play->sceneId)
    {
    case SCE_MM_GROTTOS:
        switch (play->roomCtx.curRoom.num)
        {
        case 0x00: return ENTR_MM_GROTTO_EXIT_GOSSIPS_OCEAN;
        case 0x01: return ENTR_MM_GROTTO_EXIT_GOSSIPS_SWAMP;
        case 0x02: return ENTR_MM_GROTTO_EXIT_GOSSIPS_CANYON;
        case 0x03: return ENTR_MM_GROTTO_EXIT_GOSSIPS_MOUNTAIN;
        case 0x04:
            switch (gGrottoData & 0x1f)
            {
            case 0x13: return ENTR_MM_GROTTO_EXIT_GENERIC_PATH_SNOWHEAD;
            case 0x14: return ENTR_MM_GROTTO_EXIT_GENERIC_VALLEY;
            case 0x15: return ENTR_MM_GROTTO_EXIT_GENERIC_ZORA_CAPE;
            case 0x16: return ENTR_MM_GROTTO_EXIT_GENERIC_PATH_IKANA;
            case 0x17: return ENTR_MM_GROTTO_EXIT_GENERIC_GREAT_BAY_COAST;
            case 0x18: return ENTR_MM_GROTTO_EXIT_GENERIC_GRAVEYARD;
            case 0x19: return ENTR_MM_GROTTO_EXIT_GENERIC_TWIN_ISLANDS;
            case 0x1a: return ENTR_MM_GROTTO_EXIT_GENERIC_FIELD_PILLAR;
            case 0x1b: return ENTR_MM_GROTTO_EXIT_GENERIC_MOUNTAIN_VILLAGE;
            case 0x1c: return ENTR_MM_GROTTO_EXIT_GENERIC_WOODS;
            case 0x1d: return ENTR_MM_GROTTO_EXIT_GENERIC_SWAMP;
            case 0x1e: return ENTR_MM_GROTTO_EXIT_GENERIC_PATH_SWAMP;
            case 0x1f: return ENTR_MM_GROTTO_EXIT_GENERIC_GRASS;
            }
            UNREACHABLE();
        case 0x07: return ENTR_MM_GROTTO_EXIT_DODONGO;
        case 0x09: return ENTR_MM_GROTTO_EXIT_SCRUB;
        case 0x0a:
            switch (gLastScene)
            {
            case SCE_MM_TERMINA_FIELD: return ENTR_MM_GROTTO_EXIT_COW_FIELD;
            case SCE_MM_GREAT_BAY_COAST: return ENTR_MM_GROTTO_EXIT_COW_COAST;
            }
            UNREACHABLE();
        case 0x0b: return ENTR_MM_GROTTO_EXIT_BIO_BABA;
        case 0x0d: return ENTR_MM_GROTTO_EXIT_PEAHAT;
        case 0x0e: return ENTR_MM_GROTTO_EXIT_HOT_WATER;
        }
    }

    return ENTR_MM_INTERNAL_EXIT_GROTTO;
}

static const u8 kGrottoDataGeneric[] = { 0x1a, 0x1f, 0x1e, 0x1c, 0x1d, 0x1b, 0x19, 0x13, 0x17, 0x15, 0x16, 0x18, 0x14 };

u32 Play_ApplyCustomEntrance(u32 entrance)
{
    if (entrance == ENTR_MM_PIRATE_FORTRESS_GATE_CURRENT)
        return ENTR_MM_PIRATE_FORTRESS_MINE_CURRENT;

    if (entrance >= 0x20000 && entrance <= 0x2ffff)
        return Door_DecodeEntrance(entrance);

    const GrottoExit* ge;

    if (entrance >= ENTR_MM_GROTTO_GENERIC_FIELD_PILLAR && entrance <= ENTR_MM_GROTTO_GENERIC_VALLEY)
    {
        gGrottoData &= ~0x1f;
        gGrottoData |= kGrottoDataGeneric[entrance - ENTR_MM_GROTTO_GENERIC_FIELD_PILLAR];
        return ENTR_MM_GROTTO_TYPE_GENERIC;
    }

    if (entrance >= ENTR_MM_GROTTO_COW_FIELD && entrance <= ENTR_MM_GROTTO_COW_COAST)
    {
        if (entrance == ENTR_MM_GROTTO_COW_FIELD)
            gLastScene = SCE_MM_TERMINA_FIELD;
        else
            gLastScene = SCE_MM_GREAT_BAY_COAST;
        return ENTR_MM_GROTTO_TYPE_COW;
    }

    if (entrance >= ENTR_MM_GROTTO_EXIT_GENERIC_FIELD_PILLAR && entrance <= ENTR_MM_GROTTO_EXIT_HOT_WATER)
    {
        if ((entrance == ENTR_MM_GROTTO_EXIT_GENERIC_MOUNTAIN_VILLAGE) && !MM_GET_EVENT_WEEK(EV_MM_WEEK_DUNGEON_SH))
            ge = &kGrottoExitMountainWinter;
        else
        {
            ge = &kGrottoExits[entrance - ENTR_MM_GROTTO_EXIT_GENERIC_FIELD_PILLAR];
        }
        return applyGrottoExit(ge);
    }

    return entrance;
}

static void spawnSirloin(PlayState* play)
{
    if (!gSharedCustomSave.storedSirloin)
        return;
    if (play->sceneId != SCE_MM_MOUNTAIN_VILLAGE_WINTER)
        return;
    if (MM_CHECK_EVENT_INF(EV_MM_WEEK_DUNGEON_SH))
        return;

    Actor_Spawn(&play->actorCtx, play, ACTOR_EN_MM, -1025.f, 8.f, 400.f, 0.f, 0.f, 0.f, 0x8000);
}

static void spawnCustomBgLonepeak(PlayState* play)
{
    if (play->sceneId != SCE_MM_GORON_VILLAGE_SPRING)
        return;

    Actor_Spawn(
        &play->actorCtx, play, ACTOR_CUSTOM_BG_LONEPEAK,
        2407.f + 80.f,
        -200.f,
        -1320.f,
        0.f, 0.f, 0.f, 0
    );
}

static void Play_FixupSpawnTime(void)
{
    int firstHalfDay;

    /* Check if we need to skip forward in time */
    if (!(gSave.day == 0 || (gSave.day == 1 && gSave.time == 0x4000)))
        return;

    /* Set/clear 1st day events */
    Sram_ClearFlagsAtDawnOfTheFirstDay();

    firstHalfDay = 6;
    for (int i = 0; i < 6; ++i)
    {
        if (gSharedCustomSave.mm.halfDays & (1 << i))
        {
            firstHalfDay = i;
            break;
        }
    }

    if (firstHalfDay == 0)
    {
        /* Work around a vanilla bug */
        if (gSave.entrance != ENTR_MM_CLOCK_TOWN_FROM_CLOCK_TOWER)
        {
            gSave.day = 1;
            gSave.time = CLOCK_TIME(6, 1);
        }
        return;
    }

    /* We start on a later clock */
    if (firstHalfDay & 1)
    {
        gSave.day = (firstHalfDay / 2) + 1;
        gSave.time = 0xc000;
    }
    else
    {
        gSave.day = (firstHalfDay / 2);
        gSave.time = 0x3fff;
    }
}

void ComboPlay_JpLayout(PlayState* play);

void Play_RoomChangeHook(PlayState* play)
{
    ComboPlay_JpLayout(play);
}

void Play_CheckRoomChangeHook(PlayState* play)
{
    if (g.prevRoom != play->roomCtx.curRoom.num)
    {
        g.prevRoom = play->roomCtx.curRoom.num;
        Play_RoomChangeHook(play);
    }
}

static void Play_CheckItemRestrictions()
{
    if (gPlayerFormItemRestrictions[MM_PLAYER_FORM_HUMAN][ITEM_MM_POWDER_KEG] == 0 && Config_Flag(CFG_MM_KEG_STRENGTH_3) && gSave.info.inventory.upgrades.strength >= 3)
    {
        gPlayerFormItemRestrictions[MM_PLAYER_FORM_HUMAN][ITEM_MM_POWDER_KEG] = 1;
    }
}

static void Play_FreezeClock(PlayState* play)
{
    play->envCtx.sceneTimeSpeed = 0;
    R_TIME_SPEED = 0;
}

s32 Scene_ExecuteCommands(PlayState* play, void* commands);

static void Play_ExecuteRoomCommands(PlayState* play, void* commands)
{
    Scene_ExecuteCommands(play, commands);

    if (sFreezeDungeonClock)
        Play_FreezeClock(play);
}

PATCH_CALL(0x8012eb00, Play_ExecuteRoomCommands);

static void Play_AfterInit(PlayState* play)
{
    Player* player;
    Entrance_InitWaterReturn(play);
    DrawGiSystem_Reset(play);
    gLastEntrance = gSave.entrance;
    g.inGrotto = (play->sceneId == SCE_MM_GROTTOS);
    if (!g.inGrotto)
    {
        gLastScene = play->sceneId;
    }
    comboSpawnCustomWarps(play);
    comboSpawnCustomSongTags(play);

    spawnSirloin(play);
    spawnCustomBgLonepeak(play);

    Play_CheckRoomChangeHook(play);

    Play_CheckItemRestrictions();

    if (Config_Flag(CFG_ER_ANY))
    {
        if (play->sceneId == SCE_MM_STONE_TOWER_INVERTED)
        {
            Flags_SetSwitch(play, 0x14);
        }
        else if (play->sceneId == SCE_MM_STONE_TOWER)
        {
            ClearSwitchFlag(play, 0x14);
        }
    }

    if (Config_Flag(CFG_ER_DOORS_MIX_ROOMS) && (Door_RoomHome(play) >= 0 || Dungeon_Current(play) >= 0))
    {
        sFreezeDungeonClock = !Dungeon_HasMmClock(play);
        if (sFreezeDungeonClock)
            Play_FreezeClock(play);
    }
    else if (gSave.entrance == g.initialEntrance)
    {
        switch (gSave.entrance)
        {
        case ENTR_MM_BOSS_TEMPLE_WOODFALL:
        case ENTR_MM_BOSS_TEMPLE_SNOWHEAD:
        case ENTR_MM_BOSS_TEMPLE_GREAT_BAY:
        case ENTR_MM_BOSS_TEMPLE_STONE_TOWER:
            Play_FreezeClock(play);
            break;
        }
    }

    switch (play->sceneId)
    {
    case SCE_MM_CASTLE_IKANA:
        /* Courtyard spawns are overworld. Shuffled doors also decode to
         * 0x3400 (the Well exit), including doors onto the castle roof. */
        if (!g.doorArrival &&
            (gSave.entrance == ENTR_MM_IKANA_CASTLE_GARDENS ||
            gSave.entrance == ENTR_MM_IKANA_CASTLE_EXTERIOR_FROM_WELL ||
            gSave.entrance == ENTR_MM_IKANA_CASTLE_EXTERIOR_FROM_CASTLE))
        {
            comboClearCustomRespawn(CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE);
            break;
        }
        __attribute__((fallthrough));
    case SCE_MM_TEMPLE_WOODFALL:
    case SCE_MM_TEMPLE_SNOWHEAD:
    case SCE_MM_TEMPLE_GREAT_BAY:
    case SCE_MM_TEMPLE_STONE_TOWER:
    case SCE_MM_TEMPLE_STONE_TOWER_INVERTED:
    case SCE_MM_SPIDER_HOUSE_SWAMP:
    case SCE_MM_SPIDER_HOUSE_OCEAN:
    case SCE_MM_BENEATH_THE_WELL:
    case SCE_MM_PIRATE_FORTRESS_ENTRANCE:
    case SCE_MM_PIRATE_FORTRESS_EXTERIOR:
    case SCE_MM_PIRATE_FORTRESS_INTERIOR:
    case SCE_MM_SECRET_SHRINE:
    case SCE_MM_MOON:
    case SCE_MM_MOON_DEKU:
    case SCE_MM_MOON_GORON:
    case SCE_MM_MOON_ZORA:
    case SCE_MM_MOON_LINK:
    case SCE_MM_LAIR_ODOLWA:
    case SCE_MM_LAIR_GOHT:
    case SCE_MM_LAIR_GYORG:
    case SCE_MM_LAIR_TWINMOLD:
    case SCE_MM_LAIR_IKANA:
    case SCE_MM_LAIR_MAJORA:
        Entrance_TrackDungeon();
        break;
    case SCE_MM_GROTTOS:
    case SCE_MM_POTION_SHOP:
    case SCE_MM_BENEATH_THE_GRAVEYARD:
    case SCE_MM_CURIOSITY_SHOP:
    case SCE_MM_RANCH_HOUSE_BARN:
    case SCE_MM_HONEY_DARLING:
    case SCE_MM_MAYOR_HOUSE:
    case SCE_MM_MILK_BAR:
    case SCE_MM_TREASURE_SHOP:
    case SCE_MM_DEKU_PLAYGROUND:
    case SCE_MM_SHOOTING_GALLERY:
    case SCE_MM_SHOOTING_GALLERY_SWAMP:
    case SCE_MM_PINNACLE_ROCK:
    case SCE_MM_FAIRY_FOUNTAIN:
    case SCE_MM_OBSERVATORY:
    case SCE_MM_BLACKSMITH:
    case SCE_MM_POST_OFFICE:
    case SCE_MM_LABORATORY:
    case SCE_MM_DAMPE_HOUSE:
    case SCE_MM_GORON_SHRINE:
    case SCE_MM_TRADING_POST:
    case SCE_MM_LOTTERY:
    case SCE_MM_FISHERMAN_HUT:
    case SCE_MM_GORON_SHOP:
    case SCE_MM_DEKU_KING_CHAMBER:
    case SCE_MM_DOG_RACETRACK:
    case SCE_MM_CUCCO_SHACK:
    case SCE_MM_WATERFALL_RAPIDS:
    case SCE_MM_ZORA_HALL_ROOMS:
    case SCE_MM_GORON_GRAVEYARD:
    case SCE_MM_SAKON_HIDEOUT:
    case SCE_MM_GHOST_HUT:
    case SCE_MM_DEKU_SHRINE:
    case SCE_MM_SWORDSMAN_SCHOOL:
    case SCE_MM_MUSIC_BOX_HOUSE:
    case SCE_MM_TOURIST_INFORMATION:
    case SCE_MM_STOCK_POT_INN:
    case SCE_MM_CLOCK_TOWER_INTERIOR:
    case SCE_MM_WOODS_MYSTERY:
    case SCE_MM_BOMB_SHOP:
    case SCE_MM_GORON_RACETRACK:
        Entrance_TrackInterior();
        break;
    case SCE_MM_CUTSCENE_MAP:
        break;
    case SCE_MM_TERMINA_FIELD:
        if (gSave.entrance == ENTR_MM_TERMINA_FIELD_MOON_CRASH)
            break;
        /* Fallthrough */
    default:
        if (!g.doorArrival)
            comboClearCustomRespawn(CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE);
        break;
    }
    player = GET_PLAYER(play);

    if (gSaveContext.save.playerForm == MM_PLAYER_FORM_HUMAN && player)
    {
        MmSword_RefreshNativeEquip(play);
        MmShield_RefreshNativeEquip(play);
    }
    else
    {
        MmSword_RefreshNativeEquip(NULL);
        MmShield_RefreshNativeEquip(NULL);
    }
}

static void MmEquipment_PrimeNativeEquips(void)
{
    if (gSaveContext.save.playerForm != MM_PLAYER_FORM_HUMAN)
        return;

    MmSword_EnsureState();
    MmShield_EnsureState();
    MmSword_RefreshNativeEquip(NULL);
    MmShield_RefreshNativeEquip(NULL);
}

static void Play_ApplyRoomPresets(void)
{
    MmCycleSceneFlags* bay = &gSaveContext.cycleSceneFlags[SCE_MM_TEMPLE_GREAT_BAY];
    MmCycleSceneFlags* tower = &gSaveContext.cycleSceneFlags[SCE_MM_TEMPLE_STONE_TOWER];
    MmCycleSceneFlags* shrine = &gSaveContext.cycleSceneFlags[SCE_MM_SECRET_SHRINE];
    MmCycleSceneFlags* well = &gSaveContext.cycleSceneFlags[SCE_MM_BENEATH_THE_WELL];

    if (Config_Flag(CFG_PRESET_WOODFALL_FLOWER))
    {
        MM_SET_EVENT_WEEK(EV_MM_WEEK_WOODFALL_FLOWER);
        gSaveContext.cycleSceneFlags[SCE_MM_TEMPLE_WOODFALL].switch0 |= 1u << 0x0e;
    }
    if (Config_Flag(CFG_PRESET_WOODFALL_FROG))
        MM_SET_EVENT_WEEK(EV_MM_WEEK_RETURNED_FROG_CYAN);
    if (Config_Flag(CFG_PRESET_GB_FROG))
        MM_SET_EVENT_WEEK(EV_MM_WEEK_RETURNED_FROG_PINK);

    if (Config_Flag(CFG_PRESET_GB_RED))    bay->switch1 |= 1u << (0x34 - 0x20);
    if (Config_Flag(CFG_PRESET_GB_RED2))   bay->switch1 |= 1u << (0x35 - 0x20);
    if (Config_Flag(CFG_PRESET_GB_GREEN))  bay->switch1 |= 1u << (0x37 - 0x20);
    if (Config_Flag(CFG_PRESET_GB_GREEN2)) bay->switch1 |= 1u << (0x38 - 0x20);

    if (Config_Flag(CFG_PRESET_ST_WATER_SWITCH))    tower->switch0 |= 1u << 0x07;
    if (Config_Flag(CFG_PRESET_ST_WATER_SUN))       tower->switch0 |= 1u << 0x0b;
    if (Config_Flag(CFG_PRESET_ST_ENTRANCE_SWITCH)) tower->switch0 |= 1u << 0x0c;
    if (Config_Flag(CFG_PRESET_ST_BRIDGE_SWITCH))   tower->switch0 |= 1u << 0x16;

    if (Config_Flag(CFG_PRESET_SHRINE_DINOLFOS)) shrine->clearedRoom |= 1u << 2;
    if (Config_Flag(CFG_PRESET_SHRINE_WIZZROBE)) shrine->clearedRoom |= 1u << 3;
    if (Config_Flag(CFG_PRESET_SHRINE_WART))     shrine->clearedRoom |= 1u << 4;
    if (Config_Flag(CFG_PRESET_SHRINE_GARO))     shrine->clearedRoom |= 1u << 5;
    if (Config_Flag(CFG_PRESET_WELL_GIBDOS_ENTRANCE))    well->switch1 |= (1u << 10) | (1u << 9);
    if (Config_Flag(CFG_PRESET_WELL_GIBDOS_LEFT_WATER))  well->switch1 |= (1u << 6) | (1u << 5);
    if (Config_Flag(CFG_PRESET_WELL_GIBDOS_BUG_AND_BOMB)) well->switch1 |= (1u << 1) | (1u << 2);
    if (Config_Flag(CFG_PRESET_WELL_GIBDOS_RIGHT_WATER)) well->switch1 |= (1u << 8) | (1u << 7);
    if (Config_Flag(CFG_PRESET_WELL_GIBDOS_RIGHT_BUG))   well->switch1 |= (1u << 3) | (1u << 4);
    if (Config_Flag(CFG_PRESET_WELL_GIBDOS_MINI_BABA))
    {
        well->switch0 |= 1u << 31;
        well->switch1 |= 1u << 0;
    }
    if (Config_Flag(CFG_PRESET_WELL_GIBDOS_SPIKE_ROLLER)) well->switch0 |= 1u << 30;
}

u32 gGameEntrance;
void ComboPlayer_ApplyAgeModelTables(void);
static RespawnData sCycleEntrance;

void Play_RememberCycleEntrance(void)
{
    sCycleEntrance = gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE];
}

static u32 Play_SongOfTimeEntrance(void)
{
    if (sCycleEntrance.playerParams && (sCycleEntrance.data & 0x80) && sCycleEntrance.entrance != 0xffff)
    {
        sCycleEntrance.tempSwitchFlags = 0;
        sCycleEntrance.unk_18 = 0;
        sCycleEntrance.tempCollectFlags = 0;
        gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE] = sCycleEntrance;
        sCycleEntrance.playerParams = 0;
        Entrance_RestoreDungeonRespawn();
        return sCycleEntrance.entrance;
    }
    return Play_ApplyCustomEntrance(g.initialEntrance);
}

static void Play_ResetCycleFromOot(PlayState* play)
{
    const MmCycleSceneFlags* flags = &gSaveContext.cycleSceneFlags[SCE_MM_CUTSCENE_MAP];
    play->sceneId = SCE_MM_CUTSCENE_MAP;
    play->actorCtx.sceneFlags.chest = flags->chest;
    play->actorCtx.sceneFlags.switches[0] = flags->switch0;
    play->actorCtx.sceneFlags.switches[1] = flags->switch1;
    play->actorCtx.sceneFlags.collectible[0] = flags->collectible;
    play->actorCtx.sceneFlags.clearedRoom = flags->clearedRoom;
    _Static_assert(sizeof(play->msgCtx) >= 0x4000 + 15, "Cycle save scratch space");
    u8* scratch = (u8*)ALIGN16((uintptr_t)&play->msgCtx);
    play->interfaceCtx.iconItemSegment = scratch;
    Sram_SaveEndOfCycle(play);
    gSaveContext.timerStates[TIMER_ID_MOON_CRASH] = 0;
    gSave.isNight = 0;
    gSave.cutscene = 0;
    play->sramCtx.saveBuf = scratch;
    PrepareSave(&play->sramCtx);
    Save_Write();
    play->sramCtx.saveBuf = NULL;
    play->interfaceCtx.iconItemSegment = NULL;
    bzero(scratch, 0x4000);

    gSave.entrance = Play_SongOfTimeEntrance();
    g.isNextEntranceInitialSong = gSave.entrance == ENTR_MM_CLOCK_TOWN_FROM_CLOCK_TOWER;
    fixupOriginalSceneSetup();
}

void hookPlay_Init(PlayState* play)
{
    u32 entrance;

    gPlay = play;
    ClearTag_ResetCollision();
    comboEnemyOverlayReset();
    comboEnemyCollisionReset();
    comboEnemyEncounterReset();
    int isEndOfGame;

    /* Init */
    g.prevRoom = -1;
    gIsEntranceOverride = 0;
    g.decoysCount = 0;
    g.bronzeScaleSolidGround = 0;
    g.bronzeScaleTimer = 0;
    isEndOfGame = 0;
    gMarkChests = 0;
    gMarkCollectibles = 0;
    gMarkSwitch0 = 0;
    gMarkSwitch1 = 0;
    Multi_OnSceneInit();
    Inventory_ReobtainProgressiveShields();

    if (Config_Flag(CFG_ER_OVERWORLD) || Config_Flag(CFG_ER_INDOORS))
        gSave.hasSirloin = 0;

    if (gSaveContext.respawnFlag == 8)
    {
        u8 fwAge;
        if (gComboCtx.isFwSpawn)
            fwAge = gComboCtx.fwSpawnAge;
        else
            fwAge = comboMmFwAge();
        s32 fwSceneId = Entrance_GetSceneIdAbsolute(gSaveContext.respawn[RESPAWN_MODE_HUMAN].entrance);
        Vec3f* pos = &gSaveContext.respawn[RESPAWN_MODE_HUMAN].pos;
        if (fwSceneId == SCE_MM_GORON_VILLAGE_SPRING || fwSceneId == SCE_MM_GORON_VILLAGE_WINTER)
        {
            if (MM_GET_EVENT_WEEK(EV_MM_WEEK_DUNGEON_SH) && pos->x > 1100.0f) /* from Lens Cave */
            {
                /* spawn near the owl area instead */
                pos->x = 1189.0f;
                pos->z = -911.0f;
            }
        }
        else if (fwSceneId == SCE_MM_WOODFALL)
        {
            if (!MM_GET_EVENT_WEEK(EV_MM_WEEK_WOODFALL_TEMPLE_RISE) && ABS(pos->z) < 500.0f)
            {
                if (pos->z > 0) /* from front of temple */
                {
                    /* spawn at owl statue instead */
                    pos->x = 1.0f;
                    pos->y = 200.0f;
                    pos->z = 1094.0f;
                }
                else /* from back of temple */
                {
                    /* spawn near exit to southern swamp instead */
                    pos->x = -41.0f;
                    pos->y = 12.0f;
                    pos->z = -1353.0f;
                }
            }
        }
        gCustomSave.fw[fwAge].pos = *pos;
        gComboCtx.isFwSpawn = 0;
    }

    ComboPlayer_ApplyAgeModelTables();

    if (!g.customKeep)
    {
        comboLoadCustomKeep();
    }

    if (gComboCtx.pendingCycleReset)
    {
        gComboCtx.pendingCycleReset = 0;
        Play_ResetCycleFromOot(play);
    }

    if (gSave.entrance == ENTR_MM_TERMINA_FIELD_FROM_CLOCK_TOWN_WEST && gSaveContext.nextCutscene == 0xfff7)
    {
        isEndOfGame = 1;
    }

    if (gSave.entrance == ENTR_MM_CLOCK_TOWN_FROM_CLOCK_TOWER && gLastEntrance == ENTR_MM_CLOCK_TOWN_FROM_SONG_OF_TIME)
        gSave.entrance = Play_SongOfTimeEntrance();
    else if (gSave.entrance == ENTR_MM_CLOCK_TOWER_MOON_CRASH)
    {
        entrance = Play_ApplyCustomEntrance(g.initialEntrance);
        gSave.entrance = entrance;
    }

    /* Raise Woodfall Temple with setting enabled */
    if (Config_Flag(CFG_MM_OPEN_WF))
        MM_SET_EVENT_WEEK(EV_MM_WEEK_WOODFALL_TEMPLE_RISE);

    /* Make Biggoron move with setting enabled */
    if (Config_Flag(CFG_MM_OPEN_SH))
        MM_SET_EVENT_WEEK(EV_MM_WEEK_SNOWHEAD_BLIZZARD);

    /* Make turtle surface with setting enabled */
    if (Config_Flag(CFG_MM_OPEN_GB))
        MM_SET_EVENT_WEEK(EV_MM_WEEK_GREAT_BAY_TURTLE);

    if (gSave.entrance == ENTR_MM_WOODFALL_FROM_TEMPLE)
    {
        /* Woodfall from temple */
        if (!MM_GET_EVENT_WEEK(EV_MM_WEEK_WOODFALL_TEMPLE_RISE))
        {
            gSave.entrance = ENTR_MM_WARP_OWL_WOODFALL;
        }
    }

    if (gSave.entrance == ENTR_MM_DEKU_PALACE_THRONE && Config_Flag(CFG_ER_INDOORS) && gSave.info.inventory.items[ITS_MM_MASK_DEKU] == ITEM_MM_MASK_DEKU  && comboCheckItemAgeReqMm(ITEM_MM_MASK_DEKU))
    {
        /* Force the player to spawn as deku */
        gSave.playerForm = MM_PLAYER_FORM_DEKU;
        gSave.equippedMask = MASK_DEKU;
    }

    comboCacheClear();
    comboObjectsReset();
    comboExObjectsReset();

    /* Force alt beaver race */
    MM_SET_EVENT_WEEK(EV_MM_WEEK_BEAVER_RACE_ALT);

    /* Pre-feed the fish at the lab */
    MM_SET_EVENT_WEEK(MM_EV(81, 4));
    MM_SET_EVENT_WEEK(MM_EV(81, 5));
    MM_SET_EVENT_WEEK(MM_EV(81, 6));
    MM_SET_EVENT_WEEK(MM_EV(81, 7));
    MM_SET_EVENT_WEEK(MM_EV(82, 0));
    MM_SET_EVENT_WEEK(MM_EV(82, 1));

    /* Tingle already knows about the player */
    MM_SET_EVENT_WEEK(EV_MM_WEEK_TINGLE_TALKED);

    Play_FixupSpawnTime();
    MmEquipment_PrimeNativeEquips();
    if (gComboConfig.preCompleted)
        Play_ApplyRoomPresets();
    sFreezeDungeonClock = 0;
    Play_Init(play);
    DungeonControls_Init(play);
    Play_AfterInit(play);

    if (gComboCtx.pendingMoonCrash)
    {
        gComboCtx.pendingMoonCrash = 0;
        Interface_SkipMoonCrash(play);
        return;
    }

    if (isEndOfGame)
    {
        /* End game */
        gMmExtraFlags2.majora = 1;
        sendSelfMajorasMask();
        if (!Config_IsGoal() && !g.isCreditWarp)
        {
            gSave.playerForm = MM_PLAYER_FORM_HUMAN;
            gSave.equippedMask = 0;
            gSave.day = 0;
            gSave.time = 0x3fff;
            Save_DoSave(play, SF_NOCOMMIT);
            Sram_SaveNewDay(play);
            play->nextEntrance = ENTR_MM_CLOCK_TOWER_MOON_CRASH;
            play->transitionTrigger = TRANS_TRIGGER_START;
            play->transitionType = TRANS_TYPE_FADE_BLACK;
            return;
        }
        g.isCredits = 1;
    }
}

void Play_DrawMainWrapper(PlayState* play)
{
    if (sNeedsScreenClear)
    {
        func_8012CF0C(play->state.gfxCtx, true, true, 0, 0, 0);
        sNeedsScreenClear--;
        return;
    }
    Picto_PrepareDraw();

    Play_DrawMain(play);
}

PATCH_CALL(0x80168f48, Play_DrawMainWrapper);

void Play_MainWrapper(PlayState* play)
{
    Player* link;
    int passageFrozen = Door_FreezePassage(play);
    if (passageFrozen)
        play->state.input[0] = (Input){ 0 };

    /* Auto-press A during credits */
    if (g.isCredits)
        play->state.input[0].press.button = (play->state.frameCount & 1) ? A_BUTTON : 0;

    comboMenuTick();
    DungeonControls_Update(play);
    Debug_Input();
    malloc_check();
    comboCacheGarbageCollect();
    comboObjectsGC();
    link = GET_PLAYER(play);
    if (!passageFrozen)
        Player_TryUpdateForm(link, play);

    if (gSaveContext.gameMode == GAMEMODE_NORMAL)
        Multi_Update(play);
    else
        Multi_Disconnect();

    int speedingTime = gSaveContext.sunsSongState == SUNSSONG_SPEED_TIME;
    Play_Main(play);

    if (speedingTime && gSaveContext.sunsSongState == SUNSSONG_INACTIVE &&
        R_TIME_SPEED == 400 && play->envCtx.sceneTimeSpeed && play->state.running)
        gSaveContext.sunsSongState = SUNSSONG_SPEED_TIME;

    Player_ClampHealth();
    if (Save_TryPermadeath(play))
        comboGameSwitch(NULL, ENTR_INVALID);

    if (play->state.running &&
        play->gameOverCtx.state == GAMEOVER_INACTIVE &&
        play->transitionTrigger == TRANS_TRIGGER_OFF &&
        play->transitionMode == 0)
    {
        comboEnemyEncounterPostFrame(play);
        if (!(play->gameplayFrames & 7))
            comboEnemyObjectReleaseUnloadedRooms(play);
    }
    Message_UpdateBlocking(play);
    Play_CheckRoomChangeHook(play);
    Audio_DisplayMusicName(play);
    Entrance_DrawReturnReason(play);

    if (play->pauseCtx.state == 0)
    {
        DrawGiSystem_Update(play);
        Play_UpdateTraps(play);
        Triggers_Update(play);
    }

    Debug_Update();
}

void Play_SetupRespawnPointRaw(PlayState* play, int respawnId, int playerParams)
{
    Player* link;

    link = GET_PLAYER(play);
    Play_SetRespawnData(play, respawnId, gSave.entrance, gPlay->roomCtx.curRoom.num, playerParams, &link->actor.world.pos, link->actor.shape.rot.y);
}

void Play_SetupRespawnPoint(PlayState* play, int respawnId, int playerParams)
{
    if (!Config_Flag(CFG_ER_GROTTOS) && play->sceneId == SCE_MM_GROTTOS)
        return;

    Play_SetupRespawnPointRaw(play, respawnId, playerParams);
}

PATCH_FUNC(0x80169e6c, Play_SetupRespawnPoint);

void CutsceneTransitionHook(PlayState* play)
{
    /* Default hook */
    void (*DefaultHook)(PlayState*);
    DefaultHook = (void*)0x801306a4;
    DefaultHook(play);

    if (gSaveContext.gameMode)
        return;

    if (gPlay->sceneId == SCE_MM_MUSIC_BOX_HOUSE && gPlay->nextEntrance == ENTR_MM_IKANA_CANYON_FROM_MUSIC_BOX_HOUSE)
    {
        /* Cutscene when getting kicked by Pam */
        gIsEntranceOverride = 1;
        return;
    }
}

NORETURN void Play_GameSwitch(PlayState* play, u32 entrance)
{
    if (Config_Flag(CFG_MM_CROSS_AGE))
        Age_SetRawMm(NULL, gOotSave.age);
    comboGameSwitch(play, entrance);
}

void Play_FastInit(GameState* gs)
{
    u32 entrance;

    /* Init the play state */
    gs->nextGameStateInit = Play_Init;
    gs->nextGameStateSize = sizeof(PlayState);

    /* Load the save file */
    gSaveContext.fileNum = gComboCtx.saveIndex;
    Sram_OpenSave(NULL, NULL);
    if (Config_Flag(CFG_CROSS_GAME_SWORD_JINX))
        gSave.jinxTimer = gComboCtx.jinxTimer;

    /* Set stuff */
    gSaveContext.gameMode = GAMEMODE_NORMAL;
    gSaveContext.showTitleCard = TRUE;

    if (gComboCtx.isFwSpawn)
    {
        u8 fwAge = gComboCtx.fwSpawnAge;
        if (Config_Flag(CFG_MM_CROSS_AGE))
            Age_SetRawMm(NULL, fwAge);
        RespawnData* fw = &gCustomSave.fw[fwAge];
        gSaveContext.respawnFlag = 8;

        /* Restore Game Over / Soar to Entrance respawn data. */
        memcpy(&gSaveContext.respawn[RESPAWN_MODE_TOP], &gCustomSave.fwRespawnTop[fwAge], sizeof(RespawnData));
        memcpy(&gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE], &gCustomSave.fwRespawnDungeonEntrance[fwAge], sizeof(RespawnData));

        if (fw->data)
        {
            gSaveContext.respawn[RESPAWN_MODE_HUMAN] = *fw;
        }
        else
        {
            gSaveContext.respawn[RESPAWN_MODE_HUMAN].data = 0;
            gSaveContext.respawn[RESPAWN_MODE_HUMAN].pos.x = 0.0f;
            gSaveContext.respawn[RESPAWN_MODE_HUMAN].pos.y = 0.0f;
            gSaveContext.respawn[RESPAWN_MODE_HUMAN].pos.z = 0.0f;
        }
    }

    gSave.cutscene = 0;
    gSaveContext.nextCutscene = 0;

    /* Load the entrance */
    entrance = gComboCtx.entrance;
    int mixedDoor = Config_Flag(CFG_ER_DOORS_MIX_ROOMS) && entrance >= 0x20000 && entrance <= 0x2ffff;
    if (!Config_Flag(CFG_ER_ANY))
        g.initialEntrance = ENTR_MM_CLOCK_TOWN_FROM_CLOCK_TOWER;
    else if ((mixedDoor || gComboCtx.pendingCycleReset || gComboCtx.pendingMoonCrash) &&
             gComboCtx.mmInitialEntrancePlusOne)
        g.initialEntrance = gComboCtx.mmInitialEntrancePlusOne - 1;
    else
        g.initialEntrance = entrance;
    gComboCtx.mmInitialEntrancePlusOne = g.initialEntrance + 1;
    if (gComboCtx.pendingMoonCrash && !Config_Flag(CFG_MM_MOON_CRASH_CYCLE))
    {
        gComboCtx.pendingMoonCrash = 0;
        Interface_PrepareMoonCrash();
        entrance = ENTR_MM_TERMINA_FIELD_MOON_CRASH;
    }
    else
    {
        entrance = Play_ApplyCustomEntrance(entrance);
    }
    gSave.entrance = entrance;
    g.isNextEntranceInitialSong = (entrance == ENTR_MM_CLOCK_TOWN_FROM_CLOCK_TOWER);

    if (gComboCtx.isDungeonEntranceSpawn)
    {
        if (gSave.info.playerData.health == 0)
            gSave.info.playerData.health = MIN(0x30, gSave.info.playerData.healthCapacity);

        gComboCtx.isDungeonEntranceSpawn = 0;
        Entrance_RestoreDungeonRespawn();
    }

    /* Fixup the scene/setup */
    fixupOriginalSceneSetup();

    /* Finished */
    gComboCtx.valid = 0;
    sNeedsScreenClear = 2;
}
