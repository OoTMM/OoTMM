#include <combo.h>
#include <combo/age.h>
#include <combo/config.h>
#include <combo/dungeon.h>
#include <combo/dungeon_controls.h>
#include <combo/entrance.h>
#include <combo/global.h>
#include <combo/menu.h>

enum
{
    WATER_LOW       = 1 << 0,
    WATER_MEDIUM    = 1 << 1,
    WATER_HIGH      = 1 << 2,
    HALL_WEST       = 1 << 3,
    HALL_EAST       = 1 << 4,
    WHEEL_REVERSED  = 1 << 5,
    PILLAR_RAISED   = 1 << 6,
    HALL_WEST_SET   = 1 << 7,
    HALL_EAST_SET   = 1 << 8,
    FOREST_WELL_DRAINED = 1 << 9,
    FOREST_WEB_BURNED = 1 << 10,
    FIRE_LAVA_BRIDGE_OPEN = 1 << 11,
    ICE_ENTRANCE_OPEN = 1 << 12,
    ICE_MAP_OPEN = 1 << 13,
    ICE_SECOND_CRYSTAL = 1 << 14,
};

enum { RELOAD_NONE, RELOAD_UNPAUSE, RELOAD_TRANSITION };
static struct
{
    u8 state;
    u8 scene;
    u8 room;
    u8 index;
} sReload;

static void applyOption(PlayState* play, int index);
static void orientPassage(PlayState* play, u8 end);
static u8 sPassage;

void DungeonControls_QueuePassage(u8 end)
{
    sPassage = end;
}

static void setSwitch(PlayState* play, int flag, int set)
{
    if (set)
        Flags_SetSwitch(play, flag);
    else
        ClearSwitchFlag(play, flag);
}

int DungeonControls_Available(PlayState* play)
{
#if defined(GAME_OOT)
    return play->sceneId == SCE_OOT_TEMPLE_WATER || play->sceneId == SCE_OOT_TEMPLE_FOREST;
#else
    return play->sceneId == SCE_MM_TEMPLE_GREAT_BAY || play->sceneId == SCE_MM_TEMPLE_SNOWHEAD;
#endif
}

#if defined(GAME_OOT)
static void syncIceSwitch(PlayState* play, int init, int flag, int room, int bit, int preset)
{
    if (init)
    {
        if (Config_Flag(preset))
            gSharedCustomSave.dungeonControls |= bit;
        setSwitch(play, flag, !(gSharedCustomSave.dungeonControls & bit));
    }
    else if (gSharedCustomSave.dungeonControls & bit)
        ClearSwitchFlag(play, flag);
    else if (play->roomCtx.curRoom.num == room && !Flags_GetSwitch(play, flag))
        gSharedCustomSave.dungeonControls |= bit;
}

static void syncMqSwitch(PlayState* play, int init, int flag, int bit, int preset)
{
    if (!(gSharedCustomSave.mqPuzzleFlags & bit) && Config_Flag(preset))
        gSharedCustomSave.mqPuzzleFlags |= bit;
    if (gSharedCustomSave.mqPuzzleFlags & bit)
    {
        if (!Flags_GetSwitch(play, flag))
            Flags_SetSwitch(play, flag);
    }
    else if (!init && Flags_GetSwitch(play, flag))
        gSharedCustomSave.mqPuzzleFlags |= bit;
}

static void syncMqPuzzles(PlayState* play, int init)
{
    switch (play->sceneId)
    {
    case SCE_OOT_TEMPLE_FOREST:
        if (!Config_IsMq(MQ_TEMPLE_FOREST))
            break;
        syncMqSwitch(play, init, 0x25, 1 << 0, CFG_PRESET_FOREST_WEST_EYE);
        syncMqSwitch(play, init, 0x2a, 1 << 1, CFG_PRESET_FOREST_EAST_EYE);
        break;
    case SCE_OOT_TEMPLE_FIRE:
        if (!Config_IsMq(MQ_TEMPLE_FIRE))
            break;
        syncMqSwitch(play, init, 0x2a, 1 << 2, CFG_PRESET_FIRE_LAVA_PLATFORMS);
        syncMqSwitch(play, init, 0x2b, 1 << 3, CFG_PRESET_FIRE_MAZE_TARGET);
        syncMqSwitch(play, init, 0x2c, 1 << 4, CFG_PRESET_FIRE_RUSTY_SWITCH);
        if (play->roomCtx.curRoom.num == 8 && play->roomCtx.prevRoom.num < 0)
            syncMqSwitch(play, init, 0x3d, 1 << 5, CFG_PRESET_FIRE_TOWER_TARGETS);
        break;
    case SCE_OOT_TEMPLE_WATER:
        if (Config_IsMq(MQ_TEMPLE_WATER))
            syncMqSwitch(play, init, 0x27, 1 << 6, CFG_PRESET_WATER_TORCH_GATE);
        break;
    case SCE_OOT_INSIDE_GANON_CASTLE:
        if (Config_IsMq(MQ_GANON_CASTLE) && play->roomCtx.curRoom.num == 12 && play->roomCtx.prevRoom.num < 0)
            syncMqSwitch(play, init, 0x3d, 1 << 7, CFG_PRESET_GANON_SHADOW_BLOCK);
        break;
    case SCE_OOT_ICE_CAVERN:
        if (!Config_IsMq(MQ_ICE_CAVERN))
            break;
        syncIceSwitch(play, init, 0x28, 1, ICE_ENTRANCE_OPEN, CFG_PRESET_ICE_ENTRANCE);
        syncIceSwitch(play, init, 0x27, 9, ICE_MAP_OPEN, CFG_PRESET_ICE_MAP);
        syncIceSwitch(play, init, 0x26, 5, ICE_SECOND_CRYSTAL, CFG_PRESET_ICE_SECOND_CRYSTAL);
        break;
    }
}

int DungeonControls_ForestWellDrained(void)
{
    return (gSharedCustomSave.dungeonControls & FOREST_WELL_DRAINED) || Config_Flag(CFG_PRESET_FOREST_WELL);
}
#endif

void DungeonControls_Init(PlayState* play)
{
    if (g.menuScreen == MENU_DUNGEON_CONTROLS)
        g.menuScreen = MENU_NONE;
#if defined(GAME_OOT)
    int saved = gSharedCustomSave.dungeonControls;
    if (play->sceneId == SCE_OOT_TEMPLE_FOREST)
    {
        if (DungeonControls_ForestWellDrained())
            Flags_SetSwitch(play, 0x26);
        if (Config_IsMq(MQ_TEMPLE_FOREST))
        {
            if ((saved & FOREST_WEB_BURNED) || Config_Flag(CFG_PRESET_FOREST_WEB))
                Flags_SetSwitch(play, 0x21);
        }
        else if (Config_Flag(CFG_ER_DOORS))
        {
            setSwitch(play, 0x20, saved & HALL_WEST_SET);
            setSwitch(play, 0x21, saved & HALL_EAST_SET);
        }
    }
    if (play->sceneId == SCE_OOT_TEMPLE_FIRE && Config_IsMq(MQ_TEMPLE_FIRE) &&
        ((saved & FIRE_LAVA_BRIDGE_OPEN) || Config_Flag(CFG_PRESET_FIRE_LAVA_BRIDGE)))
        Flags_SetSwitch(play, 0x29);
    syncMqPuzzles(play, 1);
#endif
    if (sReload.state == RELOAD_TRANSITION && play->sceneId == sReload.scene)
        applyOption(play, sReload.index);
    else if (sPassage)
        orientPassage(play, sPassage);
    sPassage = 0;
    sReload.state = RELOAD_NONE;
}

#if defined(GAME_MM)
enum
{
    BAY_YELLOW = 0x33,
    BAY_RED_1 = 0x34,
    BAY_RED_2 = 0x35,
    BAY_RED_VALVE = 0x36,
    PILLAR_DOWN = 0x33,
    PILLAR_UP = 0x34,
    PILLAR_BLOCK = 0x35,
};
#endif

static int checkOperand(PlayState* play, int op)
{
    const u8* items = gSave.info.inventory.items;
    switch (op)
    {
    case DC_TRUE: return 1;
    case DC_ADULT: return comboIsLinkAdult();
    case DC_CHILD: return !comboIsLinkAdult();
    case DC_STICKS: return gSave.info.inventory.ammo[ITS_NATIVE_STICKS] > 0;
    case DC_BOMBS: return gSave.info.inventory.ammo[ITS_NATIVE_BOMBS] > 0;
    case DC_BOMBCHU: return gSave.info.inventory.ammo[ITS_NATIVE_BOMBCHU] > 0;
    case DC_MAGIC: return gSave.info.playerData.magic >= 4;
    case DC_SPELL_MAGIC: return gSave.info.playerData.magic >= 12;
#if defined(GAME_OOT)
    case DC_ARROWS: return items[ITS_OOT_BOW] == ITEM_OOT_BOW && gSave.info.inventory.ammo[ITS_OOT_BOW] > 0;
    case DC_ARROW_FIRE: return items[ITS_OOT_ARROW_FIRE] == ITEM_OOT_ARROW_FIRE;
    case DC_SPELL_FIRE: return (gOotExtraAmmo.spellMaskSlots[0] & 1) || items[ITS_OOT_SPELL_FIRE] == ITEM_OOT_SPELL_FIRE;
    case DC_HOOKSHOT: return gOotExtraItems.hookshot;
    case DC_HAMMER: return gOotExtraItems.gfsHammer & 1;
    case DC_MASK_GORON: return gOotExtraAmmo.spellMaskSlots[1] & 2;
    case DC_MASK_ZORA: return gOotExtraAmmo.spellMaskSlots[2] & 2;
    case DC_MASK_DEKU: return gOotExtraAmmo.spellMaskSlots[0] & 2;
    case DC_MASK_FIERCE_DEITY: return gOotExtraAmmo.spellMaskSlots[2] & 4;
    case DC_MASK_BLAST: return gOotExtraTrade.child & (1 << XITEM_OOT_CHILD_MASK_BLAST);
    case DC_SWORD_KOKIRI: return gSave.info.inventory.equipment.swords & 1;
    case DC_SWORD_MASTER: return gSave.info.inventory.equipment.swords & 2;
    case DC_SWORD_GORON: return gSave.info.inventory.equipment.swords & 4;
    case DC_SWORD_GREAT_FAIRY: return gOotExtraItems.gfsHammer & 2;
    case DC_SLINGSHOT: return items[ITS_OOT_SLINGSHOT] == ITEM_OOT_SLINGSHOT;
    case DC_SEEDS: return gSave.info.inventory.ammo[ITS_OOT_SLINGSHOT] > 0;
    case DC_BOOMERANG: return items[ITS_OOT_BOOMERANG] == ITEM_OOT_BOOMERANG;
    case DC_STRENGTH: return gSave.info.inventory.upgrades.strength;
    case DC_BUGS:
    case DC_FISH:
        for (int i = ITS_OOT_BOTTLE; i <= ITS_OOT_TRADE_CHILD; ++i)
            if (items[i] == (op == DC_BUGS ? ITEM_OOT_BUGS : ITEM_OOT_FISH))
                return 1;
        return 0;
    case DC_TIME_TRAVEL: return GetEventChk(EV_OOT_CHK_MASTER_SWORD_CHAMBER) && GetEventChk(EV_OOT_CHK_MASTER_SWORD_PULLED);
    case DC_OCARINA: return items[ITS_OOT_OCARINA] != ITEM_NONE;
    case DC_OCARINA_2: return items[ITS_OOT_OCARINA] == ITEM_OOT_OCARINA_TIME;
    case DC_BUTTON_A: return gSharedCustomSave.ocarinaButtonMaskOot & A_BUTTON;
    case DC_BUTTON_C_LEFT: return gSharedCustomSave.ocarinaButtonMaskOot & L_CBUTTONS;
    case DC_BUTTON_C_RIGHT: return gSharedCustomSave.ocarinaButtonMaskOot & R_CBUTTONS;
    case DC_BUTTON_C_UP: return gSharedCustomSave.ocarinaButtonMaskOot & U_CBUTTONS;
    case DC_BUTTON_C_DOWN: return gSharedCustomSave.ocarinaButtonMaskOot & D_CBUTTONS;
    case DC_SONG_ZELDA: return gSave.info.inventory.quest.songZelda;
    case DC_SONG_EPONA: return gSave.info.inventory.quest.songEpona;
    case DC_SONG_SARIA: return gSave.info.inventory.quest.songSaria;
    case DC_SONG_STORMS: return gSave.info.inventory.quest.songStorms;
    case DC_SONG_SUN: return gSave.info.inventory.quest.songSun;
    case DC_SONG_TIME: return gSave.info.inventory.quest.songTime;
    case DC_SONG_TP_FOREST: return gSave.info.inventory.quest.songTpForest;
    case DC_SONG_TP_FIRE: return gSave.info.inventory.quest.songTpFire;
    case DC_SONG_TP_WATER: return gSave.info.inventory.quest.songTpWater;
    case DC_SONG_TP_SPIRIT: return gSave.info.inventory.quest.songTpSpirit;
    case DC_SONG_TP_SHADOW: return gSave.info.inventory.quest.songTpShadow;
    case DC_SONG_TP_LIGHT: return gSave.info.inventory.quest.songTpLight;
    case DC_SONG_HEALING: return gCustomSave.hasSongHealing;
    case DC_SONG_SOARING: return gCustomSave.hasSongSoaring;
    case DC_SONG_AWAKENING: return gCustomSave.hasSongAwakening;
    case DC_SONG_GORON: return gCustomSave.hasSongGoron;
    case DC_SONG_GORON_HALF: return gCustomSave.hasSongGoronHalf;
    case DC_SONG_ZORA: return gCustomSave.hasSongZora;
    case DC_SONG_EMPTINESS: return gCustomSave.hasElegy;
    case DC_SONG_ORDER: return gCustomSave.hasSongOrder;
    case DC_WATER_LEVEL_LOW: return (gSharedCustomSave.dungeonControls & WATER_LOW) || Config_Flag(CFG_PRESET_WATER_LOW);
    case DC_WATER_LEVEL_MID: return (gSharedCustomSave.dungeonControls & WATER_MEDIUM) || Config_Flag(CFG_PRESET_WATER_MEDIUM);
#else
    case DC_ARROWS: return (gMmExtraItems.bowSlingshot & 1) && gSave.info.inventory.ammo[ITS_MM_BOW] > 0;
    case DC_ARROW_FIRE: return items[ITS_MM_ARROW_FIRE] == ITEM_MM_ARROW_FIRE;
    case DC_SPELL_FIRE: return gMmExtraTrade.trade1 & (1 << XITEM_MM_TRADE1_SPELL_FIRE);
    case DC_SPELL_WIND: return gMmExtraTrade.trade2 & (1 << XITEM_MM_TRADE2_SPELL_WIND);
    case DC_BOOTS_HOVER: return gMmExtraTrade.trade3 & (1 << XITEM_MM_TRADE3_BOOTS_HOVER);
    case DC_HOOKSHOT: return gMmExtraItems.hookshot;
    case DC_HOOKSHOT_2: return gMmExtraItems.hookshot & 2;
    case DC_HAMMER: return gMmExtraItems.hammerGFS & 2;
    case DC_MASK_GORON: return items[ITS_MM_MASK_GORON] == ITEM_MM_MASK_GORON;
    case DC_MASK_BLAST: return items[ITS_MM_MASK_BLAST] == ITEM_MM_MASK_BLAST;
    case DC_MASK_ADULT: return gMmExtraItems.fierceDeityAdult & 2;
    case DC_OCARINA: return items[ITS_MM_OCARINA] != ITEM_NONE;
    case DC_OCARINA_2: return items[ITS_MM_OCARINA] == ITEM_MM_OCARINA_OF_TIME;
    case DC_HOT_WATER:
        for (int i = ITS_MM_BOTTLE; i <= ITS_MM_BOTTLE6; ++i)
            if (items[i] == ITEM_MM_SPRING_WATER_HOT)
                return 1;
        return 0;
    case DC_SCARECROW: return gSave.info.scarecrowSpawnSongSet;
    case DC_GB_PIPE_RED: return Flags_GetSwitch(play, BAY_RED_1);
    case DC_GB_PIPE_RED2: return Flags_GetSwitch(play, BAY_RED_2);
#endif
    default: return 0;
    }
}

static int checkControl(PlayState* play, int control)
{
    const u8* code = gComboConfig.dungeonControls;
    int pc = code[control];
    u32 stack = 0;
    while (pc && pc < DC_SIZE)
    {
        int op = code[pc++];
        if (op == DC_END)
            return stack & 1;
        if (op & DC_OPERAND)
            stack = (stack << 1) | !!checkOperand(play, op & DC_OPERAND);
        if (op & DC_AND)
            stack = (stack >> 1) & (stack | ~1u);
        if (op & DC_OR)
            stack = (stack >> 1) | (stack & 1);
    }
    return 0;
}

#if defined(GAME_OOT)

int DungeonControls_HallFlag(int east)
{
    if (Config_IsMq(MQ_TEMPLE_FOREST))
        return east ? 0x18 : 0x13;
    return east ? 0x21 : 0x20;
}

static void trackSwitches(PlayState* play)
{
    syncMqPuzzles(play, 0);
    if (play->sceneId == SCE_OOT_TEMPLE_FIRE && Config_IsMq(MQ_TEMPLE_FIRE) && Flags_GetSwitch(play, 0x29))
        gSharedCustomSave.dungeonControls |= FIRE_LAVA_BRIDGE_OPEN;
    if (play->sceneId != SCE_OOT_TEMPLE_FOREST)
        return;

    if (Config_IsMq(MQ_TEMPLE_FOREST) && Flags_GetSwitch(play, 0x21))
        gSharedCustomSave.dungeonControls |= FOREST_WEB_BURNED;
    if (Flags_GetSwitch(play, 0x26))
        gSharedCustomSave.dungeonControls |= FOREST_WELL_DRAINED;

    for (int i = 0; i < 2; ++i)
    {
        int state = HALL_WEST_SET << i;
        if (Flags_GetSwitch(play, DungeonControls_HallFlag(i)))
            gSharedCustomSave.dungeonControls |= (HALL_WEST << i) | state;
        else
            gSharedCustomSave.dungeonControls &= ~state;
    }
}

void DungeonControls_LearnWater(int flag)
{
    if (flag >= 0x1c && flag <= 0x1e)
        gSharedCustomSave.dungeonControls |= WATER_LOW << (flag - 0x1c);
}

static int waterLevel(PlayState* play)
{
    if (Flags_GetSwitch(play, 0x1c)) return 0;
    if (Flags_GetSwitch(play, 0x1d)) return 1;
    return 2;
}

void DungeonControls_Get(PlayState* play, DungeonControls* controls)
{
    int learned = gSharedCustomSave.dungeonControls;
    if (play->sceneId == SCE_OOT_TEMPLE_WATER)
    {
        static const char* const names[] = { "Low", "Medium", "High" };
        int current = waterLevel(play);
        if (Config_Flag(CFG_PRESET_WATER_LOW)) learned |= WATER_LOW;
        if (Config_Flag(CFG_PRESET_WATER_MEDIUM)) learned |= WATER_MEDIUM;
        if (Config_Flag(CFG_PRESET_WATER_HIGH)) learned |= WATER_HIGH;
        controls->title = "Water Temple - Level";
        controls->note = Config_IsMq(MQ_TEMPLE_WATER) && (learned & 7) != 7 ? "High > Low > Med > High" : NULL;
        controls->toggle = 0;
        controls->count = 3;
        for (int i = 0; i < 3; ++i)
            controls->options[i] = (DungeonOption){ names[i], NULL,
                (learned & (WATER_LOW << i)) && checkControl(play, DC_WATER_LOW + i), i == current };
    }
    else
    {
        if (Config_Flag(CFG_PRESET_FOREST_WEST)) learned |= HALL_WEST;
        if (Config_Flag(CFG_PRESET_FOREST_EAST)) learned |= HALL_EAST;
        controls->title = "Forest Temple - Halls";
        controls->note = NULL;
        controls->toggle = 1;
        controls->count = 2;
        for (int i = 0; i < 2; ++i)
        {
            int twisted = !!Flags_GetSwitch(play, DungeonControls_HallFlag(i)) == i;
            controls->options[i] = (DungeonOption){ i ? "East hall" : "West hall",
                twisted ? "Twisted" : "Straight", (learned & (HALL_WEST << i)) && checkControl(play, DC_FOREST_WEST + i), 0 };
        }
    }
}

static void applyOption(PlayState* play, int index)
{
    if (play->sceneId == SCE_OOT_TEMPLE_WATER)
    {
        for (int i = 0; i < 3; ++i)
            setSwitch(play, 0x1c + i, i == index);
    }
    else
    {
        int flag = DungeonControls_HallFlag(index);
        setSwitch(play, flag, !Flags_GetSwitch(play, flag));
        trackSwitches(play);
    }
}
#else

static int redPipesActive(PlayState* play)
{
    return Flags_GetSwitch(play, BAY_RED_1) && Flags_GetSwitch(play, BAY_RED_2);
}

static int bayFlow(PlayState* play)
{
    int yellow = !Flags_GetSwitch(play, BAY_YELLOW);
    int red = redPipesActive(play) && Flags_GetSwitch(play, BAY_RED_VALVE);
    return yellow - red;
}

static void setBayFlow(PlayState* play, int reverse)
{
    setSwitch(play, BAY_RED_VALVE, reverse);
    setSwitch(play, BAY_YELLOW, reverse);
}

static void trackSwitches(PlayState* play)
{
    if (!DungeonControls_Available(play))
        return;
    if (play->sceneId == SCE_MM_TEMPLE_GREAT_BAY)
    {
        if (bayFlow(play) < 0)
            gSharedCustomSave.dungeonControls |= WHEEL_REVERSED;
    }
    else if (Flags_GetSwitch(play, PILLAR_UP))
    {
        gSharedCustomSave.dungeonControls |= PILLAR_RAISED;
    }
}

void DungeonControls_Get(PlayState* play, DungeonControls* controls)
{
    int learned = gSharedCustomSave.dungeonControls;
    if (play->sceneId == SCE_MM_TEMPLE_GREAT_BAY)
    {
        int flow = bayFlow(play);
        int unlocked = ((learned & WHEEL_REVERSED) || Config_Flag(CFG_PRESET_GB_WHEEL)) && checkControl(play, DC_GB_WHEEL);
        controls->title = "Great Bay - Water flow";
        controls->note = "Reverse the current";
        controls->toggle = 1;
        controls->count = 1;
        controls->options[0] = (DungeonOption){
            flow > 0 ? "Counterclockwise" : flow < 0 ? "Clockwise" : "Stopped",
            NULL, unlocked, 0 };
    }
    else
    {
        int raised = Flags_GetSwitch(play, PILLAR_UP);
        int unlocked = ((learned & PILLAR_RAISED) || Config_Flag(CFG_PRESET_SH_PILLAR)) && checkControl(play, DC_SH_PILLAR);
        controls->title = "Snowhead - Pillar";
        controls->note = "Lowering restores blocks";
        controls->toggle = 0;
        controls->count = 2;
        controls->options[0] = (DungeonOption){ "Lowered", NULL, unlocked, !raised };
        controls->options[1] = (DungeonOption){ "Raised", NULL, unlocked, raised };
    }
}

static void setPillar(PlayState* play, int raised)
{
    setSwitch(play, PILLAR_DOWN, !raised);
    setSwitch(play, PILLAR_UP, raised);
    if (!raised)
    {
        for (int i = 0; i < 4; ++i)
            ClearSwitchFlag(play, PILLAR_BLOCK + i);
    }
}

static void applyOption(PlayState* play, int index)
{
    if (play->sceneId == SCE_MM_TEMPLE_GREAT_BAY)
        setBayFlow(play, bayFlow(play) >= 0);
    else
        setPillar(play, index);
}
#endif

static void orientPassage(PlayState* play, u8 end)
{
    DungeonControls controls;
#if defined(GAME_OOT)
    if (play->sceneId != SCE_OOT_TEMPLE_FOREST || (end != 0x2b && end != 0x2d))
        return;
    int east = end == 0x2b;
    if (Flags_GetSwitch(play, DungeonControls_HallFlag(east)))
        return;
    DungeonControls_Get(play, &controls);
    if (controls.options[east].unlocked)
        applyOption(play, east);
#else
    static const s8 flow[] = { -1, -1, 1, 1, 0, 0, 1, -1, 1 };
    if (play->sceneId != SCE_MM_TEMPLE_GREAT_BAY || end < 0x14 || end > 0x25)
        return;
    int desired = flow[(end - 0x14) >> 1];
    if (end & 1)
        desired = -desired;
    if (!desired || bayFlow(play) == desired)
        return;
    DungeonControls_Get(play, &controls);
    if (controls.options[0].unlocked)
        setBayFlow(play, desired < 0);
#endif
}

int DungeonControls_Select(PlayState* play, int index)
{
    DungeonControls controls;
    if (!DungeonControls_Available(play) || sReload.state != RELOAD_NONE ||
        play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != 0 ||
        play->roomCtx.curRoom.num < 0)
        return 0;
    DungeonControls_Get(play, &controls);
    if (index < 0 || index >= controls.count || !controls.options[index].unlocked || controls.options[index].current)
        return 0;
#if defined(GAME_OOT)
    if (play->sceneId == SCE_OOT_TEMPLE_WATER && Config_IsMq(MQ_TEMPLE_WATER) &&
        index != (waterLevel(play) + 1) % 3 &&
        !(controls.options[0].unlocked && controls.options[1].unlocked && controls.options[2].unlocked))
        return 0;
#endif
    sReload.scene = play->sceneId;
    sReload.room = play->roomCtx.curRoom.num;
    sReload.index = index;
    sReload.state = RELOAD_UNPAUSE;
    return 1;
}

static void reloadRoom(PlayState* play)
{
#if defined(GAME_OOT)
    const OotRespawnData* entry = &gSaveContext.respawn[RESPAWN_MODE_DOWN];
    int movingRoom = sReload.scene == SCE_OOT_TEMPLE_FOREST && sReload.room == (sReload.index ? 20 : 19);
#else
    const RespawnData* entry = &gSaveContext.respawn[RESPAWN_MODE_DOWN];
    int movingRoom = sReload.scene == SCE_MM_TEMPLE_SNOWHEAD && sReload.room == 4;
#endif

    if (!movingRoom)
    {
        Play_SetupRespawnPoint(play, RESPAWN_MODE_RETURN, 0xdff);
        gSaveContext.respawnFlag = RESPAWN_MODE_RETURN + 1;
    }
    else if (entry->playerParams && entry->roomIndex == sReload.room && (u16)entry->entrance == gSave.entrance)
    {
        Play_SetRespawnData(play, RESPAWN_MODE_RETURN, gSave.entrance, sReload.room, 0xdff, &entry->pos, entry->yaw);
        gSaveContext.respawnFlag = RESPAWN_MODE_RETURN + 1;
    }
    else
    {
        gSaveContext.respawnFlag = 0;
    }
    gIsEntranceOverride = 0;
    comboTransition(play, gSave.entrance);
}

void DungeonControls_Update(PlayState* play)
{
    if (sReload.state == RELOAD_NONE)
    {
        trackSwitches(play);
        return;
    }
    if (sReload.state == RELOAD_TRANSITION)
        return;
    if (play->transitionTrigger != TRANS_TRIGGER_OFF || play->transitionMode != 0 ||
        play->sceneId != sReload.scene || play->roomCtx.curRoom.num != sReload.room)
    {
        sReload.state = RELOAD_NONE;
        return;
    }
    if (play->pauseCtx.state != 0)
    {
        play->state.input[0].press.button = START_BUTTON;
        return;
    }
    sReload.state = RELOAD_TRANSITION;
    reloadRoom(play);
}
