#include <combo.h>
#include <actors/En_Kanban/En_Kanban.h>

typedef struct
{
    u8 scene;
    s8 room;
    u16 flag;
    Vec3s pos;
    s16 yaw;
    s16 params;
}
ExtraSign;

static const ExtraSign kExtraSigns[] = {
    { SCE_MM_GROTTOS, 0x04, CFG_ER_GROTTOS, { 2330, -5, -40 }, 0x2000, ENKANBAN_LOCATION_NAME },
    { SCE_MM_GROTTOS, 0x0a, CFG_ER_GROTTOS, { 2350, 0, 1200 }, 0x2000, ENKANBAN_LOCATION_NAME },
    { SCE_MM_CLOCK_TOWER_ROOFTOP, -1, CFG_MM_MOON_COND_CUSTOM, { -120, 20, 150 }, 0x2800, ENKANBAN_SPECIAL_COND | SPECIAL_MOON },
    { SCE_MM_MOON, 0, CFG_ER_DOORS_MOON_HINTS, { -180, -13, -130 }, -0x5300, ENKANBAN_MOON_CHILDREN },
    { SCE_MM_TEMPLE_GREAT_BAY, 13, CFG_ER_DOORS_HINTS, { 145, -210, 2530 }, -0x3000, ENKANBAN_GB_VALVES },
    { SCE_MM_TEMPLE_SNOWHEAD, 4, CFG_ER_DOORS_HINTS, { 202, 0, 635 }, -0x3800, ENKANBAN_SH_PILLAR },
};

void ComboPlay_SpawnExtraSigns(PlayState* play)
{
    for (int i = 0; i < ARRAY_COUNT(kExtraSigns); ++i)
    {
        const ExtraSign* sign = &kExtraSigns[i];
        if (sign->scene != play->sceneId || (sign->room >= 0 && sign->room != play->roomCtx.curRoom.num) ||
            !Config_Flag(sign->flag))
            continue;
        if ((sign->params & 0xff00) == ENKANBAN_SPECIAL_COND && !gComboConfig.special[sign->params & 0xff].count)
            continue;
        Actor_Spawn(&play->actorCtx, play, ACTOR_EN_KANBAN, sign->pos.x, sign->pos.y, sign->pos.z,
            0, sign->yaw, 0, sign->params);
    }
}
