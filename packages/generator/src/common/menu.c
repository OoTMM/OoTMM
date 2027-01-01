#include <combo.h>
#include <combo/custom.h>
#include <combo/dungeon.h>
#include <combo/dungeon_controls.h>
#include <combo/entrance.h>
#include <combo/menu.h>
#include <combo/play.h>
#include <combo/text.h>
#include <combo/sr.h>
#include <combo/souls.h>
#include <combo/config.h>
#include <combo/global.h>
#include <combo/notes.h>
#if defined(GAME_MM)
# include <combo/mm/pause_menu.h>
#endif

#define VTX_COUNT 2048

#if defined(GAME_OOT)
# define SEG1        0x0a
# define SEG2        0x0b
#else
# define SEG1        0x09
# define SEG2        0x0a
#endif

#define SEG1_BASE   (SEG1 << 24)
#define SEG2_BASE   (SEG2 << 24)

#define LINES 9

static void drawMenuSoulsFrom(PlayState* play, const char* title,
                              const char* const* names, int soulBase, int mm, int offset);

#define OOT_ENEMY_SOULS_NATIVE (GI_OOT_SOUL_ENEMY_POE - GI_OOT_SOUL_ENEMY_STALFOS + 6)
#define MM_ENEMY_SOULS_NATIVE  (GI_MM_SOUL_ENEMY_POE - GI_MM_SOUL_ENEMY_OCTOROK + 10)

#define DD_OOT          0x00
#define DD_MM           0x01
#define DD_MISC         0x02
#define DD_MAP_COMPASS  0x04
#define DD_BOSS_KEY     0x08
#define DD_FAIRIES      0x10

#define CK_PTR(addr)    ((const char*)g.customKeep + (addr))

Vtx* gMenuVtx;
int  gMenuVtxTTL;

typedef struct
{
    const char* name;
    u8 id;
    s8 dungeonId;
    u8 flags;
}
DungeonDef;

typedef struct
{
    s8 keys;
    u8 fairies;
    u8 maxKeys;
    u8 map:1;
    u8 compass:1;
    u8 bossKey:1;
}
DungeonData;

static u32 kFairyColors[] = {
    0xba5084ff,
    0x45852bff,
    0x7f65ccff,
    0xc2c164ff,
    0xbc702dff,
};

static const DungeonDef kDungeonDefsOot[] = {
    { "Deku",           SCE_OOT_DEKU_TREE,              DUNGEONID_DEKU_TREE, DD_OOT | DD_MAP_COMPASS | DD_BOSS_KEY },
    { "Dodongo",        SCE_OOT_DODONGO_CAVERN,         DUNGEONID_DODONGOS_CAVERN, DD_OOT | DD_MAP_COMPASS | DD_BOSS_KEY },
    { "Jabu",           SCE_OOT_INSIDE_JABU_JABU,       DUNGEONID_JABU_JABU, DD_OOT | DD_MAP_COMPASS | DD_BOSS_KEY },
    { "Forest",         SCE_OOT_TEMPLE_FOREST,          DUNGEONID_TEMPLE_FOREST, DD_OOT | DD_MAP_COMPASS | DD_BOSS_KEY },
    { "Fire",           SCE_OOT_TEMPLE_FIRE,            DUNGEONID_TEMPLE_FIRE, DD_OOT | DD_MAP_COMPASS | DD_BOSS_KEY },
    { "Water",          SCE_OOT_TEMPLE_WATER,           DUNGEONID_TEMPLE_WATER, DD_OOT | DD_MAP_COMPASS | DD_BOSS_KEY },
    { "Shadow",         SCE_OOT_TEMPLE_SHADOW,          DUNGEONID_TEMPLE_SHADOW, DD_OOT | DD_MAP_COMPASS | DD_BOSS_KEY },
    { "Spirit",         SCE_OOT_TEMPLE_SPIRIT,          DUNGEONID_TEMPLE_SPIRIT, DD_OOT | DD_MAP_COMPASS | DD_BOSS_KEY },
    { "Well",           SCE_OOT_BOTTOM_OF_THE_WELL,     DUNGEONID_BOTTOM_OF_THE_WELL, DD_OOT | DD_MAP_COMPASS },
    { "Ice",            SCE_OOT_ICE_CAVERN,             DUNGEONID_ICE_CAVERN, DD_OOT | DD_MAP_COMPASS },
    { "Hideout",        SCE_OOT_THIEVES_HIDEOUT,        -1, DD_OOT },
    { "GTG",            SCE_OOT_GERUDO_TRAINING_GROUND, DUNGEONID_GERUDO_TRAINING_GROUNDS, DD_OOT },
    { "Ganon Castle",   SCE_OOT_INSIDE_GANON_CASTLE,    DUNGEONID_GANON_CASTLE, DD_OOT | DD_BOSS_KEY },
    { "Ganon Tower",    SCE_OOT_GANON_TOWER,            DUNGEONID_GANON_TOWER, DD_OOT },
    { "Chest Game",     SCE_OOT_TREASURE_SHOP,          -1, DD_OOT },
};

static const DungeonDef kDungeonDefsMm[] = {
    { "Woodfall",       0,                              DUNGEONID_TEMPLE_WOODFALL, DD_MM  | DD_MAP_COMPASS | DD_BOSS_KEY | DD_FAIRIES },
    { "Snowhead",       1,                              DUNGEONID_TEMPLE_SNOWHEAD, DD_MM  | DD_MAP_COMPASS | DD_BOSS_KEY | DD_FAIRIES },
    { "Great Bay",      2,                              DUNGEONID_TEMPLE_GREAT_BAY, DD_MM  | DD_MAP_COMPASS | DD_BOSS_KEY | DD_FAIRIES },
    { "Stone Tower",    3,                              DUNGEONID_TEMPLE_STONE_TOWER, DD_MM  | DD_MAP_COMPASS | DD_BOSS_KEY | DD_FAIRIES },
    { "Inv. Tower",     MM_KEY_POOL_IST,                DUNGEONID_TEMPLE_STONE_TOWER_INVERTED, DD_MM | DD_BOSS_KEY },
    { "Clock Town",     0,                              -1, DD_MISC },
};

static const DungeonDef kSideDungeonsMm[] = {
    { "Swamp House",   4, DUNGEONID_SPIDER_HOUSE_SWAMP, DD_MM },
    { "Ocean House",   5, DUNGEONID_SPIDER_HOUSE_OCEAN, DD_MM },
    { "Beneath Well",  6, DUNGEONID_BENEATH_THE_WELL, DD_MM },
    { "Ikana Castle",  7, DUNGEONID_IKANA_CASTLE, DD_MM },
    { "Secret Shrine", 8, DUNGEONID_SECRET_SHRINE, DD_MM },
};

static const DungeonDef* homeDefinition(int dungeon)
{
    for (int i = 0; i < ARRAY_COUNT(kSideDungeonsMm); ++i)
        if (kSideDungeonsMm[i].dungeonId == dungeon)
            return &kSideDungeonsMm[i];
    if (dungeon < 0)
        return NULL;
    for (int i = 0; i < ARRAY_COUNT(kDungeonDefsOot); ++i)
        if (kDungeonDefsOot[i].dungeonId == dungeon)
            return &kDungeonDefsOot[i];
    for (int i = 0; i < ARRAY_COUNT(kDungeonDefsMm); ++i)
        if (kDungeonDefsMm[i].dungeonId == dungeon)
            return &kDungeonDefsMm[i];
    return NULL;
}

int Menu_HomeKeys(int dungeon)
{
    const DungeonDef* def = homeDefinition(dungeon);
    if (!def)
        return -1;
    if (!(def->flags & DD_MM))
        return g.maxKeysOot[def->id] ? gOotSave.info.inventory.dungeonKeys[def->id] : -1;
    return g.maxKeysMm[def->id] ? *MmKeyCount(def->id) : -1;
}

#if defined(GAME_OOT)
# define MAP_INDEX gSaveContext.mapIndex
#else
# define MAP_INDEX gSaveContext.dungeonId2
#endif

int Menu_BeginDungeonMap(PlayState* play)
{
    const DungeonDef* def = homeDefinition(Door_RoomHome(play));
    int saved;
    int key = 0;

    if (!def || MAP_INDEX >= ARRAY_COUNT(gSave.info.inventory.dungeonItems))
        return -1;
    if (def->dungeonId == DUNGEONID_GANON_CASTLE || def->dungeonId == DUNGEONID_GANON_TOWER)
        key = gOotSave.info.inventory.dungeonItems[SCE_OOT_GANON_TOWER].bossKey;
    else if (def->flags & DD_BOSS_KEY)
    {
        if (def->flags & DD_MM)
            key = gMmSave.info.inventory.dungeonItems[def->id == MM_KEY_POOL_IST ? 3 : def->id].bossKey;
        else
            key = gOotSave.info.inventory.dungeonItems[def->id].bossKey;
    }
    int map;
    int compass;
    if (def->flags & DD_MM)
    {
        map = gMmSave.info.inventory.dungeonItems[def->id].map;
        compass = gMmSave.info.inventory.dungeonItems[def->id].compass;
    }
    else
    {
        map = gOotSave.info.inventory.dungeonItems[def->id].map;
        compass = gOotSave.info.inventory.dungeonItems[def->id].compass;
    }
    saved = gSave.info.inventory.dungeonItems[MAP_INDEX].bossKey |
        (gSave.info.inventory.dungeonItems[MAP_INDEX].map << 1) |
        (gSave.info.inventory.dungeonItems[MAP_INDEX].compass << 2);
    gSave.info.inventory.dungeonItems[MAP_INDEX].map = map;
    gSave.info.inventory.dungeonItems[MAP_INDEX].compass = compass;
    gSave.info.inventory.dungeonItems[MAP_INDEX].bossKey = key;
    return saved;
}

void Menu_EndDungeonMap(int saved)
{
    if (saved >= 0)
    {
        gSave.info.inventory.dungeonItems[MAP_INDEX].bossKey = saved & 1;
        gSave.info.inventory.dungeonItems[MAP_INDEX].map = (saved >> 1) & 1;
        gSave.info.inventory.dungeonItems[MAP_INDEX].compass = (saved >> 2) & 1;
    }
}

#undef MAP_INDEX

static const DungeonDef kDungeonDataTokens = { "Tokens", 1, -1, DD_MISC };
static const DungeonDef kDungeonDataTriforce = { "Triforce", 2, -1, DD_MISC };

static const DungeonDef kDungeonDefsCoins[] = {
    { "Red Coins",      3, -1, DD_MISC },
    { "Green Coins",    4, -1, DD_MISC },
    { "Blue Coins",     5, -1, DD_MISC },
    { "Yellow Coins",   6, -1, DD_MISC },
};

static const DungeonDef kDungeonDefClocks = { "Clocks", 7, -1, DD_MISC };

static const DungeonDef* gDungeonDefs[ARRAY_COUNT(kDungeonDefsOot) + ARRAY_COUNT(kDungeonDefsMm) +
    ARRAY_COUNT(kSideDungeonsMm) + 3 + ARRAY_COUNT(kDungeonDefsCoins)];
static int gDungeonDefCount = 0;

static void addDefs(const DungeonDef* defs, int count)
{
    for (int i = 0; i < count; ++i)
    {
        gDungeonDefs[gDungeonDefCount + i] = defs + i;
    }
    gDungeonDefCount += count;
}

static u8 gSongNotesOot[19] = {
    NOTES_SONG_OOT_ZELDA,
    NOTES_SONG_OOT_EPONA,
    NOTES_SONG_OOT_SARIA,
    NOTES_SONG_OOT_SUN,
    NOTES_SONG_OOT_TIME,
    NOTES_SONG_OOT_STORMS,
    NOTES_SONG_OOT_TP_FOREST,
    NOTES_SONG_OOT_TP_FIRE,
    NOTES_SONG_OOT_TP_WATER,
    NOTES_SONG_OOT_TP_SHADOW,
    NOTES_SONG_OOT_TP_SPIRIT,
    NOTES_SONG_OOT_TP_LIGHT,
};

static u8 gSongNotesCountOot;

static u8 gSongNotesMm[19] = {
    NOTES_SONG_MM_TIME,
    NOTES_SONG_MM_HEALING,
    NOTES_SONG_MM_EPONA,
    NOTES_SONG_MM_SOARING,
    NOTES_SONG_MM_STORMS,
    NOTES_SONG_MM_AWAKENING,
    NOTES_SONG_MM_GORON,
    NOTES_SONG_MM_ZORA,
    NOTES_SONG_MM_EMPTINESS,
    NOTES_SONG_MM_ORDER,
};

static u8 gSongNotesCountMm;

typedef struct
{
    u16 flag;
    u8 song;
} MenuSong;

static const MenuSong kExtraSongsMm[] = {
    { CFG_MM_SONG_ZELDA, NOTES_SONG_MM_ZELDA },
    { CFG_MM_SONG_SARIA, NOTES_SONG_MM_SARIA },
    { CFG_MM_SONG_SUN, NOTES_SONG_MM_SUN },
    { CFG_MM_SONG_TP_FOREST, NOTES_SONG_MM_TP_FOREST },
    { CFG_MM_SONG_TP_FIRE, NOTES_SONG_MM_TP_FIRE },
    { CFG_MM_SONG_TP_WATER, NOTES_SONG_MM_TP_WATER },
    { CFG_MM_SONG_TP_SPIRIT, NOTES_SONG_MM_TP_SPIRIT },
    { CFG_MM_SONG_TP_SHADOW, NOTES_SONG_MM_TP_SHADOW },
    { CFG_MM_SONG_TP_LIGHT, NOTES_SONG_MM_TP_LIGHT },
};

static const MenuSong kExtraSongsOot[] = {
    { CFG_OOT_SONG_HEALING, NOTES_SONG_OOT_HEALING },
    { CFG_OOT_SONG_SOARING, NOTES_SONG_OOT_SOARING },
    { CFG_OOT_SONG_AWAKENING, NOTES_SONG_OOT_AWAKENING },
    { CFG_OOT_SONG_GORON, NOTES_SONG_OOT_GORON },
    { CFG_OOT_SONG_ZORA, NOTES_SONG_OOT_ZORA },
    { CFG_OOT_SONG_EMPTINESS, NOTES_SONG_OOT_EMPTINESS },
    { CFG_OOT_SONG_ORDER, NOTES_SONG_OOT_ORDER },
};

static const char* kSongNames[] = {
    "Minuet of Forest", // NOTES_SONG_OOT_TP_FOREST
    "Bolero of Fire", // NOTES_SONG_OOT_TP_FIRE
    "Serenade of Water", // NOTES_SONG_OOT_TP_WATER
    "Requiem of Spirit", // NOTES_SONG_OOT_TP_SPIRIT
    "Nocturne of Shadow", // NOTES_SONG_OOT_TP_SHADOW
    "Prelude of Light", // NOTES_SONG_OOT_TP_LIGHT
    "Zelda's Lullaby", // NOTES_SONG_OOT_ZELDA
    "Epona's Song", // NOTES_SONG_OOT_EPONA
    "Saria's Song", // NOTES_SONG_OOT_SARIA
    "Sun's Song", // NOTES_SONG_OOT_SUN
    "Song of Time", // NOTES_SONG_OOT_TIME
    "Song of Storms", // NOTES_SONG_OOT_STORMS
    "Song of Healing", // NOTES_SONG_OOT_HEALING
    "Song of Soaring", // NOTES_SONG_OOT_SOARING
    "Sonata of Awakening", // NOTES_SONG_OOT_AWAKENING
    "Goron Lullaby", // NOTES_SONG_OOT_GORON
    "New Wave Bossa Nova", // NOTES_SONG_OOT_ZORA
    "Elegy of Emptiness", // NOTES_SONG_OOT_EMPTINESS
    "Oath to Order", // NOTES_SONG_OOT_ORDER
    "Sonata of Awakening", // NOTES_SONG_MM_AWAKENING
    "Goron's Lullaby", // NOTES_SONG_MM_GORON
    "New Wave Bossa Nova", // NOTES_SONG_MM_ZORA
    "Elegy of Emptiness", // NOTES_SONG_MM_EMPTINESS
    "Oath to Order", // NOTES_SONG_MM_ORDER
    "Song of Time", // NOTES_SONG_MM_TIME
    "Song of Healing", // NOTES_SONG_MM_HEALING
    "Epona's Song", // NOTES_SONG_MM_EPONA
    "Song of Soaring", // NOTES_SONG_MM_SOARING
    "Song of Storms", // NOTES_SONG_MM_STORMS
    "Minuet of Forest", // NOTES_SONG_MM_TP_FOREST
    "Bolero of Fire", // NOTES_SONG_MM_TP_FIRE
    "Serenade of Water", // NOTES_SONG_MM_TP_WATER
    "Requiem of Spirit", // NOTES_SONG_MM_TP_SPIRIT
    "Nocturne of Shadow", // NOTES_SONG_MM_TP_SHADOW
    "Prelude of Light", // NOTES_SONG_MM_TP_LIGHT
    "Zelda's Lullaby", // NOTES_SONG_MM_ZELDA
    "Saria's Song", // NOTES_SONG_MM_SARIA
    "Sun's Song", // NOTES_SONG_MM_SUN
};

static const char* kRustyKeysNamesOot[] = {
    "Market Treasure Chest Game",
    "Guard House",
    "Hyrule Castle Gatehouse",
    "Dog Lady House",
    "Back Alley House",
    "Bombchu Shop",
    "Mask Shop",
    "Market Bazaar",
    "Market Potion Shop",
    "Market Shooting Gallery",
    "Bombchu Bowling",
    "Lakeside Laboratory",
    "Fishing Pond",
    "Lon Lon Ranch Silo",
    "Lon Lon Ranch Stables",
    "Lon Lon Ranch House",
    "Malon's Room",
    "Kakariko Graveyard Hut",
    "Windmill",
    "Impa's House",
    "Carpenter's House",
    "Granny Potion Shop",
    "Kakariko Shooting Gallery",
    "House of Skulltula",
    "Kakariko Bazaar",
    "Kakariko Potion Shop",
    "Kakariko Potion Shop Back",
};

static const char* kRustyKeysNamesMm[] = {
    "Tourist Information",
    "Kotake's Potion Shop",
    "Post Office",
    "Swordsman's School",
    "Lottery",
    "Bomb Shop",
    "Trading Post",
    "Curiosity Shop",
    "Kafei's Hideout",
    "Clock Town Shooting Gallery",
    "Swamp Shooting Gallery",
    "Astral Observatory",
    "Mountain Smithy",
    "Music Box House",
    "Marine Research Lab",
    "Beneath the Graveyard",
    "Dampe's House",
    "Mayor's Residence",
    "Mayor's Residence Office",
    "Mayor's Residence Salon",
    "Mayor's Residence Bedroom",
    "Clock Town Chest Game",
    "Honey & Darling",
    "Milk Bar",
    "Doggy Racetrack",
    "Cucco Shack",
    "Romani Ranch House",
    "Romani Ranch Barn",
    "Romani Ranch Bedroom",
    "Zora Shop",
    "Japas' Room",
    "Tijo's Room",
    "Lulu's Room",
    "Evan's Room",
    "Stock Pot Inn",
    "Stock Pot Inn Roof",
    "Grandma's Room",
    "Stock Pot Inn Staff Room",
    "Stock Pot Inn Dormitory",
};

void menuInit()
{
    const int extraDungeons = Config_Flag(CFG_ER_DOORS_MIX_ROOMS) || Config_Flag(CFG_ER_DUNGEONS);
    gDungeonDefCount = 0;

    if (!Config_Flag(CFG_ONLY_MM))
        for (int i = 0; i < ARRAY_COUNT(kDungeonDefsOot); ++i)
            if (kDungeonDefsOot[i].id != SCE_OOT_GANON_TOWER || extraDungeons)
                addDefs(kDungeonDefsOot + i, 1);
    if (!Config_Flag(CFG_ONLY_OOT))
        for (int i = 0; i < ARRAY_COUNT(kDungeonDefsMm); ++i)
            if (kDungeonDefsMm[i].id != MM_KEY_POOL_IST || extraDungeons)
                addDefs(kDungeonDefsMm + i, 1);
    if (extraDungeons && !Config_Flag(CFG_ONLY_OOT))
        for (int i = 0; i < ARRAY_COUNT(kSideDungeonsMm); ++i)
            addDefs(kSideDungeonsMm + i, 1);
    addDefs(&kDungeonDataTokens, 1);

    if (Config_Flag(CFG_MM_CLOCKS))
        addDefs(&kDungeonDefClocks, 1);

    if (Config_Flag(CFG_GOAL_TRIFORCE) || Config_Flag(CFG_GOAL_TRIFORCE3))
        addDefs(&kDungeonDataTriforce, 1);

    for (int i = 0; i < 4; ++i)
    {
        if (gComboConfig.maxCoins[i])
            addDefs(kDungeonDefsCoins + i, 1);
    }

    gSongNotesCountMm = 10;
    for (int i = 0; i < ARRAY_COUNT(kExtraSongsMm); ++i)
        if (Config_Flag(kExtraSongsMm[i].flag))
            gSongNotesMm[gSongNotesCountMm++] = kExtraSongsMm[i].song;

    gSongNotesCountOot = 12;
    for (int i = 0; i < ARRAY_COUNT(kExtraSongsOot); ++i)
        if (Config_Flag(kExtraSongsOot[i].flag))
            gSongNotesOot[gSongNotesCountOot++] = kExtraSongsOot[i].song;
}

static const char* const kSoulsEnemyOot[] = {
    "Stalfos",
    "Octoroks",
    "Wallmasters",
    "Dodongos",
    "Keeses",
    "Tektites",
    "Leevers",
    "Peahats",
    "Lizalfos",
    "Gohma Larvae",
    "Shaboms",
    "Baby Dodongos",
    "Dark Link",
    "Biris",
    "Tailpasarans",
    "Parasites",
    "Skulltulas",
    "Torch Slugs",
    "Moblins",
    "Armos",
    "Deku Babas",
    "Deku Scrubs",
    "Bubbles",
    "Beamos",
    "Floormasters",
    "ReDeads/Gibdos",
    "Skullwalltulas",
    "Flare Dancers",
    "Dead Hands",
    "Shell Blades",
    "Like-Likes",
    "Spikes",
    "Anubis",
    "Iron Knuckles",
    "Skull Kids",
    "Flying Pots",
    "Freezards",
    "Stingers",
    "Wolfos",
    "Stalchildren",
    "Guays",
    "Gerudo Fighters",
    "Poes",
    "Dinolfos",
    "Arwing",
    "Baris",
    "Jabu Big Octos",
    "Them",
    "Bad Bats",
    "Bio Babas",
    "Boes",
    "Captain Keeta",
    "Chuchus",
    "Dexihands",
    "Dragonflies",
    "Eenos",
    "Eyegores",
    "Garo",
    "Gekkos",
    "Giant Bees",
    "Gomess",
    "Hiploops",
    "Nejirons",
    "Real Bombchu",
    "Skullfish",
    "Snappers",
    "Takkuri",
    "Warts",
    "Wizzrobes",
    "Moths",
    "Garahna",
    "Boss Remains",
    "Odolwa Bugs",
    "Swamp Big Octos",
};

static const char* const kSoulsBossOot[] = {
    "Queen Gohma",
    "King Dodongo",
    "Barinade",
    "Phantom Ganon",
    "Volvagia",
    "Morpha",
    "Bongo-Bongo",
    "Twinrova",
};

static const char* const kSoulsNpcOot[] = {
    "Saria",
    "Darunia",
    "Ruto",
    "King Zora",
    "Zelda",
    "Sheik",
    "Cucco Lady",
    "Carpenters",
    "Guru-Guru",
    "Mido",
    "Kokiri",
    "Kokiri Shopkeeper",
    "Hylian Guard",
    "Hylian Citizen",
    "Malon",
    "Talon",
    "Fishing Pond Owner",
    "Goron",
    "Medigoron",
    "Biggoron",
    "Child Goron",
    "Goron Shopkeeper",
    "Zora",
    "Zora Shopkeeper",
    "Bazaar Shopkeeper",
    "Bombchu Shopkeeper",
    "Potion Shopkeeper",
    "Bombchu Bowling Lady",
    "Chest Game Owner",
    "Shooting Gallery Owner",
    "Dampe",
    "Graveyard Kid",
    "Poe Collector",
    "Composer Bros.",
    "Lovers",
    "Astronomer",
    "Rooftop Man",
    "Bean Salesman",
    "Scientist",
    "Ingo",
    "Punk Boy",
    "Dog Lady",
    "Carpet Man",
    "Old Hag",
    "Beggar",
    "Gerudo Guards",
};

static const char* const kSoulsEnemyMm[] = {
    "Octoroks",
    "Wallmasters",
    "Dodongos",
    "Keeses",
    "Tektites",
    "Peahats",
    "Dinolfos",
    "Skulltulas",
    "Armos",
    "Deku Babas",
    "Deku Scrubs",
    "Bubbles",
    "Beamos",
    "ReDeads/Gibdos",
    "Skullwalltulas",
    "Shell Blades",
    "Like-Likes",
    "Iron Knuckles",
    "Freezards",
    "Wolfos",
    "Guays",
    "Flying Pots",
    "Floormasters",
    "Chuchus",
    "Deep Pythons",
    "Stalchildren",
    "Leevers",
    "Skullfish",
    "Dexihands",
    "Dragonflies",
    "Eenos",
    "Eyegores",
    "Hiploops",
    "Real Bombchu",
    "Takkuri",
    "Boes",
    "Nejirons",
    "Bio Babas",
    "Garo",
    "Wizzrobes",
    "Gomess",
    "Gekkos",
    "Bad Bats",
    "Snappers",
    "Warts",
    "Captain Keeta",
    "Pirate Fighters",
    "Poes",
    "Arwing",
    "Giant Bees",
    "Moths",
    "Garahna",
    "Shaboms",
    "Boss Remains",
    "Odolwa Bugs",
    "Swamp Big Octos",
    "Them",
    "Anubis",
    "Baby Dodongos",
    "Biris",
    "Baris",
    "Dark Link",
    "Dead Hands",
    "Flare Dancers",
    "Gohma Larvae",
    "Lizalfos",
    "Moblins",
    "Skull Kids",
    "Spikes",
    "Stalfos",
    "Stingers",
    "Tailpasarans",
    "Torch Slugs",
    "Jabu Big Octos",
};

static const char* const kSoulsBossMm[] = {
    "Odolwa",
    "Goht",
    "Gyorg",
    "Twinmold",
    "Igos",
};

static const char* const kSoulsNpcMm[] = {
    "Madame Aroma",
    "Town Archery Owner",
    "Swamp Archery Owner",
    "Goron",
    "Baby Goron",
    "Bombs Shopkeeper",
    "Bombers' Kids",
    "Deku Butler",
    "Clock Town Citizen",
    "Composer Bros",
    "Dampe",
    "Deku King",
    "Deku Princess",
    "Playground Scrubs",
    "Goron Elder",
    "Fisherman",
    "Goron Shopkeeper",
    "Honey & Darling",
    "Toto",
    "Lulu",
    "Zora Musicians",
    "Kafei",
    "Keaton",
    "Koume & Kotake",
    "Mayor Dotour",
    "Keg Trial Goron",
    "Biggoron",
    "Mr. Barten",
    "Astronomer",
    "Poe Hut Owner",
    "Blacksmiths",
    "Chest Game Lady",
    "Tingle",
    "Toilet Hand",
    "Trading Post Owner",
    "Part-Timer",
    "Zoras",
    "Zora Shopkeeper",
    "Romani/Cremia",
    "Bean Salesman",
    "Carpenters",
    "Anju",
    "Guru-Guru",
    "Marine Scientist",
    "Gorman & Bros.",
    "Grog",
    "Dog Lady",
    "Swordsman",
    "Anju\'s Grandmother",
    "Boat Cruise Man",
    "Banker",
    "Moon Children",
    "Pirate Guards"
};

static const char* const kSoulsAnimalOot[] = {
    "Cuccos",
    "Cows",
    "Dogs",
    "Butterflies",
};

static const char* const kSoulsAnimalMm[] = {
    "Cuccos",
    "Cows",
    "Dogs",
    "Butterflies",
};

static const char* const kSoulsMiscOot[] = {
    "Gold Skulltulas",
    "Business Scrubs",
};

static const char* const kSoulsMiscMm[] = {
    "Gold Skulltulas",
    "Business Scrubs",
};

static const Gfx kDlistQuadRGBA16_12x12[] = {
    gsDPPipeSync(),
    gsSPVertex(SEG1_BASE, 4, 0),
    gsDPTileSync(),
    gsDPLoadTextureTile(
        SEG2_BASE,
        G_IM_FMT_RGBA,
        G_IM_SIZ_16b,
        12, 12,
        0, 0,
        11, 11,
        0,
        G_TX_WRAP, G_TX_WRAP,
        G_TX_NOMASK, G_TX_NOMASK,
        G_TX_NOLOD, G_TX_NOLOD
    ),
    gsDPTileSync(),
    gsSP2Triangles(
        0, 2, 1, 0,
        0, 3, 2, 0
    ),
    gsSPEndDisplayList(),
};

static const Gfx kDlistQuadIA4_8x12[] = {
    gsDPPipeSync(),
    gsSPVertex(SEG1_BASE, 4, 0),
    gsDPTileSync(),
    gsDPLoadTextureTile_4b(
        SEG2_BASE,
        G_IM_FMT_IA,
        8, 12,
        0, 0,
        7, 11,
        0,
        G_TX_WRAP, G_TX_WRAP,
        G_TX_NOMASK, G_TX_NOMASK,
        G_TX_NOLOD, G_TX_NOLOD
    ),
    gsDPTileSync(),
    gsSP2Triangles(
        0, 2, 1, 0,
        0, 3, 2, 0
    ),
    gsSPEndDisplayList(),
};

static int digitCount(int v)
{
    if (v >= 100)
        return 3;
    if (v >= 10)
        return 2;
    return 1;
}

static void color4(u8* r, u8* g, u8* b, u8* a, u32 color)
{
    *r = (color >> 24) & 0xff;
    *g = (color >> 16) & 0xff;
    *b = (color >> 8) & 0xff;
    *a = color & 0xff;
}

static int gVtxBufferIndex;

static Vtx* vtxAlloc(PlayState* play, int count)
{
    Vtx* v;

    v = &gMenuVtx[gVtxBufferIndex];
    gVtxBufferIndex = (gVtxBufferIndex + count) % VTX_COUNT;

    return v;
}

static void drawBackground(PlayState* play, float x, float y, float w, float h)
{
    Vtx* v;

    int xx[4];
    int yy[4];

    v = vtxAlloc(play, 4);

    xx[0] = x;
    xx[1] = x + w;
    xx[2] = x + w;
    xx[3] = x;

    yy[0] = y;
    yy[1] = y;
    yy[2] = y - h;
    yy[3] = y - h;

    for (int i = 0; i < 4; ++i)
    {
        v[i].v.ob[0] = xx[i];
        v[i].v.ob[1] = yy[i];
        v[i].v.ob[2] = 0;
        v[i].v.tc[0] = 0;
        v[i].v.tc[1] = 0;
        v[i].v.flag = 0;
        v[i].v.cn[0] = 0x00;
        v[i].v.cn[1] = 0x00;
        v[i].v.cn[2] = 0x00;
        v[i].v.cn[3] = 0xff;
    }

    OPEN_DISPS(play->state.gfxCtx);
    gDPPipeSync(POLY_OPA_DISP++);
    gSPVertex(POLY_OPA_DISP++, (u32)v & 0xffffffff, 4, 0);
    gSP2Triangles(
        POLY_OPA_DISP++,
        0, 2, 1, 0,
        0, 3, 2, 0
    );
    CLOSE_DISPS();
}

static void drawTexIA4_8x12(PlayState* play, const void* texPtr, float x, float y)
{
    Vtx* v;
    int xx[4];
    int yy[4];
    int txx[4];
    int tyy[4];

    v = vtxAlloc(play, 4);

    xx[0] = x;
    xx[1] = x + 8;
    xx[2] = x + 8;
    xx[3] = x;

    yy[0] = y;
    yy[1] = y;
    yy[2] = y - 12;
    yy[3] = y - 12;

    txx[0] = 0;
    txx[1] = 8 * 32;
    txx[2] = 8 * 32;
    txx[3] = 0;

    tyy[0] = 0;
    tyy[1] = 0;
    tyy[2] = 12 * 32;
    tyy[3] = 12 * 32;

    for (int i = 0; i < 4; ++i)
    {
        v[i].v.ob[0] = xx[i];
        v[i].v.ob[1] = yy[i];
        v[i].v.ob[2] = 0;
        v[i].v.tc[0] = txx[i];
        v[i].v.tc[1] = tyy[i];
        v[i].v.flag = 0;
        v[i].v.cn[0] = 0xff;
        v[i].v.cn[1] = 0xff;
        v[i].v.cn[2] = 0xff;
        v[i].v.cn[3] = 0xff;
    }

    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, SEG1, v);
    gSPSegment(POLY_OPA_DISP++, SEG2, texPtr);
    gSPDisplayList(POLY_OPA_DISP++, (u32)kDlistQuadIA4_8x12 & 0xffffff);
    CLOSE_DISPS();
}

static void drawTexRGBA16_12x12(PlayState* play, const void* texPtr, float x, float y)
{
    Vtx* v;
    int xx[4];
    int yy[4];
    int txx[4];
    int tyy[4];

    v = vtxAlloc(play, 4);

    xx[0] = x;
    xx[1] = x + 12;
    xx[2] = x + 12;
    xx[3] = x;

    yy[0] = y;
    yy[1] = y;
    yy[2] = y - 12;
    yy[3] = y - 12;

    txx[0] = 0;
    txx[1] = 12 * 32;
    txx[2] = 12 * 32;
    txx[3] = 0;

    tyy[0] = 0;
    tyy[1] = 0;
    tyy[2] = 12 * 32;
    tyy[3] = 12 * 32;

    for (int i = 0; i < 4; ++i)
    {
        v[i].v.ob[0] = xx[i];
        v[i].v.ob[1] = yy[i];
        v[i].v.ob[2] = 0;
        v[i].v.tc[0] = txx[i];
        v[i].v.tc[1] = tyy[i];
        v[i].v.flag = 0;
        v[i].v.cn[0] = 0xff;
        v[i].v.cn[1] = 0xff;
        v[i].v.cn[2] = 0xff;
        v[i].v.cn[3] = 0xff;
    }

    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, SEG1, v);
    gSPSegment(POLY_OPA_DISP++, SEG2, texPtr);
    gSPDisplayList(POLY_OPA_DISP++, (u32)kDlistQuadRGBA16_12x12 & 0xffffff);
    CLOSE_DISPS();
}

static void printChar(PlayState* play, char c, float x, float y)
{
    drawTexIA4_8x12(play, CK_PTR(CUSTOM_KEEP_FONT + (c - ' ') * 0x30), x, y);
}

static void printStr(PlayState* play, const char* str, float x, float y)
{
    int i;
    char c;

    i = 0;
    for (;;)
    {
        c = str[i++];
        if (!c)
            break;
        printChar(play, c, x + 8 * i, y);
    }
}

static void printDigit(PlayState* play, int digit, float x, float y)
{
    printChar(play, '0' + digit, x, y);
}

static void printNum(PlayState* play, int num, int max, int digits, float x, float y, int showMax)
{
    int d;
    int denum;
    int zero;

    if (num == 0)
    {
        x += 8.f * (digits - 1);
        printDigit(play, 0, x, y);
        x += 8.f;
    }
    else
    {
        denum = 1;
        for (int i = 1; i < digits; ++i)
            denum *= 10;
        zero = 0;
        while (denum)
        {
            d = (num / denum) % 10;
            if (d || zero)
            {
                printDigit(play, d, x, y);
                zero = 1;
            }
            denum /= 10;
            x += 8.f;
        }
    }

    if (showMax)
    {
        printChar(play, '/', x, y);
        x += 8.f;
        printNum(play, max, max, digits, x, y, 0);
    }
}

static void printChecks(PlayState* play, int collected, int total, float right, float y)
{
    int digits = total >= 1000 ? 4 : digitCount(total);
    printNum(play, collected, total, digits, right - (2 * digits + 1) * 8, y, 1);
}

static void printAreaChecks(PlayState* play, int collected, int total, float right, float y)
{
    OPEN_DISPS(play->state.gfxCtx);
    if (total > 0 && collected == total)
    {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 100, 255, 120, 255);
    }
    else
    {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 100, 220, 255, 255);
    }
    CLOSE_DISPS();
    printChecks(play, collected, total, right, y);
}

static void printNumColored(PlayState* play, int num, int max, int digits, float x, float y, int showMax)
{
    u8 r;
    u8 g;
    u8 b;

    if (num <= 0)
    {
        r = 127;
        g = 127;
        b = 127;
    }
    else if (num >= max)
    {
        r = 200;
        g = 100;
        b = 100;
    }
    else
    {
        r = 255;
        g = 255;
        b = 255;
    }
    OPEN_DISPS(play->state.gfxCtx);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, r, g, b, 255);
    CLOSE_DISPS();

    printNum(play, num, max, digits, x, y, showMax);
}

static void dungeonDataOot(DungeonData* out, const DungeonDef* def)
{
    out->maxKeys = g.maxKeysOot[def->id];
    out->keys = gOotSave.info.inventory.dungeonItems[def->id].maxKeys;
    out->fairies = 0;
    out->map = gOotSave.info.inventory.dungeonItems[def->id].map;
    out->compass = gOotSave.info.inventory.dungeonItems[def->id].compass;
    if (def->id == SCE_OOT_INSIDE_GANON_CASTLE)
        out->bossKey = gOotSave.info.inventory.dungeonItems[SCE_OOT_GANON_TOWER].bossKey;
    else
        out->bossKey = gOotSave.info.inventory.dungeonItems[def->id].bossKey;
}

static void dungeonDataMm(DungeonData* out, const DungeonDef* def)
{
    out->maxKeys = g.maxKeysMm[def->id];
    out->keys = gMmSave.info.inventory.dungeonItems[def->id].maxKeys;
    out->bossKey = gMmSave.info.inventory.dungeonItems[def->id].bossKey;
    if (def->id == MM_KEY_POOL_IST)
        out->bossKey = Config_Flag(CFG_ER_DOORS_MIX_ROOMS) && gMmSave.info.inventory.dungeonItems[3].bossKey;
    else if (def->dungeonId == DUNGEONID_TEMPLE_STONE_TOWER && Config_Flag(CFG_ER_DOORS_MIX_ROOMS))
        out->bossKey = 0;
    out->fairies = gMmSave.info.inventory.strayFairies[def->id];
    out->map = gMmSave.info.inventory.dungeonItems[def->id].map;
    out->compass = gMmSave.info.inventory.dungeonItems[def->id].compass;
}

static void printDungeonSilverRupees(PlayState* play, float x, float y, int srBase, int srCount)
{
    const ComboSilverRupeeData* data;
    int sr;
    int digits;
    int count;

    if (gSilverRupeeData[srBase].count == 0)
        return;

    OPEN_DISPS(play->state.gfxCtx);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
    drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_RUPEE), x, y);
    x += 12.f;

    for (int i = 0; i < srCount; ++i)
    {
        sr = srBase + i;
        data = gSilverRupeeData + sr;
        if (data->count == 0)
            continue;
        digits = digitCount(data->count);
        count = SilverRupees_GetCount(sr);
        printNumColored(play, count, data->count, digits, x, y, 0);
        x += 8.f * digits + 2.f;
    }
    CLOSE_DISPS();
}

static void printSongNote(PlayState* play, int offset, u8 note)
{
    float x;
    float y;
    u8 count;
    u8 max;

    x = -110.f;
    y = 42.f - 12.f * offset;
    count = gSharedCustomSave.notes[note];
    max = kMaxSongNotes[note];

    OPEN_DISPS(play->state.gfxCtx);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
    printStr(play, kSongNames[note], x, y);
    if (count == 0)
    {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 127, 127, 127, 255);
    }
    else if (count >= max)
    {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 200, 100, 100, 255);
    }
    printNum(play, count, max, 1, x + 8.f * 24, y, 0);
    CLOSE_DISPS();
}

static void drawMenuSouls(PlayState* play, const char* title, const char* const* names, int soulBase, int mm)
{
    drawMenuSoulsFrom(play, title, names, soulBase, mm, 0);
}


static void printBitmap(PlayState* play, int index, const char* str, int bit)
{
    float x;
    float y;

    x = -110.f;
    y = 42.f - 12 * index;

    OPEN_DISPS(play->state.gfxCtx);
    if (bit)
    {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
    }
    else
    {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 70, 70, 70, 255);
    }
    printStr(play, str, x, y);
    CLOSE_DISPS();
}

static void printSoul(PlayState* play, const char* const* names, int soulBase, int base, int index, int mm)
{
    const char* name;
    float x;
    float y;
    int id;
    int hasSoul;

    id = base + index;
    int gi = soulBase + id;
    if (names == kSoulsEnemyOot && id > GI_OOT_SOUL_ENEMY_POE - GI_OOT_SOUL_ENEMY_STALFOS)
    {
        static const s16 extra[] = {
            GI_OOT_SOUL_ENEMY_DINOLFOS,
            GI_OOT_SOUL_ENEMY_ARWING,
            GI_OOT_SOUL_ENEMY_BARI,
            GI_OOT_SOUL_ENEMY_JABU_BIG_OCTO,
            GI_OOT_SOUL_ENEMY_ALIEN,
            GI_OOT_SOUL_ENEMY_BAD_BAT,
            GI_OOT_SOUL_ENEMY_BIO_BABA,
            GI_OOT_SOUL_ENEMY_BOE,
            GI_OOT_SOUL_ENEMY_CAPTAIN_KEETA,
            GI_OOT_SOUL_ENEMY_CHUCHU,
            GI_OOT_SOUL_ENEMY_DEXIHAND,
            GI_OOT_SOUL_ENEMY_DRAGONFLY,
            GI_OOT_SOUL_ENEMY_EENO,
            GI_OOT_SOUL_ENEMY_EYEGORE,
            GI_OOT_SOUL_ENEMY_GARO,
            GI_OOT_SOUL_ENEMY_GEKKO,
            GI_OOT_SOUL_ENEMY_GIANT_BEE,
            GI_OOT_SOUL_ENEMY_GOMESS,
            GI_OOT_SOUL_ENEMY_HIPLOOP,
            GI_OOT_SOUL_ENEMY_NEJIRON,
            GI_OOT_SOUL_ENEMY_REAL_BOMBCHU,
            GI_OOT_SOUL_ENEMY_SKULLFISH,
            GI_OOT_SOUL_ENEMY_SNAPPER,
            GI_OOT_SOUL_ENEMY_TAKKURI,
            GI_OOT_SOUL_ENEMY_WART,
            GI_OOT_SOUL_ENEMY_WIZZROBE,
            GI_OOT_SOUL_ENEMY_MOTH,
            GI_OOT_SOUL_ENEMY_GARAHNA,
            GI_OOT_SOUL_ENEMY_BOSS_REMAINS,
            GI_OOT_SOUL_ENEMY_ODOLWA_BUG,
            GI_OOT_SOUL_ENEMY_SWAMP_BIG_OCTO,
        };
        enum { kOotSoulMenuCountOk = 1 / (ARRAY_COUNT(kSoulsEnemyOot) ==
            (GI_OOT_SOUL_ENEMY_POE - GI_OOT_SOUL_ENEMY_STALFOS + 1) + ARRAY_COUNT(extra)) };
        gi = extra[id - (GI_OOT_SOUL_ENEMY_POE - GI_OOT_SOUL_ENEMY_STALFOS + 1)];
    }
    else if (names == kSoulsEnemyMm && id > GI_MM_SOUL_ENEMY_POE - GI_MM_SOUL_ENEMY_OCTOROK)
    {
        static const s16 extra[] = {
            GI_MM_SOUL_ENEMY_ARWING,
            GI_MM_SOUL_ENEMY_GIANT_BEE,
            GI_MM_SOUL_ENEMY_MOTH,
            GI_MM_SOUL_ENEMY_GARAHNA,
            GI_MM_SOUL_ENEMY_SHABOM,
            GI_MM_SOUL_ENEMY_BOSS_REMAINS,
            GI_MM_SOUL_ENEMY_ODOLWA_BUG,
            GI_MM_SOUL_ENEMY_SWAMP_BIG_OCTO,
            GI_MM_SOUL_ENEMY_ALIEN,
            GI_MM_SOUL_ENEMY_ANUBIS,
            GI_MM_SOUL_ENEMY_BABY_DODONGO,
            GI_MM_SOUL_ENEMY_BIRI,
            GI_MM_SOUL_ENEMY_BARI,
            GI_MM_SOUL_ENEMY_DARK_LINK,
            GI_MM_SOUL_ENEMY_DEAD_HAND,
            GI_MM_SOUL_ENEMY_FLARE_DANCER,
            GI_MM_SOUL_ENEMY_GOHMA_LARVA,
            GI_MM_SOUL_ENEMY_LIZALFOS,
            GI_MM_SOUL_ENEMY_MOBLIN,
            GI_MM_SOUL_ENEMY_SKULL_KID,
            GI_MM_SOUL_ENEMY_SPIKE,
            GI_MM_SOUL_ENEMY_STALFOS,
            GI_MM_SOUL_ENEMY_STINGER,
            GI_MM_SOUL_ENEMY_TAILPASARN,
            GI_MM_SOUL_ENEMY_TORCH_SLUG,
            GI_MM_SOUL_ENEMY_JABU_BIG_OCTO,
        };
        enum { kMmSoulMenuCountOk = 1 / (ARRAY_COUNT(kSoulsEnemyMm) ==
            (GI_MM_SOUL_ENEMY_POE - GI_MM_SOUL_ENEMY_OCTOROK + 1) + ARRAY_COUNT(extra)) };
        gi = extra[id - (GI_MM_SOUL_ENEMY_POE - GI_MM_SOUL_ENEMY_OCTOROK + 1)];
    }
    hasSoul = mm ? comboHasSoulMm(gi) : comboHasSoulOot(gi);
    name = names[id];
    x = -110.f;
    y = 42.f - 12 * index;

    OPEN_DISPS(play->state.gfxCtx);
    if (hasSoul)
    {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
    }
    else
    {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 70, 70, 70, 255);
    }
    printStr(play, name, x, y);
    CLOSE_DISPS();
}

static void printMoonSun(PlayState* play, float x, float y, int isNight)
{
    u32 icon;
    u8 id;
    u8 alpha;

    icon = isNight ? CUSTOM_KEEP_SMALL_ICON_MOON : CUSTOM_KEEP_SMALL_ICON_SUN;

    OPEN_DISPS(play->state.gfxCtx);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
    drawTexRGBA16_12x12(play, CK_PTR(icon), x, y);
    for (int i = 0; i < 3; ++i)
    {
        id = (isNight ? 1 : 0) + 2 * i;
        if (gSharedCustomSave.mm.halfDays & (1 << id))
            alpha = 255;
        else
            alpha = 70;
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, alpha);
        printDigit(play, i + 1, x + 12.f + 8.f * i, y);
    }
    CLOSE_DISPS();
}

static void printDungeonData(PlayState* play, int base, int index)
{
    const DungeonDef* def;
    DungeonData data;
    int triforceMax;
    int triforceDigits;
    int srBase;
    int srCount;
    float x;
    float y;
    float offX;
    u8 cr;
    u8 cg;
    u8 cb;
    u8 ca;

    triforceMax = Config_Flag(CFG_GOAL_TRIFORCE3) ? 3 : (gOotExtraFlags.triforceWin ? gComboConfig.triforcePieces : gComboConfig.triforceGoal);
    triforceDigits = digitCount(triforceMax);

    OPEN_DISPS(play->state.gfxCtx);
    def = gDungeonDefs[base + index];
    offX = 0.f;
    if (Config_Flag(CFG_OOT_SILVER_RUPEE_SHUFFLE) && def->flags & DD_OOT)
        offX = -30.f;

    switch (base + index)
    {
    case 1:
        srBase = SR_DC;
        srCount = 1;
        break;
    case 6:
        srBase = SR_SHADOW1;
        srCount = 4;
        break;
    case 7:
        srBase = SR_SPIRIT1;
        srCount = 3;
        break;
    case 8:
        srBase = SR_BOTW;
        srCount = 1;
        break;
    case 9:
        srBase = SR_IC1;
        srCount = 2;
        break;
    case 11:
        srBase = SR_GTG1;
        srCount = 3;
        break;
    case 12:
        srBase = SR_GANON1;
        srCount = 4;
        break;
    default:
        srBase = -1;
        srCount = 0;
        break;
    }

    x = -94.f;
    y = 42.f - 12 * index;
    int dungeon = def->dungeonId == DUNGEONID_TEMPLE_STONE_TOWER_INVERTED ? DUNGEONID_TEMPLE_STONE_TOWER : def->dungeonId;
    if (dungeon != -1 && gComboConfig.preCompleted & (1 << dungeon))
    {
        cr = 0x3f;
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cr, cr, cr, 255);
        printStr(play, def->name, x, y);
        cr = 0xff;
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cr, cr, cr, 255);
    }
    else
    {
        cr = 0xff;
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cr, cr, cr, 255);
        printStr(play, def->name, x, y);
    }
    x += offX;
    if (def->flags & DD_MISC)
    {
        switch (def->id)
        {
        case 0:
            /* Town Fairy */
            color4(&cr, &cg, &cb, &ca, kFairyColors[4]);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cr, cg, cb, ca);
            drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_FAIRY), x + 174.f, y);
            printNumColored(play, !!MM_GET_EVENT_WEEK(EV_MM_WEEK_TOWN_FAIRY), 1, 2, x + 186.f, y, 0);
            break;
        case 1:
            if (!Config_Flag(CFG_ONLY_MM))
            {
                /* OoT skulls */
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 0, 255);
                drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_SKULL), x + 104.f, y);
                printNumColored(play, gOotSave.info.inventory.goldTokens, 100, 3, x + 116.f, y, 0);
            }

            if (!Config_Flag(CFG_ONLY_OOT))
            {
                /* MM skulls - swamp */
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 255, 0, 255);
                drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_SKULL), x + 144.f, y);
                printNumColored(play, gMmSave.info.skullCountSwamp, 30, 2, x + 156.f, y, 0);

                /* MM skulls - ocean */
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 255, 255);
                drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_SKULL), x + 184.f, y);
                printNumColored(play, gMmSave.info.skullCountOcean, 30, 2, x + 196.f, y, 0);
            }
            break;
        case 2:
            /* Triforce */
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
            drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_TRIFORCE), x + 104.f, y);
            printNumColored(play, gSharedCustomSave.triforcePieces, triforceMax, triforceDigits, x + 116.f, y, 1);
            break;
        case 3:
            /* Red Coins */
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 0, 0, 255);
            drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_COIN), x + 104.f, y);
            printNumColored(play, gSharedCustomSave.coins[0], gComboConfig.maxCoins[0], digitCount(gComboConfig.maxCoins[0]), x + 116.f, y, 1);
            break;
        case 4:
            /* Green Coins */
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 255, 0, 255);
            drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_COIN), x + 104.f, y);
            printNumColored(play, gSharedCustomSave.coins[1], gComboConfig.maxCoins[1], digitCount(gComboConfig.maxCoins[1]), x + 116.f, y, 1);
            break;
        case 5:
            /* Blue Coins */
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 255, 255);
            drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_COIN), x + 104.f, y);
            printNumColored(play, gSharedCustomSave.coins[2], gComboConfig.maxCoins[2], digitCount(gComboConfig.maxCoins[2]), x + 116.f, y, 1);
            break;
        case 6:
            /* Yellow Coins */
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 0, 255);
            drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_COIN), x + 104.f, y);
            printNumColored(play, gSharedCustomSave.coins[3], gComboConfig.maxCoins[3], digitCount(gComboConfig.maxCoins[3]), x + 116.f, y, 1);
            break;
        case 7:
            /* Clocks */
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
            printMoonSun(play, x + 110.f, y, 0);
            printMoonSun(play, x + 170.f, y, 1);
            break;
        }
    }
    else
    {
        if (def->flags & DD_MM)
            dungeonDataMm(&data, def);
        else
            dungeonDataOot(&data, def);
        if ((def->flags & DD_MAP_COMPASS) || (def->dungeonId >= 0 && (Config_Flag(CFG_ER_DOORS_MIX_ROOMS) || Config_Flag(CFG_ER_DUNGEONS))))
        {
            if (data.map)
                drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_MAP), x + 104.f, y);
            if (data.compass)
            {
                drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_COMPASS), x + 116.f, y);
                printAreaChecks(play, gSharedCustomSave.dungeonCollected[def->dungeonId],
                                gComboConfig.dungeonChecks[def->dungeonId], -94.f, y);
                gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
            }
        }
        if ((def->flags & DD_BOSS_KEY) && data.bossKey)
        {
            drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_BOSS_KEY), x + 128.f, y);
        }
        if (data.maxKeys)
        {
            drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_KEY), x + 144.f, y);
            printNumColored(play, data.keys, data.maxKeys, data.maxKeys >= 10 ? 2 : 1, x + 156.f, y, 0);
        }
        if (def->flags & DD_FAIRIES)
        {
            color4(&cr, &cg, &cb, &ca, kFairyColors[def->id]);
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cr, cg, cb, ca);
            drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_FAIRY), x + 174.f, y);
            printNumColored(play, data.fairies, gComboConfig.strayFairyRewardCount, 2, x + 186.f, y, 0);
        }

        if (Config_Flag(CFG_OOT_SILVER_RUPEE_SHUFFLE) && srBase != -1)
            printDungeonSilverRupees(play, x + 173.f, y, srBase, srCount);
    }
    CLOSE_DISPS();
}

static void movePageCursor(PlayState* play, s16 side)
{
    PauseContext* pause = &play->pauseCtx;
    if (!pause->cursorSpecialPos)
    {
#if defined(GAME_OOT)
        void (*moveTo)(PlayState*, u16) = OverlayAddr(0x8081f184);
#else
        void (*moveTo)(PlayState*, s16) = OverlayAddr(0x80821984);
#endif
        moveTo(play, side);
    }
    else if (pause->cursorSpecialPos != side)
    {
#if defined(GAME_OOT)
        pause->cursorSpecialPos = 0;
        pause->nameDisplayTimer = 0;
        PlaySound(0x4809);
#else
        void (*moveFrom)(PlayState*) = OverlayAddr(0x80821a04);
        moveFrom(play);
#endif
    }
}

static void updateControls(PlayState* play, int direction)
{
    DungeonControls controls;

    if (direction)
    {
        DungeonControls_Get(play, &controls);
        if (controls.count > 1)
        {
            g.menuCursor = (g.menuCursor + direction + controls.count) % controls.count;
            PlaySound(0x4809);
        }
    }
    if (play->state.input[0].press.button & A_BUTTON)
        PlaySound(DungeonControls_Select(play, g.menuCursor) ? 0x4809 : 0x4806);
}

static const struct
{
    u16 flag;
    u16 shared;
    u16 required;
    u16 count;
}
kMenuPages[] = {
    [MENU_SOULS_OOT_ENEMY]   = { CFG_OOT_SOULS_ENEMY, CFG_SHARED_SOULS_ENEMY, 0, OOT_ENEMY_SOULS_NATIVE },
    [MENU_SOULS_OOT_FOREIGN] = { CFG_OOT_SOULS_ENEMY, CFG_SHARED_SOULS_ENEMY, CFG_OOT_CROSS_GAME_ENEMIES, ARRAY_COUNT(kSoulsEnemyOot) - OOT_ENEMY_SOULS_NATIVE },
    [MENU_SOULS_OOT_BOSS]    = { CFG_OOT_SOULS_BOSS, 0, 0, ARRAY_COUNT(kSoulsBossOot) },
    [MENU_SOULS_OOT_NPC]     = { CFG_OOT_SOULS_NPC, CFG_SHARED_SOULS_NPC, 0, ARRAY_COUNT(kSoulsNpcOot) },
    [MENU_SOULS_OOT_ANIMAL]  = { CFG_OOT_SOULS_ANIMAL, CFG_SHARED_SOULS_ANIMAL, 0, ARRAY_COUNT(kSoulsAnimalOot) },
    [MENU_SOULS_OOT_MISC]    = { CFG_OOT_SOULS_MISC, CFG_SHARED_SOULS_MISC, 0, ARRAY_COUNT(kSoulsMiscOot) },
    [MENU_SOULS_MM_ENEMY]    = { CFG_MM_SOULS_ENEMY, CFG_SHARED_SOULS_ENEMY, 0, MM_ENEMY_SOULS_NATIVE },
    [MENU_SOULS_MM_FOREIGN]  = { CFG_MM_SOULS_ENEMY, CFG_SHARED_SOULS_ENEMY, CFG_MM_CROSS_GAME_ENEMIES, ARRAY_COUNT(kSoulsEnemyMm) - MM_ENEMY_SOULS_NATIVE },
    [MENU_SOULS_MM_BOSS]     = { CFG_MM_SOULS_BOSS, 0, 0, ARRAY_COUNT(kSoulsBossMm) },
    [MENU_SOULS_MM_NPC]      = { CFG_MM_SOULS_NPC, CFG_SHARED_SOULS_NPC, 0, ARRAY_COUNT(kSoulsNpcMm) },
    [MENU_SOULS_MM_ANIMAL]   = { CFG_MM_SOULS_ANIMAL, CFG_SHARED_SOULS_ANIMAL, 0, ARRAY_COUNT(kSoulsAnimalMm) },
    [MENU_SOULS_MM_MISC]     = { CFG_MM_SOULS_MISC, CFG_SHARED_SOULS_MISC, 0, ARRAY_COUNT(kSoulsMiscMm) },
    [MENU_RUSTY_KEYS_OOT]    = { CFG_OOT_RUSTY_KEYS, 0, 0, ARRAY_COUNT(kRustyKeysNamesOot) },
    [MENU_RUSTY_KEYS_MM]     = { CFG_MM_RUSTY_KEYS, 0, 0, ARRAY_COUNT(kRustyKeysNamesMm) },
};

void comboMenuUpdate(PlayState* play)
{
    PauseContext* pause = &play->pauseCtx;

    switch (g.menuScreen)
    {
    case MENU_INFO:
        g.menuCursorMax = gDungeonDefCount;
        break;
    case MENU_SONG_NOTES_OOT:
        g.menuCursorMax = gSongNotesCountOot;
        break;
    case MENU_SONG_NOTES_MM:
        g.menuCursorMax = gSongNotesCountMm;
        break;
    default:
        if (g.menuScreen < ARRAY_COUNT(kMenuPages))
            g.menuCursorMax = kMenuPages[g.menuScreen].count;
        break;
    }

    if (pause->state != PAUSE_STATE_MAIN || pause->mainState != 0)
        return;

    u16 press = play->state.input[0].press.button;
    int direction = 0;
    if ((press & U_JPAD) || pause->stickAdjY > 30)
        direction = -1;
    else if ((press & D_JPAD) || pause->stickAdjY < -30)
        direction = 1;
    if (direction && pause->cursorSpecialPos)
        movePageCursor(play, 0);
    if (!direction && (pause->stickAdjX < -30 || pause->stickAdjX > 30))
        movePageCursor(play, pause->stickAdjX < 0 ? PAUSE_CURSOR_PAGE_LEFT : PAUSE_CURSOR_PAGE_RIGHT);
    else if (!pause->cursorSpecialPos)
    {
        if (g.menuScreen == MENU_DUNGEON_CONTROLS)
            updateControls(play, direction);
        else if ((direction < 0 && g.menuCursor > 0) ||
                 (direction > 0 && g.menuCursor + LINES < g.menuCursorMax))
        {
            g.menuCursor += direction;
            PlaySound(0x4809);
        }
    }
}

static int min(int a, int b)
{
    return a < b ? a : b;
}

static void drawMenuSongNotes(PlayState* play, const char* title, const u8* notes)
{
    OPEN_DISPS(play->state.gfxCtx);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 0, 255);
    printStr(play, title, -110.f, 54.f);
    for (int i = 0; i < min(LINES, g.menuCursorMax); ++i)
        printSongNote(play, i, notes[g.menuCursor + i]);
    CLOSE_DISPS();
}

static void drawMenuSoulsFrom(PlayState* play, const char* title, const char* const* names, int soulBase, int mm, int offset)
{
    OPEN_DISPS(play->state.gfxCtx);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 0, 255);
    printStr(play, title, -110.f, 54.f);
    for (int i = 0; i < min(LINES, g.menuCursorMax); ++i)
    {
        printSoul(play, names, soulBase, offset + g.menuCursor, i, mm);
    }
    CLOSE_DISPS();
}

static void drawMenuBitmap(PlayState* play, const char* title, const char* const* names, u8* bitmap)
{
    int id;

    OPEN_DISPS(play->state.gfxCtx);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 0, 255);
    printStr(play, title, -110.f, 54.f);
    for (int i = 0; i < min(LINES, g.menuCursorMax); ++i)
    {
        id = g.menuCursor + i;
        printBitmap(play, i, names[id], BITMAP8_GET(bitmap, id));
    }
    CLOSE_DISPS();
}

static int currentRegion(PlayState* play)
{
    u32 entrance = g.inGrotto ? Play_GrottoExitEntrance(play) : (u16)gSave.entrance;
    u32 region = comboEntranceOverride(0x60000000 | entrance);
    if (region == ENTR_INVALID)
        region = comboEntranceOverride(0x61000000 | play->sceneId);
    return region == ENTR_INVALID ? 0 : Entrance_ToAbsolute(region);
}

static void drawMenuInfo(PlayState* play)
{
    int home = Door_RoomHome(play);
    int dungeon = home >= 0 ? home : Dungeon_Current(play);
    if (dungeon == DUNGEONID_TEMPLE_STONE_TOWER_INVERTED && !Config_Flag(CFG_ER_DOORS_MIX_ROOMS))
        dungeon = DUNGEONID_TEMPLE_STONE_TOWER;
    const DungeonDef* def = homeDefinition(dungeon);

    OPEN_DISPS(play->state.gfxCtx);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 0, 255);
    printStr(play, "World checks", -156.f, 68.f);
    printChecks(play, gSharedCustomSave.totalCollected, gComboConfig.totalChecks, 26.f, 68.f);
    int keys = Menu_HomeKeys(home);
    if (keys >= 0)
    {
        drawTexRGBA16_12x12(play, CK_PTR(CUSTOM_KEEP_SMALL_ICON_KEY), 114.f, 68.f);
        printNum(play, keys, 0, 2, 128.f, 68.f, 0);
    }

    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 100, 220, 255, 255);
    if (def)
    {
        DungeonData data;
        if (def->flags & DD_MM)
            dungeonDataMm(&data, def);
        else
            dungeonDataOot(&data, def);
        printStr(play, def->name, -156.f, 54.f);
        if (data.compass)
            printAreaChecks(play, gSharedCustomSave.dungeonCollected[dungeon], gComboConfig.dungeonChecks[dungeon], 144.f, 54.f);
    }
    else if (dungeon < 0)
    {
        int region = currentRegion(play);
        const char* name = Text_RegionLabel(region);
        if (name)
        {
            printStr(play, name, -156.f, 54.f);
            printAreaChecks(play, gSharedCustomSave.regionCollected[region], gComboConfig.regionChecks[region], 144.f, 54.f);
        }
    }
    for (int i = 0; i < min(LINES, g.menuCursorMax); ++i)
        printDungeonData(play, g.menuCursor, i);
    CLOSE_DISPS();
}

static void drawControls(PlayState* play)
{
    DungeonControls controls;
    DungeonControls_Get(play, &controls);
    OPEN_DISPS(play->state.gfxCtx);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 225, 80, 255);
    printStr(play, controls.title, -108.f, 52.f);
    for (int i = 0; i < controls.count; ++i)
    {
        const DungeonOption* row = &controls.options[i];
        float y = (controls.count - 1) * 6.5f - i * 13.f;
        if (g.menuCursor == i && !play->pauseCtx.cursorSpecialPos)
        {
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 225, 80, 255);
            printChar(play, '>', -99.f, y);
        }
        if (row->current)
        {
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 74, 166, 255, 255);
        }
        else
        {
            int c = row->unlocked ? 255 : 128;
            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, c, c, c, 255);
        }
        printStr(play, row->name, -90.f, y);
        if (row->value)
            printStr(play, row->value, 20.f, y);
    }
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 210, 210, 210, 255);
    if (controls.note)
        printStr(play, controls.note, -104.f, -30.f);
    printStr(play, controls.toggle ? "A Toggle" : "A Select", -104.f, -52.f);
    printStr(play, "L/C-Up Next", -8.f, -52.f);
    CLOSE_DISPS();
}

void comboMenuTick(void)
{
    if (gMenuVtxTTL)
    {
        gMenuVtxTTL--;
    }
    else
    {
        if (gMenuVtx)
        {
            free(gMenuVtx);
            gMenuVtx = NULL;
        }
    }
}

void comboMenuDraw(PlayState* play)
{
    if (!gMenuVtx)
    {
        gMenuVtx = malloc(sizeof(Vtx) * VTX_COUNT);
        if (!gMenuVtx)
            return;
        gMenuVtxTTL = 3;
    }

    /* Draw the black background */
    OPEN_DISPS(play->state.gfxCtx);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 0, 255);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    drawBackground(play, -110.f, 59.f, 217.f, 128.f);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gSPSegment(POLY_OPA_DISP++, 0x06, g.customKeep);
    CLOSE_DISPS();

    switch (g.menuScreen)
    {
    case MENU_DUNGEON_CONTROLS:
        drawControls(play);
        break;
    case MENU_INFO:
    {
        OPEN_DISPS(play->state.gfxCtx);
        Matrix_Push();
        Matrix_Translate(-1.5f, -6.75f, 0.f, MTXMODE_NEW);
        Matrix_Scale(0.70f, 0.875f, 1.f, MTXMODE_APPLY);
        gSPMatrix(POLY_OPA_DISP++, Matrix_Finalize(play->state.gfxCtx), G_MTX_PUSH | G_MTX_MUL | G_MTX_MODELVIEW);
        Matrix_Pop();
        drawMenuInfo(play);
        gSPPopMatrix(POLY_OPA_DISP++, G_MTX_MODELVIEW);
        CLOSE_DISPS();
        break;
    }
    case MENU_SONG_NOTES_OOT:
        drawMenuSongNotes(play, "OoT Song Notes", gSongNotesOot);
        break;
    case MENU_SONG_NOTES_MM:
        drawMenuSongNotes(play, "MM Song Notes", gSongNotesMm);
        break;
    case MENU_SOULS_OOT_ENEMY:
        drawMenuSouls(play, (Config_Flag(CFG_SHARED_SOULS_ENEMY) ? "OoT Shared Enemies" : "OoT Enemy Souls"), kSoulsEnemyOot, GI_OOT_SOUL_ENEMY_STALFOS, 0);
        break;
    case MENU_SOULS_OOT_FOREIGN:
        drawMenuSoulsFrom(play, (Config_Flag(CFG_SHARED_SOULS_ENEMY) ? "OoT Shared Imports" : "OoT Imported Souls"), kSoulsEnemyOot, GI_OOT_SOUL_ENEMY_STALFOS, 0, OOT_ENEMY_SOULS_NATIVE);
        break;
    case MENU_SOULS_OOT_BOSS:
        drawMenuSouls(play, "OoT Boss Souls", kSoulsBossOot, GI_OOT_SOUL_BOSS_QUEEN_GOHMA, 0);
        break;
    case MENU_SOULS_OOT_NPC:
        drawMenuSouls(play, "OoT NPC Souls", kSoulsNpcOot, GI_OOT_SOUL_NPC_SARIA, 0);
        break;
    case MENU_SOULS_OOT_ANIMAL:
        drawMenuSouls(play, "OoT Animal Souls", kSoulsAnimalOot, GI_OOT_SOUL_ANIMAL_CUCCO, 0);
        break;
    case MENU_SOULS_OOT_MISC:
        drawMenuSouls(play, "OoT Misc. Souls", kSoulsMiscOot, GI_OOT_SOUL_MISC_GS, 0);
        break;
    case MENU_SOULS_MM_ENEMY:
        drawMenuSouls(play, (Config_Flag(CFG_SHARED_SOULS_ENEMY) ? "MM Shared Enemies" : "MM Enemy Souls"), kSoulsEnemyMm, GI_MM_SOUL_ENEMY_OCTOROK, 1);
        break;
    case MENU_SOULS_MM_FOREIGN:
        drawMenuSoulsFrom(play, (Config_Flag(CFG_SHARED_SOULS_ENEMY) ? "MM Shared Imports" : "MM Imported Souls"), kSoulsEnemyMm, GI_MM_SOUL_ENEMY_OCTOROK, 1, MM_ENEMY_SOULS_NATIVE);
        break;
    case MENU_SOULS_MM_BOSS:
        drawMenuSouls(play, "MM Boss Souls", kSoulsBossMm, GI_MM_SOUL_BOSS_ODOLWA, 1);
        break;
    case MENU_SOULS_MM_NPC:
        drawMenuSouls(play, "MM NPC Souls", kSoulsNpcMm, GI_MM_SOUL_NPC_AROMA, 1);
        break;
    case MENU_SOULS_MM_ANIMAL:
        drawMenuSouls(play, "MM Animal Souls", kSoulsAnimalMm, GI_MM_SOUL_ANIMAL_CUCCO, 1);
        break;
    case MENU_SOULS_MM_MISC:
        drawMenuSouls(play, "MM Misc. Souls", kSoulsMiscMm, GI_MM_SOUL_MISC_GS, 1);
        break;
    case MENU_RUSTY_KEYS_OOT:
        drawMenuBitmap(play, "OoT Rusty Keys", kRustyKeysNamesOot, gSharedCustomSave.rustyKeysOot);
        break;
    case MENU_RUSTY_KEYS_MM:
        drawMenuBitmap(play, "MM Rusty Keys", kRustyKeysNamesMm, gSharedCustomSave.rustyKeysMm);
        break;
    }
}

void comboMenuNext(void)
{
    if (g.menuScreen == MENU_NONE && DungeonControls_Available(gPlay))
    {
        g.menuScreen = MENU_DUNGEON_CONTROLS;
        g.menuCursor = 0;
        PlaySound(0x4809);
        return;
    }
    int leavingControls = g.menuScreen == MENU_DUNGEON_CONTROLS;
    if (leavingControls)
        g.menuScreen = MENU_NONE;
    if (Config_Flag(CFG_MENU_NOTEBOOK) && !gMmSave.info.inventory.quest.notebook)
    {
        PlaySound(leavingControls ? 0x4809 : 0x4806);
        return;
    }

    PlaySound(0x4809);
    g.menuScreen++;
    g.menuCursor = 0;
    g.menuCursorMax = 0;

    if (g.menuScreen == MENU_SONG_NOTES_OOT && (!Config_Flag(CFG_SONG_NOTES) || Config_Flag(CFG_ONLY_MM)))
        g.menuScreen++;
    if (g.menuScreen == MENU_SONG_NOTES_MM && (!Config_Flag(CFG_SONG_NOTES) || Config_Flag(CFG_ONLY_OOT)))
        g.menuScreen++;
    while (g.menuScreen >= MENU_SOULS_OOT_ENEMY && g.menuScreen < ARRAY_COUNT(kMenuPages))
    {
        int page = g.menuScreen;
        if ((Config_Flag(kMenuPages[page].flag) || (kMenuPages[page].shared && Config_Flag(kMenuPages[page].shared))) &&
            (!kMenuPages[page].required || Config_Flag(kMenuPages[page].required)))
            break;
        g.menuScreen++;
    }

    if (g.menuScreen >= MENU_DUNGEON_CONTROLS)
        g.menuScreen = MENU_NONE;
}
