#include <combo.h>
#include <combo/play.h>
#include <combo/entrance.h>
#include <combo/context.h>
#include <combo/multi.h>
#include <combo/door_cargo.h>
#include <combo/age.h>

#if defined(GAME_OOT)
# include <combo/oot/form.h>
# define ENTR_INTERNAL_EXIT_GROTTO ENTR_OOT_INTERNAL_EXIT_GROTTO
#endif

#if defined(GAME_MM)
# define ENTR_INTERNAL_EXIT_GROTTO ENTR_MM_INTERNAL_EXIT_GROTTO
#endif

int Play_CanUseMaskCamera(PlayState* play)
{
    Camera* main = play->cameraPtrs[CAM_ID_MAIN];
    if (!main || !play->roomCtx.curRoom.roomShape || !Play_CamIsNotFixed(play))
        return 0;
#if defined(GAME_MM)
    if (play->activeCamId != CAM_ID_MAIN)
    {
        Camera* active = GET_ACTIVE_CAM(play);
        if (!active || active->setting != CAM_SET_MASK_TRANSFORMATION)
            return 0;
    }
#endif

    switch (main->setting)
    {
    case CAM_SET_NONE:
    case CAM_SET_PREREND_FIXED:
    case CAM_SET_PREREND_PIVOT:
#if defined(GAME_OOT)
    case CAM_SET_PREREND_SIDE_SCROLL:
    case CAM_SET_MARKET_BALCONY:
    case CAM_SET_CHU_BOWLING:
    case CAM_SET_PIVOT_CRAWLSPACE:
    case CAM_SET_PIVOT_SHOP_BROWSING:
    case CAM_SET_PIVOT_IN_FRONT:
    case CAM_SET_PIVOT_CORNER:
    case CAM_SET_PIVOT_VERTICAL:
    case CAM_SET_PIVOT_FROM_SIDE:
    case CAM_SET_FOREST_BIRDS_EYE:
    case CAM_SET_MEADOW_BIRDS_EYE:
    case CAM_SET_FIRE_BIRDS_EYE:
#else
    case CAM_SET_FIXED0:
    case CAM_SET_FIXED1:
    case CAM_SET_FIXED2:
    case CAM_SET_FIXED3:
    case CAM_SET_RFIXED1:
    case CAM_SET_CIRCLE0:
    case CAM_SET_CIRCLE1:
    case CAM_SET_CIRCLE2:
    case CAM_SET_CIRCLE3:
    case CAM_SET_CIRCLE4:
    case CAM_SET_CIRCLE6:
    case CAM_SET_CIRCLE7:
    case CAM_SET_CIRCLE8:
    case CAM_SET_CIRCLE9:
    case CAM_SET_CIRCLEA:
    case CAM_SET_RCIRC0:
    case CAM_SET_HONEY_AND_DARLING_1:
    case CAM_SET_BIRDS_EYE_VIEW_0:
    case CAM_SET_BIRDS_EYE_VIEW_1:
#endif
        return 0;
    default:
        return 1;
    }
}

int Play_MergeMQ(int sceneId)
{
    switch (sceneId)
    {
    case SCE_OOT_DEKU_TREE_MQ: return SCE_OOT_DEKU_TREE;
    case SCE_OOT_DODONGO_CAVERN_MQ: return SCE_OOT_DODONGO_CAVERN;
    case SCE_OOT_INSIDE_JABU_JABU_MQ: return SCE_OOT_INSIDE_JABU_JABU;
    case SCE_OOT_TEMPLE_FOREST_MQ: return SCE_OOT_TEMPLE_FOREST;
    case SCE_OOT_TEMPLE_FIRE_MQ: return SCE_OOT_TEMPLE_FIRE;
    case SCE_OOT_TEMPLE_WATER_MQ: return SCE_OOT_TEMPLE_WATER;
    case SCE_OOT_TEMPLE_SPIRIT_MQ: return SCE_OOT_TEMPLE_SPIRIT;
    case SCE_OOT_TEMPLE_SHADOW_MQ: return SCE_OOT_TEMPLE_SHADOW;
    case SCE_OOT_BOTTOM_OF_THE_WELL_MQ: return SCE_OOT_BOTTOM_OF_THE_WELL;
    case SCE_OOT_ICE_CAVERN_MQ: return SCE_OOT_ICE_CAVERN;
    case SCE_OOT_GERUDO_TRAINING_GROUND_MQ: return SCE_OOT_GERUDO_TRAINING_GROUND;
    case SCE_OOT_INSIDE_GANON_CASTLE_MQ: return SCE_OOT_INSIDE_GANON_CASTLE;
    }

    return sceneId;
}

#if defined(GAME_OOT)
static u32 Play_HandleCrossFaroreEntrance(void)
{
    u32 entrance;
    u8 fwAge = gSave.age;
    RespawnData* fw = &gSharedCustomSave.mm.fw[fwAge];
    if (fw->data <= 0 || fw->entrance == ENTR_FW_CROSS)
    {
        gSave.info.fw.set = 0;

        gIsEntranceOverride = 0;
        return gSave.entrance;
    }
    entrance = fw->entrance | MASK_FOREIGN_ENTRANCE;
    gComboCtx.isFwSpawn = 1;
    gComboCtx.fwSpawnAge = fwAge;
    return entrance;
}

static u32 Play_SetDefaultGrottoRespawn(void)
{
    gIsEntranceOverride = 0;
    gSaveContext.respawnFlag = 2;
    gSaveContext.nextTransitionType = 3;
    return gSaveContext.respawn[1].entrance;
}
#endif

#if defined(GAME_MM)
OotFaroreWind* Play_GetCrossFarore(u8 fwAge)
{
    OotFaroreWind* fw = Age_GetFaroreOot(fwAge);
    if (fw->set <= 0 || fw->entrance == ENTR_FW_CROSS || (u16)fw->entrance == 0xffff)
    {
        gCustomSave.fw[fwAge].data = 0;
        gSaveContext.respawn[RESPAWN_MODE_HUMAN].data = 0;
        return NULL;
    }
    return fw;
}

static u32 Play_HandleCrossFaroreEntrance(void)
{
    u8 fwAge = comboMmFwAge();
    OotFaroreWind* fw = Play_GetCrossFarore(fwAge);
    if (!fw)
    {
        gIsEntranceOverride = 0;
        return gSave.entrance;
    }
    gComboCtx.isFwSpawn = 1;
    gComboCtx.fwSpawnAge = fwAge;
    return fw->entrance | MASK_FOREIGN_ENTRANCE;
}

static u32 Play_SetDefaultGrottoRespawn(void)
{
    gIsEntranceOverride = 0;
    gSaveContext.respawnFlag = 4;
    return gSaveContext.respawn[3].entrance;
}
#endif

int Door_StickButton(void)
{
    if (!gSharedCustomSave.heldStick)
        return EQUIP_SLOT_NONE;
#if defined(GAME_OOT)
    if (gSave.age == AGE_ADULT && !Config_Flag(CFG_OOT_AGELESS_STICKS))
        return EQUIP_SLOT_NONE;
#else
    if (!comboCheckItemAgeReqMm(ITEM_MM_STICK))
        return EQUIP_SLOT_NONE;
#endif
    for (int button = EQUIP_SLOT_C_LEFT; button <= EQUIP_SLOT_C_RIGHT; ++button)
    {
#if defined(GAME_OOT)
        if (gSaveContext.buttonStatus[button] != BTN_DISABLED && gSave.info.equips.buttonItems[button] == ITEM_OOT_STICK)
#else
        if ((gSaveContext.buttonStatus[button] != BTN_DISABLED || gSaveContext.hudVisibility == HUD_VISIBILITY_A_B_C) &&
            GET_CUR_FORM_BTN_ITEM(button) == ITEM_MM_STICK)
#endif
            return button;
    }
    return EQUIP_SLOT_NONE;
}

static int isDoorEntrance(u32 source)
{
#if defined(GAME_OOT)
    u32 base = source & ~0xfffffu;
    return base == ENTR_OOT_DOOR_BASE || base == ENTR_OOT_MQ_DOOR_BASE;
#else
    return (source >> 16) == 2;
#endif
}

static int canEnterCrawlspace(void)
{
#if defined(GAME_OOT)
    u8 form = OotPlayerForm();
    return form == ITEM_OOT_FORM_DEKU || (form == ITEM_NONE && gSave.age == AGE_CHILD);
#else
    return gOotSave.age == AGE_CHILD &&
        (gSave.playerForm == MM_PLAYER_FORM_HUMAN || gSave.playerForm == MM_PLAYER_FORM_DEKU);
#endif
}

static u32 waterReturnForEntrance(u32 source)
{
    u32 reverse;
    if (isDoorEntrance(source))
        return Entrance_ToAbsolute(source ^ 1);
    reverse = comboEntranceOverride(0x50000000 | source);
    return Entrance_ToAbsolute(reverse == ENTR_INVALID ? gLastEntrance : reverse);
}

void Play_TransitionDone(PlayState* play)
{
    u32 entrance;
    u32 infoOriginal;
    u32 infoEntrance;
    u32 override;
    u8 age;

    /* Resolve extended entrance */
    entrance = play->nextEntrance;
    if (entrance == ENTR_EXTENDED)
        entrance = g.nextEntrance;

    /* Resolve special entrances */
    switch (entrance)
    {
    case ENTR_FW_CROSS:
        entrance = Play_HandleCrossFaroreEntrance();
        break;
    case ENTR_CROSS_RESPAWN:
        entrance = gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE].entrance | MASK_FOREIGN_ENTRANCE;
        gComboCtx.isDungeonEntranceSpawn = 1;
        break;
    }

    infoEntrance = entrance;

    /* Handle grotto exits */
    if (entrance == ENTR_INTERNAL_EXIT_GROTTO)
    {
        infoEntrance = Play_GrottoExitEntrance(play);
        if (Config_Flag(CFG_ER_GROTTOS))
            entrance = infoEntrance;
        if (entrance == ENTR_INTERNAL_EXIT_GROTTO)
            entrance = Play_SetDefaultGrottoRespawn();
    }

    /* Handle transition override */
    gComboCtx.waterReturn = ENTR_INVALID;
    if (gIsEntranceOverride)
    {
        gIsEntranceOverride = 0;
        infoOriginal = Play_EntranceForOverride(entrance);
        override = comboEntranceOverride(infoOriginal);
        if (override != ENTR_INVALID)
        {
            if (override != infoOriginal)
                gComboCtx.waterReturn = waterReturnForEntrance(infoOriginal);
            infoEntrance = override;
            if (isDoorEntrance(infoOriginal) && Door_IsCrawlspace(Entrance_ToAbsolute(override)) &&
                !canEnterCrawlspace())
            {
                entrance = infoOriginal ^ 1;
#if defined(GAME_OOT)
                if (infoOriginal == ENTR_OOT_HYRULE_CASTLE_CRAWLSPACE_PASSAGE_B)
                    entrance = ENTR_OOT_CASTLE_COURTYARD;
#endif
                gComboCtx.waterReturn = ENTR_INVALID;
            }
            else
                entrance = override;
        }
        else
        {
            infoEntrance = infoOriginal;
        }
#if defined(GAME_MM)
        g.isNextEntranceInitialSong = (entrance == ENTR_MM_CLOCK_TOWN_FROM_CLOCK_TOWER) && (entrance != gSave.entrance);
#endif
    }
    else
    {
        infoOriginal = ENTR_INVALID;
        infoEntrance = Play_EntranceForOverride(infoEntrance);
    }

    gSharedCustomSave.fromHole = Door_FromHole(infoOriginal);
    gSharedCustomSave.storedRuto = 0;
    gSharedCustomSave.heldStick = 0;
    gSharedCustomSave.stickTimer = 0;
    if (Config_Flag(CFG_ER_DOORS) && isDoorEntrance(infoOriginal) &&
        !(gSharedCustomSave.fromHole && Door_IsSubmergedPassage(play, (infoOriginal >> 1) & 0x7f, 0)))
    {
        Player* player = GET_PLAYER(play);
        Actor* held = player ? player->heldActor : NULL;
#if defined(GAME_OOT)
        gSharedCustomSave.storedRuto = held && (held->id == ACTOR_EN_RU1 || held->id == ACTOR_DOOR_CARGO);
        gSharedCustomSave.heldStick = player && player->heldItemId == ITEM_OOT_STICK;
        int burningStick = gSharedCustomSave.heldStick && player->unk_860 > 0;
#else
        gSharedCustomSave.storedRuto = held && held->id == ACTOR_DOOR_CARGO;
        gSharedCustomSave.heldStick = player && player->heldItemId == ITEM_MM_STICK;
        int burningStick = gSharedCustomSave.heldStick && player->unk_B28 > 0;
#endif
        gSharedCustomSave.stickTimer = burningStick ? 210 : 0;
        if ((entrance & MASK_FOREIGN_ENTRANCE) &&
            (gOotSave.info.inventory.items[ITS_OOT_STICKS] != ITEM_OOT_STICK ||
             gMmSave.info.inventory.items[ITS_MM_STICKS] != ITEM_MM_STICK ||
             gOotSave.info.inventory.ammo[ITS_OOT_STICKS] <= 0 ||
             gMmSave.info.inventory.ammo[ITS_MM_STICKS] <= 0))
        {
            gSharedCustomSave.heldStick = 0;
            gSharedCustomSave.stickTimer = 0;
        }
    }

    /* Send tracking infos */
#if defined(GAME_MM)
    infoEntrance ^= MASK_FOREIGN_ENTRANCE;
    if (infoOriginal != ENTR_INVALID)
        infoOriginal ^= MASK_FOREIGN_ENTRANCE;
    age = gOotSave.age;
#endif

#if defined(GAME_OOT)
    age = play->linkAgeOnLoad;
#endif
    Multi_InfoEntrance(infoOriginal, infoEntrance, age);

    entrance = Play_ApplyCustomEntrance(entrance);

    if (entrance & MASK_FOREIGN_ENTRANCE)
    {
        Play_GameSwitch(play, entrance & ~MASK_FOREIGN_ENTRANCE);
    }
    else
    {
        play->nextEntrance = entrance & 0xffff;
    }
}
