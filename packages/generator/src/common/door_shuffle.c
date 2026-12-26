#include <combo.h>
#include <combo/entrance.h>
#include <combo/audio.h>
#include <combo/play.h>
#include <combo/global.h>
#include <combo/config.h>
#include <combo/dungeon.h>
#include <combo/dungeon_controls.h>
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

#if defined(GAME_MM)
typedef struct
{
    s16 width;
    s16 top;
}
DoorWaterway;

static const DoorWaterway* Door_Waterway(PlayState* play, u32 index)
{
    static const DoorWaterway gate = { 150, 200 };
    static const DoorWaterway sewer = { 200, 280 };
    static const DoorWaterway bay = { 200, 200 };

    if (play->sceneId == SCE_MM_PIRATE_FORTRESS_INTERIOR && index >= 13 && index <= 16)
        return index == 13 ? &gate : &sewer;
    if (play->sceneId == SCE_MM_TEMPLE_GREAT_BAY && index >= 10 && index <= 18 && index != 15)
        return &bay;
    return NULL;
}

static u32 Door_StairId(PlayState* play, u32 index)
{
    u32 other = (u16)play->transiActorCtx.list[index].params >> 10;
    return index < other ? Door_Id(play, index, 1) : Door_Id(play, other, 0);
}

void Door_CheckStair(PlayState* play, Actor* actor)
{
    Player* player = GET_PLAYER(play);
    u32 index = (u16)actor->params >> 10;
    u32 key;

    if (player->doorActor != actor || player->doorType != 4 ||
        !Config_Flag(CFG_ER_DOORS) || index >= play->transiActorCtx.numActors)
        return;
    key = Door_StairId(play, index);
    if (comboEntranceOverride(key) == ENTR_INVALID)
        return;
    player->doorType = 0;
    player->doorActor = NULL;
    if (!play->transitionTrigger && !play->transitionMode)
    {
        comboTransition(play, key);
        gIsEntranceOverride = 1;
    }
}
#endif

typedef struct
{
    Vec3s upper;
    Vec3s lower;
}
DoorDrop;

static const DoorDrop* Door_Drop(PlayState* play, u32 index)
{
#if defined(GAME_OOT)
    static const DoorDrop deku[] = {
        { { 0, 0, 260 }, { 0, -880, 260 } },
        { { -635, -820, 180 }, { -635, -1880, -500 } },
    };
    static const DoorDrop jabu[] = {
        { { -120, -340, -3000 }, { -40, -1209, -3083 } },
        { { -150, -340, -3300 }, { 40, -1201, -3323 } },
        { { -200, -340, -3200 }, { -260, -1015, -3403 } },
        { { 0, -340, -2800 }, { -300, -1113, -2863 } },
        { { 260, -340, -3000 }, { 220, -1113, -3203 } },
        { { 160, -340, -3400 }, { -60, -1113, -3543 } },
    };
    static const DoorDrop fireMqTower = { { 1341, 4400, -219 }, { 1798, 2800, -32 } };
    static const DoorDrop fire[] = {
        { { 2195, 2940, -640 }, { 2080, 2080, -540 } },
        { { -1020, 2800, 200 }, { -1020, 0, 200 } },
        { { 1560, 2800, -190 }, { 1560, 130, 0 } },
        { { 1341, 4400, -219 }, { 1832, 2800, -83 } },
        { { -2066, 4400, -165 }, { -1780, 2800, 0 } },
    };
    static const DoorDrop well[] = {
        { { -160, 0, -540 }, { -310, -731, -540 } },
        { { -805, 0, -1445 }, { -900, -720, -1500 } },
        { { 0, 0, -590 }, { 0, -560, -740 } },
        { { 370, 0, -995 }, { 370, -720, -1150 } },
        { { 490, 0, -1520 }, { 640, -720, -1520 } },
        { { 990, 0, -1240 }, { 1100, -720, -1240 } },
        { { 900, 0, -990 }, { 900, -720, -1100 } },
        { { 1040, 0, -1010 }, { 1040, -720, -900 } },
    };
    static const DoorDrop forest[] = {
        { { 1115, 193, -1760 }, { 1265, -236, -1760 } },
        { { -880, 203, -1760 }, { -1030, -236, -1760 } },
    };
    static const DoorDrop halls[] = {
        { { 1999, 1033, -3425 }, { 2124, 403, -3445 } },
        { { -1661, 1033, -3295 }, { -1761, 443, -3320 } },
    };
    static const DoorDrop spirit[] = {
        { { 150, 463, -61 }, { 0, -50, -61 } },
        { { 210, 1613, -1090 }, { 60, 333, -1090 } },
    };
    static const DoorDrop boat = { { 3833, -543, -1226 }, { 3983, -1203, -1226 } };
    static const DoorDrop river = { { -2970, 1060, -4220 }, { -3120, 380, -4220 } };

    if (play->sceneId == SCE_OOT_TEMPLE_SHADOW && index == 22)
        return &boat;
    if (play->sceneId == SCE_OOT_TEMPLE_SPIRIT && index - 31 < ARRAY_COUNT(spirit))
        return &spirit[index - 31];
    if (play->sceneId == SCE_OOT_BOTTOM_OF_THE_WELL && index - 7 < ARRAY_COUNT(well))
        return &well[index - 7];
    if (play->sceneId == SCE_OOT_TEMPLE_FOREST && index - 18 < ARRAY_COUNT(forest))
        return &forest[index - 18];
    if (play->sceneId == SCE_OOT_TEMPLE_FOREST && index - 21 < ARRAY_COUNT(halls))
        return &halls[index - 21];
    if (play->sceneId == SCE_OOT_TEMPLE_WATER && index == 26)
        return &river;
    if (play->sceneId == SCE_OOT_DEKU_TREE && index - 9 < ARRAY_COUNT(deku))
        return &deku[index - 9];
    if (play->sceneId == SCE_OOT_INSIDE_JABU_JABU && index - 15 < ARRAY_COUNT(jabu))
        return &jabu[index - 15];
    if (play->sceneId == SCE_OOT_TEMPLE_FIRE && index == 3 && Config_IsMq(MQ_TEMPLE_FIRE))
        return &fireMqTower;
    if (play->sceneId == SCE_OOT_TEMPLE_FIRE && index < ARRAY_COUNT(fire))
        return &fire[index];
#else
    static const DoorDrop woodfall[] = {
        { { 240, -330, -50 }, { -200, -1185, -550 } },
        { { -148, -330, 32 }, { -100, -1185, -550 } },
        { { 60, -330, 250 }, { 0, -1185, -550 } },
        { { 430, -330, 240 }, { 100, -1185, -550 } },
        { { -60, -330, 550 }, { 200, -1185, -550 } },
    };
    static const DoorDrop garden = { { -1200, 0, -1350 }, { -1350, -1200, -1450 } };

    if (play->sceneId == SCE_MM_TEMPLE_STONE_TOWER && index == 1)
        return &garden;
    if (play->sceneId == SCE_MM_TEMPLE_WOODFALL && index - 12 < ARRAY_COUNT(woodfall))
        return &woodfall[index - 12];
#endif
    return NULL;
}

int Door_IsSubmergedPassage(PlayState* play, u32 index, int arriving)
{
#if defined(GAME_MM)
    return Door_Waterway(play, index) ||
        (play->sceneId == SCE_MM_TEMPLE_STONE_TOWER && index == 3);
#else
    if (play->sceneId == SCE_OOT_ICE_CAVERN)
        return index == 0;
    if (play->sceneId == SCE_OOT_TEMPLE_FOREST && (index == 18 || index == 19))
        return !(arriving ? Config_Flag(CFG_PRESET_FOREST_WELL) : Flags_GetSwitch(play, 0x26));
    if (play->sceneId != SCE_OOT_TEMPLE_WATER)
        return 0;

    u32 flags = arriving ? gSave.info.perm[SCE_OOT_TEMPLE_WATER].switches : play->actorCtx.flags.swch;
    switch (index)
    {
    case 0: case 3:
        return !(flags & (1u << 0x1c));
    case 1: case 4:
        return !(flags & (3u << 0x1c));
    case 5: case 7:
        return 1;
    default:
        return 0;
    }
#endif
}

static u32 sHoleSource;
static void Door_UsePassage(PlayState* play, u32 key)
{
    sHoleSource = key;
    comboTransition(play, key);
    gIsEntranceOverride = 1;
}

static const Vec3s* sLaunchTarget;
static int sLaunchFrame;

void Door_UpdateLaunch(Player* player)
{
    const Vec3s* target = sLaunchTarget;
    if (!target)
        return;
    Actor* actor = &player->actor;
    if (!sLaunchFrame)
        actor->velocity.y = 15.f;
    ++sLaunchFrame;
    if (sLaunchFrame > 40 || (actor->velocity.y <= 0.f &&
        (actor->world.pos.y <= target->y || (actor->bgCheckFlags & BGCHECKFLAG_GROUND))))
    {
        sLaunchTarget = NULL;
        return;
    }
    if (actor->world.pos.y < target->y + 3.f)
        return;

    f32 steps = actor->velocity.y + 6.f;
    if (steps < 1.f)
        steps = 1.f;
    actor->world.pos.x += (target->x - actor->world.pos.x) / steps;
    actor->world.pos.z += (target->z - actor->world.pos.z) / steps;
#if defined(GAME_OOT)
    player->speedXZ = 0.f;
#else
    player->linearVelocity = 0.f;
#endif
}

#if defined(GAME_OOT)
typedef struct
{
    u8 scene;
    u8 index;
    Vec3s grip;
    s16 yaw;
}
DoorClimb;

static const DoorClimb* sPendingClimb;
static u8 sCoveredLaunch;
static u8 sWellArrival;

int Door_IsShaftLaunch(void)
{
    return sCoveredLaunch && sLaunchTarget;
}

static const DoorClimb* Door_Climb(PlayState* play, u32 index, u32 side)
{
    static const DoorClimb basement = { SCE_OOT_DEKU_TREE, 9, { 84, -500, 35 }, 0x3000 };
    static const DoorClimb climbs[] = {
        { SCE_OOT_DEKU_TREE, 9, { 84, -155, 35 }, 0x3000 },
        { SCE_OOT_DEKU_TREE, 10, { -600, -970, 84 }, 0x1000 },
        { SCE_OOT_INSIDE_JABU_JABU, 18, { -300, -490, -2803 }, 0 },
        { SCE_OOT_TEMPLE_FIRE, 0, { 2020, 2780, -640 }, -0x4000 },
        { SCE_OOT_TEMPLE_SHADOW, 22, { 3908, -688, -1226 }, -0x4000 },
        { SCE_OOT_TEMPLE_FOREST, 18, { 1321, 64, -1760 }, 0x4000 },
        { SCE_OOT_TEMPLE_FOREST, 19, { -1087, 190, -1760 }, -0x4000 },
    };
    if (side)
        return play->sceneId == basement.scene && index == basement.index ? &basement : NULL;
    for (int i = 0; i < ARRAY_COUNT(climbs); i++)
        if (climbs[i].scene == play->sceneId && climbs[i].index == index)
            return &climbs[i];
    return NULL;
}

void Door_UpdatePlayerArrival(PlayState* play)
{
    const DoorClimb* c = sPendingClimb;
    Player* player = GET_PLAYER(play);
    Actor* actor = &player->actor;
    CollisionPoly* poly;
    Vec3f hit;
    s32 bgId;
    u32 flags;
    s32 (*start)(Player*, PlayState*, u32);

    if (sWellArrival)
    {
        WaterBox* box;
        const Vec3s* shaft = &play->transiActorCtx.list[sWellArrival].pos;
        f32 x = c ? shaft->x : actor->world.pos.x;
        f32 z = c ? shaft->z : actor->world.pos.z;
        f32 surface = shaft->y;
        for (Actor* bg = play->actorCtx.actors[ACTORCAT_BG].first; bg; bg = bg->next)
            if (bg->id == ACTOR_BG_MORI_IDOMIZU && bg->init)
                return;
        sWellArrival = 0;
        if (WaterBox_GetSurface1(play, &play->colCtx, x, z, &surface, &box) &&
            surface > shaft->y)
        {
            s32 (*setStartingMovement)(PlayState*, Player*, f32) = OverlayAddr(0x8083a9c0);
            f32 y = c ? surface - 90.f : -172.f;
            sPendingClimb = NULL;
            actor->world.pos = (Vec3f){ x, y, z };
            actor->prevPos = actor->world.pos;
            actor->velocity.y = 0.f;
            actor->depthInWater = surface - y;
            actor->bgCheckFlags &= ~BGCHECKFLAG_GROUND;
            player->fallStartHeight = y;
            setStartingMovement(play, player, 120.f);
            return;
        }
    }
    if (!c)
        return;
    sPendingClimb = NULL;
    Vec3f from = { c->grip.x, c->grip.y + 18.f, c->grip.z };
    f32 sn = Math_SinS(c->yaw);
    f32 cs = Math_CosS(c->yaw);
    Vec3f to = { from.x + sn * 40.f, from.y, from.z + cs * 40.f };
    if (!BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &poly, 1, 0, 0, 1, &bgId))
        return;
    flags = SurfaceType_GetWallFlags(&play->colCtx, poly, bgId);
    if (!(flags & (2 | 8)))
        return;

    Vec3f safe = actor->world.pos;
    u16 bgFlags = actor->bgCheckFlags;
    actor->world.pos = from;
    actor->world.pos.y = c->grip.y;
    actor->wallPoly = poly;
    actor->wallBgId = bgId;
    actor->wallYaw = c->yaw + 0x8000;
    actor->bgCheckFlags = (bgFlags & ~BGCHECKFLAG_GROUND) | BGCHECKFLAG_WALL | BGCHECKFLAG_PLAYER_WALL_INTERACT;
    player->distToInteractWall = (hit.x - from.x) * sn + (hit.z - from.z) * cs;
    player->yDistToLedge = 150.f;
    start = OverlayAddr(0x8083cc90);
    if (!start(player, play, flags))
    {
        actor->world.pos = safe;
        actor->bgCheckFlags = bgFlags;
    }
}
#endif

static u32 sReturnArmed[2];

static f32 Door_ReturnRadius(PlayState* play, u32 index)
{
#if defined(GAME_OOT)
    if (play->sceneId == SCE_OOT_TEMPLE_FIRE && index == 3)
        return 24.f;
#endif
    return 45.f;
}

static int Door_ReturnSpot(PlayState* play, const Vec3s* lower, u32 index)
{
    Vec3f* pos = &GET_PLAYER(play)->actor.world.pos;
    f32 x = pos->x - lower->x;
    f32 y = pos->y - lower->y;
    f32 z = pos->z - lower->z;

    f32 radius = Door_ReturnRadius(play, index);
    f32 distSq = x * x + z * z;
    u32* armed = &sReturnArmed[index >> 5];
    u32 bit = 1u << (index & 31);

    if (distSq >= (radius + 4.f) * (radius + 4.f))
        *armed |= bit;
    return (*armed & bit) && distSq < radius * radius && y > -20.f && y < 60.f;
}

int Door_FromHole(u32 source)
{
    int result = sHoleSource && source == sHoleSource;
    sHoleSource = 0;
    return result;
}

static void Door_DrawReturnLight(PlayState* play, const Vec3s* pos, f32 radius)
{
#define RIM(x, z) {{{ x, 0, z }, 0, { 0, 0 }, { 255, 245, 156, 112 }}}
#define TOP(x, z) {{{ x, 160, z }, 0, { 0, 0 }, { 255, 255, 206, 0 }}}
    static const Vtx light[] = {
        RIM(45, 0), RIM(32, 32), RIM(0, 45), RIM(-32, 32),
        RIM(-45, 0), RIM(-32, -32), RIM(0, -45), RIM(32, -32),
        TOP(35, 0), TOP(25, 25), TOP(0, 35), TOP(-25, 25),
        TOP(-35, 0), TOP(-25, -25), TOP(0, -35), TOP(25, -25),
        {{{ 0, 0, 0 }, 0, { 0, 0 }, { 255, 255, 245, 255 }}},
    };
#undef RIM
#undef TOP
    OPEN_DISPS(play->state.gfxCtx);
    Matrix_Push();
    Matrix_Translate(pos->x, pos->y + 4.f, pos->z, MTXMODE_NEW);
    Matrix_Scale(radius / 45.f, 1.f + 0.1f * Math_SinS(play->gameplayFrames * 0x400), radius / 45.f, MTXMODE_APPLY);
    Gfx_SetupDL25_Xlu(play->state.gfxCtx);
    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
    Matrix_Pop();
    gSPClearGeometryMode(POLY_XLU_DISP++, G_CULL_BOTH | G_LIGHTING | G_FOG);
    gSPSetGeometryMode(POLY_XLU_DISP++, G_SHADE | G_SHADING_SMOOTH);
    gDPSetCycleType(POLY_XLU_DISP++, G_CYC_1CYCLE);
    gDPSetRenderMode(POLY_XLU_DISP++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
    gDPSetCombineMode(POLY_XLU_DISP++, G_CC_SHADE, G_CC_SHADE);
    gSPVertex(POLY_XLU_DISP++, light, 17, 0);
    for (int i = 0; i < 8; i += 2)
        gSP2Triangles(POLY_XLU_DISP++, 16, i, i + 1, 0, 16, i + 1, (i + 2) & 7, 0);
    for (int i = 0; i < 8; ++i)
    {
        int j = (i + 1) & 7;
        gSP2Triangles(POLY_XLU_DISP++, i, j, j + 8, 0, i, j + 8, i + 8, 0);
    }
    CLOSE_DISPS();
}

static void Door_DrawPassage(Actor* actor, PlayState* play)
{
    static const Vtx plane[] = {
        {{{ -100, -100, 0 }, 0, { 0, 0 }, { 0, 0, 0, 255 }}},
        {{{  100, -100, 0 }, 0, { 0, 0 }, { 0, 0, 0, 255 }}},
        {{{  100,  100, 0 }, 0, { 0, 0 }, { 0, 0, 0, 255 }}},
        {{{ -100,  100, 0 }, 0, { 0, 0 }, { 0, 0, 0, 255 }}},
    };
    u32 index = (u16)actor->params >> 10;
    f32 scale = 1.f / actor->scale.x;
    Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
    const DoorDrop* drop = Door_Drop(play, index);
    if (drop)
    {
        if (play->transiActorCtx.list[index].sides[1].room == play->roomCtx.curRoom.num
#if defined(GAME_OOT)
            && !Door_Climb(play, index, 0)
#endif
        )
            Door_DrawReturnLight(play, &drop->lower, Door_ReturnRadius(play, index));
        scale = 1.2f;
#if defined(GAME_OOT)
        if (play->sceneId == SCE_OOT_TEMPLE_FIRE && index >= 2)
            scale = 5.f;
        if (play->sceneId == SCE_OOT_TEMPLE_FOREST && (index == 18 || index == 19))
        {
            Matrix_Translate(index == 19 ? 3.f : 0.f, 4.f, 0.f, MTXMODE_APPLY);
            scale = 0.81f;
        }
#endif
        Matrix_RotateX(M_PI / 2.f, MTXMODE_APPLY);
        Matrix_Scale(scale, scale, 1.f, MTXMODE_APPLY);
    }
    else
    {
#if defined(GAME_MM)
        const DoorWaterway* water = Door_Waterway(play, index);
        if (water)
        {
            Matrix_Translate(0.f, (water->top - 50.f) * 0.5f, 0.f, MTXMODE_APPLY);
            Matrix_Scale(water->width * 0.01f, (water->top + 50.f) * 0.005f, 1.f, MTXMODE_APPLY);
        }
        else
#endif
            Matrix_Translate(0.f, 100.f, 0.f, MTXMODE_APPLY);
    }
    OPEN_DISPS(play->state.gfxCtx);
    Gfx_SetupDL25_Opa(play->state.gfxCtx);
    MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
    gSPClearGeometryMode(POLY_OPA_DISP++, G_CULL_BOTH | G_LIGHTING);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 0, 255);
    gSPVertex(POLY_OPA_DISP++, plane, 4, 0);
    gSP2Triangles(POLY_OPA_DISP++, 0, 1, 2, 0, 0, 2, 3, 0);
    CLOSE_DISPS();
}

static int Door_ReloadsBothWays(PlayState* play, int index)
{
    int id = play->transiActorCtx.list[index].id;
    u32 key;

    if (id < 0)
        id = -id;
#if defined(GAME_MM)
    if (id == ACTOR_DOOR_SPIRAL)
        key = Door_StairId(play, index);
    else
#endif
    if (id == ACTOR_EN_HOLL || id == ACTOR_EN_DOOR || id == ACTOR_DOOR_SHUTTER)
        key = Door_Id(play, index, 0);
    else
        return 0;
    return comboEntranceOverride(key) != ENTR_INVALID && comboEntranceOverride(key ^ 1) != ENTR_INVALID;
}

static int Door_HidePreviousRoom(PlayState* play, Room* room)
{
    Room* current = &play->roomCtx.curRoom;
    int found = 0;
    int i;

    if (room->num < 0 || current->num == room->num || !current->segment ||
        !play->transiActorCtx.list || !Config_Flag(CFG_ER_DOORS))
        return 0;
    for (i = 0; i < play->transiActorCtx.numActors; ++i)
    {
        TransitionActorEntry* entry = &play->transiActorCtx.list[i];
        int a = entry->sides[0].room;
        int b = entry->sides[1].room;

        if (!((a == current->num && b == room->num) || (b == current->num && a == room->num)))
            continue;
        if (!Door_ReloadsBothWays(play, i))
            return 0;
        found = 1;
    }
    return found;
}

void Room_Draw(PlayState* play, Room* room, u32 flags);

static void Door_DrawPreviousRoom(PlayState* play, Room* room, u32 flags)
{
    if (!Door_HidePreviousRoom(play, room))
        Room_Draw(play, room, flags);
}

#if defined(GAME_OOT)
PATCH_CALL(0x8009c770, Door_DrawPreviousRoom);
#else
PATCH_CALL(0x80168958, Door_DrawPreviousRoom);
#endif

int Door_UpdatePassage(PlayState* play, Actor* actor)
{
    u32 index = (u16)actor->params >> 10;
    const DoorDrop* drop;
    TransitionActorEntry* entry;
    Vec3f* pos;
    u32 side;
    u32 key;
    f32 x, y, z;

    if (!Config_Flag(CFG_ER_DOORS) || index >= play->transiActorCtx.numActors)
        return 0;
    entry = &play->transiActorCtx.list[index];
    side = entry->sides[0].room == play->roomCtx.curRoom.num;
    key = Door_Id(play, index, side);
    if (entry->sides[side ^ 1].room != play->roomCtx.curRoom.num)
        return comboEntranceOverride(key) != ENTR_INVALID && comboEntranceOverride(key ^ 1) != ENTR_INVALID;
    if (comboEntranceOverride(key) == ENTR_INVALID)
        return 0;
    actor->draw = Door_DrawPassage;
    if (play->transitionTrigger || play->transitionMode)
        return 1;

    pos = &GET_PLAYER(play)->actor.world.pos;
    x = pos->x - entry->pos.x;
    y = pos->y - entry->pos.y;
    z = pos->z - entry->pos.z;
    drop = Door_Drop(play, index);
    if (drop)
    {
#if defined(GAME_OOT)
        if (Door_Climb(play, index, 0))
        {
            if (x * x + z * z >= 120.f * 120.f)
                return 1;
            u32 climbOrSwim = PLAYER_STATE1_21;
            if (play->sceneId == SCE_OOT_TEMPLE_FOREST)
                climbOrSwim |= PLAYER_ACTOR_STATE_WATER;
            if (side ? (y > 0.f || y < -200.f) :
                (y <= 0.f || !(GET_PLAYER(play)->stateFlags1 & climbOrSwim)))
                return 1;
        }
        else
#endif
        if (side)
        {
            if (sLaunchTarget)
                return 1;
            f32 radius = 120.f;
#if defined(GAME_OOT)
            if (play->sceneId == SCE_OOT_TEMPLE_FIRE && index >= 2)
                radius = 500.f;
#endif
            if (x * x + z * z >= radius * radius || y > 110.f || y < -200.f)
                return 1;
        }
        else
        {
            actor->flags |= ACTOR_FLAG_DRAW_CULLING_DISABLED;
            if (!Door_ReturnSpot(play, &drop->lower, index) &&
                !(x * x + z * z < 120.f * 120.f && y > 0.f && y < 200.f))
                return 1;
        }
    }
    else
    {
        f32 sn = Math_SinS(actor->world.rot.y);
        f32 cs = Math_CosS(actor->world.rot.y);
        f32 lateral = x * cs - z * sn;
        f32 depth = x * sn + z * cs;
        f32 width = 100.f;
        f32 top = 200.f;
#if defined(GAME_MM)
        const DoorWaterway* water = Door_Waterway(play, index);
        if (water)
        {
            width = water->width;
            top = water->top;
        }
#endif
        if (y < -50.f || y > top || lateral < -width || lateral > width ||
            depth < -100.f || depth > 100.f || (side ? depth < -10.f : depth > 10.f))
            return 1;
    }
    Door_UsePassage(play, key);
    return 1;
}

static int sHomeRoom = -1;
static int sHomeDungeon;

int Door_RoomHome(PlayState* play)
{
    int room = play->roomCtx.curRoom.num;
    if (!Config_Flag(CFG_ER_DOORS_MIX_ROOMS) || room < 0 || !play->transiActorCtx.list)
        return -1;
    if (room == sHomeRoom)
        return sHomeDungeon;

    sHomeRoom = room;
    sHomeDungeon = -1;
    for (int i = 0; i < play->transiActorCtx.numActors; ++i)
    {
        TransitionActorEntry* door = &play->transiActorCtx.list[i];
        u32 value;
        if (door->sides[0].room != room && door->sides[1].room != room)
            continue;
        u32 key = Door_Id(play, i, door->sides[0].room == room);
#if defined(GAME_MM)
        if (door->id == ACTOR_DOOR_SPIRAL || door->id == -ACTOR_DOOR_SPIRAL)
            key = Door_StairId(play, i);
#endif
        value = comboEntranceOverride(0x20000000 | key);
        if (value != ENTR_INVALID)
        {
            sHomeDungeon = Entrance_ToAbsolute(value);
            break;
        }
    }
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
    if (home == DUNGEONID_DEKU_TREE || home == DUNGEONID_DODONGOS_CAVERN || home == DUNGEONID_JABU_JABU)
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
    if (override != ENTR_INVALID)
    {
        comboTransition(play, key);
        gIsEntranceOverride = 1;
        return;
    }

    room = play->transiActorCtx.list[index].sides[side].room;
    if (room >= 0 && room < play->numRooms && room != play->roomCtx.curRoom.num)
        Room_StartRoomTransition(play, &play->roomCtx, room);
}

int Door_IsCrawlspace(u32 entrance)
{
    switch (entrance & ~1u)
    {
    case ENTR_OOT_DEKU_TREE_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_MQ_DEKU_TREE_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_SPIRIT_TEMPLE_CHILD_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_MQ_SPIRIT_TEMPLE_CHILD_CRAWLSPACE_PASSAGE_B:
        return 1;
    default:
        return 0;
    }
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
#if defined(GAME_MM)
    if (entry->id == ACTOR_DOOR_SPIRAL)
    {
        if (side)
        {
            u32 other = (u16)entry->params >> 10;
            if (other >= play->transiActorCtx.numActors)
                return;
            entry = &play->transiActorCtx.list[other];
        }
        side = 1;
        offset = 90.f;
    }
#endif
    if (entry->sides[side].room < 0 || entry->sides[side].room >= play->numRooms)
        return;

    if ((gSharedCustomSave.fromHole && entry->id == ACTOR_EN_DOOR) ||
        (entry->id == ACTOR_EN_HOLL && Door_IsSubmergedPassage(play, index, 1)) ||
        Door_IsCrawlspace(Entrance_ToAbsolute(id)))
    {
        gSharedCustomSave.storedRuto = 0;
        gSharedCustomSave.heldStick = 0;
        gSharedCustomSave.stickTimer = 0;
    }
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
    if (entry->id == ACTOR_EN_HOLL)
    {
        DungeonControls_QueuePassage((u8)(id ^ 1));
        offset = 64.f;
#if defined(GAME_MM)
        if (Door_Waterway(play, index))
        {
            offset = 130.f;
            spawn.pos.y += (play->sceneId == SCE_MM_PIRATE_FORTRESS_INTERIOR && index == 14 && !side) ? 10.f : 50.f;
        }
#else
        if (Door_IsCrawlspace(id))
            offset = 180.f;
        if (play->sceneId == SCE_OOT_ICE_CAVERN || play->sceneId == SCE_OOT_TEMPLE_SHADOW)
            spawn.pos.y += 40.f;
#endif
    }
    if (!side)
        spawn.yaw += 0x8000;
    spawn.pos.x = entry->pos.x + Math_SinS(spawn.yaw) * offset;
    spawn.pos.z = entry->pos.z + Math_CosS(spawn.yaw) * offset;
    if (entry->id == ACTOR_EN_HOLL)
    {
        const DoorDrop* drop = Door_Drop(play, index);
        if (drop)
        {
            const Vec3s* pos = side ? &drop->lower : &drop->upper;
#if defined(GAME_OOT)
            sCoveredLaunch = !side &&
                ((play->sceneId == SCE_OOT_TEMPLE_FOREST && (index == 21 || index == 22)) ||
                 (play->sceneId == SCE_OOT_TEMPLE_FIRE && index <= 1));
            sPendingClimb = sCoveredLaunch ? NULL : Door_Climb(play, index, side);
            if (play->sceneId == SCE_OOT_TEMPLE_FOREST && (index == 18 || index == 19))
                sWellArrival = index;
            if (sPendingClimb)
            {
                gSharedCustomSave.storedRuto = 0;
                gSharedCustomSave.heldStick = 0;
                gSharedCustomSave.stickTimer = 0;
            }
#endif
            spawn.pos.x = pos->x;
            spawn.pos.y = pos->y + 4.f;
            spawn.pos.z = pos->z;
#if defined(GAME_OOT)
            if (sWellArrival)
            {
                spawn.yaw = index == 18 ? -0x4000 : 0x4000;
                if (side)
                    spawn.pos.x = index == 18 ? 1110 : -870;
            }
#endif
            if (!side
#if defined(GAME_OOT)
                && !sPendingClimb
#endif
            )
                sLaunchTarget = pos;
        }
    }
    gSaveContext.respawn[RESPAWN_MODE_DOWN] = spawn;
#if defined(GAME_OOT)
    sLastDoor = spawn;
#endif
    if (sLaunchTarget)
    {
        Vec3f landing = spawn.pos;
        spawn.pos.x = entry->pos.x;
        spawn.pos.z = entry->pos.z;
#if defined(GAME_OOT)
        if (play->sceneId == SCE_OOT_TEMPLE_FIRE && index == 2)
            spawn.pos.z -= 90.f;
#endif
        spawn.pos.y = sLaunchTarget->y - 40.f;
        spawn.yaw = Math_Vec3f_Yaw(&spawn.pos, &landing);
        spawn.playerParams = 0x04ff;
    }
#if defined(GAME_OOT)
    gSaveContext.respawn[RESPAWN_MODE_RETURN] = spawn;
    gSaveContext.respawnFlag = RESPAWN_MODE_RETURN + 1;
#else
    gSaveContext.respawn[RESPAWN_MODE_TOP] = spawn;
    gSaveContext.respawnFlag = RESPAWN_MODE_TOP + 1;
#endif
}

static u32 Door_AllocateRooms(PlayState* play, RoomContext* roomCtx)
{
    TransitionActorEntry* entries = play->transiActorCtx.list;
    int count = play->transiActorCtx.numActors;
    RomFile* rooms = play->roomList;
    TransitionActorEntry* largest = NULL;
    u32 peak = 0;
    u32 size;

    for (int i = 0; i < count; ++i)
    {
        int a = entries[i].sides[0].room;
        int b = entries[i].sides[1].room;
        if (a < 0 || b < 0 || a == b)
            continue;
        if (a >= play->numRooms || b >= play->numRooms)
            return Room_SetupFirstRoom(play, roomCtx);
        size = (u32)rooms[a].vromEnd - (u32)rooms[a].vromStart +
               ((u32)rooms[b].vromEnd - (u32)rooms[b].vromStart);
        if (size > peak && !Door_ReloadsBothWays(play, i))
        {
            peak = size;
            largest = &entries[i];
        }
    }
    play->transiActorCtx.numActors = largest != NULL;
    play->transiActorCtx.list = largest;
    size = Room_SetupFirstRoom(play, roomCtx);
    play->transiActorCtx.list = entries;
    play->transiActorCtx.numActors = count;
    return size;
}

u32 Door_SetupFirstRoom(PlayState* play, RoomContext* roomCtx)
{
    u32 id = sDoorEntrance;
    sDoorEntrance = 0;
    sLaunchTarget = NULL;
    sLaunchFrame = 0;
    sReturnArmed[0] = sReturnArmed[1] = 0;
    sHoleSource = 0;
    g.doorArrival = id != 0;
    sHomeRoom = -1;
#if defined(GAME_OOT)
    sPendingClimb = NULL;
    sCoveredLaunch = 0;
    sWellArrival = 0;
    if (gSaveContext.respawnFlag != RESPAWN_MODE_RETURN + 1 ||
        memcmp(&sLastDoor, &gSaveContext.respawn[RESPAWN_MODE_RETURN], sizeof(sLastDoor)) != 0)
        sLastDoor.playerParams = 0;
    if (!id)
        Door_CheckStairRespawn(play);
#endif
    if (id)
        Door_SetSpawn(play, id);
    gSharedCustomSave.fromHole = 0;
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
    u32 size = Door_AllocateRooms(play, roomCtx);
    if (Config_Flag(CFG_ER_DOORS_MIX_ROOMS))
        Audio_SetRoomMusic(play, Door_RoomHome(play));
    return size;
}

EXPORT_SYMBOL(DOOR_ROOM_BUFFER_V1, Door_SetupFirstRoom);
