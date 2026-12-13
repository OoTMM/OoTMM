#include <combo.h>
#include <combo/entrance.h>
#include <combo/play.h>
#include <combo/global.h>
#include <combo/dungeon.h>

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
    key = 0x20000 | (gSave.entrance & 0xfe00) | (index << 1) | side;
#else
    key = (Play_ExpandMQ(play, play->sceneId) != play->sceneId ? ENTR_OOT_MQ_DOOR_BASE : ENTR_OOT_DOOR_BASE) |
          (GetSceneEntranceForDoors(play->sceneId) << 8) | (index << 1) | side;
#endif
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
    return Room_SetupFirstRoom(play, roomCtx);
}
