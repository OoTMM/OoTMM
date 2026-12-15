#include <combo.h>
#include <combo/enemy.h>
#include <combo/enemy_ground.h>
#include <combo/enemy_native.h>

#if defined(GAME_MM)
# include "../src/mm/enemy_ports/generated/oot_compat.h"
# undef Actor_ChangeCategory
# undef Actor_Kill
# define BEE_ID ACTOR_EN_BEE
#else
# define BEE_ID (FOREIGN_ENEMY_ACTOR_BASE + 0x204)
#endif

#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)

static PlayState play;
PlayState* gPlay = &play;
static Actor target;
static int observedCategory;
static int categoryChanges;

static void recordCategory(Actor* actor, PlayState* play)
{
    observedCategory = actor->category;
}

Actor* comboEnemyDynamicSpawn(ActorContext* ctx, ActorEntry* entry, PlayState* play, u32 operation)
{
    target.id = entry->id;
    target.category = ACTORCAT_ENEMY;
    target.update = recordCategory;
    target.draw = recordCategory;
    ctx->actors[ACTORCAT_ENEMY].first = &target;
    return &target;
}

void Actor_ChangeCategory(PlayState* play, ActorContext* ctx, Actor* actor, u8 category)
{
    ++categoryChanges;
    ctx->actors[actor->category].first = NULL;
    actor->category = category;
    ctx->actors[category].first = actor;
}

int comboIsForeignEnemyActor(s16 id) { return id >= FOREIGN_ENEMY_ACTOR_BASE; }
int comboEnemyIsRedeadCorpse(const Actor* actor) { return 0; }
void comboEnemyCheckFloorCrossing(PlayState* play, Actor* actor, Vec3f before) {}
void Actor_Kill(Actor* actor) { __builtin_trap(); }
#if defined(GAME_MM)
f32 BgCheck_EntityRaycastFloor5(CollisionContext* ctx, CollisionPoly** poly, s32* bgId, Actor* actor, Vec3f* pos)
#else
f32 BgCheck_EntityRaycastDown4(CollisionContext* ctx, CollisionPoly** poly, s32* bgId, Actor* actor, Vec3f* pos)
#endif
{
    __builtin_trap();
}

int main(void)
{
    EnemyFamily family = { .flags = ENEMY_FAMILY_GOLD_SKULLTULA | ENEMY_FAMILY_NO_CLEAR };
    ActorEntry entry = { .id = BEE_ID };
    Actor* actor = comboEnemyFamilySpawn(&family, &play.actorCtx, &entry, &play, 0);
    CHECK(actor == &target && family.live == 1);

#if defined(GAME_MM)
    static Actor child;
    child.parent = actor;
    CHECK(comboEnemyFindParent(&play, &child, actor->id) == actor);
#endif
    ((ActorFunc)actor->update)(actor, &play);
    CHECK(observedCategory == ACTORCAT_ENEMY && actor->category == ACTORCAT_BOSS);
    ((ActorFunc)actor->draw)(actor, &play);
    CHECK(observedCategory == ACTORCAT_BOSS);
    ((ActorFunc)actor->update)(actor, &play);
    CHECK(observedCategory == ACTORCAT_ENEMY && actor->category == ACTORCAT_BOSS);
    CHECK(categoryChanges == 1 && play.actorCtx.actors[ACTORCAT_BOSS].first == actor);

    actor->id = 0xca4;
    ((ActorFunc)actor->update)(actor, &play);
    CHECK(observedCategory == ACTORCAT_BOSS);
#if defined(GAME_MM)
    CHECK(comboEnemyFindParent(&play, &child, 0xca4) == actor);
    CHECK(!comboEnemyFindParent(&play, &child, 0xc99));
#endif

    Actor_ChangeCategory(&play, &play.actorCtx, actor, ACTORCAT_ITEMACTION);
#if defined(GAME_MM)
    CHECK(!comboEnemyFindParent(&play, &child, 0xca4));
#endif
    actor->id = BEE_ID;
    ((ActorFunc)actor->update)(actor, &play);
    CHECK(observedCategory == ACTORCAT_ITEMACTION && actor->category == ACTORCAT_ITEMACTION);
    return 0;
}
