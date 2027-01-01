#include <combo.h>

#include <combo/config.h>
#include <combo/dungeon.h>

#include <combo/oot/actors/Door_Shutter.h>
#include <combo/oot/actors/Obj_Switch.h>
#include <combo/oot/actors/En_Box.h>
#include <combo/oot/actors/Bg_Jya_Bombchuiwa.h>
#include <combo/oot/actors/Bg_Hidan_Kousi.h>
#include <combo/oot/actors/Bg_Bdan_Switch.h>
#include <combo/oot/actors/Obj_Lightswitch.h>
#include <combo/oot/actors/En_Go2.h>
#include <combo/oot/actors/Fishing.h>

static Actor *csActor = NULL;

static void OnePointCutscene_Sfx(s32 *shouldCsPlay, s32 playSfx)
{
    *shouldCsPlay = !Config_Flag(CFG_OOT_SKIP_CUTSCENES);

    if (playSfx)
        Sfx_PlaySuccessChime();
}

static s32 OnePointCutscene_ShouldCutscenePlay(PlayState *play, Actor *actor)
{
    if (!actor || actor->id == ACTOR_PLAYER)
        return true;
    if (actor->id == ACTOR_EN_PO_SISTERS && actor->params == 0x3f)
        return false;

    if (!Config_Flag(CFG_OOT_CUTSCENE_GLITCH_AID) && !Config_Flag(CFG_OOT_SKIP_CUTSCENES))
        return true;

    s32 shouldCsPlay = true;

    D_8011D3AC = actor->category;
    if (actor->category == ACTORCAT_BG)
    {
        switch (actor->id)
        {
        case ACTOR_BG_HEAVY_BLOCK:
            break;
        case ACTOR_BG_DDAN_KD:
            Flags_SetSwitch(play, actor->params);
            // FALLTHROUGH
        default:
            shouldCsPlay = false;
            OnePointCutscene_Sfx(&shouldCsPlay, true);
        }
    }

    switch (actor->id)
    {
    case ACTOR_OBJ_SWITCH:
    {
        if (Config_Flag(CFG_OOT_CUTSCENE_GLITCH_AID))
        {
            // Allows OI to open them
            if (play->sceneId == SCE_OOT_DODONGO_CAVERN && actor->params == 0x2020)
                break;
            if (play->sceneId == SCE_OOT_TEMPLE_WATER && actor->params == 0x1b43)
                break;
        }
        ObjSwitch *objSwitch = (ObjSwitch *)actor;
        objSwitch->cooldownTimer = 0;
        OnePointCutscene_Sfx(&shouldCsPlay, true);
        break;
    }
    case ACTOR_BG_BDAN_SWITCH:
    {
        // Blue switches in Jabu, left in for glitch purposes
        if (Config_Flag(CFG_OOT_CUTSCENE_GLITCH_AID) && PARAMS_GET_U(actor->params, 0, 8) == 0)
            break;
        BgBdanSwitch *bdanSwitch = (BgBdanSwitch *)actor;
        bdanSwitch->unk_1D8 = bdanSwitch->unk_1DA = 0;
        OnePointCutscene_Sfx(&shouldCsPlay, true);
        break;
    }
    case ACTOR_BG_JYA_BOMBCHUIWA:
    {
        BgJyaBombchuiwa *bombchuiwa = (BgJyaBombchuiwa *)actor;
        if (bombchuiwa->timer >= 0 && bombchuiwa->timer <= 8 && !(bombchuiwa->drawFlags & 0x4))
        {
            bombchuiwa->timer = 9;
        }
        OnePointCutscene_Sfx(&shouldCsPlay, true);
        break;
    }
    case ACTOR_BG_HIDAN_KOUSI:
    {
        BgHidanKousi *hidanKousi = (BgHidanKousi *)actor;
        hidanKousi->actionFunc = actorAddr(ACTOR_BG_HIDAN_KOUSI, 0x8091d1f0);
        OnePointCutscene_Sfx(&shouldCsPlay, true);
        break;
    }
    case ACTOR_EN_GO2:
    {
        EnGo2 *goron = (EnGo2 *)actor;
        goron->isAwake = true;
        OnePointCutscene_Sfx(&shouldCsPlay, false);
        break;
    }
    case ACTOR_EN_SIOFUKI:
    {
        // Allows Actor Glitch in MQ Spirit
        if (Config_Flag(CFG_OOT_CUTSCENE_GLITCH_AID) && Config_IsMq(MQ_TEMPLE_SPIRIT) && play->sceneId == SCE_OOT_TEMPLE_SPIRIT)
        {
            shouldCsPlay = true;
            break;
        }
        OnePointCutscene_Sfx(&shouldCsPlay, false);
        break;
    }
    case ACTOR_EN_BOX:
    {
        // Allows Actor Glitch in MQ Jabu
        if (Config_Flag(CFG_OOT_CUTSCENE_GLITCH_AID) && Config_IsMq(MQ_JABU_JABU) && play->sceneId == SCE_OOT_INSIDE_JABU_JABU && PARAMS_GET_U(actor->params, 0, 5) == 7)
        {
            shouldCsPlay = true;
            break;
        }
        OnePointCutscene_Sfx(&shouldCsPlay, true);
        break;
    }
    case ACTOR_DOOR_SHUTTER:
    {
        if (Config_Flag(CFG_OOT_CUTSCENE_GLITCH_AID))
        {
            if (play->sceneId == SCE_OOT_INSIDE_JABU_JABU && play->roomCtx.curRoom.num == 7 && actor->params == 0xb8)
                break;
            if (play->sceneId == SCE_OOT_DODONGO_CAVERN && play->roomCtx.curRoom.num == 7 && actor->params == 0xa0)
                break;
        }
        OnePointCutscene_Sfx(&shouldCsPlay, true);
        break;
    }
    case ACTOR_OBJ_LIGHTSWITCH:
    {
        ObjLightswitch *lightswitch = (ObjLightswitch *)actor;
        lightswitch->toggleDelay = 0;
        OnePointCutscene_Sfx(&shouldCsPlay, true);
        break;
    }
    case ACTOR_BG_HIDAN_FWBIG:
    {
        OnePointCutscene_Sfx(&shouldCsPlay, false);
        break;
    }
    case ACTOR_BG_HAKA_GATE:      // Truth Spinner Puzzle (Shadow Temple)
    case ACTOR_BG_HAKA_ZOU:       // Bombable Shadow Temple themed objects
    case ACTOR_BG_HIDAN_CURTAIN:  // Flame circle
    case ACTOR_BG_ICE_SHUTTER:    // Vertical Ice Bars (Doors) in Ice Cavern
    case ACTOR_BG_MIZU_SHUTTER:   // Water Temple Gate
    case ACTOR_BG_MORI_HINERI:    // Forest Temple Twisting Corridor
    case ACTOR_BG_SPOT05_SOKO:    // Sacred Forest Meadow Pond Bottom (?)
    case ACTOR_BG_SPOT06_OBJECTS: // Lake Hylia Objects
    case ACTOR_BG_SPOT18_BASKET:  // Spinning Goron Vase
    case ACTOR_BG_SPOT18_SHUTTER: // Door to Darunia's Room
    case ACTOR_BG_YDAN_MARUTA:    // Deku Tree Spiked Log & Dropdown Ladder
    // case ACTOR_EN_DNT_DEMO:       // Forest Stage Actor Spawner
    // case ACTOR_EN_DNT_JIJI:       // Forest Stage Judge
    case ACTOR_EN_DNT_NOMAL:      // Deku Scrub (Deku Target Game)
    case ACTOR_EN_EX_ITEM:        // Bombchu Bowling Prizes
    case ACTOR_EN_KAKASI2:        // Pierre (Wandering)
    case ACTOR_EN_PO_SISTERS:     // Poe Sisters
    case ACTOR_EN_TA:             // Talon
    case ACTOR_OBJ_ICE_POLY:      // ???
    case ACTOR_OBJ_SYOKUDAI:      // Torch Stand (Generic)
    case ACTOR_OBJ_TIMEBLOCK:     // Time Block
    case ACTOR_SHOT_SUN:          // Fire Arrow Trigger & Big Fairy
        OnePointCutscene_Sfx(&shouldCsPlay, true);
        break;
    }

    return shouldCsPlay;
}

s16 OnePointCutscene_InitHook(PlayState *play, s16 csId, s16 timer, Actor *actor, s16 parentCamId)
{
    if (csId == 9806 && play->sceneId == SCE_OOT_FISHING_POND && play->gameOverCtx.state == GAMEOVER_DEATH_START)
        Fishing_EndOnDeath(play);

    if ((csId == 9806 || csId == 9908) &&
        (!play->roomCtx.curRoom.roomShape || !Play_CamIsNotFixed(play)))
        return SUBCAM_NONE;

    csActor = actor;
    if (!OnePointCutscene_ShouldCutscenePlay(play, actor))
        return SUBCAM_NONE;

    return _OnePointCutscene_Init(play, csId, timer, actor, parentCamId);
}

s16 OnePointCutscene_EndCutsceneHook(PlayState *play, s16 subCamId)
{
    if (csActor && OnePointCutscene_ShouldCutscenePlay(play, csActor))
        return _OnePointCutscene_EndCutscene(play, subCamId);
    else
        return SUBCAM_NONE;
}
