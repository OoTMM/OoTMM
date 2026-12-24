#include <combo.h>
#include <combo/debug.h>
#include <combo/item.h>
#include <combo/custom.h>
#include <combo/entrance.h>
#include <combo/player.h>
#include <combo/global.h>
#include <combo/inventory.h>
#if defined(DEBUG)
#include <combo/enemy.h>
#include <combo/enemy_native.h>
#include <combo/dma.h>
#define DEBUGMENU_PAGE_NONE    0
#define DEBUGMENU_PAGE_MAIN    1
#define DEBUGMENU_PAGE_CHEATS  2
#define DEBUGMENU_PAGE_WARP    3
#define DEBUGMENU_PAGE_WARP2   4
#define DEBUGMENU_PAGE_TIME    5
#define DEBUGMENU_PAGE_AGE     6
#define DEBUGMENU_PAGE_RELOAD  7
#define DEBUGMENU_PAGE_WIN     8
#define DEBUGMENU_PAGE_ENEMIES 9
#define DEBUGMENU_TOGGLE_WATER 10

static int sWaterTrace;

#define DEBUG_X 30
#define DEBUG_Y 30

#define OPTION_NONE   0
#define OPTION_OK     1
#define OPTION_CANCEL 2

#define DEBUG_CHAR_SCALE 3
#define DEBUG_CHAR_STEP ((4 << 10) / DEBUG_CHAR_SCALE)

u8 gDebugMenuOpen;
#if defined(GAME_OOT)
void (*gFlowerPlacerDebugDraw)(PlayState*);
#endif
static s16 sCursor[3];
static s16 sScroll[3];
#define sDebugPage gDebugMenuOpen
static Input sInput;
static u32 sDebugWarpVrom __attribute__((section(".data"))) = 0;
EXPORT_SYMBOL(DEBUG_WARP_TABLE, sDebugWarpVrom);
static const char* sEnemySpawnStatus;

#if defined(GAME_MM)
static int sTimeDay;
static int sTimeHour;
static int sTimeMinute;
#endif

typedef void (*DebugMenuFunc)(int);

static const Gfx kDlistLoadIA4_8x12[] = {
    gsDPLoadTextureTile_4b(
        0x09000000,
        G_IM_FMT_IA,
        8, 12,
        0, 0,
        7, 11,
        0,
        G_TX_WRAP, G_TX_WRAP,
        G_TX_NOMASK, G_TX_NOMASK,
        G_TX_NOLOD, G_TX_NOLOD),
    gsDPTileSync(),
    gsSPEndDisplayList(),
};

static const char* kCheats[] = {
    "All Items",
    "Infinite Health",
    "Infinite Magic",
    "Infinite Ammo"
};

static const DebugMenuEntry kMenuMain[] = {
    { "Cheats", DEBUGMENU_PAGE_CHEATS },
    { "Warp", DEBUGMENU_PAGE_WARP },
#if defined(GAME_MM)
    { "Time", DEBUGMENU_PAGE_TIME },
#endif
#if defined(GAME_OOT)
    { "Age Swap", DEBUGMENU_PAGE_AGE },
#endif
    { "Reload", DEBUGMENU_PAGE_RELOAD },
    { "Win", DEBUGMENU_PAGE_WIN },
    { "Toggle Water Trace", DEBUGMENU_TOGGLE_WATER },
    { NULL, 0 },
};

int btnHeld(u16 but)
{
    return ((sInput.cur.button & but) == but);
}

int btnPressed(u16 but)
{
    return ((sInput.press.button & but) == but);
}

static const DebugMenuFunc kDebugMenuFuncs[];

static DebugMenuEntry* sDebugEntries;

static int loadMenuEntries(u32 vrom, u32 offset, u32 size)
{
    if (!vrom || size < 16 || size > 0x4000 || sDebugEntries)
        return 0;

    DebugMenuEntry* entries = malloc(size);
    if (!entries)
        return 0;
    if (comboDmaLoadFilePartial(entries, vrom, offset, size) != size)
        goto fail;

    const char* base = (const char*)entries;
    u32 pool = (u32)entries[0].name;
    if (pool < 2 * sizeof(*entries) || pool >= size || pool % sizeof(*entries) || base[size - 1])
        goto fail;
    u32 count = pool / sizeof(*entries) - 1;
    if (entries[count].name)
        goto fail;
    for (u32 i = 0; i < count; ++i)
    {
        u32 name = (u32)entries[i].name;
        if (name < pool || name >= size)
            goto fail;
        entries[i].name = base + name;
    }
    sDebugEntries = entries;
    return 1;

fail:
    free(entries);
    return 0;
}

static void setPage(int page)
{
    if (sDebugEntries && (sDebugPage == DEBUGMENU_PAGE_ENEMIES || sDebugPage == DEBUGMENU_PAGE_WARP2))
    {
        free(sDebugEntries);
        sDebugEntries = NULL;
    }
    sDebugPage = page;
    kDebugMenuFuncs[page](1);
}

static void debugDrawChar(int x, int y, char c)
{
    x = DEBUG_X + (x * 8);
    y = DEBUG_Y + (y * 12);

    OPEN_DISPS(gPlay->state.gfxCtx);
    Gfx* opa = POLY_OPA_DISP;
    gSPSegment(opa++, 0x09, (char*)g.customKeep + CUSTOM_KEEP_FONT + ((c - ' ') * 0x30));
    gSPDisplayList(opa++, kDlistLoadIA4_8x12);
    gSPTextureRectangle(
        opa++,
        x * DEBUG_CHAR_SCALE, y * DEBUG_CHAR_SCALE,
        (x + 8) * DEBUG_CHAR_SCALE, (y + 12) * DEBUG_CHAR_SCALE,
        0,
        0, 0,
        DEBUG_CHAR_STEP, DEBUG_CHAR_STEP);
    POLY_OPA_DISP = opa;
    CLOSE_DISPS();
}

static void debugDrawStr(int x, int y, const char* str)
{
    int i;
    char c;

    i = 0;
    for (;;)
    {
        c = str[i];
        if (c == 0)
            break;
        debugDrawChar(x + i, y, c);
        i++;
    }
}

static u8 menu(const DebugMenuEntry* entries, s16* cursor, s16* scroll, u32* data)
{
    int entryCount;
    int displayCount;
    int tmpCursor;

    entryCount = 0;
    for (;;)
    {
        if (entries[entryCount].name == NULL)
            break;
        entryCount++;
    }
    displayCount = entryCount;
    if (displayCount > 16)
        displayCount = 16;

    for (int i = 0; i < displayCount; ++i)
    {
        debugDrawStr(2, i, entries[(*scroll) + i].name);
    }
    debugDrawChar(0, *cursor - *scroll, '>');

    tmpCursor = *cursor;
    if (btnPressed(D_JPAD))
        tmpCursor++;
    if (btnPressed(U_JPAD))
        tmpCursor--;
    if (btnPressed(L_JPAD))
        tmpCursor -= 5;
    if (btnPressed(R_JPAD))
        tmpCursor += 5;
    if (tmpCursor < 0)
        tmpCursor = entryCount - 1;
    if (tmpCursor >= entryCount)
        tmpCursor = 0;
    *cursor = (u16)tmpCursor;

    if (*cursor < *scroll)
        *scroll = *cursor;
    if (*cursor >= *scroll + displayCount)
        *scroll = *cursor - displayCount + 1;

    if (btnPressed(A_BUTTON))
    {
        *data = entries[*cursor].data;
        return OPTION_OK;
    }
    else if (btnPressed(B_BUTTON))
    {
        return OPTION_CANCEL;
    }

    return OPTION_NONE;
}

static void DebugHandler_None(int trigger)
{
    if (trigger)
        return;

    if (btnHeld(Z_TRIG | L_TRIG))
    {
        sCursor[0] = 0;
        sScroll[0] = 0;
        setPage(DEBUGMENU_PAGE_MAIN);
    }
}

static void DebugHandler_Main(int trigger)
{
    u32 data;

    if (trigger)
        return;

    switch (menu(kMenuMain, &sCursor[0], &sScroll[0], &data))
    {
    case OPTION_OK:
        sCursor[1] = 0;
        sScroll[1] = 0;
        if (data == DEBUGMENU_TOGGLE_WATER)
        {
            sWaterTrace = !sWaterTrace;
            setPage(DEBUGMENU_PAGE_NONE);
        }
        else
            setPage(data);
        break;
    case OPTION_CANCEL:
        setPage(DEBUGMENU_PAGE_NONE);
        break;
    }
}

static void DebugHandler_Cheats(int trigger)
{
    if (trigger)
        return;

    if (btnPressed(B_BUTTON))
    {
        setPage(DEBUGMENU_PAGE_MAIN);
        return;
    }

    for (int i = 0; i < ARRAY_COUNT(kCheats); ++i)
    {
        debugDrawChar(2, i, '[');
        if (BITMAP8_GET(gSharedCustomSave.cheats, i))
            debugDrawChar(3, i, 'x');
        debugDrawChar(4, i, ']');
        debugDrawStr(6, i, kCheats[i]);
    }

    debugDrawStr(2, ARRAY_COUNT(kCheats), "Spawn Enemy");
    debugDrawChar(0, sCursor[1], '>');
    if (btnPressed(D_JPAD))
        sCursor[1]++;
    if (btnPressed(U_JPAD))
        sCursor[1]--;
    if (btnPressed(R_JPAD))
        sCursor[1] += 5;
    if (btnPressed(L_JPAD))
        sCursor[1] -= 5;
    if (sCursor[1] < 0)
        sCursor[1] = 0;
    if (sCursor[1] > ARRAY_COUNT(kCheats))
        sCursor[1] = ARRAY_COUNT(kCheats);

    if (btnPressed(A_BUTTON))
    {
        if (sCursor[1] == ARRAY_COUNT(kCheats))
        {
            setPage(DEBUGMENU_PAGE_ENEMIES);
            return;
        }
        if (BITMAP8_GET(gSharedCustomSave.cheats, sCursor[1]))
            CHEAT_CLEAR(sCursor[1]);
        else
            BITMAP8_SET(gSharedCustomSave.cheats, sCursor[1]);
    }
}

Actor* comboDebugSpawnForeignEnemy(PlayState* play, s16 actorId, u16 params, Vec3f* pos, s16 yaw);

int gDebugEnemySpawn;
int gDebugEnemyWater;
f32 gDebugEnemyWaterSurface;

typedef struct
{
    CollisionHeader* original;
    CollisionHeader header;
    WaterBox box;
} DebugEnemyWaterScope;

static void DebugEnemyWater_Begin(DebugEnemyWaterScope* scope, PlayState* play, Vec3f* pos, f32 surface)
{
    scope->original = play->colCtx.colHeader;
    scope->header = *scope->original;
    scope->box = (WaterBox){
        CLAMP(pos->x - 512.f, -32768.f, 31743.f),
        CLAMP(surface, -32768.f, 32767.f),
        CLAMP(pos->z - 512.f, -32768.f, 31743.f),
        1024,
        1024,
        0x3f << 13,
    };
    scope->header.numWaterBoxes = 1;
    scope->header.waterBoxes = &scope->box;
    play->colCtx.colHeader = &scope->header;
}

void comboDebugEnemyRunInWater(ActorFunc callback, Actor* actor, PlayState* play, f32 surface)
{
    DebugEnemyWaterScope scope;
    DebugEnemyWater_Begin(&scope, play, &actor->world.pos, surface);
    callback(actor, play);
    play->colCtx.colHeader = scope.original;
}

typedef struct DebugAquaticActor
{
    struct DebugAquaticActor* next;
    Actor* actor;
    ActorFunc init, update, fini;
    f32 surface;
} DebugAquaticActor;

static DebugAquaticActor* sDebugAquatics;

static DebugAquaticActor** DebugAquatic_Find(Actor* actor)
{
    DebugAquaticActor** entry = &sDebugAquatics;
    while (*entry && (*entry)->actor != actor)
        entry = &(*entry)->next;
    return entry;
}

static void DebugAquatic_Update(Actor* actor, PlayState* play);

static void DebugAquatic_Call(DebugAquaticActor* entry, ActorFunc callback, Actor* actor, PlayState* play)
{
    int savedDebug = gDebugEnemySpawn;
    int savedWater = gDebugEnemyWater;
    f32 savedSurface = gDebugEnemyWaterSurface;
    gDebugEnemySpawn = gDebugEnemyWater = 1;
    gDebugEnemyWaterSurface = entry->surface;
    actor->update = entry->update;
    comboDebugEnemyRunInWater(callback, actor, play, entry->surface);
    entry->update = actor->update;
    if (actor->update)
        actor->update = DebugAquatic_Update;
    gDebugEnemySpawn = savedDebug;
    gDebugEnemyWater = savedWater;
    gDebugEnemyWaterSurface = savedSurface;
}

static void DebugAquatic_Init(Actor* actor, PlayState* play)
{
    DebugAquaticActor* entry = *DebugAquatic_Find(actor);
    if (entry)
        DebugAquatic_Call(entry, entry->init, actor, play);
}

static void DebugAquatic_Update(Actor* actor, PlayState* play)
{
    DebugAquaticActor* entry = *DebugAquatic_Find(actor);
    if (entry && entry->update)
        DebugAquatic_Call(entry, entry->update, actor, play);
}

static void DebugAquatic_Destroy(Actor* actor, PlayState* play)
{
    DebugAquaticActor** link = DebugAquatic_Find(actor);
    DebugAquaticActor* entry = *link;
    if (!entry)
        return;
    *link = entry->next;
    if (entry->fini)
        comboDebugEnemyRunInWater(entry->fini, actor, play, entry->surface);
    free(entry);
}

static void DebugAquatic_Track(Actor* actor, f32 surface)
{
    DebugAquaticActor* entry = malloc(sizeof(*entry));
    if (!entry)
        return;
    *entry = (DebugAquaticActor){ sDebugAquatics, actor, actor->init, actor->update, actor->fini, surface };
    sDebugAquatics = entry;
    if (actor->init)
        actor->init = DebugAquatic_Init;
    actor->update = DebugAquatic_Update;
    actor->fini = DebugAquatic_Destroy;
}

static const char* Debug_SpawnEnemy(u32 data)
{
    PlayState* play = gPlay;
    Player* player = GET_PLAYER(play);
    if (!player || play->roomCtx.curRoom.num < 0)
        return "Wait for the room to load";

    Vec3f from = player->actor.world.pos;
    from.y += 30.f;
    s16 yaw = player->actor.shape.rot.y;
    s16 actorId = (data >> 16) & 0xfff;
    u16 params = data;
    int habitat = data >> 28;
    CollisionPoly* poly = NULL;
    s32 bgId;
    Vec3f hit;
    Vec3f pos = from;
    pos.x += 90.f * Math_SinS(yaw);
    pos.z += 90.f * Math_CosS(yaw);
    if (BgCheck_EntityLineTest1(&play->colCtx, &from, &pos, &hit, &poly, 1, 0, 0, 0, &bgId))
    {
        pos.x = (from.x + hit.x) * .5f;
        pos.z = (from.z + hit.z) * .5f;
    }

    f32 floor = BgCheck_EntityRaycastDown4(&play->colCtx, &poly, &bgId, &player->actor, &pos);
    pos.y = poly && fabsf(floor - player->actor.world.pos.y) <= 60.f ? floor : player->actor.world.pos.y;
    int dryAquatic = 0;
    f32 water = 0.f;
    if (habitat == 1)
        pos.y += 40.f;
    else if (habitat >= 2)
    {
        WaterBox* box;
        if (!WaterBox_GetSurface1_2(play, &play->colCtx, pos.x, pos.z, &water, &box) ||
            (actorId == ACTOR_ENEMY_BIG_OCTO ? poly && floor > water + 1.f :
             water - pos.y < (habitat == 3 ? 40.f : 8.f)))
        {
            dryAquatic = 1;
            water = actorId == ACTOR_ENEMY_BIG_OCTO ? (poly ? floor : pos.y) : pos.y + 60.f;
        }
        pos.y = habitat == 3 ? water - 30.f : water - (dryAquatic ? 1.f : 0.f);
    }
    if (BgCheck_EntityLineTest1(&play->colCtx, &from, &pos, &hit, &poly, 1, 0, 1, 0, &bgId))
    {
        pos = from;
        if (habitat >= 2)
        {
            dryAquatic = 1;
            if (actorId == ACTOR_ENEMY_BIG_OCTO)
            {
                WaterBox* box;
                floor = BgCheck_EntityRaycastDown4(&play->colCtx, &poly, &bgId, &player->actor, &pos);
                dryAquatic = !WaterBox_GetSurface1_2(play, &play->colCtx, pos.x, pos.z, &water, &box) ||
                             (poly && floor > water + 1.f);
                if (dryAquatic)
                    water = poly ? floor : player->actor.world.pos.y;
                pos.y = water;
            }
            else
                water = pos.y + (habitat == 3 ? 30.f : 1.f);
        }
    }

    int lackSoul = g.roomEnemyLackSoul;
    int foreign = comboIsForeignEnemyActor(actorId);
    DebugEnemyWaterScope scope;
    if (dryAquatic)
        DebugEnemyWater_Begin(&scope, play, &pos, water);
    gDebugEnemySpawn = 1;
    gDebugEnemyWater = dryAquatic;
    gDebugEnemyWaterSurface = water;
    Actor* enemy;
    if (!foreign)
    {
        ActorEntry entry = { .id = actorId, .pos = { pos.x, pos.y, pos.z }, .params = params };
#if defined(GAME_MM)
        u16 degrees = ((u32)(u16)(yaw + 0x8000) * 360u) >> 16;
        entry.rot = (Vec3s){ 7, (degrees << 7) | 0x7f, 0x7f };
#else
        entry.rot.y = yaw + 0x8000;
#endif
        enemy = comboEnemyDynamicSpawn(&play->actorCtx, &entry, play, 0xffff);
    }
    else
        enemy = comboDebugSpawnForeignEnemy(play, actorId, params, &pos, yaw + 0x8000);
#if defined(GAME_OOT)
    void comboDebugTrackOotDarkLink(Actor*);
    comboDebugTrackOotDarkLink(enemy);
#endif
    gDebugEnemySpawn = gDebugEnemyWater = 0;
    if (dryAquatic)
    {
        play->colCtx.colHeader = scope.original;
        if (enemy && enemy->update && !foreign)
            DebugAquatic_Track(enemy, water);
    }
    g.roomEnemyLackSoul = lackSoul;
    if (!enemy)
        return "Actor allocation or load failed";
    if (!enemy->update)
        return "Actor ended during initialization";
    return "Spawned";
}

EXPORT_SYMBOL(DEBUG_ENEMY_PICKER, Debug_SpawnEnemy);

static u32 sDebugEnemyTableVrom __attribute__((section(".data"))) = 0;
#if defined(GAME_OOT)
EXPORT_SYMBOL(DEBUG_ENEMY_TABLE_OOT, sDebugEnemyTableVrom);
#else
EXPORT_SYMBOL(DEBUG_ENEMY_TABLE_MM, sDebugEnemyTableVrom);
#endif

static void DebugHandler_Enemies(int trigger)
{
    if (trigger)
    {
        sCursor[2] = sScroll[2] = 0;
        sEnemySpawnStatus = NULL;
        if (sDebugEnemyTableVrom)
            loadMenuEntries(sDebugEnemyTableVrom, 0, comboDmaLoadFile(NULL, sDebugEnemyTableVrom));
        return;
    }
    if (!sDebugEntries)
    {
        debugDrawStr(2, 0, "Enemy catalog load failed");
        if (btnPressed(B_BUTTON))
            setPage(DEBUGMENU_PAGE_CHEATS);
        return;
    }
    u32 data;
    switch (menu(sDebugEntries, &sCursor[2], &sScroll[2], &data))
    {
    case OPTION_OK:
        sEnemySpawnStatus = Debug_SpawnEnemy(data);
        break;
    case OPTION_CANCEL:
        setPage(DEBUGMENU_PAGE_CHEATS);
        return;
    }
    if (sEnemySpawnStatus)
        debugDrawStr(2, 16, sEnemySpawnStatus);
}

static void DebugHandler_Warp(int trigger)
{
    u32 data;

    if (trigger)
        return;

    switch (menu(kDebugMenuWarp, &sCursor[1], &sScroll[1], &data))
    {
    case OPTION_OK:
    {
        u32 size = kDebugMenuWarp[sCursor[1] + 1].data - data;
        if (!loadMenuEntries(sDebugWarpVrom, data, size))
            return;
        sCursor[2] = 0;
        sScroll[2] = 0;
        setPage(DEBUGMENU_PAGE_WARP2);
        break;
    }
    case OPTION_CANCEL:
        setPage(DEBUGMENU_PAGE_MAIN);
        break;
    }
}

static void DebugHandler_Warp2(int trigger)
{
    u32 entrance;
    u8 ret;

    if (trigger)
        return;

    ret = menu(sDebugEntries, &sCursor[2], &sScroll[2], &entrance);
    if (ret == OPTION_CANCEL)
    {
        setPage(DEBUGMENU_PAGE_WARP);
        return;
    }

    if (ret != OPTION_OK)
        return;

    setPage(DEBUGMENU_PAGE_NONE);
#if defined(GAME_MM)
    entrance ^= MASK_FOREIGN_ENTRANCE;
#endif
    comboTransition(gPlay, entrance);
}

#if defined(GAME_OOT)
static void DebugHandler_Reload(int trigger)
{
    setPage(DEBUGMENU_PAGE_NONE);
    Play_SetupRespawnPoint(gPlay, 1, 0xdff);
    gSaveContext.respawnFlag = 2;
    gSaveContext.nextCutscene = 0;
    comboTransition(gPlay, gSave.entrance);
}
#else
static void DebugHandler_Reload(int trigger)
{
    Player* link;

    link = GET_PLAYER(gPlay);
    setPage(DEBUGMENU_PAGE_NONE);
    Play_SetRespawnData(gPlay, 1, gSave.entrance, gPlay->roomCtx.curRoom.num, 0xdff, &link->actor.world.pos, link->actor.shape.rot.y);
    gSaveContext.respawnFlag = 2;
    gSaveContext.nextCutscene = 0;
    comboTransition(gPlay, gSave.entrance);
}
#endif

#if defined(GAME_MM)
static void DebugHandler_Time(int trigger)
{
    int isNightOld;
    int isNightNew;
    u16 timeOld;
    u16 timeNew;
    int delta;

    if (trigger)
    {
        sTimeDay = gSave.day;
        sTimeHour = gSave.time / (0x10000 / 24);
        sTimeMinute = (gSave.time % (0x10000 / 24)) / (0x10000 / 24 / 60);
        sTimeMinute = (sTimeMinute / 10) * 10;
        return;
    }

    if (btnPressed(D_JPAD))
        sCursor[1]++;
    if (btnPressed(U_JPAD))
        sCursor[1]--;
    if (sCursor[1] < 0)
        sCursor[1] = 2;
    if (sCursor[1] > 2)
        sCursor[1] = 0;

    delta = 0;
    if (btnPressed(L_JPAD))
        delta--;
    if (btnPressed(R_JPAD))
        delta++;
    switch (sCursor[1])
    {
    case 0:
        sTimeDay += delta;
        if (sTimeDay < 1)
            sTimeDay = 1;
        if (sTimeDay > 4)
            sTimeDay = 4;
        break;
    case 1:
        sTimeHour += delta;
        if (sTimeHour < 0)
            sTimeHour = 23;
        if (sTimeHour > 23)
            sTimeHour = 0;
        break;
    case 2:
        sTimeMinute += delta * 10;
        if (sTimeMinute < 0)
            sTimeMinute = 50;
        if (sTimeMinute > 50)
            sTimeMinute = 0;
        break;
    }

    debugDrawStr(2, 0, "Day");
    debugDrawStr(2, 1, "Hour");
    debugDrawStr(2, 2, "Minute");

    debugDrawChar(11, 0, '0' + sTimeDay);
    debugDrawChar(10, 1, '0' + sTimeHour / 10);
    debugDrawChar(11, 1, '0' + sTimeHour % 10);
    debugDrawChar(10, 2, '0' + sTimeMinute / 10);
    debugDrawChar(11, 2, '0' + sTimeMinute % 10);

    debugDrawChar(0, sCursor[1], '>');

    if (btnPressed(B_BUTTON))
    {
        sDebugPage = DEBUGMENU_PAGE_MAIN;
        return;
    }

    if (!btnPressed(A_BUTTON))
        return;

    sDebugPage = DEBUGMENU_PAGE_NONE;
    timeNew = (((s32)sTimeHour * 60 + sTimeMinute) * 0x10000) / (24 * 60);
    timeOld = gSave.time;
    isNightNew = (timeNew >= 0xc000 || timeNew < 0x4000);
    isNightOld = (timeOld >= 0xc000 || timeOld < 0x4000);
    if (gSave.day != sTimeDay || isNightOld != isNightNew)
        DebugHandler_Reload(1);
    gSave.day = sTimeDay;
    gSave.time = timeNew;
    gSave.isNight = isNightNew;
}
#endif

#if defined(GAME_OOT)
void ageSwap(PlayState* play);

static void DebugHandler_Age(int trigger)
{
    setPage(DEBUGMENU_PAGE_NONE);
    ageSwap(gPlay);
}
#endif

static void DebugHandler_Win(int trigger)
{
    if (trigger)
    {
        comboCreditWarp(gPlay);
        setPage(DEBUGMENU_PAGE_NONE);
    }
}

static const DebugMenuFunc kDebugMenuFuncs[] = {
    DebugHandler_None,
    DebugHandler_Main,
    DebugHandler_Cheats,
    DebugHandler_Warp,
    DebugHandler_Warp2,
#if defined(GAME_MM)
    DebugHandler_Time,
#else
    NULL,
#endif
#if defined(GAME_OOT)
    DebugHandler_Age,
#else
    NULL,
#endif
    DebugHandler_Reload,
    DebugHandler_Win,
    DebugHandler_Enemies,
};

void Debug_Input(void)
{
    Input* src;

    src = &gPlay->state.input[0];
    memcpy(&sInput, src, sizeof(Input));
    if (sDebugPage != DEBUGMENU_PAGE_NONE)
        bzero(src, sizeof(Input));
}

void Debug_Init(void)
{
    sDebugPage = DEBUGMENU_PAGE_NONE;
}

#if defined(GAME_MM)
static void cheatAllItems(PlayState* play)
{
    gSave.info.weekEventReg[66] = 0xff;
    gSave.info.weekEventReg[67] = 0xff;
    gSave.info.weekEventReg[68] = 0xff;
    gSave.info.weekEventReg[69] = 0xff;
    gSave.info.weekEventReg[70] = 0xff;
    gSave.info.weekEventReg[71] = 0xff;
    gSave.info.weekEventReg[72] = 0x7f;
    gSharedCustomSave.mm.swords.sword = 0x07;
    gMmSave.info.playerData.swordHealth = 100;
    gSharedCustomSave.mm.swords.masterSword = 1;
    comboAddItemRaw(play, GI_MM_SWORD_BIGGORON);
    gSharedCustomSave.mm.shieldsOwned = (1 << (MM_SHIELD_DEKU - 1)) | (1 << (MM_SHIELD_HERO - 1)) | (1 << (MM_SHIELD_HYLIAN - 1)) | (1 << (MM_SHIELD_MIRROR - 1));
    gSharedCustomSave.mmProgressiveShields = 3;
    gSave.info.inventory.upgrades.scale = 3;
    gSave.info.inventory.upgrades.quiver = 3;
    gSave.info.inventory.upgrades.bulletBag = 3;
    gSave.info.inventory.upgrades.dekuStick = 3;
    gSave.info.inventory.upgrades.dekuNut = 3;
    gSave.info.inventory.upgrades.strength = 3;
    gMmExtraFlags2.childWallet = 1;
    gSave.info.inventory.upgrades.wallet = 3;
    gSave.info.inventory.upgrades.bombBag = 3;
    gSharedCustomSave.bombchuBagMm = 3;
    Inventory_UpdateMaxBombchu();
    gSave.info.inventory.items[ITS_MM_OCARINA] = ITEM_MM_OCARINA_OF_TIME;
    gSave.info.inventory.items[ITS_MM_BOW] = ITEM_MM_BOW;
    gSave.info.inventory.items[ITS_MM_ARROW_FIRE] = ITEM_MM_ARROW_FIRE;
    gSave.info.inventory.items[ITS_MM_ARROW_ICE] = ITEM_MM_ARROW_ICE;
    gSave.info.inventory.items[ITS_MM_ARROW_LIGHT] = ITEM_MM_ARROW_LIGHT;
    gSave.info.inventory.items[ITS_MM_BOMBS] = ITEM_MM_BOMB;
    gSave.info.inventory.items[ITS_MM_BOMBCHU] = ITEM_MM_BOMBCHU;
    gSave.info.inventory.items[ITS_MM_STICKS] = ITEM_MM_STICK;
    gSave.info.inventory.items[ITS_MM_NUTS] = ITEM_MM_NUT;
    gSave.info.inventory.items[ITS_MM_BEANS] = ITEM_MM_MAGIC_BEAN;
    gSave.info.inventory.items[ITS_MM_KEG] = ITEM_MM_POWDER_KEG;
    gSave.info.inventory.items[ITS_MM_PICTOBOX] = ITEM_MM_PICTOGRAPH_BOX;
    gSave.info.inventory.items[ITS_MM_LENS] = ITEM_MM_LENS_OF_TRUTH;
    gSave.info.inventory.items[ITS_MM_HOOKSHOT] = ITEM_MM_HOOKSHOT;
    gSave.info.inventory.items[ITS_MM_GREAT_FAIRY_SWORD] = ITEM_MM_GREAT_FAIRY_SWORD;
    gSave.info.inventory.items[ITS_MM_BOTTLE + 0] = ITEM_MM_DEKU_PRINCESS;
    gSave.info.inventory.items[ITS_MM_BOTTLE + 1] = ITEM_MM_SPRING_WATER_HOT;
    gSave.info.inventory.items[ITS_MM_BOTTLE + 2] = ITEM_MM_MAGIC_MUSHROOM;
    gSave.info.inventory.items[ITS_MM_BOTTLE + 3] = ITEM_MM_POE;
    gSave.info.inventory.items[ITS_MM_BOTTLE + 4] = ITEM_MM_FISH;
    gSave.info.inventory.items[ITS_MM_BOTTLE + 5] = ITEM_MM_POTION_RED;

    gSave.info.inventory.items[ITS_MM_STICKS] = ITEM_MM_STICK;
    gSave.info.inventory.ammo[ITS_MM_STICKS] = 30;

    gSave.info.inventory.items[ITS_MM_MASK_POSTMAN] = ITEM_MM_MASK_POSTMAN;
    gSave.info.inventory.items[ITS_MM_MASK_ALL_NIGHT] = ITEM_MM_MASK_ALL_NIGHT;
    gSave.info.inventory.items[ITS_MM_MASK_BLAST] = ITEM_MM_MASK_BLAST;
    gSave.info.inventory.items[ITS_MM_MASK_STONE] = ITEM_MM_MASK_STONE;
    gSave.info.inventory.items[ITS_MM_MASK_GREAT_FAIRY] = ITEM_MM_MASK_GREAT_FAIRY;
    comboAddItemRaw(play, GI_MM_MASK_DEKU);
    gSave.info.inventory.items[ITS_MM_MASK_KEATON] = ITEM_MM_MASK_KEATON;
    gSave.info.inventory.items[ITS_MM_MASK_BREMEN] = ITEM_MM_MASK_BREMEN;
    gSave.info.inventory.items[ITS_MM_MASK_BUNNY] = ITEM_MM_MASK_BUNNY;
    gSave.info.inventory.items[ITS_MM_MASK_DON_GERO] = ITEM_MM_MASK_DON_GERO;
    gSave.info.inventory.items[ITS_MM_MASK_SCENTS] = ITEM_MM_MASK_SCENTS;
    comboAddItemRaw(play, GI_MM_MASK_GORON);
    gSave.info.inventory.items[ITS_MM_MASK_ROMANI] = ITEM_MM_MASK_ROMANI;
    gSave.info.inventory.items[ITS_MM_MASK_TROUPE_LEADER] = ITEM_MM_MASK_TROUPE_LEADER;
    gSave.info.inventory.items[ITS_MM_MASK_KAFEI] = ITEM_MM_MASK_KAFEI;
    gSave.info.inventory.items[ITS_MM_MASK_COUPLE] = ITEM_MM_MASK_COUPLE;
    gSave.info.inventory.items[ITS_MM_MASK_TRUTH] = ITEM_MM_MASK_TRUTH;
    comboAddItemRaw(play, GI_MM_MASK_ZORA);
    gSave.info.inventory.items[ITS_MM_MASK_KAMARO] = ITEM_MM_MASK_KAMARO;
    gSave.info.inventory.items[ITS_MM_MASK_GIBDO] = ITEM_MM_MASK_GIBDO;
    gSave.info.inventory.items[ITS_MM_MASK_GARO] = ITEM_MM_MASK_GARO;
    gSave.info.inventory.items[ITS_MM_MASK_CAPTAIN] = ITEM_MM_MASK_CAPTAIN;
    gSave.info.inventory.items[ITS_MM_MASK_GIANT] = ITEM_MM_MASK_GIANT;
    comboAddItemRaw(play, GI_MM_MASK_FIERCE_DEITY);

    gSave.info.playerData.rupees = 999;

    gSave.info.inventory.quest.notebook = 1;
    gSave.info.inventory.quest.songHealing = 1;
    gSave.info.inventory.quest.songTime = 1;
    gSave.info.inventory.quest.songSoaring = 1;
    gSave.info.inventory.quest.songEpona = 1;
    gSave.info.inventory.quest.songStorms = 1;
    gSave.info.inventory.quest.songAwakening = 1;
    gSave.info.inventory.quest.songLullabyIntro = 1;
    gSave.info.inventory.quest.songLullaby = 1;
    gSave.info.inventory.quest.songNewWave = 1;
    gSave.info.inventory.quest.songEmpty = 1;
    gSave.info.inventory.quest.songOrder = 1;
    gSave.info.inventory.quest.songSun = 1;

    gMmSave.info.playerData.isMagicAcquired = 1;
    gMmSave.info.playerData.isDoubleMagicAcquired = 1;
    gMmSave.info.playerData.magic = 2 * 0x30;
    gSaveContext.magicFillTarget = 0x60;

    gSave.info.inventory.ammo[ITS_MM_STICKS] = 30;
    gSave.info.inventory.ammo[ITS_MM_NUTS] = 40;
    gSave.info.inventory.ammo[ITS_MM_KEG] = 1;
    gSave.info.inventory.ammo[ITS_MM_BEANS] = 10;
    gSave.info.inventory.ammo[ITS_MM_BOW] = 50;
    gSave.info.inventory.ammo[ITS_MM_BOMBCHU] = 50;
    gSave.info.inventory.ammo[ITS_MM_BOMBS] = 40;
    gMmExtraAmmo.slingshotSeeds = 50;

    gSave.info.playerData.healthCapacity = 0x10 * 20;
    gSave.info.playerData.health = gSave.info.playerData.healthCapacity;
    gMmExtraFlags3.stoneAgony = 1;
    gMmExtraTrade.trade1 = 0x3f;
    gMmExtraTrade.trade2 = 0x1f;
    gMmExtraTrade.trade3 = 0x1f;
    gMmExtraItems.hookshot = 3;
    gMmExtraItems.ocarina = 3;
    gMmExtraItems.hammerGFS = 3;
    gMmExtraItems.boomPicto = 3;
    gCustomSave.ootSongs.value = 0xff;
    gMmExtraItems.bowSlingshot = 3;
    gMmExtraItems.stoneGerudoSkull = 7;
    gMmExtraItems.gibdoSpooky = 3;
    gMmExtraItems.fierceDeityAdult = 3;

    gSave.info.inventory.items[ITS_MM_TRADE1] = ITEM_MM_DEED_LAND;
    gSave.info.inventory.items[ITS_MM_TRADE2] = ITEM_MM_ROOM_KEY;
    gSave.info.inventory.items[ITS_MM_TRADE3] = ITEM_MM_PENDANT_OF_MEMORIES;

    gMmOwlFlags = 0x3ff;

    MM_SET_EVENT_WEEK(EV_MM_WEEK_HEALED_WITCH_WOODS);
    MM_SET_EVENT_WEEK(EV_MM_WEEK_SPIN_UPGRADE);
}
#endif

#if defined(GAME_OOT)
static void cheatAllItems(PlayState* play)
{
    MM_SET_EVENT_WEEK(EV_MM_WEEK_DRANK_CHATEAU_ROMANI);
    SetEventChk(EV_OOT_CHK_MASTER_SWORD_PULLED);
    SetEventChk(EV_OOT_CHK_MASTER_SWORD_CHAMBER);
    comboAddItemRaw(play, GI_OOT_SWORD_BIGGORON);
    gSharedCustomSave.extraSwordsOot = 0x07;
    gSharedCustomSave.ootChildShields = (1u << OOT_CHILD_SHIELD_DEKU) | (1u << OOT_CHILD_SHIELD_HERO);
    gSave.info.inventory.goldTokens = 100;
    gSharedCustomSave.foundMasterSword = 1;

    gSave.info.inventory.quest.gerudoCard = 1;
    gSave.info.inventory.quest.agonyStone = 1;

    gSave.info.inventory.items[ITS_OOT_STICKS] = ITEM_OOT_STICK;
    gSave.info.inventory.items[ITS_OOT_NUTS] = ITEM_OOT_NUT;
    gSave.info.inventory.items[ITS_OOT_BOMBS] = ITEM_OOT_BOMB;
    gSave.info.inventory.items[ITS_OOT_BOW] = ITEM_OOT_BOW;
    gSave.info.inventory.items[ITS_OOT_ARROW_FIRE] = ITEM_OOT_ARROW_FIRE;
    gSave.info.inventory.items[ITS_OOT_ARROW_ICE] = ITEM_OOT_ARROW_ICE;
    gSave.info.inventory.items[ITS_OOT_ARROW_LIGHT] = ITEM_OOT_ARROW_LIGHT;
    gSave.info.inventory.items[ITS_OOT_SLINGSHOT] = ITEM_OOT_SLINGSHOT;
    gSave.info.inventory.items[ITS_OOT_OCARINA] = ITEM_OOT_OCARINA_TIME;
    gSave.info.inventory.items[ITS_OOT_BOOMERANG] = ITEM_OOT_BOOMERANG;
    gSave.info.inventory.items[ITS_OOT_BOTTLE] = ITEM_OOT_SPRING_WATER_HOT;
    gSave.info.inventory.items[ITS_OOT_BOTTLE2] = ITEM_OOT_SPRING_WATER;
    gSave.info.inventory.items[ITS_OOT_BOTTLE3] = ITEM_OOT_BIG_POE;
    gSave.info.inventory.items[ITS_OOT_BOTTLE4] = ITEM_OOT_BIG_POE;
    gSave.info.inventory.items[ITS_OOT_BOMBCHU] = ITEM_OOT_BOMBCHU_10;
    gSave.info.inventory.items[ITS_OOT_TRADE_CHILD] = ITEM_OOT_ZELDA_LETTER;
    gSave.info.inventory.items[ITS_OOT_HAMMER] = ITEM_OOT_HAMMER;
    gSave.info.inventory.items[ITS_OOT_HOOKSHOT] = ITEM_OOT_LONGSHOT;
    gSave.info.inventory.items[ITS_OOT_LENS] = ITEM_OOT_LENS;
    comboAddItemRaw(play, GI_OOT_SPELL_WIND);
    comboAddItemRaw(play, GI_OOT_SPELL_FIRE);
    comboAddItemRaw(play, GI_OOT_SPELL_LOVE);
    gSave.info.inventory.items[ITS_OOT_MAGIC_BEAN] = ITEM_OOT_MAGIC_BEAN;

    gOotExtraItems.ocarina = 3;
    gOotExtraItems.hookshot = 3;
    gOotExtraItems.gfsHammer = 3;

    gSave.info.inventory.equipment.swords = 0x7;
    gSave.info.inventory.equipment.shields = 0x7;
    gSave.info.inventory.equipment.tunics = 0x7;
    gSave.info.inventory.equipment.boots = 0x7;

    gSave.info.inventory.upgrades.dekuStick = 3;
    gSave.info.inventory.upgrades.dekuNut = 3;
    gSave.info.inventory.upgrades.bulletBag = 3;
    gSave.info.inventory.upgrades.bombBag = 3;
    gSharedCustomSave.bombchuBagOot = 3;
    Inventory_UpdateMaxBombchu();
    gSave.info.inventory.upgrades.quiver = 3;
    gSave.info.inventory.upgrades.dive = 2;
    gSave.info.inventory.upgrades.wallet = 3;
    gSave.info.inventory.upgrades.strength = 3;
    gOotExtraFlags.bottomlessWallet = 1;
    gOotMaxRupees[3] = 9999;
    gWalletDigits[3] = 4;

    gSave.info.inventory.ammo[ITS_OOT_STICKS] = 10;
    gSave.info.inventory.ammo[ITS_OOT_SLINGSHOT] = 50;
    gSave.info.inventory.ammo[ITS_OOT_NUTS] = 40;
    gSave.info.inventory.ammo[ITS_OOT_BOMBS] = 40;
    gSave.info.inventory.ammo[ITS_OOT_BOW] = 50;
    gSave.info.inventory.ammo[ITS_OOT_BOMBCHU] = 50;
    gSave.info.inventory.ammo[ITS_OOT_MAGIC_BEAN] = 10;
    gSave.info.inventory.quest.songZelda = 1;
    gSave.info.inventory.quest.songSaria = 1;
    gSave.info.inventory.quest.songTime = 1;
    gSave.info.inventory.quest.songSun = 1;
    gSave.info.inventory.quest.songEpona = 1;
    gSave.info.inventory.quest.songStorms = 1;
    gSave.info.inventory.quest.songTpLight = 1;
    gSave.info.inventory.quest.songTpShadow = 1;
    gSave.info.inventory.quest.songTpWater = 1;
    gSave.info.inventory.quest.songTpFire = 1;
    gSave.info.inventory.quest.songTpForest = 1;
    gSave.info.inventory.quest.songTpSpirit = 1;

    gSave.info.playerData.isMagicAcquired = 1;
    gSave.info.playerData.isDoubleMagicAcquired = 1;
    gOotSave.info.playerData.magicLevel = 0;
    gSaveContext.magicFillTarget = 0x60;

    gSave.info.playerData.healthCapacity = 20 * 0x10;
    gSave.info.playerData.health = gSave.info.playerData.healthCapacity;

    gSave.info.playerData.rupees = 500;

    gOotExtraTrade.child = 0xffff;
    if (Config_Flag(CFG_OOT_TRANSFORM_DEKU))
        comboAddItemRaw(play, GI_OOT_MASK_DEKU);
    if (Config_Flag(CFG_OOT_TRANSFORM_GORON))
        gOotExtraTrade.child &= ~(1 << XITEM_OOT_CHILD_GORON_MASK);
    comboAddItemRaw(play, GI_OOT_MASK_GORON);
    if (Config_Flag(CFG_OOT_TRANSFORM_ZORA))
        gOotExtraTrade.child &= ~(1 << XITEM_OOT_CHILD_ZORA_MASK);
    comboAddItemRaw(play, GI_OOT_MASK_ZORA);
    if (Config_Flag(CFG_OOT_TRANSFORM_FIERCE_DEITY))
        comboAddItemRaw(play, GI_OOT_MASK_FIERCE_DEITY);

    gOotExtraTrade.adult = 0xffff;
    gOotExtraTrade.adult |= (1 << XITEM_OOT_ADULT_EYEBALL_FROG);
    gOotExtraTrade.adult |= (1 << XITEM_OOT_ADULT_EYE_DROPS);
    gOotExtraTrade.adult |= (1 << XITEM_OOT_ADULT_CLAIM_CHECK);
    gOotExtraItems.bottleAdultSlot = ITEM_OOT_CHATEAU;
    gOotExtraItems.bottleChildSlot = ITEM_OOT_SPRING_WATER;
    gOotExtraAmmo.kegAmmo = 1;
    gOotExtraItems.bombSlot = 0b11;
    gSave.info.inventory.items[ITS_OOT_TRADE_ADULT] = ITEM_OOT_POCKET_EGG;
    gSave.info.inventory.items[ITS_OOT_TRADE_CHILD] = ITEM_OOT_BUNNY_HOOD;

    SetEventChk(EV_OOT_CHK_EPONA);

    gCustomSave.hasElegy = 1;
    gCustomSave.hasSongHealing = 1;
    gCustomSave.hasSongSoaring = 1;

    gCustomSave.hasSongAwakening = 1;
    gCustomSave.hasSongGoronHalf = 1;
    gCustomSave.hasSongGoron = 1;
    gCustomSave.hasSongZora = 1;
    gCustomSave.hasSongOrder = 1;
    gOotExtraFlags.spinUpgrade = 1;
}
#endif

static void cheatAllSmallKeys(void)
{
    for (int dungeon = 0; dungeon < ARRAY_COUNT(g.maxKeysOot); ++dungeon)
    {
        u8 count = g.maxKeysOot[dungeon];
        if (!count)
            continue;
        if (gOotSave.info.inventory.dungeonKeys[dungeon] < count)
            gOotSave.info.inventory.dungeonKeys[dungeon] = count;
        if (gOotSave.info.inventory.dungeonItems[dungeon].maxKeys < count)
            gOotSave.info.inventory.dungeonItems[dungeon].maxKeys = count;
    }

    if (gOotSave.info.inventory.dungeonKeys[SCE_OOT_TREASURE_SHOP] < 6)
        gOotSave.info.inventory.dungeonKeys[SCE_OOT_TREASURE_SHOP] = 6;

    for (int dungeon = 0; dungeon < ARRAY_COUNT(g.maxKeysMm); ++dungeon)
    {
        u8 count = g.maxKeysMm[dungeon];
        if (!count)
            continue;
        s8* keys = MmKeyCount(dungeon);
        if (*keys < count)
            *keys = count;
        if (gMmSave.info.inventory.dungeonItems[dungeon].maxKeys < count)
            gMmSave.info.inventory.dungeonItems[dungeon].maxKeys = count;
    }
}

static void debugApplyCheats(void)
{
    if (CHEAT_ON(CHEAT_ALL_ITEMS))
    {
        cheatAllItems(gPlay);
        cheatAllSmallKeys();
        CHEAT_CLEAR(CHEAT_ALL_ITEMS);
    }

    if (CHEAT_ON(CHEAT_HEALTH))
        gSave.info.playerData.health = gSave.info.playerData.healthCapacity;

    if (CHEAT_ON(CHEAT_MAGIC))
    {
#if defined(GAME_OOT)
        gSave.info.playerData.magic = gSave.info.playerData.isDoubleMagicAcquired ? 0x60 : gSave.info.playerData.isMagicAcquired ? 0x30 : 0;
#else
        gSave.info.playerData.magic = gSave.info.playerData.isDoubleMagicAcquired ? 0x60 : gSave.info.playerData.isMagicAcquired ? 0x30 : 0;
#endif
    }

    if (CHEAT_ON(CHEAT_AMMO))
    {
#if defined(GAME_OOT)
        gSave.info.inventory.ammo[ITS_OOT_STICKS] = 30;
        gSave.info.inventory.ammo[ITS_OOT_NUTS] = 40;
        gSave.info.inventory.ammo[ITS_OOT_SLINGSHOT] = 50;
        gSave.info.inventory.ammo[ITS_OOT_BOMBS] = 40;
        gSave.info.inventory.ammo[ITS_OOT_BOW] = 50;
        gSave.info.inventory.ammo[ITS_OOT_BOMBCHU] = 50;
#else
        gSave.info.inventory.ammo[ITS_MM_STICKS] = 30;
        gSave.info.inventory.ammo[ITS_MM_NUTS] = 40;
        gSave.info.inventory.ammo[ITS_MM_KEG] = 1;
        gSave.info.inventory.ammo[ITS_MM_BEANS] = 10;
        gSave.info.inventory.ammo[ITS_MM_BOW] = 50;
        gSave.info.inventory.ammo[ITS_MM_BOMBCHU] = 50;
        gSave.info.inventory.ammo[ITS_MM_BOMBS] = 40;
        gMmExtraAmmo.slingshotSeeds = 50;
#endif
    }
}

void Debug_Update(void)
{
    GraphicsContext* ctx;
    Gfx* opaOriginal;
    Gfx* opaTarget;
    Gfx* opaNew;

    debugApplyCheats();

    if (sDebugPage)
    {
        ctx = gPlay->state.gfxCtx;
        opaOriginal = ctx->polyOpa.append;
        ctx->polyOpa.append++;
        opaTarget = ctx->polyOpa.append;

        OPEN_DISPS(gPlay->state.gfxCtx);
        gDPSetRenderMode(POLY_OPA_DISP++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 0, 0xc0);
        gDPFillRectangle(POLY_OPA_DISP++, 0, 0, 319, 239);
        gDPPipeSync(POLY_OPA_DISP++);
        gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0xff, 0xff, 0xff, 0xff);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);
        CLOSE_DISPS();
        kDebugMenuFuncs[sDebugPage](0);
#if defined(GAME_OOT)
        if (gFlowerPlacerDebugDraw)
            gFlowerPlacerDebugDraw(gPlay);
#endif
        gSPEndDisplayList(ctx->polyOpa.append++);

        opaNew = ctx->polyOpa.append;
        gSPBranchList(opaOriginal, opaNew);
        gSPDisplayList(ctx->overlay.append++, opaTarget);
    }
    else
    {
        DebugHandler_None(0);
    }
}
#endif
