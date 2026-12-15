#include <combo.h>

static void PatchWeather(PlayState* play)
{
    gWeatherMode = 0;
    if (gSave.age != AGE_ADULT || gSaveContext.sceneSetupId >= 4)
        return;

    if (gSave.entrance == ENTR_OOT_FIELD_FROM_MARKET_ENTRANCE)
    {
        gWeatherMode = 1;
        return;
    }

    if (!GetEventChk(EV_OOT_CHK_EPONA))
    {
        switch (gSave.entrance)
        {
        case ENTR_OOT_LON_LON_RANCH_FROM_FIELD:
        case ENTR_OOT_FIELD_FROM_LON_LON_RANCH:
            gWeatherMode = 2;
            return;
        }
    }

    if (!GetEventChk(EV_OOT_CHK_MEDALLION_WATER))
    {
        switch (gSave.entrance)
        {
        case ENTR_OOT_ZORA_RIVER_FROM_LOST_WOODS:
        case ENTR_OOT_LOST_WOODS_FROM_ZORA_RIVER:
        case 0x019D: /* Zora River from Zora's Domain? */
            gWeatherMode = 3;
            return;
        }

        switch (play->sceneId)
        {
        case SCE_OOT_ZORA_DOMAIN:
        case SCE_OOT_ZORA_FOUNTAIN:
            gWeatherMode = 3;
            return;
        }
    }

    if (gSave.info.inventory.quest.medallionForest && gSave.info.inventory.quest.medallionFire && gSave.info.inventory.quest.medallionWater && !GetEventChk(EV_OOT_CHK_MEDALLION_SHADOW))
    {
        switch (play->sceneId)
        {
        case SCE_OOT_KAKARIKO_VILLAGE:
        case SCE_OOT_GRAVEYARD:
            switch (gSave.entrance)
            {
            case ENTR_OOT_KAKARIKO_FROM_FIELD:
            case ENTR_OOT_KAKARIKO_FROM_DEATH_MOUNTAIN:
            case ENTR_OOT_GRAVEYARD_FROM_TEMPLE_SHADOW:
                break;
            default:
                gWeatherMode = 5;
                return;
            }
        }
    }

    if (!GetEventChk(EV_OOT_CHK_MEDALLION_FIRE))
    {
        if (gSave.entrance == ENTR_OOT_LOST_WOODS_FROM_GORON_CITY)
        {
            gWeatherMode = 2;
            return;
        }

        switch (play->sceneId)
        {
        case SCE_OOT_KAKARIKO_VILLAGE:
        case SCE_OOT_GRAVEYARD:
        case SCE_OOT_DEATH_MOUNTAIN_TRAIL:
        case SCE_OOT_DEATH_MOUNTAIN_CRATER:
            switch (gSave.entrance)
            {
            case ENTR_OOT_KAKARIKO_FROM_FIELD:
            case 0x0195: /* Kakariko from Graveyard */
                break;
            default:
                gWeatherMode = 2;
                return;
            }
        }
    }
}

static void InitLakeHyliaWater(PlayState* play)
{
    if (play->sceneId != SCE_OOT_LAKE_HYLIA || gSave.age != AGE_ADULT ||
        gSaveContext.sceneSetupId >= 4 || GetEventChk(EV_OOT_CHK_LAKE_HYLIA_WATER))
        return;

    WaterBox* boxes = play->colCtx.colHeader->waterBoxes;
    boxes[1].ySurface = -1193;
    boxes[2].ySurface = -1993;
    boxes[3].ySurface = -1993;
}

static void Play_InitEnvironmentWrapper(PlayState* play, u16 skyboxId)
{
    PatchWeather(play);
    InitLakeHyliaWater(play);
    Play_InitEnvironment(play, skyboxId);
}

PATCH_CALL(0x8009ced0, Play_InitEnvironmentWrapper);
