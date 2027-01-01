#include <combo/enemy_placement.h>
#include <combo/enemy_native.h>
#include <combo/light_rays.h>
#include <combo/enemy_oot_enemizer.h>
#include <combo/enemy_soul_preview.h>
#include <combo/enemy_gold_skulltula.h>
#include <combo/enemy.h>
#include <combo.h>
#include <combo/oot_gameplay_memory.h>
#include <combo/dungeon.h>
#include <combo/entrance.h>
#include <combo/souls.h>
#include <combo/player.h>
#include <combo/mask.h>
#include <combo/config.h>
#include <combo/global.h>
#include <combo/actor.h>
#include <combo/multi.h>
#include <combo/actors.h>
#include <combo/enemy_debris.h>
#include <combo/oot/actors/Obj_Switch.h>
#include <combo/text.h>

void comboEnemyGohmaHatchedWrap(Actor*, PlayState*);
int comboEnemyGohmaSpawnAllowed(PlayState*, u16);

static s16 sActorIdToSpawn;

static int opt(int x)
{
    return x > 0 ? 1 : -1;
}

#if defined(DEBUG)
extern int gDebugEnemySpawn;
#endif

int gOotBariChildSpawn;

int comboEnemyNativeSoulCheck(PlayState* play, s16 actorId, u16 variable)
{
    if (g.isCredits)
        return 1;

    switch (actorId)
    {
    case ACTOR_ENEMY_BOSS_REMAINS:
        return variable == 4 || comboHasSoulOot(GI_OOT_SOUL_ENEMY_BOSS_REMAINS);
    case ACTOR_ENEMY_ODOLWA_BUG:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_ODOLWA_BUG);
    case ACTOR_ENEMY_BIG_OCTO:
        return comboHasSoulOot(variable ? GI_OOT_SOUL_ENEMY_JABU_BIG_OCTO : GI_OOT_SOUL_ENEMY_SWAMP_BIG_OCTO);
    case 0x076:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_ALIEN);
    case 0x073:
        return variable ? 1 : comboHasSoulOot(GI_OOT_SOUL_ENEMY_ARWING);
    case ACTOR_EN_DS:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_OLD_HAG));
    case ACTOR_EN_JS:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_CARPET_MAN));
    case ACTOR_EN_HS:
    case ACTOR_EN_HS2:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_GROG));
    case ACTOR_EN_IN:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_GORMAN));
    case ACTOR_EN_MK:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_SCIENTIST));
    case ACTOR_EN_MS:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_BEAN_SALESMAN));
    case ACTOR_EN_TG:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_HONEY_DARLING));
    case ACTOR_EN_TAKARA_MAN:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_CHEST_GAME_OWNER));
    case ACTOR_EN_POH:
        switch (variable)
        {
        case 2:
        case 3:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_COMPOSER_BROS));
        default:
            return comboHasSoulOot(GI_OOT_SOUL_ENEMY_POE);
        }
    case ACTOR_EN_PO_SISTERS:
    case ACTOR_EN_PO_FIELD:
    case ACTOR_ENEMY_POE_COMPOSER:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_POE);
    case ACTOR_EN_SHOPNUTS:
        if (variable == OOT_SHOPNUTS_COMBAT_PARAMS)
            return comboHasSoulOot(GI_OOT_SOUL_ENEMY_DEKU_SCRUB);
        __attribute__((fallthrough));
    case ACTOR_EN_DNS:
        return opt(comboHasSoulOot(GI_OOT_SOUL_MISC_BUSINESS_SCRUB));
    case ACTOR_EN_TEST:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_STALFOS);
    case ACTOR_BG_MORI_BIGST:
        return 1;
    case ACTOR_BG_BDAN_OBJECTS:
        if (variable & 0xff)
            return 1;
        __attribute__((fallthrough));
    case ACTOR_EN_OKUTA:
    case ACTOR_EN_BIGOKUTA:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_OCTOROK);
    case ACTOR_EN_WALLMAS:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_WALLMASTER);
    case ACTOR_EN_DODONGO:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_DODONGO);
    case ACTOR_EN_FIREFLY:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_KEESE);
    case ACTOR_EN_TITE:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_TEKTITE);
    case ACTOR_EN_PEEHAT:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_PEAHAT);
    case ACTOR_EN_ZF:
        return comboHasSoulOot((u16)variable == 0xfffe ? GI_OOT_SOUL_ENEMY_DINOLFOS : GI_OOT_SOUL_ENEMY_LIZALFOS);
    case ACTOR_EN_GOMA:
        if (play->sceneId == SCE_OOT_LAIR_GOHMA)
            return 1;
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_GOHMA_LARVA);
    case ACTOR_EN_BUBBLE:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_SHABOM);
    case ACTOR_EN_DODOJR:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_BABY_DODONGO);
    case ACTOR_EN_TORCH2:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_DARK_LINK);
    case ACTOR_EN_BILI:
        return gOotBariChildSpawn || comboHasSoulOot(GI_OOT_SOUL_ENEMY_BIRI);
    case ACTOR_EN_VALI:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_BARI);
    case ACTOR_EN_TP:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_TAILPASARN);
    case ACTOR_EN_ST:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_SKULLTULA);
    case ACTOR_EN_BW:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_TORCH_SLUG);
    case ACTOR_EN_MB:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_MOBLIN);
    case ACTOR_EN_AM:
        if (variable == 0)
            return 1;
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_ARMOS);
    case ACTOR_EN_DEKUBABA:
    case ACTOR_EN_KAREBABA:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_DEKU_BABA);
    case ACTOR_EN_DEKUNUTS:
    case ACTOR_EN_HINTNUTS:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_DEKU_SCRUB);
    case ACTOR_EN_BB:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_BUBBLE);
    case ACTOR_EN_VM:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_BEAMOS);
    case ACTOR_EN_FLOORMAS:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_FLOORMASTER);
    case ACTOR_EN_RD:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_REDEAD_GIBDO);
    case ACTOR_EN_SW:
        if (variable & 0xe000)
            return opt(comboHasSoulOot(GI_OOT_SOUL_MISC_GS));
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_SKULLWALLTULA);
    case ACTOR_EN_FD:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_FLARE_DANCER);
    case ACTOR_EN_DH:
    case ACTOR_EN_DHA:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_DEAD_HAND);
    case ACTOR_EN_SB:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_SHELL_BLADE);
    case ACTOR_EN_RR:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_LIKE_LIKE);
    case ACTOR_EN_NY:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_SPIKE);
    case ACTOR_EN_ANUBICE_TAG:
    case ACTOR_EN_ANUBICE:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_ANUBIS);
    case ACTOR_EN_IK:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_IRON_KNUCKLE);
    case ACTOR_EN_SKJ:
        if (gSave.age == AGE_CHILD)
            return 1;
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_SKULL_KID);
    case ACTOR_EN_TUBO_TRAP:
        return opt(comboHasSoulOot(GI_OOT_SOUL_ENEMY_FLYING_POT));
    case ACTOR_EN_FZ:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_FREEZARD);
    case ACTOR_EN_WEIYER:
    case ACTOR_EN_EIYER:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_STINGER);
    case ACTOR_EN_WF:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_WOLFOS);
    case ACTOR_EN_CROW:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_GUAY);
    case ACTOR_BOSS_GOMA:
        return comboHasSoulOot(GI_OOT_SOUL_BOSS_QUEEN_GOHMA);
    case ACTOR_BOSS_DODONGO:
        return comboHasSoulOot(GI_OOT_SOUL_BOSS_KING_DODONGO);
    case ACTOR_BOSS_VA:
        return comboHasSoulOot(GI_OOT_SOUL_BOSS_BARINADE);
    case ACTOR_BOSS_GANONDROF:
        return comboHasSoulOot(GI_OOT_SOUL_BOSS_PHANTOM_GANON);
    case ACTOR_BOSS_FD:
        return comboHasSoulOot(GI_OOT_SOUL_BOSS_VOLVAGIA);
    case ACTOR_BOSS_MO:
        return comboHasSoulOot(GI_OOT_SOUL_BOSS_MORPHA);
    case ACTOR_BOSS_SST:
        return comboHasSoulOot(GI_OOT_SOUL_BOSS_BONGO_BONGO);
    case ACTOR_BOSS_TW:
        return comboHasSoulOot(GI_OOT_SOUL_BOSS_TWINROVA);
    case ACTOR_EN_BA:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_PARASITE);
    case ACTOR_EN_REEBA:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_LEEVER);
    case ACTOR_EN_SKB:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_STALCHILD);
    case ACTOR_EN_SA:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_SARIA));
    case ACTOR_EN_DU:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_DARUNIA));
    case ACTOR_EN_RU1:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_RUTO));
    case ACTOR_EN_KZ:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_KING_ZORA));
    case ACTOR_EN_NIW_LADY:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_ANJU));
    case ACTOR_EN_TORYO:
    case ACTOR_EN_DAIKU:
    case ACTOR_EN_DAIKU_KAKARIKO:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_CARPENTERS));
    case ACTOR_EN_FU:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_GURU_GURU));
    case ACTOR_EN_MD:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_MIDO));
    case ACTOR_EN_KO:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_KOKIRI));
    case ACTOR_EN_OSSAN:
        switch (variable)
        {
        case 0:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_KOKIRI_SHOPKEEPER));
        case 1:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_POTION_SHOPKEEPER));
        case 2:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_BOMBCHU_SHOPKEEPER));
        case 3:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_POTION_SHOPKEEPER));
        case 4:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_BAZAAR_SHOPKEEPER));
        case 7:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_ZORA_SHOPKEEPER));
        case 8:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_GORON_SHOPKEEPER));
        default:
            return 1;
        }
        break;
    case ACTOR_EN_HEISHI2:
    case ACTOR_EN_HEISHI3:
    case ACTOR_EN_HEISHI4:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_HYLIAN_GUARD));
    case ACTOR_EN_ANI:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_ROOFTOP_MAN));
    case ACTOR_EN_MU:
    case ACTOR_EN_NIW_GIRL:
    case ACTOR_EN_MM:
    case ACTOR_EN_MM2:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_CITIZEN));
    case ACTOR_EN_HY:
        switch (variable & 0x3f)
        {
        case 0x00:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_DOG_LADY));
        case 0x05:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_BANKER));
        case 0x07:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_ASTRONOMER));
        default:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_CITIZEN));
        }
    case ACTOR_EN_MA1:
    case ACTOR_EN_MA2:
    case ACTOR_EN_MA3:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_MALON));
    case ACTOR_BG_SPOT15_RRBOX:
        if (play->sceneId != SCE_OOT_HYRULE_CASTLE)
            return 1;
        __attribute__((fallthrough));
    case ACTOR_EN_TA:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_TALON));
    case ACTOR_EN_FISHING:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_FISHING_POND_OWNER));
    case ACTOR_EN_GO:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_GORON));
    case ACTOR_EN_GO2:
        switch (variable & 0x1f)
        {
        case 1:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_GORON_CHILD));
        case 2:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_BIGGORON));
        default:
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_GORON));
        }
        break;
    case ACTOR_EN_GM:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_MEDIGORON));
    case ACTOR_EN_ZO:
    case ACTOR_EN_DIVING_GAME:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_ZORA));
    case ACTOR_EN_BOM_BOWL_MAN:
    case ACTOR_BG_BOWL_WALL:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_BOMBCHU_BOWLING_LADY));
    case ACTOR_EN_SYATEKI_MAN:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_SHOOTING_GALLERY_OWNER));
    case ACTOR_EN_TK:
    case ACTOR_EN_PO_RELAY:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_DAMPE));
    case ACTOR_EN_CS:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_BOMBERS));
    case ACTOR_EN_GB:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_POE_COLLECTOR));
    case ACTOR_EN_XC:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_SHEIK));
    case ACTOR_EN_ZL1:
    case ACTOR_EN_ZL3:
    case ACTOR_EN_ZL4:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_ZELDA));
    case ACTOR_EN_GE1:
    case ACTOR_EN_GE2:
        return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_THIEVES));
    case ACTOR_EN_GELDB:
        return comboHasSoulOot(GI_OOT_SOUL_ENEMY_THIEVES);
    case ACTOR_EN_NIW:
    case ACTOR_EN_NWC:
        return opt(comboHasSoulOot(GI_OOT_SOUL_ANIMAL_CUCCO));
    case ACTOR_EN_COW:
        return opt(comboHasSoulOot(GI_OOT_SOUL_ANIMAL_COW));
    case ACTOR_EN_DOG:
        return opt(comboHasSoulOot(GI_OOT_SOUL_ANIMAL_DOG));
    case ACTOR_EN_BUTTE:
        return opt(comboHasSoulOot(GI_OOT_SOUL_ANIMAL_BUTTERFLY));
    default:
        return 1;
    }
}

static int canSpawnActor(PlayState* play, s16 actorId, u16 param)
{
    switch (actorId)
    {
    case ACTOR_BG_HIDAN_DALM:
        return !Door_SkipHammerTotem(play, param);
    case ACTOR_EN_SYATEKI_MAN:
        if (gSave.entrance == ENTR_OOT_CHILD_ARCHERY && gSave.age == AGE_CHILD)
            return 1;
        if (gSave.entrance == ENTR_OOT_ADULT_ARCHERY && gSave.age == AGE_ADULT)
            return 1;
        else
            return 0;
    case ACTOR_BG_JYA_BLOCK:
        return !Config_Flag(CFG_OOT_AGELESS_STRENGTH) &&
               !Config_Flag(CFG_OOT_TRANSFORM_GORON) &&
               !Config_Flag(CFG_OOT_TRANSFORM_ZORA);
    case ACTOR_ITEM_OCARINA:
        return gSave.info.inventory.quest.stoneEmerald && gSave.info.inventory.quest.stoneRuby && gSave.info.inventory.quest.stoneSapphire && comboHasSoulOot(GI_OOT_SOUL_NPC_ZELDA);
    case ACTOR_EN_MM:
        if (param == 0x01)
            return gSave.info.inventory.quest.stoneEmerald && gSave.info.inventory.quest.stoneRuby && gSave.info.inventory.quest.stoneSapphire;
        return 1;
    case ACTOR_EN_RIVER_SOUND:
        if (play->sceneId == SCE_OOT_MARKET_CHILD_DAY && PARAMS_GET_U(param, 0, 8) == 0xa)
            return opt(comboHasSoulOot(GI_OOT_SOUL_NPC_CITIZEN));
        else
            return 1;
    case ACTOR_DOOR_ANA:
        return !(Config_Flag(CFG_OOT_SHOVEL) && !SaveFlag_Get(SAVE_FLAG_SHOVEL_OOT));
    default:
        return 1;
    }
}

typedef struct
{
    u16 id, params, operation, enabled;
} ForestPoeChoice;

static const Vec3s kForestPoePositions[] = {
    { 119, 245, -1740 }, { -632, 828, -3440 }, { 752, 828, -3440 }, { 1850, 404, -1440 },
};
static ForestPoeChoice sForestPoeChoices[4] __attribute__((section(".data")));
static EnemyFamily sForestPoeFamilies[4];
EXPORT_SYMBOL(ENEMY_FOREST_POE_CHOICES, sForestPoeChoices);

static void ForestPoeComplete(EnemyFamily* family, PlayState* play)
{
    int slot = family - sForestPoeFamilies;
    if (!comboEnemyFamilyDone(family) || play->sceneId != SCE_OOT_TEMPLE_FOREST)
        return;
    Flags_SetSwitch(play, 0x1c + slot);
    if (slot == 0)
        ClearSwitchFlag(play, 0x1b);
    play->envCtx.lightSettingOverride = LIGHT_SETTING_OVERRIDE_NONE;
}

static Actor* ForestPoeSpawn(ActorContext* ctx, PlayState* play, int slot, s16 yaw)
{
    const ForestPoeChoice* choice = &sForestPoeChoices[slot];
    EnemyFamily* family = &sForestPoeFamilies[slot];
    if (Flags_GetSwitch(play, 0x1c + slot) || family->live)
        return NULL;
    *family = (EnemyFamily){ .flags = ENEMY_FAMILY_COMBAT_CHILDREN, .complete = ForestPoeComplete };
    if (choice->operation == ENEMY_NATIVE_EMPTY)
    {
        family->started = 1;
        ForestPoeComplete(family, play);
        return NULL;
    }
    ActorEntry entry = { choice->id, kForestPoePositions[slot], { 0, yaw, 0 }, choice->params };
    u32 segment = gSegments[6];
    Actor* actor = comboEnemyFamilySpawn(family, ctx, &entry, play, choice->operation);
    gSegments[6] = segment;
    if (!actor || (!actor->init && !actor->update))
    {
        family->blocked = 1;
        g.roomEnemyLackSoul = 1;
        return NULL;
    }
    return actor;
}

Actor* Actor_SpawnWrapper(ActorContext* actorCtx, PlayState* play, short actorId, float x, float y, float z, s16 rx, s16 ry, s16 rz, u16 variable)
{
    int ret;
    Actor* actor;

    if (actorId == ACTOR_BG_SPOT15_RRBOX && play->sceneId == SCE_OOT_RANCH_HOUSE_SILO &&
        Door_IsSiloCrawlArrival())
    {
        if (x == -370.f && z == -170.f)
            x = -310.f;
        else if (x == -370.f && z == -110.f)
            x = -250.f;
        else if (x == -330.f && z == -50.f)
            x = -310.f;
    }

    if (actorId == ACTOR_EN_PO_SISTERS && play->sceneId == SCE_OOT_TEMPLE_FOREST)
    {
        int slot = (variable >> 8) & 3;
        u16 combat = (slot << 8) | (0x1c + slot);
        if (sForestPoeChoices[slot].enabled)
        {
            if (variable == combat)
                return ForestPoeSpawn(actorCtx, play, slot, ry);
            if (variable == (combat | 0x1000) && play->roomCtx.curRoom.num != 2)
                return NULL;
        }
    }

    variable = Door_ApplyLock(play, actorId, variable);
    if (comboIsForeignEnemyActor(actorId))
        return comboSpawnForeignEnemy(actorCtx, play, actorId, x, y, z, rx, ry, rz, variable, 0x7f, 0x3ff, NULL);

    if (actorId == ACTOR_EN_GOMA && !comboEnemyGohmaSpawnAllowed(play, variable))
        return NULL;

    if (!comboEnemyDebrisActorAllowed(actorCtx, actorId, variable))
        return NULL;

    if (actorId < 0 || !canSpawnActor(play, actorId, variable) || !OotForm_CanSpawn(play, actorId, variable))
        return NULL;

    if (actorId == ACTOR_OBJ_ROOMTIMER && comboEnemyOotCombatRoomTimer(play, play->roomCtx.curRoom.num))
        variable |= 0x3ff;

    if (actorId == ACTOR_EN_TEST && play->sceneId == 3 && play->roomCtx.curRoom.num == 6 &&
        Flags_GetClear(play, 6) && !comboEnemyFamilySpawning() && !comboEnemyGoldSkulltulaSpawning())
    {
#if defined(DEBUG)
        if (!gDebugEnemySpawn)
#endif
            return NULL;
    }

    comboEnemySoulPreviewGateBegin();
#if defined(DEBUG)
    if (gDebugEnemySpawn)
        ret = 1;
    else
#endif
        ret = comboEnemyNativeSoulCheck(play, actorId, variable);

    ret = comboEnemySoulPreviewGate(play, 0, actorId, variable, x, y, z, ry, ret);
    if (ret <= 0)
    {
        if (ret == 0)
            g.roomEnemyLackSoul = 1;

        switch (actorId)
        {
        case ACTOR_BOSS_MO:
            play->roomCtx.drawParams[0] = 0xff;
            play->colCtx.colHeader->waterBoxes[0].ySurface = -500;
            break;
        case ACTOR_BOSS_SST:
            Actor_Spawn(&play->actorCtx, play, ACTOR_BG_SST_FLOOR, -50.f, 0.f, 0.f, 0, 0, 0, 0);
            break;
        }

        return NULL;
    }

    if (actorId == ACTOR_OBJ_HANA)
    {
        switch (variable & 3)
        {
        case 1:
            actorId = ACTOR_EN_ISHI;
            variable = 0x200;
            break;
        case 2:
            actorId = ACTOR_EN_KUSA;
            variable = 0xff00;
            break;
        }
    }

    if (Config_Flag(CFG_OOT_OPEN_MASK_SHOP) && play->sceneId == SCE_OOT_MARKET_CHILD_NIGHT && actorId == ACTOR_EN_DOOR)
    {
        if (((variable >> 7 & 7) == 0x5) && ((variable & 0x3f) == 0x10))
        {
            variable &= 0xfc00;
            variable |= 0x1bf;
        }
    }

    if (Config_Flag(CFG_OOT_OPEN_ZD_SHORTCUT) && actorId == ACTOR_BG_SPOT06_OBJECTS && play->sceneId == SCE_OOT_LAKE_HYLIA)
        if (((variable >> 8) & 0xff) == 3)
            return NULL;

    int hatchedGohma = actorId == ACTOR_EN_GOMA && variable == 0x4006;
    if (hatchedGohma)
        variable = 6;
    sActorIdToSpawn = actorId;
    actor = _Actor_Spawn(actorCtx, play, comboLightRaySlot(actorId, variable), x, y, z, rx, ry, rz, variable);
    if (hatchedGohma)
        comboEnemyGohmaHatchedWrap(actor, play);
    if (actorId == ACTOR_EN_SW)
        comboEnemyGoldSkulltulaWrap(actor, play, variable);
    comboEnemyFamilySpawned(actor);
    if (actorId == ACTOR_ARMS_HOOK && gSave.age == AGE_ADULT)
        actor->objectSlot = Object_GetSlot(&play->objectCtx, 0x14);
    return actor;
}

static int ForestPoeRoomClear(PlayState* play, int room, int clear)
{
    if (play->sceneId == SCE_OOT_TEMPLE_FOREST && (room == 12 || room == 13) &&
        (Config_Flag(CFG_ER_DOORS) || sForestPoeChoices[room - 11].enabled))
        return Flags_GetSwitch(play, room == 12 ? 0x1d : 0x1e);
    return clear;
}

static int EnBox_RoomClear(PlayState* play, int room)
{
    return ForestPoeRoomClear(play, room, Flags_GetClear(play, room));
}

static int EnBox_TempRoomClear(PlayState* play, int room)
{
    return ForestPoeRoomClear(play, room, play->actorCtx.flags.tempClear & (1u << room));
}

PATCH_CALL(0x808689cc, EnBox_RoomClear);
PATCH_CALL(0x808692e8, EnBox_TempRoomClear);

static int GetRoomClearFlagForActor(PlayState* play, int flag)
{
    int res;

#if defined(DEBUG)
    if (gDebugEnemySpawn)
        return 0;
#endif

    if (comboEnemyGoldSkulltulaSpawning() || comboEnemyFamilySpawning())
        return 0;
    res = Flags_GetClear(play, flag);
    if (sActorIdToSpawn == ACTOR_EN_PO_SISTERS)
        return ForestPoeRoomClear(play, flag, res);
    if (Config_Flag(CFG_ER_WALLMASTERS) && sActorIdToSpawn == ACTOR_EN_WALLMAS)
        res = 0;
    return res;
}

PATCH_CALL(0x80025284, GetRoomClearFlagForActor);

static int shouldActorIgnorePlayer(Actor* this, Player* link)
{
    u16 variable;

    if (link->mask != MASK_STONE)
        return 0;

    variable = this->params;

    switch (this->id)
    {
    case ACTOR_EN_AM:
        return !!(variable != 0);
    case ACTOR_EN_NY:
    case ACTOR_EN_SB:
    case ACTOR_EN_RR:
    case ACTOR_EN_TORCH2:
    case ACTOR_EN_FZ:
    case ACTOR_EN_WEIYER:
    case ACTOR_EN_EIYER:
    case ACTOR_EN_BB:
    case ACTOR_EN_ANUBICE:
    case ACTOR_EN_TP:
    case ACTOR_EN_BA:
    case ACTOR_EN_GOMA:
    case ACTOR_EN_DODOJR:
    case ACTOR_EN_SKJ:
    case ACTOR_EN_CROW:
    case ACTOR_EN_HINTNUTS:
    case ACTOR_EN_WALLMAS:
    case ACTOR_EN_REEBA:
    case ACTOR_EN_FLOORMAS:
    case ACTOR_EN_DEKUNUTS:
    case ACTOR_EN_DNS:
    case ACTOR_EN_MB:
    case ACTOR_EN_TITE:
    case ACTOR_EN_PEEHAT:
    case ACTOR_EN_FIREFLY:
    case ACTOR_EN_DODONGO:
    case ACTOR_EN_SW:
    case ACTOR_EN_VM:
    case ACTOR_EN_ST:
    case ACTOR_EN_GE1:
    case ACTOR_EN_GE2:
    case ACTOR_EN_BILI:
    case ACTOR_EN_VALI:
    case ACTOR_EN_HEISHI2:
    case ACTOR_EN_HEISHI3:
    case ACTOR_EN_HEISHI4:
        return 1;
    default:
        return 0;
    }
}

static s32 (*sDeadHandGrabPlayer)(PlayState*, Player*);

static s32 shuffledDeadHandGrabPlayer(PlayState* play, Player* player)
{
    return (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && player->actor.velocity.y <= 0.f &&
        sDeadHandGrabPlayer(play, player);
}

static void Actor_FilterDekuBubbleEyeSwitchHit(Actor* actor)
{
    Collider* collider;
    if (actor->id != ACTOR_OBJ_SWITCH || (actor->params & 7) != 2)
        return;

    collider = &((ObjSwitch*)actor)->tris.collider.base;
    if ((collider->acFlags & AC_HIT) && collider->ac &&
        collider->ac->id == ACTOR_OOT_DEKU_BUBBLE)
        collider->acFlags &= ~AC_HIT;
}

static void ForestPoeTorch_Talk(Actor* torch, PlayState* play)
{
    static const char* const names[] = {
        TEXT_COLOR_RED "Joelle", TEXT_COLOR_BLUE "Beth", TEXT_COLOR_GREEN "Amy",
    };
    int sister = torch->params - 0x1d;

    if (torch->room != 2 || sister < 0 || sister >= 3 || !Config_Flag(CFG_ER_DOORS_HINTS))
        return;

    if (Actor_TalkOfferAccepted(torch, play))
    {
        char* start = play->msgCtx.font.msgBuf;
        char* b = start;
        comboTextAppendHeader(&b);
        comboTextAppendStr(&b, TEXT_FAST "A whisper from the torch..." TEXT_NL);
        comboTextAppendStr(&b, names[sister]);
        comboTextAppendClearColor(&b);
        if (gComboConfig.poeDungeons[sister] == ROOM_HINT_PRECOMPLETED)
            comboTextAppendStr(&b, " - ");
        else if (Config_Flag(CFG_ER_DOORS_MIX_ROOMS))
            comboTextAppendStr(&b, Flags_GetSwitch(play, torch->params) ? " once haunted " : " hides in ");
        else
            comboTextAppendStr(&b, TEXT_NL "Closest dungeon entrance" TEXT_NL);
        comboTextAppendRoomHint(&b, gComboConfig.poeDungeons[sister]);
        comboTextAppendStr(&b, "." TEXT_END);
        comboTextAutoLineBreaks(start);
    }
    else
    {
        torch->messageId = 0x300;
        Actor_OfferTalk(torch, play, 78.f);
    }
}

static void JabuTentacle_Talk(Actor* tentacle, PlayState* play)
{
    static const char* const names[] = {
        TEXT_COLOR_RED "red parasite", TEXT_COLOR_GREEN "green parasite", TEXT_COLOR_BLUE "blue parasite",
    };
    int color = tentacle->params & 0x7f;

    if (color >= ARRAY_COUNT(names) || !Config_Flag(CFG_ER_DOORS_HINTS))
        return;

    tentacle->focus.pos.y = tentacle->home.pos.y + 50.f;
    if (Actor_TalkOfferAccepted(tentacle, play))
    {
        char* start = play->msgCtx.font.msgBuf;
        char* b = start;
        comboTextAppendHeader(&b);
        comboTextAppendStr(&b, "This tentacle is linked to the ");
        comboTextAppendStr(&b, names[color]);
        comboTextAppendClearColor(&b);
        if (gComboConfig.parasiteDungeons[color] == ROOM_HINT_PRECOMPLETED)
            comboTextAppendStr(&b, "." TEXT_NL);
        else
            comboTextAppendStr(&b, Config_Flag(CFG_ER_DOORS_MIX_ROOMS) ? " in " : "." TEXT_NL "Closest dungeon entrance" TEXT_NL);
        comboTextAppendRoomHint(&b, gComboConfig.parasiteDungeons[color]);
        comboTextAppendStr(&b, "." TEXT_END);
        comboTextAutoLineBreaks(start);
    }
    else
    {
        tentacle->messageId = 0x300;
        Actor_OfferTalk(tentacle, play, 165.f);
    }
}

static int DemoKekkai_ClearTrial(Actor* actor, PlayState* play)
{
    typedef struct
    {
        Actor actor;
        ColliderCylinder barrier;
        ColliderCylinder orb;
    } DemoKekkai;
    ASSERT_OFFSET(DemoKekkai, orb, 0x188);
    ASSERT_OFFSET(DemoKekkai, orb.base.acFlags, 0x199);
    static const u8 trials[] = {
        EV_OOT_CHK_TRIAL_WATER, EV_OOT_CHK_TRIAL_LIGHT, EV_OOT_CHK_TRIAL_FIRE,
        EV_OOT_CHK_TRIAL_SHADOW, EV_OOT_CHK_TRIAL_SPIRIT, EV_OOT_CHK_TRIAL_FOREST,
    };
    DemoKekkai* kekkai = (DemoKekkai*)actor;
    unsigned index = actor->params - 1;

    if (index >= ARRAY_COUNT(trials))
        return 0;
    if (GetEventChk(trials[index]))
    {
        if (play->csCtx.state != CS_STATE_STOP)
            return 0;
        Actor_Kill(actor);
        return 1;
    }
    if (!(kekkai->orb.base.acFlags & AC_HIT))
        return 0;
    int skip = Config_Flag(CFG_OOT_SKIP_CUTSCENES);
    if (skip)
    {
        Sfx_PlaySuccessChime();
        Actor_Kill(actor);
    }
    SetEventChk(trials[index]);
    for (int i = 0; i < ARRAY_COUNT(trials); ++i)
    {
        if (!GetEventChk(trials[i]))
            return skip;
    }
    SetEventChk(EN_OOT_CHK_GANON_BARRIER);
    return skip;
}

void comboCheckBubbleJinx(Actor*, PlayState*);

static void reviveStalfos(Actor* actor)
{
    void (*jumpBack)(Actor*) = actorAddr(ACTOR_EN_TEST, 0x8085f670);
    jumpBack(actor);
}

typedef struct
{
    Actor actor;
    ActorFunc action;
    ColliderCylinder body, mouth;
} OotLikeLike;
ASSERT_OFFSET(OotLikeLike, body, 0x140);
ASSERT_OFFSET(OotLikeLike, mouth, 0x18c);

static void enlargeLikeLike(Actor* actor)
{
    ColliderCylinder* body = &((OotLikeLike*)actor)->body;
    ColliderCylinder* mouth = &((OotLikeLike*)actor)->mouth;
    actor->params = 0;
    actor->colChkInfo.health = 6;
    actor->scale.x *= 1.5f;
    actor->scale.y *= 1.5f;
    actor->scale.z *= 1.5f;
    body->dim.radius *= 1.5f;
    body->dim.height *= 1.5f;
    mouth->dim.radius *= 1.5f;
    mouth->dim.height *= 1.5f;
    mouth->dim.yShift *= 1.5f;
}

static void updateRevivingStalfos(Actor* actor, PlayState* play)
{
    ActorFunc update = actor->update;
    if (actor->params == REVIVING_STALFOS)
        comboRevivingStalfosUpdate(actor, play, update, reviveStalfos);
    else
        update(actor, play);
}

void Actor_RunUpdate(Actor* this, PlayState* play, ActorFunc update)
{
    if (this->id == ACTOR_EN_PO_SISTERS && this->params == 0x3f &&
        *(ActorFunc*)((char*)this + 0x190) == actorAddr(ACTOR_EN_PO_SISTERS, 0x8093e53c))
    {
        Actor_Kill(this);
        return;
    }
    if (this->id == ACTOR_DEMO_KEKKAI && Config_Flag(CFG_ER_DOORS) && DemoKekkai_ClearTrial(this, play))
        return;
    if (this == (Actor*)GET_PLAYER(play) && Door_FreezePassage(play))
        return;
    if (this->id == ACTOR_EN_HOLL && Door_UpdatePassage(play, this))
        return;
    int ignorePlayer;
    s16 yawTowardsPlayer;
    f32 xyzDistToPlayerSq;
    f32 xzDistToPlayer;
    f32 yDistanceFromLink;

    int shuffledHand = this->id == ACTOR_EN_DHA && play->grabPlayer &&
        comboEnemyShuffledDeadHand(this->parent, play);
    if (shuffledHand)
    {
        sDeadHandGrabPlayer = play->grabPlayer;
        play->grabPlayer = shuffledDeadHandGrabPlayer;
    }

    ignorePlayer = shouldActorIgnorePlayer(this, GET_PLAYER(play));
    if (ignorePlayer)
    {
        yawTowardsPlayer = this->yawTowardsPlayer;
        xyzDistToPlayerSq = this->xyzDistToPlayerSq;
        xzDistToPlayer = this->xzDistToPlayer;
        yDistanceFromLink = this->yDistanceFromLink;

        this->yawTowardsPlayer = (s16)(u16)(Rand_ZeroOne() * 0x10000);
        this->xyzDistToPlayerSq = 10000.f;
        this->xzDistToPlayer = 10000.f;
        this->yDistanceFromLink = 10000.f;
    }
    Actor_FilterDekuBubbleEyeSwitchHit(this);
    if (this->id == ACTOR_EN_BB)
        comboCheckBubbleJinx(this, play);
    if (this->id == ACTOR_OCEFF_STORM)
        g.jinxTimer = 0;
    if (this->id == ACTOR_EN_RR && this->params == 3)
        enlargeLikeLike(this);
    if (this->id == ACTOR_EN_TEST && this->params == REVIVING_STALFOS)
        update = updateRevivingStalfos;
    u8 health = this->colChkInfo.health;
    update(this, play);
    if (this->id == ACTOR_BG_PO_SYOKUDAI && play->sceneId == SCE_OOT_TEMPLE_FOREST)
        ForestPoeTorch_Talk(this, play);
    if (this->id == ACTOR_EN_BX && play->sceneId == SCE_OOT_INSIDE_JABU_JABU)
        JabuTentacle_Talk(this, play);
    if (ignorePlayer)
    {
        this->yawTowardsPlayer = yawTowardsPlayer;
        this->xyzDistToPlayerSq = xyzDistToPlayerSq;
        this->xzDistToPlayer = xzDistToPlayer;
        this->yDistanceFromLink = yDistanceFromLink;
    }
    if (Config_Flag(CFG_OOT_HYPER_ENEMIES))
    {
        Actor_Hyper(this, play, update);
    }
    if (shuffledHand)
        play->grabPlayer = sDeadHandGrabPlayer;
    if (health && !this->colChkInfo.health)
        comboEnemyNativePoeDefeated(this, play);
}

void Actor_AfterDrawAll(void)
{
    Door_DrawArrival(gPlay);
    comboEnemySoulPreviewDraw(gPlay);
    Multi_DrawWisps(gPlay);
}
