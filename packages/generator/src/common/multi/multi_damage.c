#include "multi.h"
#include <combo/context.h>
#include <combo/player.h>
#include <combo/sfx_id.h>

#define MAX_HEARTS 20
#define MAX_DAMAGE (MAX_HEARTS * 0x10)
#define DAMAGE_AMOUNT_BITS 9
#define DAMAGE_AMOUNT_MASK ((1u << DAMAGE_AMOUNT_BITS) - 1)
#define GLOOM_BITS 5
#define GLOOM_MASK ((1u << GLOOM_BITS) - 1)
#define KNOCKBACK_FORCE 0x40000000u
#define KNOCKBACK_TYPE_SHIFT (DAMAGE_AMOUNT_BITS + GLOOM_BITS)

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

void Multi_QueueDamage(int amount, int gloom, const PlayerHitParams* hit)
{
    MultiDamageSave* damage = &gSharedCustomSave.damage;

    if (amount <= 0 || !Config_Flag(CFG_DAMAGE_LINK))
        return;

    if (Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK))
    {
        if (!damage->nextSequence && !damage->send.count && !damage->eventId && gComboCtx.isMultiConnected)
            damage->nextSequence = gComboCtx.multiSeqGame;
        MultiDamageHit* entry = queuePush(&damage->send);
        if (entry)
        {
            entry->hit = MIN(amount, MAX_DAMAGE);
            entry->force = 0;
            if (hit && (hit->type == 1 || hit->type == 2))
            {
                entry->hit |= (hit->type << KNOCKBACK_TYPE_SHIFT) |
                    (CLAMP(hit->invincibility, 0, 31) << DAMAGE_AMOUNT_BITS);
                entry->force = packForce(hit);
            }
            return;
        }
    }
    else if (!damage->outgoing && gComboCtx.isMultiConnected && (!gloom || !damage->nextSequence))
        damage->nextSequence = gComboCtx.multiSeqGame;
    damage->outgoing += amount;
    damage->outgoingGloom = MIN(MAX_HEARTS, damage->outgoingGloom + gloom);
}

static u32 nextDamageEvent(MultiDamageSave* damage)
{
    if (damage->send.count)
    {
        MultiDamageHit* entry = &damage->send.hits[damage->send.head];
        u32 id = MULTI_EVENT_DAMAGE | ((damage->nextSequence & 0x3fff) << 16);
        if ((entry->hit >> KNOCKBACK_TYPE_SHIFT) && !damage->sentForce)
        {
            damage->sentForce = 1;
            return id | KNOCKBACK_FORCE | entry->force;
        }
        damage->sentForce = 0;
        ++damage->nextSequence;
        queuePop(&damage->send);
        return id | entry->hit;
    }

    u32 amount = MIN(damage->outgoing, MAX_DAMAGE);
    u32 sequence = damage->nextSequence++;
    u32 event = MULTI_EVENT_DAMAGE | (damage->outgoingGloom << DAMAGE_AMOUNT_BITS) | amount;
    if (Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK))
        event |= (sequence & 0x3fff) << 16;
    else if (Player_GloomWholeHearts(amount))
        event |= sequence << (DAMAGE_AMOUNT_BITS + GLOOM_BITS);
    else
        event |= sequence << DAMAGE_AMOUNT_BITS;
    damage->outgoingGloom = 0;
    damage->outgoing -= amount;
    return event;
}

void Multi_SendDamage(void)
{
    MultiDamageSave* damage = &gSharedCustomSave.damage;
    MultiPacketWalEventOut pkt;
    if (!gComboCtx.isMultiConnected || !Config_Flag(CFG_DAMAGE_LINK))
        return;
    if (!damage->eventId)
    {
        if (!damage->send.count && !damage->outgoing)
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

void Multi_FlushDamage(void)
{
    MultiDamageSave* damage = &gSharedCustomSave.damage;

    if (!Config_Flag(CFG_DAMAGE_LINK))
        return;

    gMulti.ttlDamage = 0;
    while (gComboCtx.isMultiConnected && (damage->eventId || damage->outgoing || damage->send.count))
    {
        Multi_SendDamage();
        damage->eventId = 0;
    }
}

static MultiDamageForce* findForce(const MultiPacketWalEventIn* pkt)
{
    MultiDamageForce* freeSlot = NULL;
    for (int i = 0; i < ARRAY_COUNT(gSharedCustomSave.damage.pendingForce); ++i)
    {
        MultiDamageForce* force = &gSharedCustomSave.damage.pendingForce[i];
        if (!force->eventId)
            freeSlot = force;
        else if (force->from == pkt->wal.from && !memcmp(force->playerName, pkt->wal.playerName, sizeof(force->playerName)))
            return force;
    }
    return freeSlot;
}

int Multi_ReceiveDamage(const MultiPacketWalEventIn* pkt)
{
    MultiDamageSave* damage = &gSharedCustomSave.damage;
    int amount = pkt->eventId & DAMAGE_AMOUNT_MASK;
    u8 from = pkt->wal.from;

    if (!Config_Flag(CFG_DAMAGE_LINK) || (from == Multi_WorldID() && !pkt->wal.playerName[0]))
        return 1;

    if (Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK))
    {
        if (pkt->eventId & KNOCKBACK_FORCE)
        {
            MultiDamageForce* force = findForce(pkt);
            if (force)
            {
                force->from = from;
                memcpy(force->playerName, pkt->wal.playerName, sizeof(force->playerName));
                force->eventId = pkt->eventId;
            }
            return 1;
        }
        if (!amount || amount > MAX_DAMAGE)
            return 1;
        MultiDamageHit* entry = queuePush(&damage->receive);
        if (!entry)
            return 0;
        entry->hit = (u16)pkt->eventId;
        entry->force = 0;
        if (entry->hit >> KNOCKBACK_TYPE_SHIFT)
        {
            MultiDamageForce* force = findForce(pkt);
            if (force && (force->eventId >> 16) == ((pkt->eventId | KNOCKBACK_FORCE) >> 16))
            {
                entry->force = (u16)force->eventId;
                force->eventId = 0;
            }
            else
                entry->hit = amount;
        }
        return 1;
    }

    if (!amount || amount > MAX_DAMAGE)
        return 1;
    damage->incoming = MIN(damage->incoming + amount, MAX_DAMAGE);
    int gloom = Player_GloomWholeHearts(amount);
    if (gloom)
    {
        int batch = (pkt->eventId >> DAMAGE_AMOUNT_BITS) & GLOOM_MASK;
        damage->incomingGloom = MIN(MAX_HEARTS, damage->incomingGloom + MAX(gloom, batch));
    }
    return 1;
}

void Multi_ApplyDamage(PlayState* play)
{
    MultiDamageSave* damage = &gSharedCustomSave.damage;
    int amount = damage->incoming;
    int gloom = damage->incomingGloom;
    int type = 0;
    int invincibility = 0;
    u16 force = 0;
    Player* player;

    if ((!amount && !damage->receive.count) || !Config_Flag(CFG_DAMAGE_LINK))
        return;
    player = GET_PLAYER(play);
    if (!player || player->actor.id != ACTOR_PLAYER)
        return;
    if (gSave.info.playerData.health <= 0 || play->gameOverCtx.state != GAMEOVER_INACTIVE ||
        (player->stateFlags1 & PLAYER_ACTOR_STATE_DEATH))
        return;
    if (play->pauseCtx.state || play->transitionMode || player->invincibilityTimer ||
        !Item_SafeToReceive(play))
        return;

    if (damage->receive.count)
    {
        MultiDamageHit* entry = &damage->receive.hits[damage->receive.head];
        amount = entry->hit & DAMAGE_AMOUNT_MASK;
        type = entry->hit >> KNOCKBACK_TYPE_SHIFT;
        int extra = (entry->hit >> DAMAGE_AMOUNT_BITS) & GLOOM_MASK;
        force = entry->force;
        if (type && (player->stateFlags1 & (PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2 | PLAYER_ACTOR_STATE_TALKING)))
            return;
#if defined(GAME_MM)
        if (type && (player->stateFlags2 & PLAYER_STATE2_MM_10))
            return;
#endif
        gloom = Player_GloomWholeHearts(amount);
        if (type)
            invincibility = extra;
        else if (gloom)
            gloom = MAX(gloom, extra);
        queuePop(&damage->receive);
    }
    else
    {
        damage->incoming = 0;
        damage->incomingGloom = 0;
    }
    int lost = MIN(gSave.info.playerData.health, amount);
    gSave.info.playerData.health -= lost;
    Player_ApplyGloom(lost, gloom);
    if ((type == 1 || type == 2) && gSave.info.playerData.health > 0)
    {
        Player_ApplyLinkedKnockback(play, player, type, (force >> 8) * 0.25f, (s8)force * 0.25f, invincibility);
        return;
    }
#if defined(GAME_MM)
    Player_PlaySfx(player, NA_SE_VO_LI_DAMAGE_S + player->ageProperties->voiceSfxIdOffset);
#else
    Player_PlaySfx(player, comboIsLinkAdult() ? NA_SE_VO_LI_DAMAGE_S : NA_SE_VO_LI_DAMAGE_S_KID);
#endif
}
