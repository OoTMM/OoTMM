#include "multi.h"
#include <combo/context.h>
#include <combo/player.h>
#include <combo/sfx_id.h>
#if defined(GAME_OOT)
# include <combo/oot/actors/Fishing.h>
#endif

#define MAX_HEARTS 20
#define MAX_DAMAGE (MAX_HEARTS * 0x10)
#define DAMAGE_AMOUNT_BITS 9
#define DAMAGE_AMOUNT_MASK ((1u << DAMAGE_AMOUNT_BITS) - 1)
#define GLOOM_BITS 5
#define GLOOM_MASK ((1u << GLOOM_BITS) - 1)
#define DAMAGE_AUX 0x40000000u
#define KNOCKBACK_TYPE_SHIFT (DAMAGE_AMOUNT_BITS + GLOOM_BITS)

#define ELEMENTAL_HIT (3u << KNOCKBACK_TYPE_SHIFT)
#define ELEMENTAL_FORCE_SHIFT (DAMAGE_AMOUNT_BITS + 2)
#define PRECISE_LAUNCH 0xe000u

#define LINK_RELEASE 0x1fd
#define LINK_GRAB    0x1fe
#define LINK_DEATH   0x1ff
#define GRAB_REFRESH 20
#define GRAB_TIMEOUT 80
#define NAYRUS_LOVE_DURATION 1200

static MultiDamageHit* sImpact;
static MultiDamageHit* sAwaitingLaunch;
static u8 sDeathHandled;
static u8 sLocalGrab;
static u8 sGrabRefresh;
static u16 sGrabEvent;
static void* sLinkedGrabAction;

typedef struct
{
    u8 timer;
    u8 blocked;
}
LinkedGrab;

static LinkedGrab sGrabs[ARRAY_COUNT(gSharedCustomSave.damage.pendingForce)];

static int linkedEventsEnabled(void)
{
    return Config_Flag(CFG_DAMAGE_LINK) || Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK) || Config_Flag(CFG_DEATH_LINK);
}

static int nayrusLoveActive(void)
{
    int timer = gSaveContext.nayrusLoveTimer;
    return timer > 0 && timer <= NAYRUS_LOVE_DURATION && gSave.info.playerData.health > 0;
}

static int isPreciseLaunch(u16 hit)
{
    return (hit & PRECISE_LAUNCH) == PRECISE_LAUNCH;
}

static int hitElement(u16 hit)
{
    if ((hit & PRECISE_LAUNCH) != ELEMENTAL_HIT)
        return HIT_SPECIAL_EFFECT_NONE;
    return (hit >> DAMAGE_AMOUNT_BITS) & 3;
}

static int hitKnockback(u16 hit)
{
    if (isPreciseLaunch(hit))
        return PLAYER_HIT_RESPONSE_KNOCKBACK_LARGE;
    if (hitElement(hit))
        return (hit >> ELEMENTAL_FORCE_SHIFT) & 3;
    return hit >> KNOCKBACK_TYPE_SHIFT;
}

static MultiDamageHit* queuePush(MultiDamageQueue* queue)
{
    if (queue->count >= ARRAY_COUNT(queue->hits))
        return NULL;
    int index = (queue->head + queue->count) % ARRAY_COUNT(queue->hits);
    ++queue->count;
    return &queue->hits[index];
}

static void queuePop(MultiDamageQueue* queue)
{
    queue->head = (queue->head + 1) % ARRAY_COUNT(queue->hits);
    --queue->count;
}

static u16 packForce(const PlayerHitParams* hit)
{
    int speed = hit->speed * 4.f + 0.5f;
    int velocity = hit->velocityY * 4.f + (hit->velocityY < 0 ? -0.5f : 0.5f);
    return (CLAMP(speed, 0, 255) << 8) | (u8)CLAMP(velocity, -128, 127);
}

static int packPreciseLaunch(MultiDamageHit* entry, const PlayerHitParams* hit)
{
    if (hit->invincibility != 20 || hit->speed < 0.f || hit->speed >= 32.f ||
        hit->velocityY < 0.f || hit->velocityY >= 64.f)
        return 0;
    int speed = MIN(1023, (int)(hit->speed * 32.f + 0.5f));
    int lift = MIN(1023, (int)(hit->velocityY * 16.f + 0.5f));
    if (!(speed & 7) && !(lift & 3) && lift <= 508)
        return 0;
    u32 packed = (speed << 10) | lift;
    entry->hit |= PRECISE_LAUNCH | ((packed >> 16) << DAMAGE_AMOUNT_BITS);
    entry->force = (u16)packed;
    return 1;
}

void Multi_QueueDamage(int amount, int gloom, const PlayerHitParams* hit, int effect)
{
    MultiDamageSave* damage = &gSharedCustomSave.damage;

    if (amount < 0)
        return;

    if (!Config_Flag(CFG_DAMAGE_LINK))
    {
        amount = 0;
        gloom = 0;
        effect = HIT_SPECIAL_EFFECT_NONE;
    }
    int knockback = Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK);
    int type = knockback && hit && Player_IsKnockbackResponse(hit->type) ?
        hit->type : PLAYER_HIT_RESPONSE_NONE;
    if (!amount && !type && !effect)
        return;

    if (!damage->nextSequence && !damage->send.count && !damage->eventId && gComboCtx.isMultiConnected)
        damage->nextSequence = gComboCtx.multiSeqGame;
    MultiDamageHit* entry;
    if (sAwaitingLaunch && !amount && type == PLAYER_HIT_RESPONSE_KNOCKBACK_LARGE)
    {
        entry = sAwaitingLaunch;
        amount = entry->hit & DAMAGE_AMOUNT_MASK;
        sAwaitingLaunch = NULL;
    }
    else
        entry = queuePush(&damage->send);
    if (entry)
    {
        entry->hit = MIN(amount, MAX_DAMAGE);
        if (!effect && type == PLAYER_HIT_RESPONSE_KNOCKBACK_LARGE && packPreciseLaunch(entry, hit))
            return;
        entry->force = type ? packForce(hit) : 0;
        if (effect)
            entry->hit |= ELEMENTAL_HIT | (type << ELEMENTAL_FORCE_SHIFT) | (effect << DAMAGE_AMOUNT_BITS);
        else if (type)
            entry->hit |= (type << KNOCKBACK_TYPE_SHIFT) | (CLAMP(hit->invincibility, 0, 31) << DAMAGE_AMOUNT_BITS);
        else if (!knockback)
            entry->hit |= MIN(gloom, MAX_HEARTS) << DAMAGE_AMOUNT_BITS;
        else
            sImpact = entry;
        return;
    }

    damage->outgoing += amount;
    damage->outgoingGloom = MIN(MAX_HEARTS, damage->outgoingGloom + gloom);
}

static u32 nextDamageEvent(MultiDamageSave* damage)
{
    u32 id = MULTI_EVENT_DAMAGE | ((damage->nextSequence & 0x3fff) << 16);
    if (!damage->sentForce && (damage->sendDeath || sGrabEvent))
    {
        ++damage->nextSequence;
        if (damage->sendDeath)
        {
            damage->sendDeath = 0;
            return id | LINK_DEATH;
        }
        id |= sGrabEvent;
        sGrabEvent = 0;
        return id;
    }
    if (damage->send.count)
    {
        MultiDamageHit* entry = &damage->send.hits[damage->send.head];
        if (hitKnockback(entry->hit) && !damage->sentForce)
        {
            damage->sentForce = 1;
            return id | DAMAGE_AUX | entry->force;
        }
        if (hitElement(entry->hit) && !Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK))
            id |= DAMAGE_AUX;
        damage->sentForce = 0;
        ++damage->nextSequence;
        queuePop(&damage->send);
        return id | entry->hit;
    }

    u32 amount = MIN(damage->outgoing, MAX_DAMAGE);
    ++damage->nextSequence;
    id |= (damage->outgoingGloom << DAMAGE_AMOUNT_BITS) | amount;
    damage->outgoingGloom = 0;
    damage->outgoing -= amount;
    return id;
}

static void sendDamage(void)
{
    MultiDamageSave* damage = &gSharedCustomSave.damage;
    MultiPacketWalEventOut pkt;
    if (!gComboCtx.isMultiConnected || !linkedEventsEnabled())
        return;
    if (!damage->eventId)
    {
        if (!damage->sendDeath && !sGrabEvent && ((!damage->send.count && !damage->outgoing) ||
            sAwaitingLaunch == &damage->send.hits[damage->send.head]))
            return;
        damage->eventId = nextDamageEvent(damage);
        damage->token = gSharedCustomSave.multi.ackToken++;
    }
    else if (gMulti.ttlDamage)
    {
        --gMulti.ttlDamage;
        return;
    }
    pkt.wal.header.op = MULTI_OP_WAL;
    pkt.wal.type = WAL_EVENT;
    pkt.wal.token = damage->token;
    pkt.eventId = damage->eventId;
    if (Multi_SendPacket(&pkt.wal.header, sizeof(pkt)))
        gMulti.ttlDamage = TTL_RESEND;
    else
        Multi_Disconnect();
}

void Multi_CheckDeath(PlayState* play)
{
    if (!Config_Flag(CFG_DEATH_LINK))
        return;
    if (gSave.info.playerData.health > 0)
    {
        if (play->gameOverCtx.state == GAMEOVER_INACTIVE)
            sDeathHandled = 0;
        return;
    }
    if (sDeathHandled || gSaveContext.fileNum >= 2 || gSaveContext.gameMode != GAMEMODE_NORMAL ||
        g.isCredits || !play->state.running || !gSave.info.playerData.healthCapacity)
        return;

    sDeathHandled = 1;
    gSharedCustomSave.damage.receiveDeath = 0;
    gSharedCustomSave.damage.sendDeath = 1;
    if (!gSharedCustomSave.damage.eventId)
        sendDamage();
}

static void updateLocalGrab(Player* player)
{
    int grabbed = player && !sLinkedGrabAction && (player->stateFlags2 & PLAYER_ACTOR_STATE2_GRABBED) &&
        gSave.info.playerData.health > 0 && gComboCtx.isMultiConnected;
    if (sGrabRefresh)
        --sGrabRefresh;
    if (grabbed && (!sLocalGrab || !sGrabRefresh))
    {
        sGrabEvent = LINK_GRAB;
        sGrabRefresh = GRAB_REFRESH;
    }
    else if (!grabbed && sLocalGrab)
        sGrabEvent = LINK_RELEASE;
    sLocalGrab = grabbed;
}

void Multi_SendDamage(PlayState* play)
{
    if (Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK))
        updateLocalGrab(GET_PLAYER(play));
    sAwaitingLaunch = NULL;
    if (sImpact)
    {
        Player* player = GET_PLAYER(play);
#if defined(GAME_OOT)
        if (player && player->knockbackType == 2 && !player->knockbackDamage)
#else
        if (player && player->unk_B75 == 3 && !player->unk_B74)
#endif
            sAwaitingLaunch = sImpact;
        sImpact = NULL;
    }
    sendDamage();
}

void Multi_FlushDamage(void)
{
    MultiDamageSave* damage = &gSharedCustomSave.damage;

    if (!linkedEventsEnabled())
        return;

    sImpact = NULL;
    sAwaitingLaunch = NULL;
    gMulti.ttlDamage = 0;
    while (gComboCtx.isMultiConnected && (damage->eventId || damage->outgoing || damage->send.count || damage->sendDeath || sGrabEvent))
    {
        sendDamage();
        damage->eventId = 0;
    }
}

static MultiDamageForce* findSender(const MultiPacketWalEventIn* pkt)
{
    MultiDamageForce* freeSlot = NULL;
    for (int i = 0; i < ARRAY_COUNT(gSharedCustomSave.damage.pendingForce); ++i)
    {
        MultiDamageForce* force = &gSharedCustomSave.damage.pendingForce[i];
        if (!force->eventId && !sGrabs[i].timer)
            freeSlot = force;
        else if (force->from == pkt->wal.from && !memcmp(force->playerName, pkt->wal.playerName, sizeof(force->playerName)))
            return force;
    }
    if (freeSlot)
    {
        freeSlot->from = pkt->wal.from;
        memcpy(freeSlot->playerName, pkt->wal.playerName, sizeof(freeSlot->playerName));
    }
    return freeSlot;
}

int Multi_ReceiveDamage(const MultiPacketWalEventIn* pkt)
{
    MultiDamageSave* damage = &gSharedCustomSave.damage;
    MultiDamageForce* force = NULL;
    int amount = pkt->eventId & DAMAGE_AMOUNT_MASK;
    u16 hit = amount;
    u8 from = pkt->wal.from;

    if (from == Multi_WorldID() && !pkt->wal.playerName[0])
        return 1;

    u32 event = pkt->eventId & (DAMAGE_AUX | 0xffff);
    if (event == LINK_DEATH && Config_Flag(CFG_DEATH_LINK))
    {
        if (!sDeathHandled && gSave.info.playerData.health > 0)
            damage->receiveDeath = 1;
        return 1;
    }
    int damageLink = Config_Flag(CFG_DAMAGE_LINK);
    int knockback = Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK);
    if (!damageLink && !knockback)
        return 1;
    int shielded = nayrusLoveActive();
    if (knockback && (event == LINK_GRAB || event == LINK_RELEASE))
    {
        force = findSender(pkt);
        if (force)
        {
            LinkedGrab* grab = &sGrabs[force - damage->pendingForce];
            grab->blocked = shielded || (grab->timer && grab->blocked);
            grab->timer = event == LINK_GRAB ? GRAB_TIMEOUT : 0;
        }
        return 1;
    }
    if (knockback && (pkt->eventId & DAMAGE_AUX))
    {
        force = findSender(pkt);
        if (force)
        {
            force->eventId = pkt->eventId;
            force->blocked = shielded;
        }
        return 1;
    }

    int type = hitKnockback(pkt->eventId);
    int effect = HIT_SPECIAL_EFFECT_NONE;
    if (knockback || ((pkt->eventId & DAMAGE_AUX) && !type))
        effect = hitElement(pkt->eventId);
    if (knockback && Player_IsKnockbackResponse(type))
    {
        force = findSender(pkt);
        if (force && (force->eventId >> 16) != ((pkt->eventId | DAMAGE_AUX) >> 16))
            force = NULL;
    }
    if (shielded || (force && force->blocked))
    {
        if (force)
            force->eventId = 0;
        return 1;
    }
    if (!damageLink && !force)
        return 1;
    if (force)
        hit = (u16)pkt->eventId;
    else if (effect)
        hit |= ELEMENTAL_HIT | (effect << DAMAGE_AMOUNT_BITS);
    else if (Player_GloomWholeHearts(amount) && (!knockback || !type))
    {
        hit |= pkt->eventId & (GLOOM_MASK << DAMAGE_AMOUNT_BITS);
    }

    if ((!amount && !force && !effect) || amount > MAX_DAMAGE)
        return 1;

    MultiDamageHit* entry = queuePush(&damage->receive);
    if (!entry)
        return 0;
    entry->hit = hit;
    entry->force = force ? (u16)force->eventId : 0;
    if (force)
        force->eventId = 0;
    return 1;
}

static int canApplyDamage(PlayState* play, Player* player, int hasReaction)
{
    if ((player->invincibilityTimer || nayrusLoveActive()) && !gSharedCustomSave.damage.receiveDeath)
        return 0;
    if (gSave.info.playerData.health <= 0 || play->gameOverCtx.state != GAMEOVER_INACTIVE ||
        gSaveContext.gameMode || play->pauseCtx.state || play->transitionTrigger || play->transitionMode)
        return 0;
    if (player->stateFlags1 & (PLAYER_ACTOR_STATE_DEATH | PLAYER_ACTOR_STATE_TALKING |
        PLAYER_ACTOR_STATE_EPONA | PLAYER_ACTOR_STATE_GET_ITEM | PLAYER_ACTOR_STATE_FROZEN))
        return 0;
    if (Play_InCsMode(play) || Message_GetState(&play->msgCtx))
        return 0;

#if defined(GAME_OOT)
    if (Fishing_IsActive(play, player) || (player->stateFlags2 & PLAYER_STATE2_14))
        return 0;
    if ((player->stateFlags2 & (PLAYER_STATE2_29 | PLAYER_STATE2_CRAWLING)) || play->shootingGalleryStatus > 1)
        return 0;
#else
    if ((player->stateFlags3 & PLAYER_STATE3_MM_400000) || (player->stateFlags2 & PLAYER_STATE2_MM_4000))
        return 0;
    if ((player->stateFlags2 & PLAYER_STATE2_MM_20000000) || (hasReaction && (player->stateFlags2 & PLAYER_STATE2_MM_10)))
        return 0;
#endif
    if (hasReaction && (player->stateFlags1 & (PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2)))
        return 0;

    return 1;
}

static void updateLinkedGrab(PlayState* play, Player* player)
{
    int held = 0;
    for (int i = 0; i < ARRAY_COUNT(sGrabs); ++i)
    {
        LinkedGrab* grab = &sGrabs[i];
        if (!grab->timer)
            continue;
        if (nayrusLoveActive())
            grab->blocked = 1;
        if (--grab->timer && !grab->blocked)
            held = 1;
    }
    if (gSharedCustomSave.damage.receiveDeath || gSave.info.playerData.health <= 0)
        held = 0;

    if (player->stateFlags2 & PLAYER_ACTOR_STATE2_GRABBED)
    {
        if (sLinkedGrabAction && player->actionFunc == sLinkedGrabAction)
            player->av2.actionVar2 = held ? 0 : 101;
        return;
    }
    sLinkedGrabAction = NULL;
    if (held && canApplyDamage(play, player, 1) && play->grabPlayer && play->grabPlayer(play, player))
        sLinkedGrabAction = player->actionFunc;
}

static void checkBurning(PlayState* play, Player* player)
{
    if (!player->isBurning)
    {
        g.damageLinkBurning = 0;
        return;
    }
    if (g.damageLinkBurning || gSave.info.playerData.health <= 0 || play->gameOverCtx.state != GAMEOVER_INACTIVE)
        return;
#if defined(GAME_OOT)
    if (player->knockbackType)
#else
    if (player->unk_B75)
#endif
        return;
    g.damageLinkBurning = 1;
    Multi_QueueDamage(0, 0, NULL, HIT_SPECIAL_EFFECT_FIRE);
}

void Multi_ApplyDamage(PlayState* play)
{
    MultiDamageSave* damage = &gSharedCustomSave.damage;
    MultiDamageHit* entry = NULL;
    int amount = damage->incoming;
    int gloom = damage->incomingGloom;
    int type = 0;
    int effect = HIT_SPECIAL_EFFECT_NONE;
    int invincibility = 0;
    u16 force = 0;
    Player* player;

    int damageLink = Config_Flag(CFG_DAMAGE_LINK);
    int knockback = Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK);
    if (!damageLink && !knockback && !damage->receiveDeath)
        return;
    player = GET_PLAYER(play);
    if (!player || player->actor.id != ACTOR_PLAYER)
        return;
    if (knockback)
        updateLinkedGrab(play, player);
    if (damage->receiveDeath)
    {
        if (!canApplyDamage(play, player, 0) || sLinkedGrabAction)
            return;
        damage->receiveDeath = 0;
        sDeathHandled = 1;
        if (nayrusLoveActive())
            gSaveContext.nayrusLoveTimer = NAYRUS_LOVE_DURATION;
        gSave.info.playerData.health = 0;
        return;
    }
    if (damageLink)
        checkBurning(play, player);
    if (!amount && !damage->receive.count)
        return;

    if (!amount)
    {
        entry = &damage->receive.hits[damage->receive.head];
        amount = entry->hit & DAMAGE_AMOUNT_MASK;
        type = hitKnockback(entry->hit);
        effect = hitElement(entry->hit);
        int extra = (entry->hit >> DAMAGE_AMOUNT_BITS) & GLOOM_MASK;
        force = entry->force;
        gloom = Player_GloomWholeHearts(amount);
        if (isPreciseLaunch(entry->hit) || effect)
            invincibility = 20;
        else if (type)
            invincibility = extra;
        else if (gloom)
            gloom = MAX(gloom, extra);
    }
    if (!damageLink)
    {
        amount = 0;
        gloom = 0;
        effect = HIT_SPECIAL_EFFECT_NONE;
    }
    else if (effect == HIT_SPECIAL_EFFECT_ICE)
        type = PLAYER_HIT_RESPONSE_FROZEN;
    else if (effect == HIT_SPECIAL_EFFECT_ELECTRIC && !type)
        type = PLAYER_HIT_RESPONSE_ELECTRIFIED;
    if (((type || effect) && (player->stateFlags2 & PLAYER_ACTOR_STATE2_GRABBED)) ||
        !canApplyDamage(play, player, type || effect) ||
        (effect && !Player_CanApplyEffect(play, player, effect)))
        return;

    if (entry)
        queuePop(&damage->receive);
    else
    {
        damage->incoming = 0;
        damage->incomingGloom = 0;
    }
    int lost = MIN(gSave.info.playerData.health, amount);
    gSave.info.playerData.health -= lost;
    Player_ApplyGloom(lost, gloom);
    if (gSave.info.playerData.health > 0)
    {
        if (effect == HIT_SPECIAL_EFFECT_FIRE && !Player_IsFireproof(player))
            Player_StartBurning(player);
        if (effect == HIT_SPECIAL_EFFECT_ELECTRIC && Player_IsKnockbackResponse(type))
        {
#if defined(GAME_OOT)
            player->bodyShockTimer = 40;
#else
            player->shockTimer = 40;
#endif
        }
        if (type)
        {
            f32 speed = (force >> 8) * 0.25f;
            f32 lift = (s8)force * 0.25f;
            if (isPreciseLaunch(entry->hit))
            {
                u32 packed = (((entry->hit >> DAMAGE_AMOUNT_BITS) & 15) << 16) | force;
                speed = (packed >> 10) * (1.f / 32.f);
                lift = (packed & 1023) * (1.f / 16.f);
            }
            Player_ApplyLinkedHit(play, player, type, speed, lift, invincibility);
            return;
        }
        if (!amount)
            return;
        player->invincibilityTimer = 20;
        player->damageFlickerAnimCounter = 0;
    }
#if defined(GAME_MM)
    Player_PlaySfx(player, NA_SE_VO_LI_DAMAGE_S + player->ageProperties->voiceSfxIdOffset);
#else
    Player_PlaySfx(player, comboIsLinkAdult() ? NA_SE_VO_LI_DAMAGE_S : NA_SE_VO_LI_DAMAGE_S_KID);
#endif
}
