#include <combo.h>
#include <combo/item.h>
#include <combo/config.h>
#include <combo/entrance.h>
#include <combo/menu.h>

s8 gHudKeyCount;

static int hudKeys(PlayState* play)
{
    int home = Door_RoomHome(play);
    if (home >= 0)
        return Menu_HomeKeys(home);

#if defined(GAME_OOT)
    if (play->sceneId >= SCE_OOT_TEMPLE_FOREST && play->sceneId <= SCE_OOT_TREASURE_SHOP)
        return gOotSave.info.inventory.dungeonKeys[gSaveContext.mapIndex];
#else
    switch (play->sceneId)
    {
    case SCE_MM_TEMPLE_WOODFALL:
    case SCE_MM_TEMPLE_SNOWHEAD:
    case SCE_MM_TEMPLE_GREAT_BAY:
    case SCE_MM_TEMPLE_STONE_TOWER:
    case SCE_MM_TEMPLE_STONE_TOWER_INVERTED:
        return gMmSave.info.inventory.dungeonKeys[gSaveContext.dungeonId2];
    }
#endif
    return -1;
}

char gHudRupeesBuffer[4];
static const int kDivisors[] = { 1000, 100, 10, 1 };

static void rupeesText(void)
{
    char tmp[4];
    int divisor;
    int digits;
    u16 rupees;

    bzero(tmp, sizeof(tmp));
    rupees = gSave.info.playerData.rupees;
    for (int i = 0; i < 4; ++i)
    {
        divisor = kDivisors[i];
        while (rupees >= divisor)
        {
            rupees -= divisor;
            tmp[i]++;
        }
    }

    digits = gWalletDigits[gSave.info.inventory.upgrades.wallet];
    memcpy(gHudRupeesBuffer, tmp + (4 - digits), digits);
}

#if defined(GAME_MM)
extern int Picto_IsCapturing(void);
#endif

void DrawHUDWrapper(PlayState* play)
{
    //needed because picto is directly grabbing frame buffer no to fix banding so we need to hide ui during the snap
#if defined(GAME_MM)
    if (Picto_IsCapturing())
        return;
#endif
    if (Config_Flag(CFG_ER_DOORS_MIX_ROOMS))
        gHudKeyCount = hudKeys(play);
    rupeesText();
    DrawHUD(play);
}