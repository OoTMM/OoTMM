#include <combo.h>
#include <combo/entrance.h>
#include <combo/audio.h>
#include <combo/play.h>
#include <combo/global.h>
#include <combo/config.h>
#include <combo/dungeon.h>
#if defined(GAME_OOT)
# include <combo/oot/actors/Door_Shutter.h>
#endif

static u32 sDoorEntrance;

#if defined(GAME_OOT)
static const u16 kDungeonEntrances[] = {
    ENTR_OOT_DEKU_TREE,
    ENTR_OOT_DODONGO_CAVERN,
    ENTR_OOT_JABU_JABU,
    ENTR_OOT_TEMPLE_FOREST,
    ENTR_OOT_TEMPLE_FIRE,
    ENTR_OOT_TEMPLE_WATER,
    ENTR_OOT_TEMPLE_SPIRIT,
    ENTR_OOT_TEMPLE_SHADOW,
    ENTR_OOT_BOTTOM_OF_THE_WELL,
    ENTR_OOT_ICE_CAVERN,
    ENTR_OOT_GANON_TOWER,
    ENTR_OOT_GERUDO_TRAINING_GROUNDS,
    0xFFFF,
    ENTR_OOT_GANON_CASTLE,
};

static u32 GetSceneEntranceForDoors(u16 sceneId)
{
    switch (sceneId)
    {
        case SCE_OOT_DEKU_TREE:
        case SCE_OOT_DODONGO_CAVERN:
        case SCE_OOT_INSIDE_JABU_JABU:
        case SCE_OOT_TEMPLE_FOREST:
        case SCE_OOT_TEMPLE_FIRE:
        case SCE_OOT_TEMPLE_WATER:
        case SCE_OOT_TEMPLE_SPIRIT:
        case SCE_OOT_TEMPLE_SHADOW:
        case SCE_OOT_BOTTOM_OF_THE_WELL:
        case SCE_OOT_ICE_CAVERN:
        case SCE_OOT_GANON_TOWER:
        case SCE_OOT_GERUDO_TRAINING_GROUND:
        case SCE_OOT_INSIDE_GANON_CASTLE:
            return kDungeonEntrances[sceneId];
        case SCE_OOT_RANCH_HOUSE_SILO:
            if (gSave.entrance != ENTR_OOT_SILO) {
                return ENTR_OOT_HOUSE_LON_LON;
            }
            break;
        case SCE_OOT_HYRULE_CASTLE:
            return ENTR_OOT_HYRULE_CASTLE;
    }
    return gSave.entrance;
}
#endif

static u32 Door_Id(PlayState* play, u32 index, u32 side)
{
#if defined(GAME_MM)
    return 0x20000 | (gSave.entrance & 0xfe00) | (index << 1) | side;
#else
    return (Play_ExpandMQ(play, play->sceneId) != play->sceneId ? ENTR_OOT_MQ_DOOR_BASE : ENTR_OOT_DOOR_BASE) |
          (GetSceneEntranceForDoors(play->sceneId) << 8) | (index << 1) | side;
#endif
}

static int sHomeRoom = -1;
static int sHomeDungeon;

static int Door_FindRoomHome(PlayState* play, int room)
{
    u8 queue[128];
    u8 visited[16] = { 0 };
    int count = 1;

    queue[0] = room;
    BITMAP8_SET(visited, room);
    for (int n = 0; n < count; ++n)
    {
        room = queue[n];
        for (int i = 0; i < play->transiActorCtx.numActors; ++i)
        {
            TransitionActorEntry* door = &play->transiActorCtx.list[i];
            int side = door->sides[0].room == room;
            int next;
            u32 value;

            if (!side && door->sides[1].room != room)
                continue;
            value = comboEntranceOverride(0x20000000 | Door_Id(play, i, side));
            if (value != ENTR_INVALID)
                return Entrance_ToAbsolute(value);

            next = door->sides[side].room;
            if (next >= 0 && !BITMAP8_GET(visited, next))
            {
                if (comboEntranceOverride(0x20000000 | Door_Id(play, i, !side)) != ENTR_INVALID)
                    continue;
                BITMAP8_SET(visited, next);
                queue[count++] = next;
            }
        }
    }
    return -1;
}

int Door_RoomHome(PlayState* play)
{
    int room = play->roomCtx.curRoom.num;
    if (!Config_Flag(CFG_ER_DOORS_MIX_ROOMS) || room < 0 || !play->transiActorCtx.list)
        return -1;
    if (room == sHomeRoom)
        return sHomeDungeon;

    sHomeRoom = room;
    sHomeDungeon = Door_FindRoomHome(play, room);
    return sHomeDungeon;
}

int Door_BossRequirement(u32 entrance)
{
    static const u8 scenes[] = {
        SCE_OOT_TEMPLE_FOREST, SCE_OOT_TEMPLE_FIRE, SCE_OOT_TEMPLE_WATER,
        SCE_OOT_TEMPLE_SHADOW, SCE_OOT_TEMPLE_SPIRIT,
    };
    u32 value;
    int home;

    if (!Config_Flag(CFG_ER_DOORS_MIX_ROOMS))
        return -1;
    value = comboEntranceOverride(0x20000000 | entrance);
    if (value == ENTR_INVALID)
        return -1;
    home = Entrance_ToAbsolute(value);
    if (home == DUNGEONID_DODONGOS_CAVERN || home == DUNGEONID_JABU_JABU)
        return Config_Flag(CFG_OOT_NO_BOSS_KEY) || gOotSave.info.inventory.dungeonItems[home].bossKey;
    if (home >= DUNGEONID_TEMPLE_FOREST && home <= DUNGEONID_TEMPLE_SPIRIT)
        return Config_Flag(CFG_OOT_NO_BOSS_KEY) ||
            gOotSave.info.inventory.dungeonItems[scenes[home - DUNGEONID_TEMPLE_FOREST]].bossKey;
    if (home >= DUNGEONID_TEMPLE_WOODFALL && home <= DUNGEONID_TEMPLE_STONE_TOWER_INVERTED)
        return Config_Flag(CFG_MM_NO_BOSS_KEY) ||
            gMmSave.info.inventory.dungeonItems[home - DUNGEONID_TEMPLE_WOODFALL].bossKey;
    return -1;
}

int Door_SceneBossRequirement(void)
{
    switch (gPlay->sceneId)
    {
#if defined(GAME_OOT)
    case SCE_OOT_TEMPLE_FOREST: return Door_BossRequirement(ENTR_OOT_BOSS_TEMPLE_FOREST);
    case SCE_OOT_TEMPLE_FIRE: return Door_BossRequirement(ENTR_OOT_BOSS_TEMPLE_FIRE);
    case SCE_OOT_TEMPLE_WATER: return Door_BossRequirement(ENTR_OOT_BOSS_TEMPLE_WATER);
    case SCE_OOT_TEMPLE_SPIRIT: return Door_BossRequirement(ENTR_OOT_BOSS_TEMPLE_SPIRIT);
    case SCE_OOT_TEMPLE_SHADOW: return Door_BossRequirement(ENTR_OOT_BOSS_TEMPLE_SHADOW);
#else
    case SCE_MM_TEMPLE_WOODFALL: return Door_BossRequirement(ENTR_MM_BOSS_TEMPLE_WOODFALL);
    case SCE_MM_TEMPLE_SNOWHEAD: return Door_BossRequirement(ENTR_MM_BOSS_TEMPLE_SNOWHEAD);
    case SCE_MM_TEMPLE_GREAT_BAY: return Door_BossRequirement(ENTR_MM_BOSS_TEMPLE_GREAT_BAY);
    case SCE_MM_TEMPLE_STONE_TOWER_INVERTED: return Door_BossRequirement(ENTR_MM_BOSS_TEMPLE_STONE_TOWER);
#endif
    default: return -1;
    }
}

int Door_HomeBossKey(void)
{
    int required = Door_SceneBossRequirement();
    if (required >= 0)
        return required;
#if defined(GAME_OOT)
    return gOotSave.info.inventory.dungeonItems[gSaveContext.mapIndex].bossKey;
#else
    return gMmSave.info.inventory.dungeonItems[gSaveContext.dungeonId2].bossKey;
#endif
}

#define DOOR_HOME_FREE 0xffff

static TransitionActorEntry* Door_LockEntry(PlayState* play, u32 index)
{
    if (!Config_Flag(CFG_ER_DOORS_MIX_ROOMS) || !play->transiActorCtx.list || index >= play->transiActorCtx.numActors)
        return NULL;
    return &play->transiActorCtx.list[index];
}

static u32 Door_SideLock(PlayState* play, u32 index, u32 side)
{
    u32 value = comboEntranceOverride(0x40000000 | Door_Id(play, index, side));
    return value == ENTR_INVALID ? ENTR_INVALID : Entrance_ToAbsolute(value);
}

#if defined(GAME_OOT)
static u32 Door_SameRoomLock(PlayState* play, u32 index, f32 playerZ)
{
    u32 lock = Door_SideLock(play, index, playerZ < 0.f);
    if (lock == ENTR_INVALID && !(play->transiActorCtx.list[index].params & 0x3c0))
        return DOOR_HOME_FREE;
    return lock;
}
#endif

static u32 Door_HomeLock(PlayState* play, Actor* actor)
{
    u32 index = (u16)actor->params >> 10;
    TransitionActorEntry* entry = Door_LockEntry(play, index);

    if (!entry)
        return ENTR_INVALID;
#if defined(GAME_OOT)
    if (actor->id == ACTOR_DOOR_SHUTTER && entry->sides[0].room == entry->sides[1].room)
    {
        Vec3f relative;
        Actor_WorldToActorCoords(actor, &relative, &GET_PLAYER(play)->actor.world.pos);
        return Door_SameRoomLock(play, index, relative.z);
    }
#endif
    return Door_SideLock(play, index, entry->sides[0].room == play->roomCtx.curRoom.num);
}

static u16 Door_UnbarShutter(PlayState* play, u16 params)
{
#if defined(GAME_OOT)
    if ((params & 0x3ff) == 0x00bf && (play->sceneId == SCE_OOT_TEMPLE_WATER ||
        (play->sceneId == SCE_OOT_TEMPLE_FIRE && Config_IsMq(MQ_TEMPLE_FIRE))))
        return params & ~0x3c0;
    if (play->sceneId == SCE_OOT_TEMPLE_FIRE && Config_IsMq(MQ_TEMPLE_FIRE) && (params & 0x3ff) == 0x01fd)
        return (params & ~0x3c0) | 0x80;
#else
    if ((params & 0x380) == 0x180 &&
        (Config_Flag(CFG_ER_DOORS_OVERWORLD) ||
         (play->sceneId != SCE_MM_OPENING && play->sceneId != SCE_MM_SAKON_HIDEOUT)))
    {
        u32 id = Door_Id(play, params >> 10, 0);
        if (id == (ENTR_MM_TEMPLE_SNOWHEAD_MAIN_ROOM_DOOR_TO_BOSS_KEY_ENCLOSURE & ~1) &&
            !Flags_GetClear(play, 12))
            return params;
        if (id == ENTR_MM_TEMPLE_STONE_TOWER_ENTRANCE_ROOM_DOOR_TO_EYEGORE_BRIDGE_ROOM ||
            id == ENTR_MM_TEMPLE_STONE_TOWER_EYEGORE_BRIDGE_ROOM_DOOR_TO_BEFORE_WATER_BRIDGE)
            return (params & ~0x3ff) | 0x100 | 0x1c;

        /* Miniboss exits must still wait for the room clear flag. */
        if (id == ENTR_MM_TEMPLE_SNOWHEAD_UPPER_WIZZROBE_ROOM_BARRED_DOOR_TO_MAIN_ROOM ||
            id == ENTR_MM_TEMPLE_GREAT_BAY_GEKKO_ROOM_BARRED_DOOR_TO_COMPASS_ROOM ||
            id == ENTR_MM_TEMPLE_STONE_TOWER_LIGHT_ARROW_ROOM_DOOR_TO_WIND_ROOM)
            return (params & ~0x380) | 0x80;
        return params & ~0x380;
    }
#endif
    return params;
}

u16 Door_ApplyLock(PlayState* play, s16 actorId, u16 params)
{
    u32 index = params >> 10;
    TransitionActorEntry* entry;
    u32 side;
    u32 lock;
    if (actorId != ACTOR_DOOR_SHUTTER
#if defined(GAME_OOT)
        && actorId != ACTOR_EN_DOOR
#endif
    )
        return params;
    if (actorId == ACTOR_DOOR_SHUTTER && Config_Flag(CFG_ER_DOORS))
        params = Door_UnbarShutter(play, params);
    entry = Door_LockEntry(play, index);
    if (!entry)
        return params;
    side = entry->sides[0].room == play->roomCtx.curRoom.num;
    lock = Door_SideLock(play, index, side);
#if defined(GAME_OOT)
    if (actorId == ACTOR_DOOR_SHUTTER && entry->sides[0].room == entry->sides[1].room &&
        (lock == ENTR_INVALID || lock == DOOR_HOME_FREE))
        lock = Door_SideLock(play, index, side ^ 1);
#endif
    if (lock == ENTR_INVALID || lock == DOOR_HOME_FREE)
        return params;
#if defined(GAME_OOT)
    if (actorId == ACTOR_EN_DOOR)
        return (params & ~0x380) | 0x80;
    return (params & ~0x3c0) | 0x2c0;
#else
    return (params & ~0x380) | 0x200;
#endif
}

static int Door_IsLockOpen(u32 lock)
{
    if (lock == ENTR_INVALID)
        return -1;
    if (lock == DOOR_HOME_FREE)
        return 1;
    return !!BITMAP8_GET(gSharedCustomSave.homeLocks, (lock >> 8));
}

int Door_HomeUnlocked(PlayState* play, Actor* actor)
{
    return Door_IsLockOpen(Door_HomeLock(play, actor));
}

#if defined(GAME_OOT)
void DoorShutter_GetPlayerPos(DoorShutter* door, Vec3f* relative, Vec3f* pos)
{
    Actor* actor = &door->dyna.actor;
    u32 index = GET_TRANSITION_ACTOR_INDEX(actor);
    TransitionActorEntry* entry;
    int unlocked;

    Actor_WorldToActorCoords(actor, relative, pos);
    if (door->doorType != 0x0b)
        return;
    entry = Door_LockEntry(gPlay, index);
    if (!entry || entry->sides[0].room != entry->sides[1].room)
        return;
    unlocked = Door_IsLockOpen(Door_SameRoomLock(gPlay, index, relative->z));
    if (unlocked >= 0)
        door->unlockTimer = unlocked ? 0 : 10;
}
#else
int DoorShutter_UseBackSide(Actor* actor, int backSide)
{
    /* This shutter faces away from Eyegore. Check the switch only on the bridge side. */
    if (Door_Id(gPlay, (u16)actor->params >> 10, 0) ==
        ENTR_MM_TEMPLE_STONE_TOWER_ENTRANCE_ROOM_DOOR_TO_EYEGORE_BRIDGE_ROOM)
        return !backSide;
    return backSide;
}
#endif

static s8* Door_KeyPool(u32 lock)
{
    if (lock != ENTR_INVALID)
    {
        if (lock & 0x80)
            return MmKeyCount(lock & 0x7f);
        return &gOotSave.info.inventory.dungeonKeys[lock & 0x7f];
    }
#if defined(GAME_OOT)
    return &gOotSave.info.inventory.dungeonKeys[gSaveContext.mapIndex];
#else
    return &gMmSave.info.inventory.dungeonKeys[gSaveContext.dungeonId2];
#endif
}

int Door_KeyCount(Actor* actor)
{
    u32 lock = Door_HomeLock(gPlay, actor);
    return lock == DOOR_HOME_FREE ? 1 : *Door_KeyPool(lock);
}

void Door_SpendKey(Actor* actor)
{
    u32 lock = Door_HomeLock(gPlay, actor);
    if (lock == DOOR_HOME_FREE)
        return;
    if (lock != ENTR_INVALID)
        BITMAP8_SET(gSharedCustomSave.homeLocks, (lock >> 8));
    --*Door_KeyPool(lock);
}

void Door_ShutterSpendKey(Actor* actor)
{
    Door_SpendKey(actor);
    Actor_PlaySfx(actor, 0x287c);
}

void Player_StartRoomTransition(PlayState* play, Actor* door, s32 direction)
{
    u32 index;
    u32 side = direction > 0 ? 0 : 1;
    u32 key;
    u32 override;
    s32 room;

    index = (u16)door->params >> 10;
    if (index >= play->transiActorCtx.numActors || !play->transiActorCtx.list)
        return;

#if defined(GAME_MM)
    if (door->id == ACTOR_EN_DOOR && Door_HomeUnlocked(play, door) == 0)
    {
        if (Door_KeyCount(door) <= 0)
            return;
        Door_SpendKey(door);
    }
#endif
    key = Door_Id(play, index, side);
    override = comboEntranceOverride(key);
    if (override != ENTR_INVALID && override != key)
    {
        comboTransition(play, key);
        gIsEntranceOverride = 1;
        return;
    }

    room = play->transiActorCtx.list[index].sides[side].room;
    if (room >= 0 && room < play->numRooms && room != play->roomCtx.curRoom.num)
        Room_StartRoomTransition(play, &play->roomCtx, room);
}

u32 Door_DecodeEntrance(u32 entrance)
{
    sDoorEntrance = entrance;
#if defined(GAME_OOT)
    return (entrance >> 8) & 0xfff;
#else
    return entrance & 0xfe00;
#endif
}

#if defined(GAME_OOT)
static int Door_OpenStairLanding(PlayState* play, TransitionActorEntry* entry)
{
    if (play->sceneId != SCE_OOT_TEMPLE_FIRE || Config_IsMq(MQ_TEMPLE_FIRE) ||
        entry->id != ACTOR_DOOR_SHUTTER || entry->params != 0x00bd || entry->sides[1].room != 14)
        return 0;
    entry->params &= ~0x3c0;
    return 1;
}

static void Door_CheckStairRespawn(PlayState* play)
{
    const u32 index = (ENTR_OOT_TEMPLE_FIRE_FIRE_WALL_MAZE_ROOM_DOOR_TO_AFTER_HAMMER_ROOM >> 1) & 0x7f;
    const OotRespawnData* spawn;
    TransitionActorEntry* entry;

    if (play->sceneId != SCE_OOT_TEMPLE_FIRE || !play->transiActorCtx.list ||
        index >= play->transiActorCtx.numActors || gSaveContext.respawnFlag <= 0 ||
        gSaveContext.respawnFlag > RESPAWN_MODE_TOP + 1)
        return;

    spawn = &gSaveContext.respawn[gSaveContext.respawnFlag - 1];
    entry = &play->transiActorCtx.list[index];
    if (spawn->roomIndex == 14 && spawn->pos.y == entry->pos.y &&
        spawn->yaw == entry->rotY && spawn->entrance == gSave.entrance)
        Door_OpenStairLanding(play, entry);
}

static int sHammerDropArrival;

int Door_SkipHammerTotem(PlayState* play, u16 params)
{
    return sHammerDropArrival && play->sceneId == SCE_OOT_TEMPLE_FIRE &&
        play->roomCtx.curRoom.num == 13 && (params == 0x1501 || params == 0x1600);
}

static OotRespawnData sLastDoor;

int Door_Respawn(PlayState* play)
{
    if (!sLastDoor.playerParams)
        return 0;
    gSaveContext.respawn[RESPAWN_MODE_RETURN] = sLastDoor;
    gSaveContext.respawn[RESPAWN_MODE_DOWN] = sLastDoor;
    play->nextEntrance = sLastDoor.entrance;
    gSaveContext.respawnFlag = RESPAWN_MODE_RETURN + 1;
    return 1;
}
#endif

static void Door_SetSpawn(PlayState* play, u32 id)
{
    u32 index = (id >> 1) & 0x7f;
    u32 side = id & 1;
    TransitionActorEntry* entry;
    f32 offset = 40.f;
#if defined(GAME_OOT)
    OotRespawnData spawn = { 0 };
#else
    RespawnData spawn = { 0 };
#endif

#if defined(GAME_OOT)
    static TransitionActorEntry gate = {
        { { 0, -1 }, { 0, -1 } }, ACTOR_EN_DOOR, { 1224, 1292, 944 }, 0x2a00, 0x3f,
    };
    if (gSave.age == AGE_ADULT && (id == ENTR_OOT_HYRULE_CASTLE_GATE_DOOR_TO_LADDER ||
                                  id == ENTR_OOT_HYRULE_CASTLE_LADDER_DOOR_TO_GATE))
    {
        entry = &gate;
        side ^= 1;
    }
    else
#endif
    {
        if (index >= play->transiActorCtx.numActors || !play->transiActorCtx.list)
            return;
        entry = &play->transiActorCtx.list[index];
    }
    if (entry->sides[side].room < 0 || entry->sides[side].room >= play->numRooms)
        return;

    spawn.roomIndex = entry->sides[side].room;
    spawn.entrance = gSave.entrance;
    spawn.playerParams = 0x0eff;
    spawn.pos.y = entry->pos.y;
#if defined(GAME_OOT)
    spawn.yaw = entry->rotY;
    if (play->sceneId == SCE_OOT_INSIDE_JABU_JABU && entry->id == ACTOR_DOOR_SHUTTER)
    {
        switch ((entry->params >> 6) & 0xf)
        {
        case 0: case 1: case 2: case 3: case 7: case 9: case 10: case 11:
            spawn.pos.y -= 80.f;
            break;
        }
    }
    if (id == ENTR_OOT_MQ_ICE_CAVERN_BOSS_ROOM_DOOR_TO_AFTER_BOSS_CORRIDOR && Config_IsMq(MQ_ICE_CAVERN))
        spawn.tempSwitchFlags |= 1u << (0x28 - 0x20);
    if (id == ENTR_OOT_TEMPLE_FIRE_FIRE_WALL_MAZE_ROOM_DOOR_TO_AFTER_HAMMER_ROOM &&
        Door_OpenStairLanding(play, entry))
        offset = 96.f;
    if (id == ENTR_OOT_TEMPLE_FIRE_AFTER_HAMMER_ROOM_DOOR_TO_HAMMER_ROOM ||
        id == ENTR_OOT_TEMPLE_FIRE_BOSS_KEY_LOOP_FIRST_ROOM_DOOR_TO_ENTRANCE_ROOM)
        offset = 128.f;
#else
    spawn.yaw = DEG_TO_BINANG(((u16)entry->rotY >> 7) & 0x1ff);
#endif
    if (!side)
        spawn.yaw += 0x8000;
    spawn.pos.x = entry->pos.x + Math_SinS(spawn.yaw) * offset;
    spawn.pos.z = entry->pos.z + Math_CosS(spawn.yaw) * offset;
    gSaveContext.respawn[RESPAWN_MODE_DOWN] = spawn;
#if defined(GAME_OOT)
    gSaveContext.respawn[RESPAWN_MODE_RETURN] = spawn;
    gSaveContext.respawnFlag = RESPAWN_MODE_RETURN + 1;
    sLastDoor = spawn;
#else
    gSaveContext.respawn[RESPAWN_MODE_TOP] = spawn;
    gSaveContext.respawnFlag = RESPAWN_MODE_TOP + 1;
#endif
}

u32 Door_SetupFirstRoom(PlayState* play, RoomContext* roomCtx)
{
    u32 id = sDoorEntrance;
    sDoorEntrance = 0;
    g.doorArrival = id != 0;
    sHomeRoom = -1;
#if defined(GAME_OOT)
    if (gSaveContext.respawnFlag != RESPAWN_MODE_RETURN + 1 ||
        memcmp(&sLastDoor, &gSaveContext.respawn[RESPAWN_MODE_RETURN], sizeof(sLastDoor)) != 0)
        sLastDoor.playerParams = 0;
    if (!id)
        Door_CheckStairRespawn(play);
#endif
    if (id)
        Door_SetSpawn(play, id);
#if defined(GAME_OOT)
    sHammerDropArrival = 0;
    if (play->sceneId == SCE_OOT_TEMPLE_FIRE && !Config_IsMq(MQ_TEMPLE_FIRE) &&
        gSaveContext.respawnFlag > 0 && gSaveContext.respawnFlag <= RESPAWN_MODE_TOP + 1)
    {
        const OotRespawnData* spawn = &gSaveContext.respawn[gSaveContext.respawnFlag - 1];
        sHammerDropArrival = spawn->roomIndex == 13 && spawn->pos.y == 4180.f &&
            spawn->yaw == -0x2000 && spawn->entrance == gSave.entrance;
    }
#endif
    u32 size = Room_SetupFirstRoom(play, roomCtx);
    if (Config_Flag(CFG_ER_DOORS_MIX_ROOMS))
        Audio_SetRoomMusic(play, Door_RoomHome(play));
    return size;
}
