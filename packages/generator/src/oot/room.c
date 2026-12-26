#include <combo.h>
#include <combo/global.h>
#include <combo/enemy.h>
#include <combo/actor.h>

u8 gCurrentSpawnActorNum = 0xff;

typedef struct
{
    s16 scene;
    s16 room;
    ActorEntry actor;
} DekuFlowerPlacement;

_Static_assert(sizeof(DekuFlowerPlacement) == 20, "Deku Flower placement record size");

void Play_SpawnDekuFlowers(PlayState* play, s8 room)
{
    if (!Config_Flag(CFG_OOT_DEKU_FLOWERS))
        return;

    DekuFlowerPlacement* placement = comboCacheGetFile(COMBO_VROM_OOT_DEKU_FLOWERS);
    if (!placement)
        return;

    for (; placement->scene >= 0; ++placement)
    {
        if (placement->scene != play->sceneId || placement->room != room)
            continue;
        Actor* flower = Actor_SpawnEntry(&play->actorCtx, &placement->actor, play);
        if (flower)
            flower->room = room;
    }
}

void updateSceneSetup(void)
{
    u32* cmd;
    u8 code;
    u8 seg;
    u32 segOffset;
    u32* altHeader;

    /* If the scene setup ID is zero, we're good */
    if (gSaveContext.sceneSetupId == 0)
    {
        g.sceneSetupId = 0;
        return;
    }

    /* If the scene_setup_index is > 3 then we're probably in a cutscene so just return -1. */
    if (gSaveContext.sceneSetupId > 3)
    {
        g.sceneSetupId = 0;
        return;
    }

    /* Parse the scene headers */
    cmd = (u32*)gPlay->sceneSegment;
    for (;;)
    {
        code = ((*cmd) >> 24);

        /* End of header */
        if (code == 0x14)
            break;

        /* Alternate header */
        if (code == 0x18)
        {
            seg = cmd[1] >> 24;
            segOffset = cmd[1] & 0x00ffffff;
            altHeader = (u32*)(gSegments[seg] + 0x80000000 + segOffset);

            for (int i = gSaveContext.sceneSetupId; i > 0; --i)
            {
                if (altHeader[i - 1] != 0)
                {
                    g.sceneSetupId = i;
                    return;
                }
            }
        }
        cmd += 2;
    }

    g.sceneSetupId = 0;
}

static void ZeroActor(Actor* this, int size)
{
    memset(this, 0, size);
    this->actorIndex = gCurrentSpawnActorNum;
}

PATCH_CALL(0x800252f8, ZeroActor);

void ParseSceneRoomHeaders_ActorsList(PlayState* play, void* cmd)
{
    /* Clear some flags */
    g.silverRupee = 0;
    g.roomEnemyLackSoul = 0;
    g.xflagOverride = FALSE;

    /* Update the scene setup */
    updateSceneSetup();

    /* Forward */
    _ParseSceneRoomHeaders_ActorsList(play, cmd);
    comboEnemyEncounterBeginRoom(play, cmd, play->actorEntryList, play->numActorEntries);
}

static int Door_ReplacesRuto(PlayState* play, ActorEntry* entry)
{
    if (entry->id != ACTOR_EN_RU1 || play->sceneId != SCE_OOT_INSIDE_JABU_JABU ||
        !Config_Flag(CFG_ER_DOORS) || gSaveContext.gameMode != GAMEMODE_NORMAL ||
        !BITMAP16_GET(gSave.info.eventsMisc, EV_OOT_INF_RUTO_ESCORT))
        return 0;
    int type = entry->params & 0xff;
    return type == 2 || type == 3 || type == 6;
}

void Actor_SpawnEntryFromRoomActorList(ActorContext* actorCtx, ActorEntry* entry, PlayState* play)
{
    if (entry == play->actorEntryList)
        comboEnemyBeginSpawnBatch();
    gCurrentSpawnActorNum = (u8)(entry - play->actorEntryList);
    if (!Door_ReplacesRuto(play, entry))
        comboEnemySpawnRoomEntry(actorCtx, entry, play);
    if (entry == play->actorEntryList + play->numActorEntries - 1)
        comboEnemyEndSpawnBatch(actorCtx, play);
    gCurrentSpawnActorNum = 0xff;
}

PATCH_CALL(0x80023de8, Actor_SpawnEntryFromRoomActorList);

void Room_LoadInitialRoom(PlayState* play, RoomContext* roomCtx, s32 roomNum)
{
    if (gSaveContext.respawnFlag == -4)
    {
        roomNum = gSaveContext.respawn[RESPAWN_MODE_DOWN].roomIndex;
    }
    Room_StartRoomTransition(play, roomCtx, roomNum);
}

PATCH_CALL(0x80080a1c, Room_LoadInitialRoom);
