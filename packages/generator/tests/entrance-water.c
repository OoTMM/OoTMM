#include <combo.h>
#include <combo/context.h>
#include <combo/entrance.h>
#include <combo/play.h>

#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)

extern u32 Door_SetupFirstRoom(PlayState*, RoomContext*);
extern void Play_TransitionDone(PlayState*);

ComboContext gComboCtx;
ComboGlobal g;
SharedCustomSave gSharedCustomSave;
static PlayState play;
static Player player;
static TransitionActorEntry door;
static int landRespawns;

#if defined(GAME_OOT)
# include "../src/oot/weather.c"
# define SOURCE (ENTR_OOT_MQ_DOOR_BASE | 0x100)
# define DEST   (ENTR_OOT_DOOR_BASE | 0x201)
OotSaveContext gSaveContext;
u8 OotPlayerForm(void) { return ITEM_NONE; }
int GetEventChk(int index) { return BITMAP16_GET(gSave.info.eventsChk, index); }
#else
# define SOURCE 0x20a01
# define DEST   0x20600
MmSaveContext gSaveContext;
OotSave gOotSave;
u8 comboMmFwAge(void) { return 0; }
OotFaroreWind* Age_GetFaroreOot(int age) { __builtin_trap(); }
#endif

int Config_IsMq(int dungeonId) { return 0; }
int Config_Flag(int flag) { return flag == CFG_ER_DOORS || flag == CFG_MM_SCALES; }
float Math_CosS(s16 angle) { return 1.f; }
float Math_SinS(s16 angle) { return 0.f; }
void PlaySound(u16 soundId) {}
void Multi_InfoEntrance(u32 original, u32 entrance, u8 age) {}
u32 Play_EntranceForOverride(u32 id) { return id; }
u32 Play_GrottoExitEntrance(PlayState* p) { __builtin_trap(); }
void Play_GameSwitch(PlayState* p, u32 id) { __builtin_trap(); }
u32 Play_ApplyCustomEntrance(u32 id) { return id > 0xffff ? Door_DecodeEntrance(id) : id; }
u32 Room_SetupFirstRoom(PlayState* p, RoomContext* ctx) { return 0; }

u32 __wrap_comboEntranceOverride(u32 id)
{
    if (id == SOURCE)
        return DEST;
#if defined(GAME_OOT)
    if (id == ENTR_OOT_HOUSE_LINK)
        return ENTR_OOT_LAKE_HYLIA_FROM_ZORA_DOMAIN;
    if (id == (0x50000000 | ENTR_OOT_HOUSE_LINK))
        return ENTR_OOT_KOKIRI_FOREST_FROM_LINK;
#endif
    if (id == 0x123 || id == 0x124)
        return 0x321;
    if (id == 0x50000123)
        return 0x456;
    if (id == 0x125)
        return id;
    return ENTR_INVALID;
}

void Play_SetRespawnData(PlayState* p, s32 mode, u16 entrance, s32 room, s32 params, const Vec3f* pos, s16 yaw)
{
    ++landRespawns;
}

static void arrive(u32 waterReturn)
{
    gComboCtx.waterReturn = waterReturn;
    play.state.running = 1;
    play.roomCtx.curRoom.num = 1;
    play.transitionTrigger = 0;
    gSaveContext.respawnFlag = 0;
    g.bronzeScaleTimer = g.bronzeScaleSolidGround = 0;
    Entrance_InitWaterReturn(&play);
}

static void finishTransition(void)
{
    play.state.running = 0;
    Play_TransitionDone(&play);
    gSave.entrance = play.nextEntrance;
    play.transitionTrigger = TRANS_TRIGGER_OFF;
}

static void takeEntrance(u32 source)
{
    comboTransition(&play, source);
    gIsEntranceOverride = 1;
    finishTransition();
    arrive(gComboCtx.waterReturn);
}

#if defined(GAME_OOT)
static int checkLakeWaterLevels(void)
{
    WaterBox boxes[] = {
        { .ySurface = -873 }, { .ySurface = -1113 }, { .ySurface = -1313 }, { .ySurface = -1313 }
    };
    CollisionHeader lake = { .numWaterBoxes = ARRAY_COUNT(boxes), .waterBoxes = boxes };
    play.colCtx.colHeader = &lake;
    play.sceneId = SCE_OOT_LAKE_HYLIA;
    gSave.age = AGE_CHILD;
    InitLakeHyliaWater(&play);
    CHECK(boxes[2].ySurface == -1313);

    gSave.age = AGE_ADULT;
    BITMAP16_SET(gSave.info.eventsChk, EV_OOT_CHK_LAKE_HYLIA_WATER);
    InitLakeHyliaWater(&play);
    CHECK(boxes[2].ySurface == -1313);
    BITMAP16_CLEAR(gSave.info.eventsChk, EV_OOT_CHK_LAKE_HYLIA_WATER);
    gSaveContext.sceneSetupId = 4;
    InitLakeHyliaWater(&play);
    CHECK(boxes[2].ySurface == -1313);

    gSaveContext.sceneSetupId = 2;
    InitLakeHyliaWater(&play);
    CHECK(boxes[0].ySurface == -873 && boxes[1].ySurface == -1193);
    CHECK(boxes[2].ySurface == -1993 && boxes[3].ySurface == -1993);
    play.colCtx.colHeader = NULL;
    return 0;
}
#endif

int main(void)
{
    play.numRooms = 2;
    play.transiActorCtx.list = &door;
    play.transiActorCtx.numActors = 1;
    door.sides[DEST & 1].room = 1;
    play.actorCtx.actors[2].first = &player.actor;
#if defined(GAME_MM)
    player.transformation = MM_PLAYER_FORM_HUMAN;
#endif
    comboTransition(&play, SOURCE);
    gIsEntranceOverride = 1;
    finishTransition();
    CHECK(gComboCtx.waterReturn == Entrance_ToAbsolute(SOURCE ^ 1));
    Door_SetupFirstRoom(&play, &play.roomCtx);
    CHECK(gSaveContext.respawn[RESPAWN_MODE_DOWN].roomIndex == 1);
    arrive(gComboCtx.waterReturn);
    player.stateFlags1 = PLAYER_ACTOR_STATE_WATER;
    for (int i = 0; i < 18; ++i)
        Player_HandleBronzeScale(&player, &play);
    CHECK(!play.transitionTrigger);
    Player_HandleBronzeScale(&player, &play);
    CHECK(!landRespawns && play.transitionTrigger == TRANS_TRIGGER_START);
    CHECK(!gIsEntranceOverride && !gSaveContext.respawnFlag && g.nextEntrance == (SOURCE ^ 1));
    CHECK(!Entrance_TryWaterReturn(&play));
    finishTransition();
    Player_HandleBronzeScale(&player, &play);
    CHECK(!landRespawns && !gSaveContext.respawnFlag && !play.transitionTrigger);
    Door_SetupFirstRoom(&play, &play.roomCtx);
    play.roomCtx.curRoom.num = 0;
    Entrance_InitWaterReturn(&play);
    CHECK(!Entrance_TryWaterReturn(&play));
#if defined(GAME_OOT)
    takeEntrance(ENTR_OOT_HOUSE_LINK);
    CHECK(gSave.entrance == ENTR_OOT_LAKE_HYLIA_FROM_ZORA_DOMAIN);
    for (int i = 0; i < 19; ++i)
        Player_HandleBronzeScale(&player, &play);
    CHECK(play.transitionTrigger == TRANS_TRIGGER_START);
    finishTransition();
    CHECK(gSave.entrance == ENTR_OOT_KOKIRI_FOREST_FROM_LINK);
    Player_HandleBronzeScale(&player, &play);
    CHECK(!landRespawns && !gSaveContext.respawnFlag && !play.transitionTrigger);
#endif
    takeEntrance(0x123);
    player.stateFlags1 = 0;
    player.actor.bgCheckFlags = BGCHECKFLAG_GROUND;
    player.actor.floorBgId = BGCHECK_SCENE;
    Player_HandleBronzeScale(&player, &play);
    player.stateFlags1 = PLAYER_ACTOR_STATE_WATER;
    Player_HandleBronzeScale(&player, &play);
    CHECK(landRespawns == 1 && gSaveContext.respawnFlag == 1);
    takeEntrance(0x123);
    CHECK(Entrance_TryWaterReturn(&play) && g.nextEntrance == 0x456);
    gLastEntrance = 0x654;
    takeEntrance(0x124);
    CHECK(Entrance_TryWaterReturn(&play) && g.nextEntrance == 0x654);
    arrive(0x80020a00);
    CHECK(Entrance_TryWaterReturn(&play) && g.nextEntrance == Entrance_ToRelative(0x80020a00));
    arrive(ENTR_OOT_DOOR_BASE);
    CHECK(Entrance_TryWaterReturn(&play) && g.nextEntrance == Entrance_ToRelative(ENTR_OOT_DOOR_BASE));
    arrive(0);
    CHECK(Entrance_TryWaterReturn(&play) && g.nextEntrance == Entrance_ToRelative(0));
    takeEntrance(0x125);
    CHECK(!Entrance_TryWaterReturn(&play));
    takeEntrance(0x126);
    CHECK(!Entrance_TryWaterReturn(&play));
    takeEntrance(0x123);
    play.roomCtx.curRoom.num = 0;
    CHECK(!Entrance_TryWaterReturn(&play));
    takeEntrance(0x123);
    Entrance_InitWaterReturn(&play);
    CHECK(!Entrance_TryWaterReturn(&play));
#if defined(GAME_OOT)
    return checkLakeWaterLevels();
#else
    return 0;
#endif
}
