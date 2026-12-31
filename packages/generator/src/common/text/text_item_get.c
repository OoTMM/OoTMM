#include <combo.h>
#include <combo/text.h>
#include <combo/dungeon.h>
#include <combo/item.h>
#include <combo/config.h>

static int mapDungeonId(PlayState* play, s16 gi)
{
    switch (gi)
    {
    case GI_OOT_MAP_DT:
        return DUNGEONID_DEKU_TREE;
    case GI_OOT_MAP_DC:
        return DUNGEONID_DODONGOS_CAVERN;
    case GI_OOT_MAP_JJ:
        return DUNGEONID_JABU_JABU;
    case GI_OOT_MAP_FOREST:
        return DUNGEONID_TEMPLE_FOREST;
    case GI_OOT_MAP_FIRE:
        return DUNGEONID_TEMPLE_FIRE;
    case GI_OOT_MAP_WATER:
        return DUNGEONID_TEMPLE_WATER;
    case GI_OOT_MAP_SHADOW:
        return DUNGEONID_TEMPLE_SHADOW;
    case GI_OOT_MAP_SPIRIT:
        return DUNGEONID_TEMPLE_SPIRIT;
    case GI_OOT_MAP_BOTW:
        return DUNGEONID_BOTTOM_OF_THE_WELL;
    case GI_OOT_MAP_GTG:
        return DUNGEONID_GERUDO_TRAINING_GROUNDS;
    case GI_OOT_MAP_GANON:
        return DUNGEONID_GANON_CASTLE;
    case GI_OOT_MAP_TOWER:
        return DUNGEONID_GANON_TOWER;
    case GI_OOT_MAP_IC:
        return DUNGEONID_ICE_CAVERN;
    case GI_MM_MAP_WF:
        return DUNGEONID_TEMPLE_WOODFALL;
    case GI_MM_MAP_SH:
        return DUNGEONID_TEMPLE_SNOWHEAD;
    case GI_MM_MAP_GB:
        return DUNGEONID_TEMPLE_GREAT_BAY;
    case GI_MM_MAP_SSH:
        return DUNGEONID_SPIDER_HOUSE_SWAMP;
    case GI_MM_MAP_OSH:
        return DUNGEONID_SPIDER_HOUSE_OCEAN;
    case GI_MM_MAP_BTW:
        return DUNGEONID_BENEATH_THE_WELL;
    case GI_MM_MAP_ACOI:
        return DUNGEONID_IKANA_CASTLE;
    case GI_MM_MAP_SS:
        return DUNGEONID_SECRET_SHRINE;
    case GI_MM_MAP_IST:
        return DUNGEONID_TEMPLE_STONE_TOWER_INVERTED;
    case GI_MM_MAP_ST:
        return DUNGEONID_TEMPLE_STONE_TOWER;
    case GI_OOT_MAP:
    case GI_MM_MAP:
        return Dungeon_Current(play);
    default:
        return -1;
    }
}

static int compassDungeonId(PlayState* play, s16 gi)
{
    switch (gi)
    {
    case GI_OOT_COMPASS_DT:
        return DUNGEONID_DEKU_TREE;
    case GI_OOT_COMPASS_DC:
        return DUNGEONID_DODONGOS_CAVERN;
    case GI_OOT_COMPASS_JJ:
        return DUNGEONID_JABU_JABU;
    case GI_OOT_COMPASS_FOREST:
        return DUNGEONID_TEMPLE_FOREST;
    case GI_OOT_COMPASS_FIRE:
        return DUNGEONID_TEMPLE_FIRE;
    case GI_OOT_COMPASS_WATER:
        return DUNGEONID_TEMPLE_WATER;
    case GI_OOT_COMPASS_SHADOW:
        return DUNGEONID_TEMPLE_SHADOW;
    case GI_OOT_COMPASS_SPIRIT:
        return DUNGEONID_TEMPLE_SPIRIT;
    case GI_OOT_COMPASS_BOTW:
        return DUNGEONID_BOTTOM_OF_THE_WELL;
    case GI_OOT_COMPASS_GTG:
        return DUNGEONID_GERUDO_TRAINING_GROUNDS;
    case GI_OOT_COMPASS_GANON:
        return DUNGEONID_GANON_CASTLE;
    case GI_OOT_COMPASS_TOWER:
        return DUNGEONID_GANON_TOWER;
    case GI_OOT_COMPASS_IC:
        return DUNGEONID_ICE_CAVERN;
    case GI_MM_COMPASS_WF:
        return DUNGEONID_TEMPLE_WOODFALL;
    case GI_MM_COMPASS_SH:
        return DUNGEONID_TEMPLE_SNOWHEAD;
    case GI_MM_COMPASS_GB:
        return DUNGEONID_TEMPLE_GREAT_BAY;
    case GI_MM_COMPASS_SSH:
        return DUNGEONID_SPIDER_HOUSE_SWAMP;
    case GI_MM_COMPASS_OSH:
        return DUNGEONID_SPIDER_HOUSE_OCEAN;
    case GI_MM_COMPASS_BTW:
        return DUNGEONID_BENEATH_THE_WELL;
    case GI_MM_COMPASS_ACOI:
        return DUNGEONID_IKANA_CASTLE;
    case GI_MM_COMPASS_SS:
        return DUNGEONID_SECRET_SHRINE;
    case GI_MM_COMPASS_IST:
        return DUNGEONID_TEMPLE_STONE_TOWER_INVERTED;
    case GI_MM_COMPASS_ST:
        return DUNGEONID_TEMPLE_STONE_TOWER;
    case GI_OOT_COMPASS:
    case GI_MM_COMPASS:
        return Dungeon_Current(play);
    default:
        return -1;
    }
}

static void appendDungeonEntrance(char** b, int dungeonId)
{
    u32 data;

    data = gComboConfig.dungeonEntrances[dungeonId];
    if (data & 0x80000000)
    {
        /* Dungeon */
        comboTextAppendStr(b, "at ");
        comboTextAppendDungeonName(b, data & 0xff, NULL);
    }
    else
    {
        /* Region */
        comboTextAppendRegionName(b, data, 0, TF_PREPOS);
    }
}

static void comboTextMap(char** b, PlayState* play, s16 gi)
{
    int dungeonId;

    if (!Config_Flag(CFG_ER_DUNGEONS))
        return;

    dungeonId = mapDungeonId(play, gi);
    if (dungeonId < 0)
        return;

    /* Display the entrance */
    if (!Config_Flag(CFG_ER_DOORS_MIX_ROOMS) && (dungeonId == DUNGEONID_TEMPLE_STONE_TOWER || dungeonId == DUNGEONID_TEMPLE_STONE_TOWER_INVERTED))
    {
        comboTextAppendStr(b, TEXT_NL "The entrances are ");
        appendDungeonEntrance(b, DUNGEONID_TEMPLE_STONE_TOWER);
        comboTextAppendStr(b, " and ");
        appendDungeonEntrance(b, DUNGEONID_TEMPLE_STONE_TOWER_INVERTED);
        comboTextAppendStr(b, ".");
    }
    else
    {
        comboTextAppendStr(b, TEXT_NL "The entrance is ");
        appendDungeonEntrance(b, dungeonId);
        comboTextAppendStr(b, ".");
    }
}


static void comboTextCompass(char** b, PlayState* play, s16 gi)
{
    int dungeonId;
    int bossId;

    dungeonId = compassDungeonId(play, gi);
    if (dungeonId < 0)
        return;
    comboTextAppendStr(b, TEXT_NL "Dungeon checks: ");
    if (!Config_Flag(CFG_ER_DOORS_MIX_ROOMS) && dungeonId == DUNGEONID_TEMPLE_STONE_TOWER_INVERTED)
        dungeonId = DUNGEONID_TEMPLE_STONE_TOWER;
    comboTextAppendNum(b, gSharedCustomSave.dungeonCollected[dungeonId]);
    comboTextAppendStr(b, "/");
    comboTextAppendNum(b, gComboConfig.dungeonChecks[dungeonId]);
    comboTextAppendStr(b, TEXT_NL "World checks: ");
    comboTextAppendNum(b, gSharedCustomSave.totalCollected);
    comboTextAppendStr(b, "/");
    comboTextAppendNum(b, gComboConfig.totalChecks);
    comboTextAppendStr(b, ".");
    if (!Config_Flag(CFG_ER_BOSS))
        return;
    if (!Config_Flag(CFG_ER_DOORS_MIX_ROOMS) && dungeonId == DUNGEONID_TEMPLE_STONE_TOWER)
        dungeonId = DUNGEONID_TEMPLE_STONE_TOWER_INVERTED;
    bossId = Dungeon_Boss(dungeonId);
    if (bossId < 0)
        return;

    /* Display the boss */
    comboTextAppendStr(b, TEXT_NL "It points at ");
    comboTextAppendBossName(b, bossId, NULL);
    comboTextAppendStr(b, ".");
}

void comboTextExtra(char** b, PlayState* play, s16 gi)
{
    if (gi < 0)
        gi = -gi;

    comboTextMap(b, play, gi);
    comboTextCompass(b, play, gi);
}

void comboTextHijackItemEx(PlayState* play, const ComboItemOverride* o, int count)
{
    char* b;
    char* start;

#if defined(GAME_OOT)
    b = play->msgCtx.font.msgBuf;
#else
    b = play->msgCtx.font.textBuffer.schar;
#endif
    comboTextAppendHeader(&b);
    start = b;
    comboTextAppendStr(&b, "You got ");
    comboTextAppendItemNameOverride(&b, o, TF_NOCLOAK);
    comboTextAppendStr(&b, "!");
    if (Item_IsPlayerSelf(o->player))
    {
        if (count)
        {
            comboTextAppendStr(&b, TEXT_NL "This is your " TEXT_COLOR_RED);
            comboTextAppendOrd(&b, count);
            comboTextAppendClearColor(&b);
            comboTextAppendStr(&b, ".");
        }

        comboTextExtra(&b, play, o->gi);
    }
    comboTextAppendStr(&b, TEXT_END);
    comboTextAutoLineBreaks(start);
}

void comboTextHijackItem(PlayState* play, s16 gi, u8 fromPlayer, int count)
{
    ComboItemOverride o;
    memset(&o, 0, sizeof(o));
    o.gi = gi;
    o.playerFrom = fromPlayer;
    comboTextHijackItemEx(play, &o, count);
}
