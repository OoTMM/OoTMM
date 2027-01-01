#include <combo.h>
#include <combo/enemy.h>
#include <combo/enemy_gold_skulltula.h>
#include <combo/global.h>
#include <combo/actors.h>
#include <combo/enemy_native.h>
#if defined(GAME_OOT)
#include <combo/enemy_oot_enemizer.h>
#endif

static void Floormaster_SetupSpawn(Actor* actor)
{
#if defined(GAME_OOT)
    const u32 big = 0x80935420, split = 0x80935898, small = 0x80935a48;
#else
    const u32 big = 0x808d0b08, split = 0x808d19d4, small = 0x808d1d0c;
#endif
    void (*setup)(Actor*);
    if (actor->params == 0x11)
    {
        s16 yaw = actor->shape.rot.y;
        setup = actorAddr(ACTOR_EN_FLOORMAS, split);
        setup(actor);
        actor->shape.rot.y = yaw;
        actor->velocity.y = 0.f;
        setup = actorAddr(ACTOR_EN_FLOORMAS, small);
    }
    else
        setup = actorAddr(ACTOR_EN_FLOORMAS, big);
    setup(actor);
}

#if defined(GAME_OOT)
PATCH_CALL(0x80935398, Floormaster_SetupSpawn);
#else
PATCH_CALL(0x808d0888, Floormaster_SetupSpawn);
#endif

int comboEnemyIsDefeatedPoe(const Actor* actor)
{
    if (actor->init || actor->colChkInfo.health)
        return 0;
    switch (actor->id)
    {
#if defined(GAME_OOT)
    case FOREIGN_ENEMY_ACTOR_BASE + 0x208:
#else
    case ACTOR_EN_BIGPO:
#endif
        return actor->params == 0 || actor->params == 1;
    case ACTOR_EN_POH:
#if defined(GAME_OOT)
    case ACTOR_EN_PO_FIELD:
    case ACTOR_ENEMY_POE_COMPOSER:
    case FOREIGN_ENEMY_ACTOR_BASE + 0x1f3:
#else
    case FOREIGN_ENEMY_ACTOR_BASE + 0x00d:
    case FOREIGN_ENEMY_ACTOR_BASE + 0x175:
#endif
        return 1;
    default:
        return 0;
    }
}

int comboEnemyIsRedeadCorpse(const Actor* actor)
{
#if defined(GAME_OOT)
    const s16 foreignRedead = FOREIGN_ENEMY_ACTOR_BASE + 0x4c;
#else
    const s16 foreignRedead = FOREIGN_ENEMY_ACTOR_BASE + 0x90;
#endif
    return actor->category == ACTORCAT_PROP && !actor->colChkInfo.health &&
        (actor->id == ACTOR_EN_RD || actor->id == foreignRedead);
}

int comboEnemyActiveInRoom(const Actor* actor, s32 room)
{
    return (actor->init || actor->update) && ((s8)actor->room < 0 || actor->room == room) &&
        !comboEnemyIsRedeadCorpse(actor) && !comboEnemyIsDefeatedPoe(actor);
}

static int stalfosHasAllies(Actor* actor, PlayState* play)
{
    for (Actor* other = play->actorCtx.actors[ACTORCAT_ENEMY].first; other; other = other->next)
    {
        if (other == actor || !comboEnemyActiveInRoom(other, actor->room) ||
            comboEnemyFamilyNoClear(other) ||
            ((other->id == actor->id || other->id == ACTOR_EN_RR) && !other->init && !other->colChkInfo.health))
            continue;
        return 1;
    }
    return comboEnemyBossPending(actor->room);
}

void comboRevivingStalfosUpdate(Actor* actor, PlayState* play, ActorFunc update, void (*jumpBack)(Actor*))
{
    actor->params = 3;
    if (actor->colChkInfo.health)
        actor->home.rot.z = 0;
    else if (!stalfosHasAllies(actor, play))
    {
        update(actor, play);
        return;
    }
    else if (++actor->home.rot.z >= 160)
    {
        actor->home.rot.z = 0;
        actor->colChkInfo.health = 10;
        actor->colChkInfo.damageEffect = 0;
        actor->flags |= ACTOR_FLAG_ATTENTION_ENABLED;
        actor->colorFilterTimer = 0;
        jumpBack(actor);
    }
    if (actor->home.rot.z < 8)
        update(actor, play);
    actor->params = REVIVING_STALFOS;
}

void SetRoomClearHook(PlayState* play, u32 flag)
{
    if (flag >= 32)
        return;
    for (Actor* enemy = play->actorCtx.actors[ACTORCAT_ENEMY].first; enemy; enemy = enemy->next)
        if (comboEnemyActiveInRoom(enemy, flag))
            return;
    if (!g.roomEnemyLackSoul && !comboEnemyEncounterPending(flag))
        Flags_SetClear(play, flag);
}

void comboEnemyNativePoeDefeated(Actor* actor, PlayState* play)
{
    if (!comboEnemyIsDefeatedPoe(actor) || comboIsForeignEnemyActor(actor->id))
        return;
#if defined(GAME_OOT)
    comboOotEnemizerCreditActor(play, actor);
#else
    if (actor->id == ACTOR_EN_BIGPO)
    {
        s16 flag = *(s16*)((u8*)actor + 0x210);
        if (flag != 0xff)
            Flags_SetSwitch(play, flag);
    }
#endif
    if (actor->category == ACTORCAT_ENEMY)
        SetRoomClearHook(play, actor->room);
}

void Actor_Hyper(Actor* this, PlayState* play, ActorFunc update)
{
#if defined(GAME_OOT)
    if (this->id == ACTOR_EN_DOG || (this->id == ACTOR_BOSS_VA && (this->params >= 11 || this->params <= 15)) || this->id == ACTOR_BOSS_GANON)
#elif defined(GAME_MM)
    if (this->id == ACTOR_EN_DG)
#endif
        return;

    if (this->category != ACTORCAT_BOSS && this->category != ACTORCAT_ENEMY &&
        !(this->category == ACTORCAT_NPC && comboEnemyGoldSkulltulaIsTarget(this)))
        return;

    if (this->update == NULL)
        return;

    Player* link = GET_PLAYER(play);

    if (Player_InBlockingCsMode(play, link))
        return;

    int prev = play->frameAdvCtx.enabled;
    play->frameAdvCtx.enabled = true;
    update(this, play);
    play->frameAdvCtx.enabled = prev;
}
