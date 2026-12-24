#include <combo.h>
#include <combo/dungeon.h>
#include <combo/sr.h>
#include <combo/config.h>
#include <combo/entrance.h>
#include <combo/actor.h>
#include <combo/oot/actors/En_Door.h>
#include <combo/oot/actors/Door_Shutter.h>

#define DOOR_NONE       0
#define DOOR_SMALL_KEY  1
#define DOOR_BOSS_KEY   2

static int doorType(PlayState* play, Actor* this)
{
    u8 tmp;

    if (play->sceneId == SCE_OOT_GERUDO_FORTRESS || play->sceneId == SCE_OOT_TREASURE_SHOP)
        return DOOR_NONE;

    switch (this->id)
    {
    case ACTOR_EN_DOOR:
        tmp = (this->params >> 7) & 7;
        if (tmp == 1)
            return DOOR_SMALL_KEY;
        break;
    case ACTOR_DOOR_SHUTTER:
        tmp = (this->params >> 6) & 0xf;
        if (tmp == 0x05)
            return DOOR_BOSS_KEY;
        if (tmp == 0x0b)
            return DOOR_SMALL_KEY;
        break;
    }

    return DOOR_NONE;
}

int comboDoorIsUnlocked(PlayState* play, Actor* actor)
{
    u16 sceneId;
    int type;
    int flag;

    sceneId = play->sceneId;
    type = doorType(play, actor);
    if (type == DOOR_SMALL_KEY || sceneId == SCE_OOT_TREASURE_SHOP)
    {
        int unlocked = Door_HomeUnlocked(play, actor);
        if (unlocked >= 0)
            return unlocked;
    }
    flag = actor->params & 0x3f;

    /* Fire temple 1st door */
    if (sceneId == SCE_OOT_TEMPLE_FIRE && flag == 0x17 && !Config_Flag(CFG_SMALL_KEY_SHUFFLE) && !(Config_IsMq(MQ_TEMPLE_FIRE)))
        return 1;

    /* Water temple water raise door */
    if (sceneId == SCE_OOT_TEMPLE_WATER && flag == 0x15 && !(Config_IsMq(MQ_TEMPLE_WATER)))
        return 1;

    if (type == DOOR_BOSS_KEY && Config_Flag(CFG_ER_DOORS_MIX_ROOMS))
    {
        int requirement = Door_SceneBossRequirement();
        if (requirement >= 0)
            return requirement;
    }

    if (type == DOOR_BOSS_KEY)
    {
        if (sceneId == SCE_OOT_GANON_TOWER)
        {
            if (Config_Flag(CFG_GOAL_TRIFORCE) || Config_Flag(CFG_GOAL_TRIFORCE3))
                return gOotExtraFlags.triforceWin;
            if (Config_Flag(CFG_GANON_NO_BOSS_KEY))
                return 1;
        }
        else
        {
            if (Config_Flag(CFG_OOT_NO_BOSS_KEY))
                return 1;
        }
    }
    else if (type == DOOR_SMALL_KEY && Config_Flag(CFG_OOT_NO_SMALL_KEY))
        return 1;

    return Flags_GetSwitch(play, flag);
}

static int DoorShutter_IsWellGate(DoorShutter* door)
{
    return gPlay->sceneId == SCE_OOT_BOTTOM_OF_THE_WELL &&
        !Config_IsMq(MQ_BOTTOM_OF_THE_WELL) &&
        DOORSHUTTER_GET_SWITCH_FLAG(&door->dyna.actor) == gSilverRupeeData[SR_BOTW].flag;
}

int DoorShutter_BackType(DoorShutter* door)
{
    if (door->doorType == 7)
        return DoorShutter_IsWellGate(door) ? 2 : 1;
    if (door->doorType == 5)
        return 3;
    return 0;
}

int DoorShutter_ShouldCheckSwitch(DoorShutter* door)
{
    Actor* actor = &door->dyna.actor;

    /* Type 7 uses a room clear on side 0 and a switch on side 1. A shuffled
     * entrance can reach the clear side without ever setting that switch. */
    if (door->doorType == 7)
    {
        TransitionActorEntry* entry = &gPlay->transiActorCtx.list[GET_TRANSITION_ACTOR_INDEX(actor)];
        return actor->room != entry->sides[0].room || DoorShutter_IsWellGate(door);
    }
    return door->doorType > 1;
}

void DoorShutter_DrawLock(PlayState* play, DoorShutter* door, int type)
{
    if (type == 0)
    {
        switch (door->gfxType)
        {
        case 0:
        case 1:
        case 8:
            Door_DrawShutterLock(play, door->unlockTimer, 4000.f, 5500.f, 5500.f, 500.f);
            return;
        case 2:
            Door_DrawShutterLock(play, door->unlockTimer, 10000.f, 11000.f, 11000.f, 500.f);
            return;
        case 3:
        {
            Actor* actor = &door->dyna.actor;
            s16 yaw = Math_Vec3f_Yaw(&play->view.eye, &actor->world.pos);
            if (ABS((s16)(actor->shape.rot.y - yaw)) < 0x4000)
                Matrix_RotateY(M_PI, MTXMODE_APPLY);
            Matrix_Scale(10.f, 10.f, 10.f, MTXMODE_APPLY);
            Door_DrawShutterLock(play, door->unlockTimer, 6000.f, 6000.f, 0.f, 500.f);
            return;
        }
        case 16:
            Door_DrawShutterLock(play, door->unlockTimer, 4000.f, 5000.f, 5000.f, 500.f);
            return;
        }
    }
    Actor_DrawDoorLock(play, door->unlockTimer, type);
}
