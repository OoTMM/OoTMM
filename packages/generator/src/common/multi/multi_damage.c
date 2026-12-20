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
#define KNOCKBACK_TYPE_SHIFT (DAMAGE_AMOUNT_BITS + GLOOM_BITS)

#define ELEMENTAL_HIT (3u << KNOCKBACK_TYPE_SHIFT)
#define ELEMENTAL_FORCE_SHIFT (DAMAGE_AMOUNT_BITS + 2)
#define PRECISE_LAUNCH 0xe000u

#define LINK_GRABBED 1
#define LINK_GRAB_START 2
#define LINK_DEATH 0x1ff
#define GRAB_REFRESH 10
#define GRAB_TIMEOUT 30
#define NAYRUS_LOVE_DURATION 1200

typedef struct
{
    u16 hit;
    u16 force;
}
MultiDamageHit;

typedef struct
{
    MultiDamageHit hits[128];
    u8 head;
    u8 count;
}
MultiDamageQueue;

typedef struct
{
    u16 id;
    u16 color;
    u16 sequence;
    u8 ttl;
    u8 grabbed;
}
LinkedPlayer;

typedef struct
{
    MultiDamageQueue incoming;
    MultiDamageQueue outgoing;
    LinkedPlayer peers[128];
    u8 deathPending;
}
MultiLinkState;

_Static_assert(MULTI_LINK_HANDOFF + sizeof(MultiLinkState) <= ROOM_MUSIC_HANDOFF, "Multiplayer state overlaps room music");

static MultiLinkState sLinks;
static MultiDamageHit* sImpact;
static MultiDamageHit* sAwaitingLaunch;
static MultiPacketPositionOut sLivePacket;
static u8 sRepeat;
static u8 sDeathHandled;
static u8 sLocalGrab;
static u8 sGrabRefresh;
static void* sLinkedGrabAction;

static void clearOutgoing(void)
{
    sLinks.outgoing.count = 0;
    sImpact = NULL;
    sAwaitingLaunch = NULL;
    sRepeat = 0;
}

void Multi_OnSceneInit(void)
{
    Multi_ResetWisps();
    sLinkedGrabAction = NULL;
    sAwaitingLaunch = NULL;
    sImpact = NULL;
    sLocalGrab = 0;
    sGrabRefresh = 0;
    sRepeat = 0;
    for (u32 i = 0; i < ARRAY_COUNT(sLinks.peers); ++i)
        sLinks.peers[i].grabbed = 0;
}

void Multi_ResetDamage(void)
{
    gMulti.live = 0;
    memset(&sLinks, 0, sizeof(sLinks));
    clearOutgoing();
    sLocalGrab = 0;
    sGrabRefresh = 0;
}

void Multi_ExportLinks(void)
{
    gComboCtx.hasLinkState = gMulti.live && gComboCtx.isMultiConnected && gComboCtx.saveIndex < 2 &&
        (Config_Flag(CFG_DAMAGE_LINK) || Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK) || Config_Flag(CFG_DEATH_LINK));
    if (gComboCtx.hasLinkState)
        memcpy((void*)MULTI_LINK_HANDOFF, &sLinks, sizeof(sLinks));
}

void Multi_ImportLinks(void)
{
    memcpy(&sLinks, (const void*)MULTI_LINK_HANDOFF, sizeof(sLinks));
    gMulti.live = 1;
    gComboCtx.hasLinkState = 0;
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
    if (!gComboCtx.isMultiConnected || !gMulti.live || sDeathHandled || amount < 0)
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

    MultiDamageHit* entry;
    if (sAwaitingLaunch && !amount && type == PLAYER_HIT_RESPONSE_KNOCKBACK_LARGE)
    {
        entry = sAwaitingLaunch;
        amount = entry->hit & DAMAGE_AMOUNT_MASK;
        sAwaitingLaunch = NULL;
    }
    else
        entry = queuePush(&sLinks.outgoing);
    if (!entry)
        return;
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
}

static int sendLivePacket(void)
{
    if (!sRepeat)
        return 0;
    --sRepeat;
    if (!Multi_SendPacket(&sLivePacket.header, sizeof(sLivePacket)))
        Multi_Disconnect();
    return 1;
}

static int sendLiveHit(u16 hit, u16 force, int grabbed)
{
    sLivePacket.header.op = MULTI_OP_POSITION;
    sLivePacket.key = MULTI_POSITION_LINK;
    if (grabbed)
        sLivePacket.key |= LINK_GRABBED | (sLocalGrab ? 0 : LINK_GRAB_START);
    sLivePacket.x = gComboCtx.multiSeqGame;
    sLivePacket.y = hit;
    sLivePacket.z = force;
    sLocalGrab = grabbed;
    sGrabRefresh = GRAB_REFRESH;
    sRepeat = 2;
    return sendLivePacket();
}

void Multi_CheckDeath(PlayState* play)
{
    if (gSave.info.playerData.health > 0)
    {
        if (play->gameOverCtx.state == GAMEOVER_INACTIVE)
            sDeathHandled = 0;
        return;
    }
    sLinks.incoming.count = 0;
    sLinks.deathPending = 0;
    if (sDeathHandled || gSaveContext.fileNum >= 2 || gSaveContext.gameMode != GAMEMODE_NORMAL ||
        g.isCredits || !play->state.running || !gSave.info.playerData.healthCapacity)
        return;

    sDeathHandled = 1;
    MultiDamageHit fatal = { 0 };
    if (Config_Flag(CFG_DEATH_LINK))
        fatal.hit = LINK_DEATH;
    else if (sLinks.outgoing.count)
        fatal = sLinks.outgoing.hits[(sLinks.outgoing.head + sLinks.outgoing.count - 1) % ARRAY_COUNT(sLinks.outgoing.hits)];
    clearOutgoing();
    if (fatal.hit && gComboCtx.isMultiConnected && gMulti.live)
        sendLiveHit(fatal.hit, fatal.force, 0);
}

int Multi_SendDamage(PlayState* play)
{
    Player* player = GET_PLAYER(play);
    int knockback = Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK);
    int grabbed = knockback && player && !sLinkedGrabAction && (player->stateFlags2 & PLAYER_ACTOR_STATE2_GRABBED) &&
        gSave.info.playerData.health > 0;
    if (!gComboCtx.isMultiConnected || !gMulti.live || !player || player->actor.id != ACTOR_PLAYER)
    {
        sLocalGrab = grabbed;
        return 0;
    }

    sAwaitingLaunch = NULL;
#if defined(GAME_OOT)
    if (player->knockbackType == 2 && !player->knockbackDamage)
#else
    if (player->unk_B75 == 3 && !player->unk_B74)
#endif
        sAwaitingLaunch = sImpact;
    sImpact = NULL;
    if (sGrabRefresh)
        --sGrabRefresh;
    MultiDamageHit* entry = &sLinks.outgoing.hits[sLinks.outgoing.head];
    if (sLinks.outgoing.count && entry != sAwaitingLaunch)
    {
        queuePop(&sLinks.outgoing);
        return sendLiveHit(entry->hit, entry->force, grabbed);
    }
    if (grabbed != sLocalGrab || (grabbed && !sGrabRefresh))
        return sendLiveHit(0, 0, grabbed);
    return sendLivePacket();
}

void Multi_ReceiveDamage(const MultiPacketPositionIn* pkt)
{
    if (!gComboCtx.isMultiConnected)
        return;
    if (pkt->y == LINK_DEATH ? !Config_Flag(CFG_DEATH_LINK) :
        !Config_Flag(CFG_DAMAGE_LINK) && !Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK))
        return;

    LinkedPlayer* peer = NULL;
    for (u32 i = 0; i < ARRAY_COUNT(sLinks.peers); ++i)
    {
        LinkedPlayer* p = &sLinks.peers[i];
        if (!p->ttl)
            peer = p;
        else if (p->id == pkt->id && p->color == pkt->color)
        {
            if (p->sequence == (u16)pkt->x)
                return;
            peer = p;
            break;
        }
    }
    if (!peer)
        return;

    peer->id = pkt->id;
    peer->color = pkt->color;
    peer->sequence = pkt->x;
    peer->ttl = GRAB_TIMEOUT;
    if (!gMulti.live || sDeathHandled || !(pkt->key & LINK_GRABBED))
        peer->grabbed = 0;
    else if (pkt->key & LINK_GRAB_START)
        peer->grabbed = 1;

    if (!gMulti.live || sDeathHandled)
        return;
    if (pkt->y == LINK_DEATH)
        sLinks.deathPending = 1;
    else if (pkt->y && (pkt->y & DAMAGE_AMOUNT_MASK) <= MAX_DAMAGE)
    {
        MultiDamageHit* entry = queuePush(&sLinks.incoming);
        if (entry)
            *entry = (MultiDamageHit){ pkt->y, pkt->z };
    }
}

static int inLivePlay(PlayState* play)
{
    return gComboCtx.isMultiConnected && gMulti.live && play->state.running && !g.isCredits &&
        gSave.info.playerData.health > 0 && play->gameOverCtx.state == GAMEOVER_INACTIVE &&
        gSaveContext.gameMode == GAMEMODE_NORMAL && !play->transitionTrigger && !play->transitionMode;
}

static int canApplyDamage(PlayState* play, Player* player, int hasReaction)
{
    if (player->invincibilityTimer || nayrusLoveActive() || play->pauseCtx.state)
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

static void updateLinkedGrab(PlayState* play, Player* player, int live)
{
    int held = 0;
    for (u32 i = 0; i < ARRAY_COUNT(sLinks.peers); ++i)
    {
        LinkedPlayer* peer = &sLinks.peers[i];
        if (peer->ttl && !--peer->ttl)
            peer->grabbed = 0;
        held |= peer->grabbed;
    }
    if (!held && !sLinkedGrabAction)
        return;
    if (!live || sLinks.deathPending || nayrusLoveActive() || !Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK))
        held = 0;

    if (player && (player->stateFlags2 & PLAYER_ACTOR_STATE2_GRABBED))
    {
        if (sLinkedGrabAction && player->actionFunc == sLinkedGrabAction)
            player->av2.actionVar2 = held ? 0 : 101;
        else
            held = 0;
    }
    else
    {
        if (held && !sLinkedGrabAction && canApplyDamage(play, player, 1) &&
            play->grabPlayer && play->grabPlayer(play, player))
            sLinkedGrabAction = player->actionFunc;
        else
        {
            sLinkedGrabAction = NULL;
            held = 0;
        }
    }
    if (!held)
        for (u32 i = 0; i < ARRAY_COUNT(sLinks.peers); ++i)
            sLinks.peers[i].grabbed = 0;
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
    int damageLink = Config_Flag(CFG_DAMAGE_LINK);
    int knockback = Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK);
    if (!damageLink && !knockback && !Config_Flag(CFG_DEATH_LINK))
        return;
    Player* player = GET_PLAYER(play);
    if (player && player->actor.id != ACTOR_PLAYER)
        player = NULL;
    int live = player && inLivePlay(play);
    updateLinkedGrab(play, player, live);
    if (!live)
        return;
    if (sLinks.deathPending)
    {
        if (!sLinkedGrabAction && canApplyDamage(play, player, 0))
        {
            clearOutgoing();
            sLinks.incoming.count = 0;
            sLinks.deathPending = 0;
            sDeathHandled = 1;
            gSave.info.playerData.health = 0;
        }
        return;
    }
    if (damageLink)
        checkBurning(play, player);
    if (!sLinks.incoming.count)
        return;

    MultiDamageHit entry = sLinks.incoming.hits[sLinks.incoming.head];
    int amount = damageLink ? entry.hit & DAMAGE_AMOUNT_MASK : 0;
    int type = knockback ? hitKnockback(entry.hit) : 0;
    int effect = damageLink ? hitElement(entry.hit) : HIT_SPECIAL_EFFECT_NONE;
    int extra = (entry.hit >> DAMAGE_AMOUNT_BITS) & GLOOM_MASK;
    int gloom = Player_GloomWholeHearts(amount);
    int invincibility = isPreciseLaunch(entry.hit) || effect ? 20 : extra;
    u16 force = entry.force;
    if (gloom && !hitKnockback(entry.hit) && !hitElement(entry.hit))
        gloom = MAX(gloom, extra);
    if (effect == HIT_SPECIAL_EFFECT_ICE)
        type = PLAYER_HIT_RESPONSE_FROZEN;
    else if (effect == HIT_SPECIAL_EFFECT_ELECTRIC && !type)
        type = PLAYER_HIT_RESPONSE_ELECTRIFIED;
    if (((type || effect) && (player->stateFlags2 & PLAYER_ACTOR_STATE2_GRABBED)) ||
        !canApplyDamage(play, player, type || effect) ||
        (effect && !Player_CanApplyEffect(play, player, effect)))
        return;
    queuePop(&sLinks.incoming);
    if (!amount && !type && !effect)
        return;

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
            if (isPreciseLaunch(entry.hit))
            {
                u32 packed = (((entry.hit >> DAMAGE_AMOUNT_BITS) & 15) << 16) | force;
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
