#include <combo/enemy_soul_preview.h>
#include <combo.h>
#include <combo/dma.h>
#include <combo/actor_ovl.h>
#include <combo/enemy_gold_skulltula.h>
#include <combo/enemy_native.h>
#include <combo/enemy.h>
#include <combo/enemy_flight.h>
#include <combo/play.h>
#include <combo/time.h>

typedef struct
{
    u16 scene, reward, id, params, operation;
    Vec3s anchor;
} GoldSkulltulaChoice;

_Static_assert(sizeof(GoldSkulltulaChoice) == 16, "Gold Skulltula choice ABI");
_Static_assert(sizeof(Vec3s) == 6, "Gold Skulltula anchor ABI");

typedef struct GoldSkulltulaMonitor
{
    Actor actor;
    struct GoldSkulltulaMonitor* next;
    EnemyFamily family;
    GoldSkulltulaChoice choice;
    Vec3s batAnchor;
    u8 defeated, retry, preview;
} GoldSkulltulaMonitor;
#if defined(GAME_OOT)
_Static_assert(sizeof(GoldSkulltulaMonitor) <= 0x4d0, "Fits retail OoT En_Sw allocation");
#else
_Static_assert(sizeof(GoldSkulltulaMonitor) <= 0x4e0, "Fits retail MM En_Sw allocation");
#endif
static GoldSkulltulaMonitor* sMonitors;
static u32 sChoicesVrom __attribute__((section(".data"))) = 0;
static int sSpawning;
#if defined(GAME_OOT)
EXPORT_SYMBOL(ENEMY_GOLD_CHOICES_OOT_V2, sChoicesVrom);
#else
EXPORT_SYMBOL(ENEMY_GOLD_CHOICES_MM_V2, sChoicesVrom);
#endif
int comboEnemyGoldSkulltulaSpawning(void)
{
    return sSpawning;
}

static int goldSkulltulaLookup(PlayState* play, u16 params, GoldSkulltulaChoice* result)
{
    u16 reward;
#if defined(GAME_OOT)
    if (!(params >> 13))
        return 0;
    u16 bits = params & 255, group = (params >> 8) & 31, bit = 0;
    if (!group || !bits || (bits & (bits - 1)))
        return 0;
    while (!(bits & (1 << bit)))
        ++bit;
    reward = (group - 1) * 8 + bit;
    if (Play_ExpandMQ(play, play->sceneId) != play->sceneId)
        reward += 0xb0;
#else
    if (!(params & 3))
        return 0;
    reward = (params & 0xfc) >> 2;
#endif
    DmaEntry file;
    u32 header[2];
    if (!sChoicesVrom || !comboDmaLookup(&file, sChoicesVrom) || file.vstart != sChoicesVrom || file.pend || file.vend < file.vstart ||
        file.vend - file.vstart < 8 || comboDmaLoadFilePartial(header, sChoicesVrom, 0, 8) != 8 ||
        header[0] != 0x45475332 || header[1] > (file.vend - file.vstart - 8) / sizeof(*result))
        return 0;

    u32 low = 0, high = header[1];
    while (low < high)
    {
        u32 i = low + (high - low) / 2;
        if (comboDmaLoadFilePartial(result, sChoicesVrom, 8 + i * sizeof(*result), sizeof(*result)) != sizeof(*result))
            return 0;
        if (result->scene == play->sceneId && result->reward == reward)
            return 1;
        if (result->scene < play->sceneId || (result->scene == play->sceneId && result->reward < reward))
            low = i + 1;
        else
            high = i;
    }
    return 0;
}

int comboEnemyGoldSkulltulaIsTarget(Actor* actor)
{
    return comboEnemyFamilyIsGoldSkulltula(actor);
}

static void goldSkulltulaFini(Actor* actor, PlayState* play)
{
    GoldSkulltulaMonitor* m = (GoldSkulltulaMonitor*)actor;
    comboEnemyFamilyClear(&m->family);
    GoldSkulltulaMonitor** at = &sMonitors;
    while (*at && *at != m)
        at = &(*at)->next;
    if (*at)
        *at = m->next;
}

static int goldBatHeight(s16 id)
{
    if (id == ACTOR_EN_FIREFLY)
        return 10;
#if defined(GAME_OOT)
    if (id == FOREIGN_ENEMY_ACTOR_BASE + 0x00c)
        return 10;
    if (id == FOREIGN_ENEMY_ACTOR_BASE + 0x15b)
#else
    if (id == FOREIGN_ENEMY_ACTOR_BASE + 0x013)
        return 10;
    if (id == ACTOR_EN_BAT)
#endif
        return 20;
    return 0;
}

static void goldBatClearance(PlayState* play, Vec3s* anchor, int height)
{
    Vec3f pos = { anchor->x, anchor->y, anchor->z };
    for (int pass = 0; pass < 2; ++pass)
    {
        for (int axis = 0; axis < 2; ++axis)
        {
            Vec3f from = pos, to = pos, hit;
            CollisionPoly* wall = NULL;
            CollisionPoly* other;
            Vec3f reverseHit;
            s32 bgId;
            from.y += pass * height;
            to.y = from.y;
            if (axis)
            {
                from.z -= 32.f;
                to.z += 32.f;
            }
            else
            {
                from.x -= 32.f;
                to.x += 32.f;
            }
            if (!BgCheck_EntityLineTest1(&play->colCtx, &from, &to, &hit, &wall, 1, 0, 0, 1, &bgId))
                wall = NULL;
            if (BgCheck_EntityLineTest1(&play->colCtx, &to, &from, &reverseHit, &other, 1, 0, 0, 1, &bgId) &&
                (!wall || fabsf(reverseHit.x - pos.x) + fabsf(reverseHit.z - pos.z) <
                          fabsf(hit.x - pos.x) + fabsf(hit.z - pos.z)))
            {
                wall = other;
                hit = reverseHit;
            }
            if (!wall)
                continue;
            f32 nx = wall->normal.x / 32767.f, nz = wall->normal.z / 32767.f;
            f32 distance = (pos.x - hit.x) * nx + (pos.z - hit.z) * nz;
            if (distance >= 18.f || distance < -12.f)
                continue;
            f32 push = (18.f - distance) / (nx * nx + nz * nz);
            pos.x += push * nx;
            pos.z += push * nz;
        }
    }
    anchor->x = pos.x;
    anchor->z = pos.z;
}

void comboEnemyGoldBatSpawned(EnemyFamily* family, Actor* actor)
{
    int height = goldBatHeight(actor->id);
    if (!height)
        return;
    for (GoldSkulltulaMonitor* m = sMonitors; m; m = m->next)
    {
        if (&m->family != family)
            continue;
        Vec3f origin = { m->batAnchor.x, m->batAnchor.y, m->batAnchor.z };
        Vec3f from = origin, to = actor->world.pos;
        from.y += height;
        to.y += height;
        if (!enemyFlightClear(gPlay, &from, &to) || !enemyFlightClear(gPlay, &origin, &actor->world.pos))
            actor->world.pos = actor->prevPos = actor->home.pos = origin;
        break;
    }
}

void comboEnemyGoldBatUpdate(PlayState* play, Actor* actor, Vec3f before)
{
    int height = goldBatHeight(actor->id);
    if (!height || !actor->colChkInfo.health)
        return;
    enemyFlightCheckWallAt(play, actor, before, height);
    enemyFlightCheckWallAt(play, actor, before, 0.f);
}

static void goldSkulltulaUpdate(Actor* actor, PlayState* play)
{
    GoldSkulltulaMonitor* m = (GoldSkulltulaMonitor*)actor;
    if (actor->room != play->roomCtx.curRoom.num)
        return;
    if (m->defeated)
    {
        if (!m->family.live)
            Actor_Kill(actor);
        return;
    }
    if (m->retry)
    {
        --m->retry;
        return;
    }
    if (comboEnemyFamilyRewardReady(&m->family))
    {
        Player* player = GET_PLAYER(play);
        if (player->stateFlags1 & PLAYER_ACTOR_STATE_CUTSCENE_FROZEN)
            return;

        Actor_EnItem00* item = EnItem00_DropGoldSkulltulaReward(play, &player->actor.world.pos, m->choice.scene, m->choice.reward);
        if (item)
        {
            PlaySound(NA_SE_SY_KINSTA_MARK_APPEAR);
            m->defeated = 1;
            if (!m->family.live)
                Actor_Kill(actor);
        }
        else
            m->retry = 15;
        return;
    }
    if (m->family.started || m->preview)
        return;
#if defined(GAME_OOT)

    if (((u16)actor->params >> 13) == 2 && IS_DAY)
        return;
#endif
    int previous = sSpawning;
    sSpawning = 1;
    ActorEntry entry = { .id = m->choice.id, .pos = m->choice.anchor, .params = m->choice.params };
    int height = goldBatHeight(entry.id);
    if (height)
        goldBatClearance(play, &entry.pos, height);
    m->batAnchor = entry.pos;
#if defined(GAME_MM)
    entry.rot = (Vec3s){ 7, 0x7f, 0x7f };
#else
    entry.rot.y = actor->shape.rot.y;
#endif
    int previousLackSoul = g.roomEnemyLackSoul;
    u32 previewSerial = gEnemySoulPreviewSerial;
    m->family.flags = ENEMY_FAMILY_GOLD_SKULLTULA | ENEMY_FAMILY_NO_CLEAR;
    Actor* target = comboEnemyFamilySpawn(&m->family, &play->actorCtx, &entry, play, m->choice.operation);

    g.roomEnemyLackSoul = previousLackSoul;
    sSpawning = previous;
    if (!target && gEnemySoulPreviewSerial != previewSerial)
    {
        m->preview = 1;
        return;
    }
    if (!target || (!target->init && !target->update))
    {
        m->retry = 30;
        return;
    }
    target->room = actor->room;
    if (target->category == ACTORCAT_ENEMY)
        Actor_ChangeCategory(play, &play->actorCtx, target, ACTORCAT_BOSS);

}

static void goldSkulltulaConvert(Actor* actor, PlayState* play, const GoldSkulltulaChoice* choice)
{
    if (!actor->update)
        return;
    if (actor->fini)
        ((ActorFunc)actor->fini)(actor, play);
    GoldSkulltulaMonitor* m = (GoldSkulltulaMonitor*)actor;
    memset((u8*)m + sizeof(Actor), 0, sizeof(*m) - sizeof(Actor));
    m->choice = *choice;
    m->next = sMonitors;
    sMonitors = m;
    actor->init = NULL;
    actor->update = goldSkulltulaUpdate;
    actor->fini = goldSkulltulaFini;
    actor->draw = NULL;
    actor->flags = ACTOR_FLAG_UPDATE_CULLING_DISABLED;
    actor->shape.shadowDraw = NULL;
    Actor_ChangeCategory(play, &play->actorCtx, actor, ACTORCAT_NPC);
}

static void goldSkulltulaInit(Actor* actor, PlayState* play)
{
    GoldSkulltulaChoice choice;
    int selected = goldSkulltulaLookup(play, actor->params, &choice);
    ActorOvl* ovl = actor->ovl;
    ActorProfile* profile = (ActorProfile*)((u8*)ovl->data + (u32)ovl->dataInit - ovl->vramStart);
    actor->init = NULL;
    profile->init(actor, play);
    if (selected)
        goldSkulltulaConvert(actor, play, &choice);
}

void comboEnemyGoldSkulltulaWrap(Actor* actor, PlayState* play, u16 originalParams)
{
    GoldSkulltulaChoice choice;
    if (!actor || !goldSkulltulaLookup(play, originalParams, &choice))
        return;
    if (actor->init)
        actor->init = goldSkulltulaInit;
    else
        goldSkulltulaConvert(actor, play, &choice);
}
