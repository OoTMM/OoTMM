#include <combo.h>
#include <combo/entrance.h>
#include <combo/audio.h>
#include <combo/play.h>
#include <combo/global.h>
#include <combo/config.h>
#include <combo/dungeon.h>
#include <combo/dungeon_controls.h>
#if defined(GAME_OOT)
# include <combo/oot/actors/En_Door.h>
# include <assets/oot/objects/gameplay_keep.h>
# include <combo/oot/actors/Door_Shutter.h>
# include <combo/oot/player_action.h>
# include <combo/camera.h>
#else
# include <assets/mm/objects/gameplay_keep.h>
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
        case SCE_OOT_KOKIRI_FOREST:
            return ENTR_OOT_KOKIRI_FOREST_FROM_LOST_WOODS;
        case SCE_OOT_LOST_WOODS:
            return ENTR_OOT_LOST_WOODS_FROM_KOKIRI_FOREST;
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

static u32 sHoleSource;
static int sPassageFrozen;
static Vec3f sPassagePos;

int Door_FreezePassage(PlayState* play)
{
    if (!play->transitionTrigger && !play->transitionMode)
    {
        sPassageFrozen = 0;
        return 0;
    }
#if defined(GAME_OOT)
    if (!sPassageFrozen && play->transitionTrigger == TRANS_TRIGGER_START && gIsEntranceOverride &&
        (play->nextEntrance == ENTR_OOT_CASTLE_STEALTH || play->nextEntrance == ENTR_OOT_CASTLE_STEALTH_FROM_COURTYARD) &&
        Play_EntranceForOverride(play->nextEntrance) != play->nextEntrance)
    {
        sPassagePos = GET_PLAYER(play)->actor.world.pos;
        sPassageFrozen = 1;
    }
#endif
    if (!sPassageFrozen)
        return 0;

    Player* player = GET_PLAYER(play);
    player->actor.world.pos = player->actor.prevPos = sPassagePos;
    player->actor.velocity = (Vec3f){ 0 };
    player->actor.speed = player->pushedSpeed = 0.f;
#if defined(GAME_OOT)
    player->speedXZ = 0.f;
#else
    player->linearVelocity = player->windSpeed = 0.f;
#endif
    return 1;
}

static void Door_UsePassage(PlayState* play, u32 key, int hole)
{
    sHoleSource = hole ? key : 0;
    sPassagePos = GET_PLAYER(play)->actor.world.pos;
    sPassageFrozen = 1;
    comboTransition(play, key);
    gIsEntranceOverride = 1;
    Door_FreezePassage(play);
}

#if defined(GAME_MM)
typedef struct
{
    s16 width;
    s16 top;
}
DoorWaterway;

static int Door_IsSewerShaft(PlayState* play, u32 index)
{
    return play->sceneId == SCE_MM_PIRATE_FORTRESS_INTERIOR && index == 16;
}

static const DoorWaterway* Door_Waterway(PlayState* play, u32 index)
{
    static const DoorWaterway gate = { 150, 200 };
    static const DoorWaterway sewer = { 200, 280 };
    static const DoorWaterway bay = { 200, 200 };

    if (play->sceneId == SCE_MM_PIRATE_FORTRESS_INTERIOR && index >= 13 && index <= 15)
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

static int sStairArrival = -1;

int Door_TryStairTransition(PlayState* play)
{
    Player* player = GET_PLAYER(play);

    if (sStairArrival >= 0)
    {
        int index = sStairArrival;
        sStairArrival = -1;
        TransitionActorEntry* landing = &play->transiActorCtx.list[index];
        if (player->actionFunc == OverlayAddr(0x8084d820) &&
            landing->sides[0].room == play->roomCtx.curRoom.num)
        {
            player->doorNext = index;
            player->av2.actionVar2 = 1;
            player->doorDirection = 1 - ((landing->params >> 7) & 1);
            player->unk_397 = 4;
            R_PLAY_FILL_SCREEN_R = R_PLAY_FILL_SCREEN_G = R_PLAY_FILL_SCREEN_B = 0;
            R_PLAY_FILL_SCREEN_ALPHA = 255;
            R_PLAY_FILL_SCREEN_ON = 16;
        }
        return 0;
    }

    if (player->unk_397 != 4 || player->av1.actionVar1 != 1 ||
        player->actionFunc != OverlayAddr(0x8084d820) || !Config_Flag(CFG_ER_DOORS) ||
        R_PLAY_FILL_SCREEN_ON <= 0 || R_PLAY_FILL_SCREEN_ALPHA + R_PLAY_FILL_SCREEN_ON <= 255 ||
        play->transitionTrigger || play->transitionMode)
        return 0;

    u32 next = (u8)player->doorNext;
    if (next >= play->transiActorCtx.numActors)
        return 0;
    u32 index = (u16)play->transiActorCtx.list[next].params >> 10;
    if (index >= play->transiActorCtx.numActors)
        return 0;
    u32 key = Door_StairId(play, index);
    if (comboEntranceOverride(key) == ENTR_INVALID)
        return 0;

    R_PLAY_FILL_SCREEN_ALPHA = 255;
    R_PLAY_FILL_SCREEN_ON = -16;
    Door_UsePassage(play, key, 0);
    play->transitionType = TRANS_TYPE_INSTANT;
    return 1;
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
    return Door_Waterway(play, index) || Door_IsSewerShaft(play, index) ||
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

static const Vec3s* sLaunchTarget;
static int sLaunchFrame;

static u8 sArrivalFrames;
static u8 sArrivalIndex;
static s16 sArrivalActorId;
static s8 sArrivalDirection;
static u8 sArrivalStarted;

static Vec3f sDoorOrigin;
static s16 sDoorFacing;

#if defined(GAME_MM)
typedef struct {
    DynaPolyActor dyna;
    SkelAnime skelAnime;
    u8 openAnim;
    u8 playerIsOpening;
} ArrivalKnob;

typedef struct {
    DynaPolyActor dyna;
    s16 active;
    s16 timer;
    s16 csId;
    u8 type;
    u8 style;
} ArrivalShutter;

ASSERT_OFFSET(ArrivalKnob, openAnim, 0x1a0);
ASSERT_OFFSET(ArrivalShutter, style, 0x163);
#else
typedef Actor_EnDoor ArrivalKnob;
static Actor* sClosingShutter;

void Door_FinishShutterClose(Actor* actor, PlayState* play)
{
    if (sClosingShutter == actor)
    {
        actor->velocity.y = 0.f;
        sArrivalFrames = 0;
        return;
    }
    void (*setupClosed)(Actor*, PlayState*) = actorAddr(ACTOR_DOOR_SHUTTER, 0x808b932c);
    setupClosed(actor, play);
}
#endif

void Door_DrawArrival(PlayState* play)
{
    static const Vtx backing[] = {
        {{{ -110, -10, 0 }, 0, { 0, 0 }, { 0, 0, 0, 255 }}},
        {{{  110, -10, 0 }, 0, { 0, 0 }, { 0, 0, 0, 255 }}},
        {{{  110, 210, 0 }, 0, { 0, 0 }, { 0, 0, 0, 255 }}},
        {{{ -110, 210, 0 }, 0, { 0, 0 }, { 0, 0, 0, 255 }}},
    };
    if (!sArrivalFrames || !sArrivalStarted || play->activeCamId ||
        play->cameraPtrs[0]->setting != CAM_SET_DOORC || play->cameraPtrs[0]->animState != 2)
        return;

    OPEN_DISPS(play->state.gfxCtx);
    Matrix_Push();
    Matrix_Translate(sDoorOrigin.x, sDoorOrigin.y, sDoorOrigin.z, MTXMODE_NEW);
    Matrix_RotateY(sDoorFacing * (M_PI / 32768.f), MTXMODE_APPLY);
    Matrix_Translate(0.f, 0.f, -12.f, MTXMODE_APPLY);
    Gfx_SetupDL25_Opa(play->state.gfxCtx);
    MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
    Matrix_Pop();
    gSPClearGeometryMode(POLY_OPA_DISP++, G_CULL_BOTH | G_LIGHTING | G_FOG);
    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 0, 255);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gSPVertex(POLY_OPA_DISP++, backing, 4, 0);
    gSP2Triangles(POLY_OPA_DISP++, 0, 1, 2, 0, 0, 2, 3, 0);
    Gfx_SetupDL25_Opa(play->state.gfxCtx);
    CLOSE_DISPS();
}

static s16 Door_ShotDuration(PlayState* play, Player* player)
{
    Vec3f start = player->actor.world.pos;
    Vec3f end;
    Vec3f hit;
    CollisionPoly* poly;
    s32 bgId;

    start.y += 44.f;
    end.x = start.x + 195.f * Math_SinS(sDoorFacing);
    end.y = start.y + 70.f;
    end.z = start.z + 195.f * Math_CosS(sDoorFacing);
    if (BgCheck_EntityLineTest2(&play->colCtx, &start, &end, &hit, &poly, 1, 1, 1, 0, &bgId, &player->actor))
        return 1;
    return sArrivalActorId == ACTOR_EN_DOOR ? 26 : 15;
}

static void Door_StartKnobArrival(PlayState* play, Player* player, Actor* door, f32 offset)
{
    ArrivalKnob* knob = (ArrivalKnob*)door;
    SkelAnime* skel = &knob->skelAnime;
    player->doorDirection = -sArrivalDirection;
    player->doorTimer = 0;
    player->doorType = 3;
    player->doorActor = door;
    Vec3f pos = player->actor.world.pos;
    pos.x = door->world.pos.x + offset * Math_SinS(player->actor.shape.rot.y);
    pos.z = door->world.pos.z + offset * Math_CosS(player->actor.shape.rot.y);
#if defined(GAME_OOT)
    static void* const anims[] = {
        gDoorAdultOpeningLeftAnim, gDoorChildOpeningLeftAnim,
        gDoorAdultOpeningRightAnim, gDoorChildOpeningRightAnim,
    };
    s32 (*open)(Player*, PlayState*) = OverlayAddr(0x80837910);
    player->actionFunc = OverlayAddr(0x8084daa0);
    open(player, play);
#else
    static void* const anims[] = {
        gDoorFierceDeityZoraOpenLeftAnim, gDoorGoronOpenLeftAnim,
        gDoorFierceDeityZoraOpenLeftAnim, gDoorDekuOpenLeftAnim, gDoorHumanOpenLeftAnim,
        gDoorFierceDeityZoraOpenRightAnim, gDoorGoronOpenRightAnim,
        gDoorFierceDeityZoraOpenRightAnim, gDoorDekuOpenRightAnim, gDoorHumanOpenRightAnim,
    };
    void (*open)(PlayState*, Player*, Actor*) = OverlayAddr(0x80836258);
    open(play, player, door);
#endif
    knob->playerIsOpening = 0;
    player->doorType = 0;
    player->actor.world.pos = pos;
    player->stateFlags1 |= PLAYER_ACTOR_STATE_CUTSCENE_FROZEN;
    player->skelAnime.curFrame = 38.f;
    Animation_PlayOnceSetSpeed(skel, anims[knob->openAnim], 1.5f);
    skel->curFrame = 38.f;
}

static void Door_CloseBehindPlayer(PlayState* play)
{
    Player* player = GET_PLAYER(play);
    --sArrivalFrames;
    for (Actor* door = play->actorCtx.actors[ACTORCAT_DOOR].first; door; door = door->next)
    {
        if (door->id != sArrivalActorId || ((u16)door->params >> 10) != sArrivalIndex || !door->draw)
            continue;
        if (!sArrivalStarted)
        {
            if (sArrivalFrames > 37)
                return;
            if (sArrivalFrames < 30 || play->activeCamId != 0 || (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER))
            {
                sArrivalFrames = 0;
                return;
            }
            sArrivalStarted = 1;
            sDoorOrigin = door->world.pos;
            sDoorFacing = player->actor.shape.rot.y;
            s16 duration = Door_ShotDuration(play, player);
            if (door->id == ACTOR_EN_DOOR)
            {
                f32 offset = 8.f;
#if defined(GAME_OOT)
                if (play->sceneId == SCE_OOT_TEMPLE_FIRE && duration == 1)
                    offset = 50.f;
#endif
                Door_StartKnobArrival(play, player, door, offset);
            }
            else
            {
                door->velocity.y = 0;
#if defined(GAME_OOT)
                DoorShutter* shutter = (DoorShutter*)door;
                if (shutter->styleType == 4)
                {
                    sDoorOrigin.y -= 80.f;
                    shutter->jabuDoorClosedAmount = 0;
                }
#else
                if (door->id == ACTOR_BG_OPEN_SHUTTER)
                    door->world.pos.y += 120.f;
                else if (((ArrivalShutter*)door)->style == 7)
                {
                    door->world.pos.x += 120.f * Math_CosS(door->shape.rot.y);
                    door->world.pos.z -= 120.f * Math_SinS(door->shape.rot.y);
                }
#endif
                else
                    door->world.pos.y += 200.f;
            }
            s16 restore = duration == 1 && door->id == ACTOR_EN_DOOR ? 34 : 10;
            Camera_ChangeDoorCam(play->cameraPtrs[0], door, -1, 0.f, 1, duration, restore);
        }
        if (door->id == ACTOR_EN_DOOR)
        {
            if (SkelAnime_Update(&((ArrivalKnob*)door)->skelAnime))
                sArrivalFrames = 0;
            return;
        }
        if (sArrivalFrames > 30)
            return;
#if defined(GAME_MM)
        if (door->id == ACTOR_DOOR_SHUTTER)
        {
            s32 (*close)(Actor*) = actorAddr(door->id, 0x808a1a70);
            if (close(door))
            {
                door->velocity.y = 0.f;
                sArrivalFrames = 0;
            }
            return;
        }
        void (*close)(Actor*, PlayState*) = actorAddr(door->id, 0x80acaef0);
        close(door, play);
        if (door->world.pos.y == door->home.pos.y)
            sArrivalFrames = 0;
#else
        DoorShutter* shutter = (DoorShutter*)door;
        int iris = shutter->styleType == 4;
        void (*close)(Actor*, PlayState*) = actorAddr(door->id, iris ? 0x808b963c : 0x808b94f8);
        sClosingShutter = door;
        close(door, play);
        sClosingShutter = NULL;
#endif
        return;
    }
}

void Door_UpdateLaunch(Player* player)
{
    if (sArrivalFrames && player == GET_PLAYER(gPlay))
        Door_CloseBehindPlayer(gPlay);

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

typedef struct
{
    u8 scene;
    u8 room;
    u8 index;
    u8 offset;
    Vec3s pos;
    s16 yaw;
}
DoorCrawl;

#define CRAWL_INDEX(id) (((id) & 0xff) >> 1)
static const DoorCrawl kCrawls[] = {
    { SCE_OOT_BOTTOM_OF_THE_WELL, 0, CRAWL_INDEX(ENTR_OOT_BOTTOM_OF_THE_WELL_ENTRANCE_CRAWLSPACE_PASSAGE_B), 180, { 0, 240, 1240 }, 0 },
    { SCE_OOT_BOTTOM_OF_THE_WELL, 0, CRAWL_INDEX(ENTR_OOT_BOTTOM_OF_THE_WELL_PITS_CRAWLSPACE_PASSAGE_B), 140, { 920, 0, -1500 }, 0x4000 },
    { SCE_OOT_BOTTOM_OF_THE_WELL, 0, CRAWL_INDEX(ENTR_OOT_BOTTOM_OF_THE_WELL_DEAD_HAND_CRAWLSPACE_PASSAGE_B), 180, { 260, -120, 210 }, 0x4000 },
    { SCE_OOT_TEMPLE_SPIRIT, 1, CRAWL_INDEX(ENTR_OOT_SPIRIT_TEMPLE_CLIMB_CRAWLSPACE_PASSAGE_B), 180, { -1060, 0, -679 }, 0 },
    { SCE_OOT_RANCH_HOUSE_SILO, 0, CRAWL_INDEX(ENTR_OOT_LON_LON_RANCH_SILO_CRAWLSPACE_PASSAGE_B), 120, { -368, -10, -300 }, 0 },
};
static u8 sCrawlMask;
static u32 sCrawlArrival;
static int sCastleCrawl;

int Door_IsGuardTunnelArrival(void)
{
    return sDoorEntrance == ENTR_OOT_HYRULE_CASTLE_CRAWLSPACE_PASSAGE_A;
}

int Door_IsSiloCrawlArrival(void)
{
    return sCrawlArrival == ENTR_OOT_LON_LON_RANCH_SILO_CRAWLSPACE_PASSAGE_A;
}

void Door_StartCrawl(PlayState* play)
{
    if (!sCrawlArrival)
        return;

    Player* player = GET_PLAYER(play);
    LinkAnimationHeader* anim = (LinkAnimationHeader*)0x04002708;
    f32 frame = Animation_GetLastFrame(anim);
    Player_SetupActionOoT(play, player, OverlayAddr(0x8084a7ec), 0);
    player->stateFlags2 |= PLAYER_STATE2_CRAWLING;
    player->skelAnime.moveFlags = 0;
    player->actor.world.rot.y = player->yaw = player->actor.shape.rot.y;
    player->speedXZ = player->actor.speed = 0.f;
    player->actor.velocity = (Vec3f){ 0 };
    player->unk_6ad = 0;
    LinkAnimation_Change(play, &player->skelAnime, anim, 1.f, frame, frame, ANIMMODE_ONCE, 0.f);
}

static u32 Door_CrawlFloorExit(CollisionContext* col, CollisionPoly* poly, s32 bgId)
{
    return sCastleCrawl ? 0 : SurfaceType_GetSceneExitIndex(col, poly, bgId);
}
PATCH_CALL(0x808371bc, Door_CrawlFloorExit);

static void Door_UpdateCastleCrawl(PlayState* play, Player* player)
{
    int guards = sCrawlArrival == ENTR_OOT_HYRULE_CASTLE_CRAWLSPACE_PASSAGE_A;
    if (play->transitionTrigger || play->transitionMode)
        return;
    if (!(player->stateFlags2 & PLAYER_STATE2_CRAWLING))
    {
        sCastleCrawl = 0;
        if (guards)
        {
            gIsEntranceOverride = 0;
            comboTransition(play, ENTR_OOT_CASTLE_COURTYARD);
        }
        return;
    }
    if (player->actionFunc != OverlayAddr(0x8084a7ec))
        return;

    f32 distance = guards ? player->actor.world.pos.x - 2280.f : 560.f - player->actor.world.pos.x;
    if (distance > 30.f)
    {
        player->speedXZ = 2.f;
        return;
    }

    void (*startMovement)(PlayState*, Player*, s32) = OverlayAddr(0x80830f30);
    Player_SetupActionOoT(play, player, OverlayAddr(0x8084a8a8), 0);
    LinkAnimation_PlayOnce(play, &player->skelAnime, (LinkAnimationHeader*)0x04002700);
    startMovement(play, player, 0x9d);
    OnePointCutscene_Init(play, 9601, 999, NULL, CAM_ID_MAIN);
}

static int Door_CrawlOpen(PlayState* play, int i)
{
    const DoorCrawl* tunnel = &kCrawls[i];
    if (!(sCrawlMask & (1 << i)) || play->roomCtx.curRoom.num != tunnel->room)
        return 0;

    return tunnel->scene != SCE_OOT_TEMPLE_SPIRIT || !Config_IsMq(MQ_TEMPLE_SPIRIT) || Flags_GetSwitch(play, 5);
}

static void Door_UpdateCrawls(PlayState* play, Player* player)
{
    Actor* actor = &player->actor;
    if (!(player->stateFlags2 & PLAYER_STATE2_CRAWLING) || play->transitionTrigger || play->transitionMode)
        return;

    for (int i = 0; i < ARRAY_COUNT(kCrawls); ++i)
    {
        const DoorCrawl* tunnel = &kCrawls[i];
        const Vec3s* p = &tunnel->pos;
        f32 lateral = tunnel->yaw ? actor->world.pos.z - p->z : actor->world.pos.x - p->x;
        f32 height = actor->world.pos.y - p->y;
        if (!Door_CrawlOpen(play, i) || lateral < -16.f || lateral > 16.f || height < -10.f || height > 24.f)
            continue;

        f32 before = tunnel->yaw ? actor->prevPos.x - p->x : actor->prevPos.z - p->z;
        f32 after = tunnel->yaw ? actor->world.pos.x - p->x : actor->world.pos.z - p->z;
        if ((before < 0.f && after >= 0.f) || (before > 0.f && after <= 0.f))
        {
            Door_UsePassage(play, Door_Id(play, tunnel->index, before < 0.f), 1);
            return;
        }
    }
}

void Door_UpdatePlayerArrival(PlayState* play)
{
    const DoorClimb* c = sPendingClimb;
    f32 gripY = c ? c->grip.y : 0.f;
    Player* player = GET_PLAYER(play);
    Actor* actor = &player->actor;
    CollisionPoly* poly;
    Vec3f hit;
    s32 bgId;
    u32 flags;
    s32 (*start)(Player*, PlayState*, u32);

    if (sCastleCrawl)
        Door_UpdateCastleCrawl(play, player);
    if (!(player->stateFlags2 & PLAYER_STATE2_CRAWLING) && !sCastleCrawl)
        sCrawlArrival = 0;
    if (sCrawlArrival && player->actionFunc == OverlayAddr(0x8084a7ec))
    {
        const u16 contacts = BGCHECKFLAG_GROUND | BGCHECKFLAG_CEILING;
        if ((actor->bgCheckFlags & contacts) == contacts)
            actor->velocity.y = -4.f;

        Camera* camera = GET_ACTIVE_CAM(play);
        if (camera->setting == CAM_SET_CRAWLSPACE)
            memcpy(camera->unk_000 + 0x34, &player->yaw, sizeof(player->yaw));
    }
    if (sCrawlMask)
        Door_UpdateCrawls(play, player);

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
        int flooded = WaterBox_GetSurface1(play, &play->colCtx, x, z, &surface, &box) &&
                      surface > shaft->y;
        if (flooded && c)
        {
            gripY = surface + (c->index == 18 ? 2.f : 12.f);
        }
        else if (flooded)
        {
            s32 (*setStartingMovement)(PlayState*, Player*, f32) = OverlayAddr(0x8083a9c0);
            f32 y = -172.f;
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
    actor->world.pos.y = gripY;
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
#if defined(GAME_OOT)
    if ((source & ~1u) == ENTR_OOT_HYRULE_CASTLE_CRAWLSPACE_PASSAGE_B)
        result = 1;
#endif
    sHoleSource = 0;
    sPassageFrozen = 0;
    return result;
}

static void Door_DrawReturnLight(PlayState* play, const Vec3s* pos, f32 radius)
{
    static const u64 streaks[] = { 0xa3c6ffdb9bb5d6adULL, 0xe6b59daacef2c7aaULL };
#define RAY(x, y, z, u, a) {{{ x, y, z }, 0, { (u) * 32, 0 }, { 255, 249, 193, a }}}
#define RING(y, a) RAY(0, y, 40, 0, a), RAY(35, y, 20, 16, a), RAY(35, y, -20, 32, a), \
                   RAY(0, y, -40, 48, a), RAY(-35, y, -20, 64, a), RAY(-35, y, 20, 80, a), RAY(0, y, 40, 96, a)
    static const Vtx light[] = {
        RING(0, 0), RING(124, 46), RING(400, 0), RAY(0, 0, 0, 0, 58),
    };
#undef RING
#undef RAY
    int scroll = play->gameplayFrames & 63;
    OPEN_DISPS(play->state.gfxCtx);
    Matrix_Push();
    Matrix_Translate(pos->x, pos->y + 3.f, pos->z, MTXMODE_NEW);
    Matrix_Scale(radius / 45.f, 1.f, radius / 45.f, MTXMODE_APPLY);
    Gfx_SetupDL25_Xlu(play->state.gfxCtx);
    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
    Matrix_Pop();
    gSPClearGeometryMode(POLY_XLU_DISP++, G_CULL_BOTH | G_LIGHTING | G_FOG);
    gSPSetGeometryMode(POLY_XLU_DISP++, G_SHADE | G_SHADING_SMOOTH);
    gDPSetCycleType(POLY_XLU_DISP++, G_CYC_1CYCLE);
    gDPSetRenderMode(POLY_XLU_DISP++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
    gDPSetCombineMode(POLY_XLU_DISP++, G_CC_SHADE, G_CC_SHADE);
    gSPVertex(POLY_XLU_DISP++, light, 22, 0);
    for (int i = 0; i < 6; i += 2)
        gSP2Triangles(POLY_XLU_DISP++, 21, i, i + 1, 0, 21, i + 1, i + 2, 0);
    gDPPipeSync(POLY_XLU_DISP++);
    gDPLoadTextureBlock(POLY_XLU_DISP++, streaks, G_IM_FMT_I, G_IM_SIZ_8b, 16, 1,
        0, G_TX_WRAP, G_TX_CLAMP, 4, 0, G_TX_NOLOD, G_TX_NOLOD);
    gDPSetTileSize(POLY_XLU_DISP++, G_TX_RENDERTILE, scroll, 0, scroll + 60, 0);
    gDPSetCombineMode(POLY_XLU_DISP++, G_CC_MODULATEI, G_CC_MODULATEI);
    gSPSetGeometryMode(POLY_XLU_DISP++, G_CULL_BACK);
    for (int ring = 0; ring < 2; ++ring)
    {
        for (int side = 0; side < 6; ++side)
        {
            int i = ring * 7 + side;
            gSP2Triangles(POLY_XLU_DISP++, i, i + 1, i + 8, 0, i, i + 8, i + 7, 0);
        }
    }
    CLOSE_DISPS();
}

static void Door_DrawPassage(Actor* actor, PlayState* play)
{
    u32 index = (u16)actor->params >> 10;
    const DoorDrop* drop = Door_Drop(play, index);
    if (!drop || play->transiActorCtx.list[index].sides[1].room != play->roomCtx.curRoom.num)
        return;
#if defined(GAME_OOT)
    if (Door_Climb(play, index, 0))
        return;
#endif
    Door_DrawReturnLight(play, &drop->lower, Door_ReturnRadius(play, index));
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
#if defined(GAME_MM)
    if (play->sceneId == SCE_MM_WOODS_MYSTERY && (actor->params & 0x380) == 0x200)
    {
        if (comboEntranceOverride(ENTR_MM_WOODS_OF_MYSTERY_CENTER_S_PASSAGE_A) == ENTR_INVALID)
            return 0;
        actor->draw = NULL;
        return 1;
    }
#endif
    entry = &play->transiActorCtx.list[index];
    side = entry->sides[0].room == play->roomCtx.curRoom.num;
    key = Door_Id(play, index, side);
    if (entry->sides[side ^ 1].room != play->roomCtx.curRoom.num)
        return comboEntranceOverride(key) != ENTR_INVALID && comboEntranceOverride(key ^ 1) != ENTR_INVALID;
    if (comboEntranceOverride(key) == ENTR_INVALID)
        return 0;
    drop = Door_Drop(play, index);
    actor->draw = drop && Config_Flag(CFG_ER_DOORS_CONVERT_ONE_WAY_DROPS) ? Door_DrawPassage : NULL;
    if (play->transitionTrigger || play->transitionMode)
        return 1;

    pos = &GET_PLAYER(play)->actor.world.pos;
    x = pos->x - entry->pos.x;
    y = pos->y - entry->pos.y;
    z = pos->z - entry->pos.z;
#if defined(GAME_MM)
    if (Door_IsSewerShaft(play, index))
    {
        if (pos->x >= 1380.f && pos->x <= 1660.f && pos->z >= 380.f && pos->z <= 660.f &&
            (side ? pos->y >= -690.f : pos->y < -690.f))
            Door_UsePassage(play, key, 1);
        return 1;
    }
#endif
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
            int useLight = Config_Flag(CFG_ER_DOORS_CONVERT_ONE_WAY_DROPS);
            if (useLight)
                actor->flags |= ACTOR_FLAG_DRAW_CULLING_DISABLED;
            if (!(useLight && Door_ReturnSpot(play, &drop->lower, index)) &&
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
        if (play->sceneId == SCE_MM_WOODS_MYSTERY)
            width = 150.f;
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
    Door_UsePassage(play, key, 1);
    return 1;
}

#if defined(GAME_OOT)
static u32 sWellLanding;
#endif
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
#if defined(GAME_OOT)
    if (room == 0 && play->sceneId == SCE_OOT_BOTTOM_OF_THE_WELL && sWellLanding)
    {
        u32 value = comboEntranceOverride(0x20000000 | sWellLanding);
        if (value != ENTR_INVALID)
        {
            sHomeDungeon = Entrance_ToAbsolute(value);
            return sHomeDungeon;
        }
    }
#endif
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
    case ENTR_OOT_BOTTOM_OF_THE_WELL_ENTRANCE_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_BOTTOM_OF_THE_WELL_PITS_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_BOTTOM_OF_THE_WELL_DEAD_HAND_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_MQ_BOTTOM_OF_THE_WELL_ENTRANCE_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_MQ_BOTTOM_OF_THE_WELL_PITS_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_MQ_BOTTOM_OF_THE_WELL_DEAD_HAND_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_SPIRIT_TEMPLE_CLIMB_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_MQ_SPIRIT_TEMPLE_CLIMB_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_LON_LON_RANCH_SILO_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_HYRULE_CASTLE_CRAWLSPACE_PASSAGE_B:
    case ENTR_OOT_KOKIRI_FOREST_CRAWLSPACE_PASSAGE_B:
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
    if (entrance == ENTR_OOT_HYRULE_CASTLE_CRAWLSPACE_PASSAGE_A)
        return ENTR_OOT_CASTLE_STEALTH;
    if (entrance == ENTR_OOT_HYRULE_CASTLE_CRAWLSPACE_PASSAGE_B)
        return ENTR_OOT_CASTLE_STEALTH_FROM_COURTYARD;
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
    TransitionActorEntry crawl = { 0 };
    const DoorCrawl* tunnel = NULL;
    for (int i = 0; i < ARRAY_COUNT(kCrawls); ++i)
        if ((sCrawlMask & (1 << i)) && kCrawls[i].index == index)
            tunnel = &kCrawls[i];

    static TransitionActorEntry gate = {
        { { 0, -1 }, { 0, -1 } }, ACTOR_EN_DOOR, { 1224, 1292, 944 }, 0x2a00, 0x3f,
    };
    if (gSave.age == AGE_ADULT && (id == ENTR_OOT_HYRULE_CASTLE_GATE_DOOR_TO_LADDER ||
                                  id == ENTR_OOT_HYRULE_CASTLE_LADDER_DOOR_TO_GATE))
    {
        entry = &gate;
        side ^= 1;
    }
    else if ((id & ~1u) == ENTR_OOT_HYRULE_CASTLE_CRAWLSPACE_PASSAGE_B)
    {
        crawl.id = ACTOR_EN_HOLL;
        crawl.pos = side ? (Vec3s){ 2280, 0, 82 } : (Vec3s){ 560, 1617, -309 };
        crawl.rotY = -0x4000;
        entry = &crawl;
        sCastleCrawl = 1;
    }
    else if (tunnel)
    {
        crawl.id = ACTOR_EN_HOLL;
        crawl.pos = tunnel->pos;
        crawl.rotY = tunnel->yaw;
        crawl.sides[side].room = tunnel->room;
        entry = &crawl;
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
        sStairArrival = entry - play->transiActorCtx.list;
        offset = 90.f;
    }
#endif
    if (entry->sides[side].room < 0 || entry->sides[side].room >= play->numRooms)
        return;

#if defined(GAME_MM)
    if (gSaveContext.nextTransitionType == 0xff)
        gSaveContext.nextTransitionType = TRANS_TYPE_FADE_BLACK_FAST;
#endif

    if (entry->id == ACTOR_EN_DOOR ||
#if defined(GAME_OOT)
        (id & ~1u) == ENTR_OOT_ICE_CAVERN_AFTER_BOSS_CORRIDOR_DOOR_TO_BOSS_ROOM ||
        (id & ~1u) == ENTR_OOT_MQ_ICE_CAVERN_AFTER_BOSS_CORRIDOR_DOOR_TO_BOSS_ROOM ||
#endif
        (entry->id == ACTOR_EN_HOLL && Door_IsSubmergedPassage(play, index, 1)) ||
        Door_IsCrawlspace(Entrance_ToAbsolute(id)))
    {
        gSharedCustomSave.storedRuto = 0;
        gSharedCustomSave.heldStick = 0;
        gSharedCustomSave.stickTimer = 0;
    }
    if (entry->id == ACTOR_EN_DOOR || entry->id == ACTOR_DOOR_SHUTTER
#if defined(GAME_MM)
        || entry->id == ACTOR_BG_OPEN_SHUTTER
#endif
    )
    {
        sArrivalActorId = entry->id;
        sArrivalIndex = index;
        sArrivalDirection = side ? 1 : -1;
        sArrivalFrames = 40;
        sArrivalStarted = 0;
    }
    spawn.roomIndex = entry->sides[side].room;
    spawn.entrance = gSave.entrance;
    spawn.playerParams = 0x0eff;
    spawn.pos.y = entry->pos.y;
#if defined(GAME_OOT)
    if ((id == ENTR_OOT_DODONGO_CAVERN_SKULL_MAIN_ROOM_DOOR_TO_MAIN_ROOM ||
         id == ENTR_OOT_MQ_DODONGO_CAVERN_SKULL_MAIN_ROOM_DOOR_TO_MAIN_ROOM) &&
        !(gSave.info.perm[SCE_OOT_DODONGO_CAVERN].switches & (1u << 0x1a)))
    {
        offset = 720.f;
        spawn.pos.y = 0.f;
        sArrivalFrames = 0;
    }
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
    if (id == ENTR_OOT_TEMPLE_FOREST_GREEN_POE_ROOM_DOOR_TO_CHECKERBOARD_ROOM ||
        id == ENTR_OOT_MQ_TEMPLE_FOREST_GREEN_POE_ROOM_DOOR_TO_CHECKERBOARD_ROOM)
    {
        offset = 16.f;
        spawn.playerParams = 0x0dff;
    }
    if (id == ENTR_OOT_MQ_DODONGO_CAVERN_MINIBOSS_ROOM_DOOR_TO_ONE_PILLAR_ROOM)
        offset = 105.f;
    if ((id == ENTR_OOT_MQ_INSIDE_JABU_JABU_PRE_BOSS_ROOM_DOOR_TO_TALL_ROOM ||
         id == ENTR_OOT_MQ_INSIDE_JABU_JABU_BASEMENT_SIDE_ROOM_DOOR_TO_BASEMENT) &&
        !(gSave.info.perm[SCE_OOT_INSIDE_JABU_JABU].switches & (1u << 0x0b)))
    {
        offset = id == ENTR_OOT_MQ_INSIDE_JABU_JABU_PRE_BOSS_ROOM_DOOR_TO_TALL_ROOM ? 240.f : 285.f;
        spawn.playerParams = 0x0dff;
        sArrivalFrames = 0;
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
        if (play->sceneId == SCE_MM_TEMPLE_STONE_TOWER_INVERTED && index == 1)
            spawn.pos.y = 124.f;
        if (Door_Waterway(play, index))
        {
            offset = 130.f;
            spawn.pos.y += (play->sceneId == SCE_MM_PIRATE_FORTRESS_INTERIOR && index == 14 && !side) ? 10.f : 50.f;
        }
#else
        if (Door_IsCrawlspace(id))
            offset = tunnel ? tunnel->offset : 180.f;
        if (play->sceneId == SCE_OOT_ICE_CAVERN || play->sceneId == SCE_OOT_TEMPLE_SHADOW)
            spawn.pos.y += 40.f;
#endif
    }
    if (!side)
        spawn.yaw += 0x8000;
    spawn.pos.x = entry->pos.x + Math_SinS(spawn.yaw) * offset;
    spawn.pos.z = entry->pos.z + Math_CosS(spawn.yaw) * offset;
#if defined(GAME_MM)
    if (Door_IsSewerShaft(play, index))
    {
        spawn.pos = side ? (Vec3f){ 1520.f, -550.f, 340.f } : (Vec3f){ 1400.f, -900.f, 620.f };
        spawn.yaw = side ? -0x8000 : -0x2000;
    }
#else
    if (id == ENTR_OOT_LON_LON_RANCH_SILO_CRAWLSPACE_PASSAGE_A)
    {
        spawn.pos = (Vec3f){ -185.f, 0.f, 35.f };
        spawn.yaw = -0x6000;
    }
#endif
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
#if defined(GAME_OOT)
    if (sCastleCrawl)
    {
        spawn.pos.x = side ? 2247.f : 575.f;
        spawn.playerParams = 0x0dff;
    }
#endif
    gSaveContext.respawn[RESPAWN_MODE_DOWN] = spawn;
#if defined(GAME_OOT)
    sLastDoor = spawn;
    if (Door_IsCrawlspace(id))
    {
        sCrawlArrival = id;
        if (sCastleCrawl)
            offset = -48.f;
        else if (tunnel && tunnel->scene == SCE_OOT_TEMPLE_SPIRIT)
            offset = 76.f;
        else if (tunnel)
            offset = 20.f;
        else
            offset = 60.f;
        spawn.yaw = entry->rotY + (side ? 0 : 0x8000);
        spawn.pos.x = entry->pos.x + Math_SinS(spawn.yaw) * offset;
        spawn.pos.y = entry->pos.y;
        spawn.pos.z = entry->pos.z + Math_CosS(spawn.yaw) * offset;
        spawn.playerParams = 0x0dff;
    }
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
    sArrivalFrames = 0;
#if defined(GAME_MM)
    sStairArrival = -1;
#endif
    sReturnArmed[0] = sReturnArmed[1] = 0;
    sHoleSource = 0;
    sPassageFrozen = 0;
    g.doorArrival = id != 0;
    sHomeRoom = -1;
#if defined(GAME_OOT)
    sCrawlArrival = 0;
    sCastleCrawl = 0;
    sCrawlMask = 0;
    if (Config_Flag(CFG_ER_DOORS))
    {
        for (int i = 0; i < ARRAY_COUNT(kCrawls); ++i)
            if (play->sceneId == kCrawls[i].scene &&
                comboEntranceOverride(Door_Id(play, kCrawls[i].index, 0)) != ENTR_INVALID)
                sCrawlMask |= 1 << i;
    }
    sPendingClimb = NULL;
    sCoveredLaunch = 0;
    sWellArrival = 0;
    if (gSaveContext.respawnFlag != RESPAWN_MODE_RETURN + 1 ||
        memcmp(&sLastDoor, &gSaveContext.respawn[RESPAWN_MODE_RETURN], sizeof(sLastDoor)) != 0)
        sLastDoor.playerParams = 0;
    if (id || !sLastDoor.playerParams)
        sWellLanding = id && play->sceneId == SCE_OOT_BOTTOM_OF_THE_WELL ? (id ^ 1u) : 0;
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
    {
        int home = (g.isCredits || gSaveContext.gameMode == GAMEMODE_END_CREDIT) ? -1 : Door_RoomHome(play);
        Audio_SetRoomMusic(play, home);
    }
    return size;
}

EXPORT_SYMBOL(DOOR_ROOM_BUFFER_V1, Door_SetupFirstRoom);
