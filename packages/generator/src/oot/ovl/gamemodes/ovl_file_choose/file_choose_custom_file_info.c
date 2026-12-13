#include "file_select.h"
#include <combo/config.h>
#include <assets/oot/textures/parameter_static.h>

#include "combo/inventory.h"

#define EQUIP_BUFFER_SIZE 0x22000
#define ITEM_BUFFER_SIZE  0x40000

#define ICON_SIZE   12
#define ICON_NONE   0xffff
#define ICONF_MM    0x8000
#define ICONF_DIM   0x4000

enum {
    PAGE_OOT_EQUIPS = 0,
    PAGE_OOT_ITEMS,
    PAGE_MM_EQUIPS,
    PAGE_MM_ITEMS,
    PAGE_MAX,
};

static char* sSongNoteTex;

static int FileSelect_CustomFileInfoPageAvailable(int page)
{
    switch (page)
    {
    case PAGE_OOT_EQUIPS:
    case PAGE_OOT_ITEMS:
        return !Config_Flag(CFG_ONLY_MM);
    case PAGE_MM_EQUIPS:
    case PAGE_MM_ITEMS:
        return !Config_Flag(CFG_ONLY_OOT);
    }

    return 0;
}

void FileSelect_CustomFileInfoInit(FileSelectState* this)
{
    this->customFileInfoBufs[0] = malloc(EQUIP_BUFFER_SIZE);
    this->customFileInfoBufs[1] = malloc(ITEM_BUFFER_SIZE);
    this->fileInfoPage = 0;
    this->fileInfoPageLoaded = 0;
    sSongNoteTex = NULL;
}

void FileSelect_CustomFileInfoFree(FileSelectState* this)
{
    free(this->customFileInfoBufs[0]);
    free(this->customFileInfoBufs[1]);
}

static int fileInfoItemPage(int page)
{
    return page == PAGE_OOT_ITEMS || page == PAGE_MM_ITEMS;
}

static char* allocBuf(void** end, u32 size)
{
    size = (size + 0xf) & ~0xf;
    *end = (char*)*end - size;
    return (char*)*end;
}

static void* allocItemIconOot(void** end, int itemId)
{
    void* buf = allocBuf(end, 0x1000);
    comboItemIcon(buf, itemId);
    return buf;
}

static void* allocItemIconMm(void** end, int itemId)
{
    void* buf = allocBuf(end, 0x1000);
    LoadMmItemIcon(buf, itemId);
    return buf;
}

static void* allocIconItem24Oot(void** end, int id)
{
    void* buf = allocBuf(end, 0x900);
    LoadIconItem24Oot(buf, id);
    return buf;
}

static void* allocIconItem24Mm(void** end, int id)
{
    void* buf = allocBuf(end, 0x900);
    LoadIconItem24Mm(buf, id);
    return buf;
}

static void quadIA8(Gfx** gfx, void* tex, s16 w, s16 h, float x, float y, float scale)
{
    float revScale;

    revScale = 1.0f / scale;
    gDPLoadTextureBlock((*gfx)++, tex, G_IM_FMT_IA, G_IM_SIZ_8b, w, h, 0, G_TX_NOMIRROR | G_TX_CLAMP,
        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

    gSPTextureRectangle((*gfx)++,
        x * 4.f, y * 4.f,
        (int)(x * 4.f + w * scale * 4.f), (int)(y * 4.f + h * scale * 4.f),
        G_TX_RENDERTILE, 0, 0,
        (int)(revScale * (1 << 10)), (int)(revScale * (1 << 10)));
}

static void quadRGBA8(Gfx** gfx, void* tex, s16 w, s16 h, float x, float y, float scale)
{
    float revScale;

    revScale = 1.0f / scale;
    gDPLoadTextureBlock((*gfx)++, tex, G_IM_FMT_RGBA, G_IM_SIZ_32b, w, h, 0, G_TX_NOMIRROR | G_TX_CLAMP,
        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

    gSPTextureRectangle((*gfx)++,
        x * 4.f, y * 4.f,
        (int)(x * 4.f + w * scale * 4.f), (int)(y * 4.f + h * scale * 4.f),
        G_TX_RENDERTILE, 0, 0,
        (int)(revScale * (1 << 10)), (int)(revScale * (1 << 10)));
}

static s16 drawDigit(Gfx** list, s16 x, s16 y, int digit)
{
    void* tex;

    tex = (void*)(((u32)&gAmmoDigit0Tex) + 0x40 * digit);
    quadIA8(list, tex, 8, 8, x, y, 1.0f);
    return 6;
}

static void drawNumber(Gfx** list, s16 x, s16 y, int num, int paddingZeroes)
{
    int divisor = 1000000000;
    int paddingZeroesDivisor = 1;
    int startPrint;
    int digit;

    startPrint = 0;
    if (paddingZeroes)
        paddingZeroes--;
    while (paddingZeroes)
    {
        paddingZeroesDivisor *= 10;
        paddingZeroes--;
    }

    for (;;)
    {
        if (num < divisor)
        {
            if (divisor <= paddingZeroesDivisor)
                startPrint = 1;
            digit = 0;
        }
        else
        {
            digit = num / divisor;
            num -= digit * divisor;
        }
        divisor /= 10;

        if (digit || startPrint)
        {
            startPrint = 1;
            x += drawDigit(list, x, y, digit);
        }

        if (!divisor)
            break;
    }
}

static s16 drawItemIcon(Gfx** list, void** end, s16 x, s16 y, u16 id, int noDim)
{
    static const float scale = (float)ICON_SIZE / 32.f;
    u16 itemId;
    void* tex;

    if (id == ICON_NONE)
        return 0;

    itemId = id & 0x3fff;
    if (!(id & ICONF_MM))
        tex = allocItemIconOot(end, itemId);
    else
        tex = allocItemIconMm(end, itemId);

    /* Dim */
    if (!noDim)
    {
        gDPSetPrimColor((*list)++, 0, 0, 30, 30, 30, 128);
    }
    else
    {
        gDPSetPrimColor((*list)++, 0, 0, 255, 255, 255, 255);
    }

    /* Draw */
    quadRGBA8(list, tex, 32, 32, x, y, scale);
    return ICON_SIZE;
}

static float drawItemIcon24(Gfx** list, void** end, s16 x, s16 y, u16 id, int noDim)
{
    static const float scale = (float)ICON_SIZE / 24.f;
    u16 itemId;
    void* tex;

    if (id == ICON_NONE)
        return 0;

    itemId = id & 0x3fff;
    if (!(id & ICONF_MM))
        tex = allocIconItem24Oot(end, itemId);
    else
        tex = allocIconItem24Mm(end, itemId);

    /* Dim */
    if (!noDim)
    {
        gDPSetPrimColor((*list)++, 0, 0, 30, 30, 30, 128);
    }
    else
    {
        gDPSetPrimColor((*list)++, 0, 0, 255, 255, 255, 255);
    }

    /* Draw */
    quadRGBA8(list, tex, 24, 24, x, y, scale);
    return ICON_SIZE;
}

static float drawNoteIcon(Gfx** list, void** end, s16 x, s16 y, u32 color, int noDim)
{
    u8 r;
    u8 g;
    u8 b;
    u8 a;

    if (!sSongNoteTex)
    {
        sSongNoteTex = allocBuf(end, 16 * 24);
        LoadFile(sSongNoteTex, 0x7bd000 + 0x88040, 16 * 24);
    }

    r = (color >> 16) & 0xff;
    g = (color >> 8) & 0xff;
    b = color & 0xff;
    a = 0xff;

    if (!noDim)
    {
        r = (r / 2);
        g = (g / 2);
        b = (b / 2);
        a = 128;
    }

    gDPSetPrimColor((*list)++, 0, 0, r, g, b, a);
    quadIA8(list, sSongNoteTex, 16, 24, x, y, 0.5f);
    return 8.f;
}

static void drawInfoHeart(Gfx** list, int x, int y, int isDefense, int count)
{
    gDPSetCombineLERP((*list)++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
    gDPSetPrimColor((*list)++, 0, 0, gHeartPrimColors[isDefense][0], gHeartPrimColors[isDefense][1], gHeartPrimColors[isDefense][2], 255);
    gDPSetEnvColor((*list)++, gHeartEnvColors[isDefense][0], gHeartEnvColors[isDefense][1], gHeartEnvColors[isDefense][2], 255);
    quadIA8(list, &gHeartFullTex, 16, 16, x, y, ICON_SIZE / 16.f);
    gDPSetCombineMode((*list)++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor((*list)++, 0, 0, 255, 255, 255, 255);
    drawNumber(list, x + ICON_SIZE - 1, y + 3, count, 2);
}

static void drawInfoRupees(Gfx** list, int x, int y, int index, int count)
{
    u32 c;

    if (index == 0)
        return;

    c = kRupeeColor[index];
    gDPSetPrimColor((*list)++, 0, 0, (c >> 24) & 0xff, (c >> 16) & 0xff, (c >> 8) & 0xff, 255);
    quadIA8(list, &gRupeeCounterIconTex, 16, 16, x, y, ICON_SIZE / 16.f);
    gDPSetPrimColor((*list)++, 0, 0, 255, 255, 255, 255);
    drawNumber(list, x + ICON_SIZE - 1, y + 3, count, kRupeeDigits[index]);
}

static void FileSelect_CustomFileInfoPrepareOotInfos(FileSelectState* this, Gfx** list, void** end, int x, int y)
{
    /* Draw heart */
    drawInfoHeart(list, x, y, gOotSave.info.playerData.doubleDefense, gOotSave.info.playerData.healthCapacity / 0x10);
    drawInfoRupees(list, x, y + ICON_SIZE, Wallet_IndexOot(), gOotSave.info.playerData.rupees);
}

static void FileSelect_CustomFileInfoPrepareMmInfos(FileSelectState* this, Gfx** list, void** end, int x, int y)
{
    /* Draw heart */
    drawInfoHeart(list, x, y, gMmSave.info.playerData.doubleDefense, gMmSave.info.playerData.healthCapacity / 0x10);
    drawInfoRupees(list, x, y + ICON_SIZE, Wallet_IndexMm(), gMmSave.info.playerData.rupees);
}

static void FileSelect_CustomFileInfoPrepareOotMedsStones(FileSelectState* this, Gfx** list, void** end, int x, int y)
{
    static const float sqrt2_2 = 0.70710677f;

    /* Medallions */
    drawItemIcon24(list, end, x + 1 * ICON_SIZE, y, 5, gOotSave.info.inventory.quest.medallionLight);
    drawItemIcon24(list, end, x, y + sqrt2_2 * ICON_SIZE, 4, gOotSave.info.inventory.quest.medallionShadow);
    drawItemIcon24(list, end, x + 2 * ICON_SIZE, y + sqrt2_2 * ICON_SIZE, 0, gOotSave.info.inventory.quest.medallionForest);
    drawItemIcon24(list, end, x, y + ICON_SIZE + sqrt2_2 * ICON_SIZE, 3, gOotSave.info.inventory.quest.medallionSpirit);
    drawItemIcon24(list, end, x + 2 * ICON_SIZE, y + ICON_SIZE + sqrt2_2 * ICON_SIZE, 1, gOotSave.info.inventory.quest.medallionFire);
    drawItemIcon24(list, end, x + 1 * ICON_SIZE, y + ICON_SIZE + sqrt2_2 * ICON_SIZE * 2, 2, gOotSave.info.inventory.quest.medallionWater);

    /* Stones */
    drawItemIcon24(list, end, x + 0 * ICON_SIZE, y + ICON_SIZE * 4, 6, gOotSave.info.inventory.quest.stoneEmerald);
    drawItemIcon24(list, end, x + 1 * ICON_SIZE, y + ICON_SIZE * 4, 7, gOotSave.info.inventory.quest.stoneRuby);
    drawItemIcon24(list, end, x + 2 * ICON_SIZE, y + ICON_SIZE * 4, 8, gOotSave.info.inventory.quest.stoneSapphire);
}

/*
 * OoT 24 Icons
 *
 * 0x09 - Stone of Agony
 * 0x0a - Gerudo Card
 * 0x0b - Gold Skulltula Token
 * 0x0c - Heart Container
 * 0x0d - Heart Piece
 * 0x0e - Boss Key
 * 0x0f - Compass
 * 0x10 - Map
 * 0x11 - Small Key
 * 0x12 - Small Magic Jar
 * 0x13 - Large Magic Jar
 */
// TODO Figure out a good icon for bombchu bag (bronze, silver, gold bomchu maybe?)
static void FileSelect_CustomFileInfoPrepareOotEquips(FileSelectState* this, Gfx** list, void** end, int x, int y)
{
    int startX;
    u16 iconMagic;
    u16 iconStrength;
    u8 childSwordsOwned;
    u16 iconSwordKnife;
    u16 iconQuiver;
    u16 iconBombBag;
    u16 iconBulletBag;
    u16 iconWallet;

    iconMagic = 0x12;
    iconStrength = ITEM_OOT_GORON_BRACELET;
    childSwordsOwned = OotChildSword_GetOwnedMask() & 0x07;
    iconSwordKnife = ITEM_OOT_SWORD_KNIFE_BIGGORON;
    iconQuiver = ITEM_OOT_QUIVER;
    iconBombBag = ITEM_OOT_BOMB_BAG;
    iconBulletBag = ITEM_OOT_BULLET_BAG;
    iconWallet = ITEM_OOT_WALLET2;

    if (gOotSave.info.playerData.isDoubleMagicAcquired)
        iconMagic = 0x13;

    switch (gOotSave.info.inventory.upgrades.strength)
    {
    case 2:
        iconStrength = ITEM_OOT_SILVER_GAUNTLETS;
        break;
    case 3:
        iconStrength = ITEM_OOT_GOLDEN_GAUNTLETS;
        break;
    }

    switch (gOotSave.info.inventory.upgrades.quiver)
    {
    case 2:
        iconQuiver = ITEM_OOT_QUIVER2;
        break;
    case 3:
        iconQuiver = ITEM_OOT_QUIVER3;
        break;
    }
    switch (gOotSave.info.inventory.upgrades.bombBag)
    {
    case 2:
        iconBombBag = ITEM_OOT_BOMB_BAG2;
        break;
    case 3:
        iconBombBag = ITEM_OOT_BOMB_BAG3;
        break;
    }
    switch (gOotSave.info.inventory.upgrades.bulletBag)
    {
    case 2:
        iconBulletBag = ITEM_OOT_BULLET_BAG2;
        break;
    case 3:
        iconBulletBag = ITEM_OOT_BULLET_BAG3;
        break;
    }
    switch (gOotSave.info.inventory.upgrades.wallet)
    {
    case 2:
        iconWallet = ITEM_OOT_WALLET3;
        break;
    }

    if ((gOotSave.info.inventory.equipment.swords & EQ_OOT_SWORD_KNIFE) && (gOotSave.info.inventory.equipment.swords & EQ_OOT_SWORD_KNIFE_BROKEN))
    {
        iconSwordKnife = ITEM_OOT_SWORD_KNIFE_BROKEN;
    }

    /* Row 1 */
    startX = x;
    x += drawItemIcon24(list, end, x, y, 0x09, gOotSave.info.inventory.quest.agonyStone);
    x += drawItemIcon24(list, end, x, y, 0x0a, gOotSave.info.inventory.quest.gerudoCard);
    x += drawItemIcon24(list, end, x, y, iconMagic, gOotSave.info.playerData.isMagicAcquired);

    {
        void* scaleTex;
        u8 scaleLevel = gOotSave.info.inventory.upgrades.dive;
        int hasScale = scaleLevel || gSharedCustomSave.bronzeScaleOot;

        if (scaleLevel >= 2) {
            scaleTex = allocItemIconOot(end, ITEM_OOT_GOLDEN_SCALE);
        } else {
            scaleTex = allocItemIconOot(end, ITEM_OOT_SILVER_SCALE);

            if (scaleLevel == 0 && gSharedCustomSave.bronzeScaleOot) {
                change_hsv((Color_RGBA8*)scaleTex, 0x1000 / sizeof(Color_RGBA8),
                           160.0f, 1.0f, 0.8f);
            }
        }

        gDPSetPrimColor((*list)++, 0, 0,
                        hasScale ? 255 : 30,
                        hasScale ? 255 : 30,
                        hasScale ? 255 : 30,
                        hasScale ? 255 : 128);

        quadRGBA8(list, scaleTex, 32, 32, x, y, (float)ICON_SIZE / 32.0f);
        x += ICON_SIZE;
    }

    x += drawItemIcon(list, end, x, y, iconStrength, gOotSave.info.inventory.upgrades.strength);
    y += ICON_SIZE;
    x = startX;

    /* Row 2 */
    x += drawItemIcon(list, end, x, y, iconWallet,    gOotSave.info.inventory.upgrades.wallet);
    x += drawItemIcon(list, end, x, y, iconQuiver,    gOotSave.info.inventory.upgrades.quiver);
    x += drawItemIcon(list, end, x, y, iconBombBag,   gOotSave.info.inventory.upgrades.bombBag);
    x += drawItemIcon(list, end, x, y, iconBulletBag, gOotSave.info.inventory.upgrades.bulletBag);

    {
        void* stickTex = allocItemIconOot(end, ITEM_OOT_STICK);
        u8 dekuStick = gOotSave.info.inventory.upgrades.dekuStick;

        if (dekuStick == 1) {
            change_hsv((Color_RGBA8*)stickTex, 0x1000 / sizeof(Color_RGBA8),
                       1.0f, 1.0f, 1.0f);
        } else if (dekuStick == 2) {
            change_hsv((Color_RGBA8*)stickTex, 0x1000 / sizeof(Color_RGBA8),
                       0.0f, 0.15f, 1.6f);
        } else if (dekuStick >= 3) {
            change_hsv((Color_RGBA8*)stickTex, 0x1000 / sizeof(Color_RGBA8),
                       20.0f, 2.5f, 2.0f);
        }

        gDPSetPrimColor((*list)++, 0, 0,
                        dekuStick ? 255 : 30,
                        dekuStick ? 255 : 30,
                        dekuStick ? 255 : 30,
                        dekuStick ? 255 : 128);

        quadRGBA8(list, stickTex, 32, 32, x, y, (float)ICON_SIZE / 32.0f);
        x += ICON_SIZE;
    }

    {
        void* nutTex = allocItemIconOot(end, ITEM_OOT_NUT);
        u8 dekuNut = gOotSave.info.inventory.upgrades.dekuNut;

        if (dekuNut == 1) {
            change_hsv((Color_RGBA8*)nutTex, 0x1000 / sizeof(Color_RGBA8),
                       1.0f, 1.0f, 1.0f);
        } else if (dekuNut == 2) {
            change_hsv((Color_RGBA8*)nutTex, 0x1000 / sizeof(Color_RGBA8),
                       0.0f, 0.15f, 1.6f);
        } else if (dekuNut >= 3) {
            change_hsv((Color_RGBA8*)nutTex, 0x1000 / sizeof(Color_RGBA8),
                       30.0f, 2.5f, 2.5f);
        }

        gDPSetPrimColor((*list)++, 0, 0,
                        dekuNut ? 255 : 30,
                        dekuNut ? 255 : 30,
                        dekuNut ? 255 : 30,
                        dekuNut ? 255 : 128);

        quadRGBA8(list, nutTex, 32, 32, x, y, (float)ICON_SIZE / 32.0f);
        x += ICON_SIZE;
    }

    y += ICON_SIZE;
    x = startX;

    /* Row 3 */
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SWORD_KOKIRI,          childSwordsOwned & 0x01);
    if (Config_Flag(CFG_OOT_EXTRA_CHILD_SWORDS))
    {
        x += drawItemIcon(list, end, x, y, ITEM_MM_SWORD_RAZOR | ICONF_MM, childSwordsOwned & 0x02);
        x += drawItemIcon(list, end, x, y, ITEM_MM_SWORD_GILDED | ICONF_MM, childSwordsOwned & 0x04);
    }
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SWORD_MASTER, gOotSave.info.inventory.equipment.swords  & EQ_OOT_SWORD_MASTER);
    x += drawItemIcon(list, end, x, y, iconSwordKnife,        gOotSave.info.inventory.equipment.swords  & EQ_OOT_SWORD_KNIFE);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SHIELD_DEKU,   gSharedCustomSave.ootChildShields & (1u << OOT_CHILD_SHIELD_DEKU));
    if (Config_Flag(CFG_OOT_HERO_SHIELD))
        x += drawItemIcon(list, end, x, y, ITEM_MM_SHIELD_HERO | ICONF_MM, gSharedCustomSave.ootChildShields & (1u << OOT_CHILD_SHIELD_HERO));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SHIELD_HYLIAN,gOotSave.info.inventory.equipment.shields & EQ_OOT_SHIELD_HYLIAN);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SHIELD_MIRROR,gOotSave.info.inventory.equipment.shields & EQ_OOT_SHIELD_MIRROR);
    y += ICON_SIZE;
    x = startX;

    /* Row 4 */
    x += drawItemIcon(list, end, x, y, ITEM_OOT_TUNIC_KOKIRI, gOotSave.info.inventory.equipment.tunics & EQ_OOT_TUNIC_KOKIRI);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_TUNIC_GORON, gOotSave.info.inventory.equipment.tunics & EQ_OOT_TUNIC_GORON);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_TUNIC_ZORA, gOotSave.info.inventory.equipment.tunics & EQ_OOT_TUNIC_ZORA);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOOTS_KOKIRI, gOotSave.info.inventory.equipment.boots & EQ_OOT_BOOTS_KOKIRI);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOOTS_IRON, gOotSave.info.inventory.equipment.boots & EQ_OOT_BOOTS_IRON);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOOTS_HOVER, gOotSave.info.inventory.equipment.boots & EQ_OOT_BOOTS_HOVER);
}

/*
 * MM Icon 24
 *
 * 0x00 - Gold Skulltula
 * 0x01 - Heart Container
 * 0x02 - Heart Piece
 * 0x03 - Heart Piece (dup)
 * 0x04 - Heart Container (dup)
 * 0x05 - Heart Container (dup)
 * 0x06 - Boss Key
 * 0x07 - Compass
 * 0x08 - Gold Skulltula (dup)
 * 0x09 - Map
 * 0x0a - Small Key
 * 0x0b - Small Magic Jar
 */
static void FileSelect_CustomFileInfoPrepareMmEquips(FileSelectState* this, Gfx** list, void** end, int x, int y)
{
    int startX;
    u16 iconMagic;
    u16 iconStrength;
    u8 childSwordsOwned;
    u16 iconQuiver;
    u16 iconBombBag;
    u16 iconBulletBag;
    u16 iconWallet;
    u16 iconSwordKnife;
    s32 hasSwordKnife;

    iconMagic = 0x12;
    iconStrength = ITEM_OOT_GORON_BRACELET;
    childSwordsOwned = gSharedCustomSave.mm.swords.sword & 0x07;
    iconQuiver = ITEM_MM_QUIVER | ICONF_MM;
    iconBombBag = ITEM_MM_BOMB_BAG | ICONF_MM;
    iconBulletBag = ITEM_OOT_BULLET_BAG;
    iconWallet = ITEM_MM_WALLET2 | ICONF_MM;
    iconSwordKnife = ITEM_OOT_SWORD_KNIFE_BIGGORON;
    hasSwordKnife = 0;
    if (gMmSave.info.playerData.isDoubleMagicAcquired)
        iconMagic = 0x13;

    switch (gMmSave.info.inventory.upgrades.strength)
    {
    case 2:
        iconStrength = ITEM_OOT_SILVER_GAUNTLETS;
        break;
    case 3:
        iconStrength = ITEM_OOT_GOLDEN_GAUNTLETS;
        break;
    }

    switch (gMmSave.info.inventory.upgrades.quiver)
    {
    case 2:
        iconQuiver = ITEM_MM_QUIVER2 | ICONF_MM;
        break;
    case 3:
        iconQuiver = ITEM_MM_QUIVER3 | ICONF_MM;
        break;
    }
    switch (gMmSave.info.inventory.upgrades.bombBag)
    {
    case 2:
        iconBombBag = ITEM_MM_BOMB_BAG2 | ICONF_MM;
        break;
    case 3:
        iconBombBag = ITEM_MM_BOMB_BAG3 | ICONF_MM;
        break;
    }
    switch (gMmSave.info.inventory.upgrades.bulletBag)
    {
    case 2:
        iconBulletBag = ITEM_OOT_BULLET_BAG2;
        break;
    case 3:
        iconBulletBag = ITEM_OOT_BULLET_BAG3;
        break;
    }
    switch (gMmSave.info.inventory.upgrades.wallet)
    {
    case 2:
        iconWallet = ITEM_MM_WALLET3 | ICONF_MM;
        break;
    }

    /* Row 1 */
    startX = x;
    if (Config_Flag(CFG_MM_STONE_OF_AGONY))
        x += drawItemIcon24(list, end, x, y, 0x09, gMmExtraFlags3.stoneAgony);
    x += drawItemIcon24(list, end, x, y, iconMagic, gMmSave.info.playerData.isMagicAcquired);

    if (Config_Flag(CFG_MM_SCALES)) {
        void* scaleTex;
        u8 scaleLevel = gMmSave.info.inventory.upgrades.scale;
        int hasScale = scaleLevel || gSharedCustomSave.bronzeScaleMm;

        if (scaleLevel >= 2) {
            scaleTex = allocItemIconOot(end, ITEM_OOT_GOLDEN_SCALE);
        } else {
            scaleTex = allocItemIconOot(end, ITEM_OOT_SILVER_SCALE);

            if (scaleLevel == 0 && gSharedCustomSave.bronzeScaleMm) {
                change_hsv((Color_RGBA8*)scaleTex, 0x1000 / sizeof(Color_RGBA8),
                           160.0f, 1.0f, 0.8f);
            }
        }

        gDPSetPrimColor((*list)++, 0, 0,
                        hasScale ? 255 : 30,
                        hasScale ? 255 : 30,
                        hasScale ? 255 : 30,
                        hasScale ? 255 : 128);

        quadRGBA8(list, scaleTex, 32, 32, x, y, (float)ICON_SIZE / 32.0f);
        x += ICON_SIZE;
    }

    if (Config_Flag(CFG_MM_STRENGTH))
        x += drawItemIcon(list, end, x, y, iconStrength, gMmSave.info.inventory.upgrades.strength);
    //x += drawItemIcon(list, end, x, y, ITEM_MM_BOMBER_NOTEBOOK | ICONF_MM, gMmSave.info.inventory.quest.notebook);
    // Disabled, not working

    if (MmSword_IsOwned(MM_SWORD_BIGGORON)) {
        iconSwordKnife = ITEM_OOT_SWORD_KNIFE_BIGGORON;
        hasSwordKnife = 1;
    } else if (MmSword_IsOwned(MM_SWORD_GIANTS_KNIFE)) {
        if (MmSword_GetGiantsKnifeHealth() == 0) {
            iconSwordKnife = ITEM_OOT_SWORD_KNIFE_BROKEN;
        } else {
            iconSwordKnife = ITEM_OOT_SWORD_KNIFE_BIGGORON;
        }

        hasSwordKnife = 1;
    }

    y += ICON_SIZE;
    x = startX;

    /* Row 2 */
    x += drawItemIcon(list, end, x, y, iconWallet,  gMmSave.info.inventory.upgrades.wallet);
    x += drawItemIcon(list, end, x, y, iconQuiver,  gMmSave.info.inventory.upgrades.quiver);
    x += drawItemIcon(list, end, x, y, iconBombBag, gMmSave.info.inventory.upgrades.bombBag);

    if (Config_Flag(CFG_MM_SLINGSHOT))
        x += drawItemIcon(list, end, x, y, iconBulletBag, gMmSave.info.inventory.upgrades.bulletBag);


    if (Config_Flag(CFG_MM_UPGRADES_STICKS_NUTS)) {
        {
            void* stickTex = allocItemIconOot(end, ITEM_OOT_STICK);
            u8 dekuStick = gMmSave.info.inventory.upgrades.dekuStick;

            if (dekuStick == 1) {
                change_hsv((Color_RGBA8*)stickTex, 0x1000 / sizeof(Color_RGBA8),
                           1.0f, 1.0f, 1.0f);
            } else if (dekuStick == 2) {
                change_hsv((Color_RGBA8*)stickTex, 0x1000 / sizeof(Color_RGBA8),
                           0.0f, 0.15f, 1.6f);
            } else if (dekuStick >= 3) {
                change_hsv((Color_RGBA8*)stickTex, 0x1000 / sizeof(Color_RGBA8),
                           20.0f, 2.5f, 2.0f);
            }

            gDPSetPrimColor((*list)++, 0, 0,
                            dekuStick ? 255 : 30,
                            dekuStick ? 255 : 30,
                            dekuStick ? 255 : 30,
                            dekuStick ? 255 : 128);

            quadRGBA8(list, stickTex, 32, 32, x, y, (float)ICON_SIZE / 32.0f);
            x += ICON_SIZE;
        }

        {
            void* nutTex = allocItemIconOot(end, ITEM_OOT_NUT);
            u8 dekuNut = gMmSave.info.inventory.upgrades.dekuNut;

            if (dekuNut == 1) {
                change_hsv((Color_RGBA8*)nutTex, 0x1000 / sizeof(Color_RGBA8), 1.0f, 1.0f, 1.0f);
            } else if (dekuNut == 2) {
                change_hsv((Color_RGBA8*)nutTex, 0x1000 / sizeof(Color_RGBA8), 0.0f, 0.15f, 1.6f);
            } else if (dekuNut >= 3) {
                change_hsv((Color_RGBA8*)nutTex, 0x1000 / sizeof(Color_RGBA8), 30.0f, 2.5f, 2.5f);
            }

            gDPSetPrimColor((*list)++, 0, 0,
                            dekuNut ? 255 : 30,
                            dekuNut ? 255 : 30,
                            dekuNut ? 255 : 30,
                            dekuNut ? 255 : 128);

            quadRGBA8(list, nutTex, 32, 32, x, y, (float)ICON_SIZE / 32.0f);
            x += ICON_SIZE;
        }
    }

    y += ICON_SIZE;
    x = startX;

    /* Row 3 */
    x += drawItemIcon(list, end, x, y, ITEM_MM_SWORD_KOKIRI | ICONF_MM, childSwordsOwned & 0x01);
    x += drawItemIcon(list, end, x, y, ITEM_MM_SWORD_RAZOR | ICONF_MM,  childSwordsOwned & 0x02);
    x += drawItemIcon(list, end, x, y, ITEM_MM_SWORD_GILDED | ICONF_MM, childSwordsOwned & 0x04);
    if (Config_Flag(CFG_MM_MASTER_SWORD))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_SWORD_MASTER, MmSword_IsOwned(MM_SWORD_MASTER));
    if (Config_Flag(CFG_MM_GORON_SWORDS))
    x += drawItemIcon(list, end, x, y, iconSwordKnife, hasSwordKnife);

    if (Config_Flag(CFG_MM_DEKU_SHIELD))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_SHIELD_DEKU, MmShield_IsOwned(MM_SHIELD_DEKU));
    x += drawItemIcon(list, end, x, y, ITEM_MM_SHIELD_HERO | ICONF_MM, MmShield_IsOwned(MM_SHIELD_HERO));
    if (Config_Flag(CFG_MM_HYLIAN_SHIELD))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_SHIELD_HYLIAN, MmShield_IsOwned(MM_SHIELD_HYLIAN));
    x += drawItemIcon(list, end, x, y, ITEM_MM_SHIELD_MIRROR | ICONF_MM, MmShield_IsOwned(MM_SHIELD_MIRROR));

    y += ICON_SIZE;
    x = startX;

    /* Row 4 */
    //OOT Kokiri tunic and boots are used for parity in the look. These should be swapped for actual MM variants once a full MM equipment menu port happens.
    x += drawItemIcon(list, end, x, y, ITEM_OOT_TUNIC_KOKIRI, gOotSave.info.inventory.equipment.tunics & EQ_OOT_TUNIC_KOKIRI);
    if (Config_Flag(CFG_MM_TUNIC_GORON))
        x += drawItemIcon(list, end, x, y,ITEM_OOT_TUNIC_GORON, gMmExtraTrade.trade2 & (1 << XITEM_MM_TRADE2_TUNIC_GORON));
    if (Config_Flag(CFG_MM_TUNIC_ZORA))
        x += drawItemIcon(list, end, x, y,ITEM_OOT_TUNIC_ZORA, gMmExtraTrade.trade3 & (1 << XITEM_MM_TRADE3_TUNIC_ZORA));
    x += drawItemIcon(list, end, x, y,ITEM_OOT_BOOTS_KOKIRI, gOotSave.info.inventory.equipment.boots & EQ_OOT_BOOTS_KOKIRI);
    if (Config_Flag(CFG_MM_BOOTS_IRON))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_BOOTS_IRON, gMmExtraTrade.trade2 & (1 << XITEM_MM_TRADE2_BOOTS_IRON));
    if (Config_Flag(CFG_MM_BOOTS_HOVER))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_BOOTS_HOVER, gMmExtraTrade.trade3 & (1 << XITEM_MM_TRADE3_BOOTS_HOVER));
}

static void FileSelect_CustomFileInfoPrepareOotSongs(FileSelectState* this, Gfx** list, void** end, int x, int y)
{
    int startX;
    u32 colorLullaby = 0xff0000;
    if (gSharedCustomSave.oot.hasSongGoronHalf && !gSharedCustomSave.oot.hasSongGoron)
        colorLullaby = 0xff8787;

    startX = x;
    y += 12.f;
    x += drawNoteIcon(list, end, x, y, 0xffffff, gOotSave.info.inventory.quest.songZelda);
    x += drawNoteIcon(list, end, x, y, 0xffffff, gOotSave.info.inventory.quest.songEpona);
    x += drawNoteIcon(list, end, x, y, 0xffffff, gOotSave.info.inventory.quest.songSaria);
    x += drawNoteIcon(list, end, x, y, 0xffffff, gOotSave.info.inventory.quest.songSun);
    x += drawNoteIcon(list, end, x, y, 0xffffff, gOotSave.info.inventory.quest.songTime);
    x += drawNoteIcon(list, end, x, y, 0xffffff, gOotSave.info.inventory.quest.songStorms);

    x += 8.f;
    if (Config_Flag(CFG_OOT_SONG_HEALING))
        x += drawNoteIcon(list, end, x, y, 0xffffff, gSharedCustomSave.oot.hasSongHealing);
    if (Config_Flag(CFG_OOT_SONG_SOARING))
        x += drawNoteIcon(list, end, x, y, 0xffffff, gSharedCustomSave.oot.hasSongSoaring);

    y += 12.f;
    x = startX;

    x += drawNoteIcon(list, end, x, y, 0x00ff00, gOotSave.info.inventory.quest.songTpForest);
    x += drawNoteIcon(list, end, x, y, 0xff0000, gOotSave.info.inventory.quest.songTpFire);
    x += drawNoteIcon(list, end, x, y, 0x0000ff, gOotSave.info.inventory.quest.songTpWater);
    x += drawNoteIcon(list, end, x, y, 0xffa500, gOotSave.info.inventory.quest.songTpSpirit);
    x += drawNoteIcon(list, end, x, y, 0xff00ff, gOotSave.info.inventory.quest.songTpShadow);
    x += drawNoteIcon(list, end, x, y, 0xffff00, gOotSave.info.inventory.quest.songTpLight);

    x += 8.f;
    if (Config_Flag(CFG_OOT_SONG_AWAKENING))
        x += drawNoteIcon(list, end, x, y, 0x00ff00, gSharedCustomSave.oot.hasSongAwakening);
    if (Config_Flag(CFG_OOT_SONG_GORON))
        x += drawNoteIcon(list, end, x, y, colorLullaby, gSharedCustomSave.oot.hasSongGoron || gSharedCustomSave.oot.hasSongGoronHalf);
    if (Config_Flag(CFG_OOT_SONG_ZORA))
        x += drawNoteIcon(list, end, x, y, 0x0000ff, gSharedCustomSave.oot.hasSongZora);
    if (Config_Flag(CFG_OOT_SONG_EMPTINESS))
        x += drawNoteIcon(list, end, x, y, 0xffa500, gSharedCustomSave.oot.hasElegy);
    if (Config_Flag(CFG_OOT_SONG_ORDER))
        x += drawNoteIcon(list, end, x, y, 0xff00ff, gSharedCustomSave.oot.hasSongOrder);

    y += 12.f;
    x = startX;
}

static void FileSelect_CustomFileInfoPrepareMmSongs(FileSelectState* this, Gfx** list, void** end, int x, int y)
{
    u32 colorLullaby;
    int startX;

    colorLullaby = 0xff0000;
    if (gMmSave.info.inventory.quest.songLullabyIntro && !gMmSave.info.inventory.quest.songLullaby)
        colorLullaby = 0xff8787;
    startX = x;
    y += 12.f;
    x += drawNoteIcon(list, end, x, y, 0xffffff, gMmSave.info.inventory.quest.songTime);
    x += drawNoteIcon(list, end, x, y, 0xffffff, gMmSave.info.inventory.quest.songHealing);
    x += drawNoteIcon(list, end, x, y, 0xffffff, gMmSave.info.inventory.quest.songEpona);
    x += drawNoteIcon(list, end, x, y, 0xffffff, gMmSave.info.inventory.quest.songSoaring);
    x += drawNoteIcon(list, end, x, y, 0xffffff, gMmSave.info.inventory.quest.songStorms);
    x += 8.f;
    if (Config_Flag(CFG_MM_SONG_ZELDA))
        x += drawNoteIcon(list, end, x, y, 0xffffff, gSharedCustomSave.mm.ootSongs.songZelda);
    if (Config_Flag(CFG_MM_SONG_SARIA))
        x += drawNoteIcon(list, end, x, y, 0xffffff, gSharedCustomSave.mm.ootSongs.songSaria);
    if (Config_Flag(CFG_MM_SONG_SUN))
        x += drawNoteIcon(list, end, x, y, 0xffffff, gMmSave.info.inventory.quest.songSun);
    y += 12.f;
    x = startX;

    x += drawNoteIcon(list, end, x, y, 0x00ff00, gMmSave.info.inventory.quest.songAwakening);
    x += drawNoteIcon(list, end, x, y, colorLullaby, (gMmSave.info.inventory.quest.songLullaby || gMmSave.info.inventory.quest.songLullabyIntro));
    x += drawNoteIcon(list, end, x, y, 0x0000ff, gMmSave.info.inventory.quest.songNewWave);
    x += drawNoteIcon(list, end, x, y, 0xffa500, gMmSave.info.inventory.quest.songEmpty);
    x += drawNoteIcon(list, end, x, y, 0xff00ff, gMmSave.info.inventory.quest.songOrder);

    x += 8.f;
    if (Config_Flag(CFG_MM_SONG_TP_FOREST))
        x += drawNoteIcon(list, end, x, y, 0x00ff00, gSharedCustomSave.mm.ootSongs.songTpForest);
    if (Config_Flag(CFG_MM_SONG_TP_FIRE))
        x += drawNoteIcon(list, end, x, y, 0xff0000, gSharedCustomSave.mm.ootSongs.songTpFire);
    if (Config_Flag(CFG_MM_SONG_TP_WATER))
        x += drawNoteIcon(list, end, x, y, 0x0000ff, gSharedCustomSave.mm.ootSongs.songTpWater);
    if (Config_Flag(CFG_MM_SONG_TP_SPIRIT))
        x += drawNoteIcon(list, end, x, y, 0xffa500, gSharedCustomSave.mm.ootSongs.songTpSpirit);
    if (Config_Flag(CFG_MM_SONG_TP_SHADOW))
        x += drawNoteIcon(list, end, x, y, 0xff00ff, gSharedCustomSave.mm.ootSongs.songTpShadow);
    if (Config_Flag(CFG_MM_SONG_TP_LIGHT))
        x += drawNoteIcon(list, end, x, y, 0xffff00, gSharedCustomSave.mm.ootSongs.songTpLight);
    y += 12.f;
    x = startX;
}

static void FileSelect_CustomFileInfoPrepareOotInventory(FileSelectState* this, Gfx** list, void** end, int x, int y)
{
    int startX;
    u16 iconOcarina;
    u16 iconHookshot;
    u8 itemId;
    u8 bottlesCount;

    /* Pre-compute complex icons */
    if (gOotExtraItems.ocarina & 2)
        iconOcarina = ITEM_OOT_OCARINA_TIME;
    else
        iconOcarina = ITEM_OOT_OCARINA_FAIRY;

    if (gOotExtraItems.hookshot & 2)
        iconHookshot = ITEM_OOT_LONGSHOT;
    else
        iconHookshot = ITEM_OOT_HOOKSHOT;

    bottlesCount = 0;
    for (int i = 0; i < 4; ++i)
    {
        itemId = gOotSave.info.inventory.items[ITS_OOT_BOTTLE + i];
        if (itemId >= ITEM_OOT_BOTTLE_EMPTY && itemId <= ITEM_OOT_POE && itemId != ITEM_OOT_RUTO_LETTER)
            bottlesCount++;
    }

    /* Row 1 */
    startX = x;
    x += drawItemIcon(list, end, x, y, ITEM_OOT_STICK,           gOotSave.info.inventory.items[ITS_OOT_STICKS] == ITEM_OOT_STICK);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_NUT,             gOotSave.info.inventory.items[ITS_OOT_NUTS] == ITEM_OOT_NUT);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOMB,            gOotSave.info.inventory.items[ITS_OOT_BOMBS] == ITEM_OOT_BOMB);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOW,             gOotSave.info.inventory.items[ITS_OOT_BOW] == ITEM_OOT_BOW);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_ARROW_FIRE,      gOotSave.info.inventory.items[ITS_OOT_ARROW_FIRE] == ITEM_OOT_ARROW_FIRE);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SPELL_FIRE,      (gOotExtraAmmo.spellMaskSlots[0] & 1) || gOotSave.info.inventory.items[ITS_OOT_SPELL_FIRE] == ITEM_OOT_SPELL_FIRE);
    if (Config_Flag(CFG_OOT_TRANSFORM_DEKU))
        x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_DEKU | ICONF_MM, gOotExtraAmmo.spellMaskSlots[0] & 2);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOTTLE_EMPTY,    bottlesCount);
    if (bottlesCount > 1)
        drawDigit(list, x - 7, y, bottlesCount);
    if (Config_Flag(CFG_OOT_POWDER_KEG))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_POWDER_KEG,gOotExtraItems.bombSlot & 2);

    /* Row 2 */
    x = startX;
    y += ICON_SIZE;
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SLINGSHOT,   gOotSave.info.inventory.items[ITS_OOT_SLINGSHOT] == ITEM_OOT_SLINGSHOT);
    x += drawItemIcon(list, end, x, y, iconOcarina,          gOotExtraItems.ocarina);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOMBCHU_10,  gOotSave.info.inventory.items[ITS_OOT_BOMBCHU] == ITEM_OOT_BOMBCHU_10);
    x += drawItemIcon(list, end, x, y, iconHookshot,         gOotExtraItems.hookshot);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_ARROW_ICE,   gOotSave.info.inventory.items[ITS_OOT_ARROW_ICE] == ITEM_OOT_ARROW_ICE);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SPELL_WIND,  (gOotExtraAmmo.spellMaskSlots[1] & 1) || gOotSave.info.inventory.items[ITS_OOT_SPELL_WIND] == ITEM_OOT_SPELL_WIND);
    if (Config_Flag(CFG_OOT_TRANSFORM_GORON))
        x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_GORON | ICONF_MM, gOotExtraAmmo.spellMaskSlots[1] & 2);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_RUTO_LETTER, gOotExtraItems.rutoLetter);
    if (Config_Flag(CFG_OOT_GREAT_FAIRY_SWORD))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_GREAT_FAIRY_SWORD,gOotExtraItems.gfsHammer & 2);

    /* Row 3 */
    x = startX;
    y += ICON_SIZE;
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOOMERANG,   gOotSave.info.inventory.items[ITS_OOT_BOOMERANG] == ITEM_OOT_BOOMERANG);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_LENS,        gOotSave.info.inventory.items[ITS_OOT_LENS] == ITEM_OOT_LENS);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_MAGIC_BEAN,  gOotSave.info.inventory.items[ITS_OOT_MAGIC_BEAN] == ITEM_OOT_MAGIC_BEAN);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_HAMMER,      gOotSave.info.inventory.items[ITS_OOT_HAMMER] == ITEM_OOT_HAMMER);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_ARROW_LIGHT, gOotSave.info.inventory.items[ITS_OOT_ARROW_LIGHT] == ITEM_OOT_ARROW_LIGHT);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SPELL_LOVE,  (gOotExtraAmmo.spellMaskSlots[2] & 1) || gOotSave.info.inventory.items[ITS_OOT_SPELL_LOVE] == ITEM_OOT_SPELL_LOVE);
    if (Config_Flag(CFG_OOT_TRANSFORM_ZORA))
        x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_ZORA | ICONF_MM, gOotExtraAmmo.spellMaskSlots[2] & 2);

    if (Config_Flag(CFG_OOT_TRANSFORM_FIERCE_DEITY))
        x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_FIERCE_DEITY | ICONF_MM, gOotExtraAmmo.spellMaskSlots[2] & 4);

    /* Row 4 - Child Trade */
    x = startX;
    y += ICON_SIZE + 3;
    if (Config_Flag(CFG_OOT_SHUFFLE_EGGS))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_WEIRD_EGG,                gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_WEIRD_EGG));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_CHICKEN,                  gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_CHICKEN));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_ZELDA_LETTER,             gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_ZELDA_LETTER));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_KEATON_MASK,              gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_KEATON_MASK));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SKULL_MASK,               gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_SKULL_MASK));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_SPOOKY_MASK,              gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_SPOOKY_MASK));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BUNNY_HOOD,               gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_BUNNY_HOOD));
    if (!Config_Flag(CFG_OOT_TRANSFORM_GORON))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_GORON_MASK,               gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_GORON_MASK));
    if (!Config_Flag(CFG_OOT_TRANSFORM_ZORA))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_ZORA_MASK,                gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_ZORA_MASK));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_GERUDO_MASK,              gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_GERUDO_MASK));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_MASK_OF_TRUTH,            gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_MASK_OF_TRUTH));
    if (Config_Flag(CFG_OOT_MASK_BLAST))
        x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_BLAST | ICONF_MM,     gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_MASK_BLAST));
    if (Config_Flag(CFG_OOT_MASK_STONE))
        x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_STONE | ICONF_MM,     gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_MASK_STONE));
    if (Config_Flag(CFG_OOT_MASK_KAMARO))
        x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_KAMARO | ICONF_MM,     gOotExtraTradeSave.child & (1 << XITEM_OOT_CHILD_MASK_KAMARO));

    /* Row 5 - Adult Trade */
    x = startX;
    y += ICON_SIZE;
    if (Config_Flag(CFG_OOT_SHUFFLE_EGGS))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_POCKET_EGG,                gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_POCKET_EGG));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_POCKET_CUCCO,              gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_POCKET_CUCCO));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_COJIRO,                    gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_COJIRO));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_ODD_MUSHROOM,              gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_ODD_MUSHROOM));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_ODD_POTION,                gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_ODD_POTION));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_POACHER_SAW,               gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_POACHER_SAW));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_GORON_SWORD_BROKEN,        gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_BROKEN_GORON_SWORD));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_PRESCRIPTION,              gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_PRESCRIPTION));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_EYEBALL_FROG,              gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_EYEBALL_FROG));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_EYE_DROPS,                 gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_EYE_DROPS));
    x += drawItemIcon(list, end, x, y, ITEM_OOT_CLAIM_CHECK,               gOotExtraTradeSave.adult & (1 << XITEM_OOT_ADULT_CLAIM_CHECK));
}

static void FileSelect_CustomFileInfoPrepareMmRemains(FileSelectState* this, Gfx** list, void** end, int x, int y)
{
    static const float scale = 0.75f;
    static const float sqrt2_2 = 0.70710677f;

    drawItemIcon(list, end, x + ICON_SIZE * 1, y,                                      ITEM_MM_REMAINS_ODOLWA | ICONF_MM,      gMmSave.info.inventory.quest.remainsOdolwa);
    drawItemIcon(list, end, x, y + sqrt2_2 * scale * 16,                               ITEM_MM_REMAINS_GYORG | ICONF_MM,       gMmSave.info.inventory.quest.remainsGyorg);
    drawItemIcon(list, end, x + ICON_SIZE * 2, y + sqrt2_2 * scale * 16,               ITEM_MM_REMAINS_GOHT | ICONF_MM,        gMmSave.info.inventory.quest.remainsGoht);
    drawItemIcon(list, end, x + ICON_SIZE * 1, y + sqrt2_2 * scale * 16 * 2,           ITEM_MM_REMAINS_TWINMOLD | ICONF_MM,    gMmSave.info.inventory.quest.remainsTwinmold);
}

static void FileSelect_CustomFileInfoPrepareMmInventory(FileSelectState* this, Gfx** list, void** end, int x, int y)
{
    int startX;
    u16 iconOcarina;
    u16 iconHookshot;
    u16 itemId;
    u8  bottlesCount;

    /* Pre-compute complex icons */
    iconOcarina = ITEM_OOT_OCARINA_TIME;
    if (Config_Flag(CFG_MM_OCARINA_FAIRY) && !(gMmExtraItems.ocarina & 2))
        iconOcarina = ITEM_OOT_OCARINA_FAIRY;

    iconHookshot = ITEM_MM_HOOKSHOT | ICONF_MM;
    if (Config_Flag(CFG_MM_HOOKSHOT_SHORT) && !(gMmExtraItems.hookshot & 2))
        iconHookshot = ITEM_OOT_HOOKSHOT;

    /* Bottle */
    bottlesCount = 0;
    for (int i = 0; i < 6; ++i)
    {
        itemId = gMmSave.info.inventory.items[ITS_MM_BOTTLE + i];
        if (itemId >= ITEM_MM_BOTTLE_EMPTY && itemId <= ITEM_MM_CHATEAU && itemId != ITEM_MM_GOLD_DUST)
        {
            bottlesCount++;
        }
    }

    /* Main Items */
    startX = x;
    x += drawItemIcon(list, end, x, y, iconOcarina,                  gMmExtraItems.ocarina);
    x += drawItemIcon(list, end, x, y, ITEM_MM_BOW | ICONF_MM,       gMmSave.info.inventory.items[ITS_MM_BOW] == ITEM_MM_BOW);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_ARROW_FIRE,          gMmSave.info.inventory.items[ITS_MM_ARROW_FIRE] == ITEM_MM_ARROW_FIRE);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_ARROW_ICE,           gMmSave.info.inventory.items[ITS_MM_ARROW_ICE] == ITEM_MM_ARROW_ICE);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_ARROW_LIGHT,         gMmSave.info.inventory.items[ITS_MM_ARROW_LIGHT] == ITEM_MM_ARROW_LIGHT);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOTTLE_EMPTY,        bottlesCount);
    if (bottlesCount > 1)
        drawDigit(list, x - 7, y, bottlesCount);
    if (Config_Flag(CFG_MM_SPELL_FIRE))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_SPELL_FIRE,gMmExtraTrade.trade1 & (1 << XITEM_MM_TRADE1_SPELL_FIRE));
    if (Config_Flag(CFG_MM_SPELL_WIND))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_SPELL_WIND,gMmExtraTrade.trade2 & (1 << XITEM_MM_TRADE2_SPELL_WIND));
    if (Config_Flag(CFG_MM_SPELL_LOVE))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_SPELL_LOVE,gMmExtraTrade.trade3 & (1 << XITEM_MM_TRADE3_SPELL_LOVE));
    x = startX;
    y += ICON_SIZE;
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOMB,                gMmSave.info.inventory.items[ITS_MM_BOMBS] == ITEM_MM_BOMB);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_BOMBCHU_10,          gMmSave.info.inventory.items[ITS_MM_BOMBCHU] == ITEM_MM_BOMBCHU);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_STICK,               gMmSave.info.inventory.items[ITS_MM_STICKS] == ITEM_MM_STICK);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_NUT,                 gMmSave.info.inventory.items[ITS_MM_NUTS] == ITEM_MM_NUT);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_MAGIC_BEAN,          gMmSave.info.inventory.items[ITS_MM_BEANS] == ITEM_MM_MAGIC_BEAN);
    x += drawItemIcon(list, end, x, y, ITEM_MM_GOLD_DUST | ICONF_MM, gMmExtraItems.goldDust);
    if (Config_Flag(CFG_MM_SLINGSHOT))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_SLINGSHOT,gMmExtraItems.bowSlingshot & 2);
    if (Config_Flag(CFG_MM_BOOMERANG))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_BOOMERANG,gMmExtraItems.boomPicto & 2);
    if (Config_Flag(CFG_MM_HAMMER))
        x += drawItemIcon(list, end, x, y, ITEM_OOT_HAMMER,gMmExtraItems.hammerGFS & 2);
    x = startX;
    y += ICON_SIZE;
    x += drawItemIcon(list, end, x, y, ITEM_MM_POWDER_KEG | ICONF_MM,            gMmSave.info.inventory.items[ITS_MM_KEG] == ITEM_MM_POWDER_KEG);
    x += drawItemIcon(list, end, x, y, ITEM_MM_PICTOGRAPH_BOX | ICONF_MM,     gMmExtraItems.boomPicto & 1);
    x += drawItemIcon(list, end, x, y, ITEM_OOT_LENS,                            gMmSave.info.inventory.items[ITS_MM_LENS] == ITEM_MM_LENS_OF_TRUTH);
    x += drawItemIcon(list, end, x, y, iconHookshot,                             gMmExtraItems.hookshot);
    x += drawItemIcon(list, end, x, y, ITEM_MM_GREAT_FAIRY_SWORD | ICONF_MM,     gMmExtraItems.hammerGFS & 1);

    /* Trade Items */
    x = startX;
    y += ICON_SIZE + 3;
    x += drawItemIcon(list, end, x, y, ITEM_MM_MOON_TEAR | ICONF_MM,             gMmExtraTrade.tradeObtained1 & (1 << XITEM_MM_TRADE1_MOON_TEAR));
    x += drawItemIcon(list, end, x, y, ITEM_MM_DEED_LAND | ICONF_MM,             gMmExtraTrade.tradeObtained1 & (1 << XITEM_MM_TRADE1_DEED_LAND));
    x += drawItemIcon(list, end, x, y, ITEM_MM_DEED_SWAMP | ICONF_MM,            gMmExtraTrade.tradeObtained1 & (1 << XITEM_MM_TRADE1_DEED_SWAMP));
    x += drawItemIcon(list, end, x, y, ITEM_MM_DEED_MOUNTAIN | ICONF_MM,         gMmExtraTrade.tradeObtained1 & (1 << XITEM_MM_TRADE1_DEED_MOUNTAIN));
    x += drawItemIcon(list, end, x, y, ITEM_MM_DEED_OCEAN | ICONF_MM,            gMmExtraTrade.tradeObtained1 & (1 << XITEM_MM_TRADE1_DEED_OCEAN));
    x += drawItemIcon(list, end, x, y, ITEM_MM_ROOM_KEY | ICONF_MM,              gMmExtraTrade.tradeObtained2 & (1 << XITEM_MM_TRADE2_ROOM_KEY));
    x += drawItemIcon(list, end, x, y, ITEM_MM_LETTER_TO_MAMA | ICONF_MM,        gMmExtraTrade.tradeObtained2 & (1 << XITEM_MM_TRADE2_LETTER_TO_MAMA));
    x += drawItemIcon(list, end, x, y, ITEM_MM_LETTER_TO_KAFEI | ICONF_MM,       gMmExtraTrade.tradeObtained3 & (1 << XITEM_MM_TRADE3_LETTER_TO_KAFEI));
    x += drawItemIcon(list, end, x, y, ITEM_MM_PENDANT_OF_MEMORIES | ICONF_MM,   gMmExtraTrade.tradeObtained3 & (1 << XITEM_MM_TRADE3_PENDANT_OF_MEMORIES));

    /* Masks */
    x = startX;
    y += ICON_SIZE + 3;
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_POSTMAN | ICONF_MM,             gMmSave.info.inventory.items[ITS_MM_MASK_POSTMAN] == ITEM_MM_MASK_POSTMAN);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_ALL_NIGHT | ICONF_MM,           gMmSave.info.inventory.items[ITS_MM_MASK_ALL_NIGHT] == ITEM_MM_MASK_ALL_NIGHT);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_BLAST | ICONF_MM,               gMmSave.info.inventory.items[ITS_MM_MASK_BLAST] == ITEM_MM_MASK_BLAST);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_STONE | ICONF_MM,               gMmSave.info.inventory.items[ITS_MM_MASK_STONE] == ITEM_MM_MASK_STONE);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_GREAT_FAIRY | ICONF_MM,         gMmSave.info.inventory.items[ITS_MM_MASK_GREAT_FAIRY] == ITEM_MM_MASK_GREAT_FAIRY);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_DEKU | ICONF_MM,                gMmSave.info.inventory.items[ITS_MM_MASK_DEKU] == ITEM_MM_MASK_DEKU);
    x = startX;
    y += ICON_SIZE;
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_KEATON | ICONF_MM,               gMmSave.info.inventory.items[ITS_MM_MASK_KEATON] == ITEM_MM_MASK_KEATON);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_BREMEN | ICONF_MM,               gMmSave.info.inventory.items[ITS_MM_MASK_BREMEN] == ITEM_MM_MASK_BREMEN);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_BUNNY | ICONF_MM,                gMmSave.info.inventory.items[ITS_MM_MASK_BUNNY] == ITEM_MM_MASK_BUNNY);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_DON_GERO | ICONF_MM,             gMmSave.info.inventory.items[ITS_MM_MASK_DON_GERO] == ITEM_MM_MASK_DON_GERO);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_SCENTS | ICONF_MM,               gMmSave.info.inventory.items[ITS_MM_MASK_SCENTS] == ITEM_MM_MASK_SCENTS);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_GORON | ICONF_MM,                gMmSave.info.inventory.items[ITS_MM_MASK_GORON] == ITEM_MM_MASK_GORON);
    x = startX;
    y += ICON_SIZE;
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_ROMANI | ICONF_MM,               gMmSave.info.inventory.items[ITS_MM_MASK_ROMANI] == ITEM_MM_MASK_ROMANI);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_TROUPE_LEADER | ICONF_MM,        gMmSave.info.inventory.items[ITS_MM_MASK_TROUPE_LEADER] == ITEM_MM_MASK_TROUPE_LEADER);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_KAFEI | ICONF_MM,                gMmSave.info.inventory.items[ITS_MM_MASK_KAFEI] == ITEM_MM_MASK_KAFEI);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_COUPLE | ICONF_MM,               gMmSave.info.inventory.items[ITS_MM_MASK_COUPLE] == ITEM_MM_MASK_COUPLE);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_TRUTH | ICONF_MM,                gMmSave.info.inventory.items[ITS_MM_MASK_TRUTH] == ITEM_MM_MASK_TRUTH);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_ZORA | ICONF_MM,                 gMmSave.info.inventory.items[ITS_MM_MASK_ZORA] == ITEM_MM_MASK_ZORA);
    x = startX;
    y += ICON_SIZE;
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_KAMARO | ICONF_MM,               gMmSave.info.inventory.items[ITS_MM_MASK_KAMARO] == ITEM_MM_MASK_KAMARO);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_GIBDO | ICONF_MM,                gMmSave.info.inventory.items[ITS_MM_MASK_GIBDO] == ITEM_MM_MASK_GIBDO);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_GARO | ICONF_MM,                 gMmSave.info.inventory.items[ITS_MM_MASK_GARO] == ITEM_MM_MASK_GARO);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_CAPTAIN | ICONF_MM,              gMmSave.info.inventory.items[ITS_MM_MASK_CAPTAIN] == ITEM_MM_MASK_CAPTAIN);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_GIANT | ICONF_MM,                gMmSave.info.inventory.items[ITS_MM_MASK_GIANT] == ITEM_MM_MASK_GIANT);
    x += drawItemIcon(list, end, x, y, ITEM_MM_MASK_FIERCE_DEITY | ICONF_MM,         gMmSave.info.inventory.items[ITS_MM_MASK_FIERCE_DEITY] == ITEM_MM_MASK_FIERCE_DEITY);
}

static void FileSelect_DrawOotEquips(FileSelectState* this, Gfx** list, void** end)
{
    FileSelect_CustomFileInfoPrepareOotInfos(this, list, end, 56, 94);
    FileSelect_CustomFileInfoPrepareOotMedsStones(this, list, end, 96, 94);
    FileSelect_CustomFileInfoPrepareOotEquips(this, list, end, 140, 94);
    FileSelect_CustomFileInfoPrepareOotSongs(this, list, end, 140, 140);
}

static void FileSelect_DrawOotItems(FileSelectState* this, Gfx** list, void** end)
{
    FileSelect_CustomFileInfoPrepareOotInfos(this, list, end, 56, 94);
    FileSelect_CustomFileInfoPrepareOotMedsStones(this, list, end, 96, 94);
    FileSelect_CustomFileInfoPrepareOotInventory(this, list, end, 140, 94);
}

static void FileSelect_DrawMmEquips(FileSelectState* this, Gfx** list, void** end)
{
    FileSelect_CustomFileInfoPrepareMmInfos(this, list, end, 56, 94);
    FileSelect_CustomFileInfoPrepareMmRemains(this, list, end, 96, 94);
    FileSelect_CustomFileInfoPrepareMmEquips(this, list, end, 140, 94);
    FileSelect_CustomFileInfoPrepareMmSongs(this, list, end, 140, 140);
}

static void FileSelect_DrawMmItems(FileSelectState* this, Gfx** list, void** end)
{
    FileSelect_CustomFileInfoPrepareMmInfos(this, list, end, 56, 94);
    FileSelect_CustomFileInfoPrepareMmRemains(this, list, end, 96, 94);
    FileSelect_CustomFileInfoPrepareMmInventory(this, list, end, 140, 94);
}

static void FileSelect_CustomFileInfoLoad(FileSelectState* this)
{
    Gfx* list;
    void* end;

    if (this->fileInfoPageLoaded)
        return;

    /* Load the saves */
    gSaveContext.fileNum = this->selectedFileIndex;
    Save_ReadOwn();
    Save_ReadForeign();

    int items = fileInfoItemPage(this->fileInfoPage);
    list = this->customFileInfoBufs[items];
    end = (char*)list + (items ? ITEM_BUFFER_SIZE : EQUIP_BUFFER_SIZE);

    /* Init */
    gDPSetCombineMode(list++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(list++, 0, 0, 255, 255, 255, 255);
    gDPSetTexturePersp(list++, G_TP_NONE);

    switch (this->fileInfoPage)
    {
    case PAGE_OOT_EQUIPS:
        FileSelect_DrawOotEquips(this, &list, &end);
        break;
    case PAGE_OOT_ITEMS:
        FileSelect_DrawOotItems(this, &list, &end);
        break;
    case PAGE_MM_EQUIPS:
        FileSelect_DrawMmEquips(this, &list, &end);
        break;
    case PAGE_MM_ITEMS:
        FileSelect_DrawMmItems(this, &list, &end);
        break;
    }

    gSPEndDisplayList(list++);
    this->fileInfoPageLoaded = 1;
}

static void FileSelect_CustomFileInfoOnPageChange(FileSelectState* this)
{
    for (;;)
    {
        if (this->fileInfoPage >= PAGE_MAX)
        this->fileInfoPage = 0;
        if (FileSelect_CustomFileInfoPageAvailable(this->fileInfoPage))
            break;
        this->fileInfoPage++;
    }

    this->fileInfoPageLoaded = 0;
    sSongNoteTex = NULL;
}

void FileSelect_CustomFileInfoPageFirst(FileSelectState* this)
{
    this->fileInfoPage = 0;
    FileSelect_CustomFileInfoOnPageChange(this);
}

void FileSelect_CustomFileInfoPageNext(FileSelectState* this)
{
    Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale, &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
    this->fileInfoPage++;
    FileSelect_CustomFileInfoOnPageChange(this);
}

void FileSelect_CustomFileInfoDraw(FileSelectState* this)
{
    FileSelect_CustomFileInfoLoad(this);
    OPEN_DISPS(this->state.gfxCtx);
    gSPDisplayList(POLY_OPA_DISP++, this->customFileInfoBufs[fileInfoItemPage(this->fileInfoPage)]);
    CLOSE_DISPS();
}
