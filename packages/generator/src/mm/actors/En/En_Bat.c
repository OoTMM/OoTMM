#include <combo.h>
#include <combo/enemy_flight.h>

typedef struct
{
    Actor actor;
    ActorFunc action;
    u8 damageEffect;
    u8 paramFlags;
    s16 switchFlag;
} EnBat;

ASSERT_OFFSET(EnBat, switchFlag, 0x14a);

typedef struct
{
    Actor* owner;
    u32 frame;
    Vec3f checked;
    int coast;
} BatFlight;

static BatFlight sFlights[20];

static BatFlight* EnBat_Flight(Actor* actor, u32 frame)
{
    BatFlight* freeSlot = NULL;
    for (int i = 0; i < ARRAY_COUNT(sFlights); ++i)
    {
        BatFlight* flight = &sFlights[i];
        if (flight->owner == actor && frame - flight->frame == 1)
            return flight;
        if (!freeSlot && (!flight->owner || frame - flight->frame > 1))
            freeSlot = flight;
    }
    if (freeSlot)
    {
        freeSlot->owner = actor;
        freeSlot->coast = 0;
    }
    return freeSlot;
}

static int EnBat_CanCoast(Actor* actor)
{
    return !(actor->bgCheckFlags & (BGCHECKFLAG_WALL | BGCHECKFLAG_GROUND | BGCHECKFLAG_CEILING)) &&
        actor->world.pos.y > actor->floorHeight + 16.f;
}

static void EnBat_UpdateBgCheck(PlayState* play, Actor* actor, f32 wallHeight, f32 wallRadius, f32 ceilingHeight, u32 flags)
{
    EnBat* bat = (EnBat*)actor;
    BatFlight* flight = NULL;
    int idle = 0;
    Vec3f previous = actor->prevPos;
    Vec3f from = previous;

    /* Shuffled 0x0134 and its 0x0120 children. The original graveyard swarm uses switch 0xff. */
    if (bat->paramFlags == 1 && bat->switchFlag == 1)
    {
        u32 frame = play->gameplayFrames;
        flight = EnBat_Flight(actor, frame);
        if (flight)
        {
            idle = bat->action == actorAddr(ACTOR_EN_BAT, 0x80a4392c);
            flight->frame = frame;
            if (flight->coast)
            {
                if (idle && ((frame + (flight - sFlights)) & 3) &&
                    Math3D_Dist2DSq(actor->world.pos.x, actor->world.pos.z, flight->checked.x, flight->checked.z) <= 196.f)
                {
                    if (actor->xzDistToPlayer < 400.f && actor->projectedPos.z > 0.f && actor->world.pos.y < previous.y)
                        Actor_UpdateBgCheckInfo(play, actor, wallHeight, wallRadius, ceilingHeight, UPDBGCHECKINFO_FLAG_MM_4);
                    flight->coast = EnBat_CanCoast(actor);
                    return;
                }
                from = flight->checked;
                actor->prevPos = from;
            }
        }
    }
    Actor_UpdateBgCheckInfo(play, actor, wallHeight, wallRadius, ceilingHeight,
        flags | UPDBGCHECKINFO_FLAG_MM_1 | UPDBGCHECKINFO_FLAG_MM_2 | UPDBGCHECKINFO_FLAG_MM_4);
    if (actor->colChkInfo.health != 0)
    {
        enemyFlightCheckWall(play, actor, from);
        if (flight)
            enemyFlightCheckWallAt(play, actor, from, 0.f);
    }
    if (flight)
    {
        actor->prevPos = previous;
        flight->checked = actor->world.pos;
        flight->coast = idle && EnBat_CanCoast(actor);
    }
}

PATCH_VROM_U32(0xeae094, 0);
PATCH_CALL(0x80a445cc, EnBat_UpdateBgCheck);
