#include "multi.h"
#include <combo/context.h>
#if defined(GAME_OOT)
# include <combo/oot/form_combat.h>
#endif

extern s32 Play_ApplyPlayerDamage(PlayState*, Player*, s32);
#define CHECK(x) do { if (!(x)) return 1; } while (0)
#define HP gSave.info.playerData.health
#define CAPACITY gSave.info.playerData.healthCapacity
#define DAMAGE gSharedCustomSave.damage
#define WAL gSharedCustomSave.multi

ComboContext gComboCtx;
SharedCustomSave gSharedCustomSave;
ComboConfig gComboConfig;
ComboGlobal g;
static PlayState play;
PlayState* gPlay = &play;
static Player player;
static int enabled, doubled, sounds, connected, sends, positions, gloom;
static int knockback, launches, rolls;
static int sharedTraps;
static PlayerHitParams lastHit;
static int multiplayer = 1;
static int safe = 1;
static MultiPacketWalEventOut sent;
static MultiPacketWalQuery query;
static const void* incoming;
static int incomingSize;

#if defined(GAME_MM)
MmSaveContext gSaveContext;
static PlayerAgeProperties age;
int Player_IsGoronOrGoronTunic(Player* p) { return 0; }
int Message_GetState(void* ctx) { return 0; }
u8 Actor_ApplyDamage(Actor* actor) { return 1; }
#else
OotSaveContext gSaveContext;
MmSave gMmSave;
int Message_GetState(MessageContext* ctx) { return 0; }
void (*gFormUpdateBodyBurn)(PlayState*, Player*);
int OotForm_CutsceneFrame(void) { return 0; }
u8 OotForm_CombatAction(PlayState* p) { return 0; }
FormCombatActor* OotForm_PrepareCombat(PlayState* p, Player* target) { return NULL; }
u8 OotPlayerForm(void) { return ITEM_NONE; }
int comboIsLinkAdult(void) { return 0; }
#endif

void Player_PlaySfx(Player* p, u16 sfx) { sounds++; }
void PlaySound(u16 sfx) {}
u32 Rand_Next(void) { return ++rolls * 0x12340000u; }
float Rand_ZeroFloat(float scale) { return scale * 0.5f; }
s16 Rand_S16Offset(s16 base, s16 range) { return base + range / 2; }
int Player_InCsMode(PlayState* p) { return 0; }
int comboIsChateauActive(void) { return 0; }
void AddRupees(s16 amount) {}
static void trapAction(Player* target, PlayState* p) {}

static void applyDamage(PlayState* p, Player* target, s32 type, f32 speed, f32 velocityY, s16 yaw, s32 timer)
{
    lastHit = (PlayerHitParams){ type, speed, velocityY, yaw, timer };
    ++launches;
    if (type == 3 || type == 4)
        target->actionFunc = trapAction;
    if (Player_ApplyHitDamage(p, target, target->actor.colChkInfo.damage, &lastHit))
        target->invincibilityTimer = timer;
}

void* OverlayAddr(u32 addr)
{
#if defined(GAME_OOT)
    if (addr != 0x80835d08)
#else
    if (addr != 0x80833b18)
#endif
        __builtin_trap();
    return applyDamage;
}
int Item_SafeToReceive(PlayState* p) { return safe; }
int Instance_Get(PlayState* p) { return 0; }
int Item_IsPlayerSelf(u8 id) { return id == Multi_WorldID(); }
int isItemLicensed(s16 gi) { return 1; }
Actor_ItemDecoy* Item_ReceiveWithDecoy(PlayState* p, const ComboItemQuery* q, u32 k, const char* name) { return NULL; }
int Mark_GetOot(PlayState* p, u8 t, u8 s, u8 r, u8 id) { return 0; }
int Mark_GetMm(PlayState* p, u8 t, u8 s, u8 r, u8 id) { return 0; }
void Mark_SetOot(PlayState* p, u8 t, u8 s, u8 r, u8 id) {}
void Mark_SetMm(PlayState* p, u8 t, u8 s, u8 r, u8 id) {}
int DungeonBoss_GetFlag(int id) { return 1; }
void DungeonBoss_SetFlag(int id) {}
void Dungeon_SetFlags(int id, int flags) {}
void Message_StartBlocking(PlayState* p) {}
void comboTextAppendHeader(char** b) {}
void comboTextAppendStr(char** b, const char* s) {}
void comboTextAppendClearColor(char** b) {}
void comboTextAppendBossName(char** b, u8 id, const char* prefix) {}
void comboTextAutoLineBreaks(char* b) {}
void Sleep_Usec(u32 delay) { __builtin_trap(); }

int Config_Flag(int flag)
{
    if (flag == CFG_MULTIPLAYER)
        return multiplayer;
    if (flag == CFG_DAMAGE_LINK)
        return enabled;
    if (flag == CFG_DAMAGE_LINK_KNOCKBACK)
        return knockback;
    if (flag == CFG_SHARED_TRAPS)
        return sharedTraps;
    if (flag == CFG_GLOOM_HEARTS_ONE || flag == CFG_GLOOM_HEARTS_DAMAGE ||
        flag == CFG_GLOOM_HEARTS_EXACT || flag == CFG_GLOOM_HEARTS_ON_DEATH)
        return flag == gloom;
    return doubled && (flag == CFG_MM_DMG_MULT_2 || flag == CFG_OOT_DMG_MULT_2);
}

int IPC_IsConnected(void) { return connected; }
void IPC_Refresh(void) {}

int IPC_Write(const void* buf, u32 len)
{
    const MultiPacketHeader* header = buf;
    if (header->op == MULTI_OP_WAL && len == sizeof(sent))
    {
        memcpy(&sent, buf, len);
        sends++;
    }
    if (header->op == MULTI_OP_WAL_QUERY)
        memcpy(&query, buf, sizeof(query));
    if (header->op == MULTI_OP_POSITION && ((const MultiPacketPositionOut*)buf)->x == 101)
        positions++;
    return len;
}

int IPC_Read(void* buf, u32 len)
{
    int size = incomingSize;
    if (size)
        memcpy(buf, incoming, size);
    incomingSize = 0;
    return size;
}

static void receive(void* pkt, int size)
{
    incoming = pkt;
    incomingSize = size;
    Multi_Update(&play);
}

static void reconnect(u32 initialSeq)
{
    MultiPacketHelloIn hello = { .header.op = MULTI_OP_HELLO, .magic = "OoTMM\x7f\x01\x00", .seqGame = initialSeq };
    connected = 1;
    receive(&hello, sizeof(hello));
}

static void ack(u32 token)
{
    MultiPacketWalAckIn packet = { .header = { gComboCtx.multiSeqNet, MULTI_OP_WAL_ACK }, .token = token };
    receive(&packet, sizeof(packet));
}

static void replay(u32 index, u8 world, u8 name, u32 eventId)
{
    MultiPacketWalEventIn pkt = {
        .wal.header = { gComboCtx.multiSeqNet, MULTI_OP_WAL },
        .wal.index = index, .wal.from = world, .wal.playerName = { name }, .wal.type = WAL_EVENT,
        .eventId = eventId,
    };
    receive(&pkt, sizeof(pkt));
}

static int checkExactGloom(void)
{
    Multi_Disconnect();
    memset(&gSharedCustomSave, 0, sizeof(gSharedCustomSave));
    multiplayer = enabled = connected = knockback = 0;
    gloom = CFG_GLOOM_HEARTS_ON_DEATH;
    HP = 48;
    CAPACITY = 32;
    Player_ClampHealth();
    CHECK(HP == 32);
    Play_ApplyPlayerDamage(&play, &player, -4);
    CHECK(HP == 28 && CAPACITY == 32);
    gloom = CFG_GLOOM_HEARTS_EXACT;
    HP = CAPACITY = 4;
    Play_ApplyPlayerDamage(&play, &player, -1);
    CHECK(HP == 3 && CAPACITY == 4);
    CAPACITY = HP = 48;
    gSave.info.playerData.doubleDefense = 1;
    Play_ApplyPlayerDamage(&play, &player, -8);
    CHECK(HP == 44 && CAPACITY == 44);
    gSave.info.playerData.doubleDefense = 0;
    Play_ApplyPlayerDamage(&play, &player, -1);
    CHECK(HP == 43 && CAPACITY == 43);
    HP = 48;
    Player_ClampHealth();
    CHECK(HP == 43);
    HP = 24;
    Play_ApplyPlayerDamage(&play, &player, -17);
    CHECK(HP == 7 && CAPACITY == 26);
    Play_ApplyPlayerDamage(&play, &player, 48);
    CHECK(HP == 26 && CAPACITY == 26 && !DAMAGE.outgoing);
    Play_ApplyPlayerDamage(&play, &player, -16);
    CHECK(HP == 10 && CAPACITY == 16);

    multiplayer = enabled = 1;
    CAPACITY = HP = 160;
    Play_ApplyPlayerDamage(&play, &player, -32);
    Play_ApplyPlayerDamage(&play, &player, -3);
    CHECK(HP == 125 && CAPACITY == 125 && DAMAGE.outgoing == 35 && !DAMAGE.outgoingGloom);
    reconnect(1234);
    u32 event = sent.eventId;
    CHECK((event & 511) == 35);
    ack(sent.wal.token);
    play.pauseCtx.state = 1;
    replay(0, 2, 'A', event);
    replay(0, 2, 'A', event);
    CHECK(DAMAGE.incoming == 35 && !DAMAGE.incomingGloom);
    SharedCustomSave checkpoint = gSharedCustomSave;
    Multi_Disconnect();
    gSharedCustomSave = checkpoint;
    play.pauseCtx.state = 0;
    Multi_Update(&play);
    CHECK(HP == 90 && CAPACITY == 90 && !DAMAGE.incoming && !DAMAGE.outgoing);
    HP = 3;
    reconnect(1235);
    replay(1, 2, 'A', event);
    CHECK(!HP && CAPACITY == 87 && !DAMAGE.outgoing);
    return 0;
}

static int checkKnockback(void)
{
    PlayerHitParams large = { 1, 9.5f, 4.25f, 0x4000, 20 };
    PlayerHitParams small = { 2, 3.f, 6.f, 0x4000, 12 };
    SharedCustomSave checkpoint;
    MultiPacketWalEventOut forces[2], hits[2];

    Multi_Disconnect();
    memset(&gSharedCustomSave, 0, sizeof(gSharedCustomSave));
    connected = 0;
    gloom = 0;
    HP = CAPACITY = 320;
    CHECK(Player_ApplyHitDamage(&play, &player, 4, &large));
    CHECK(HP == 316 && DAMAGE.outgoing == 4 && !DAMAGE.send.count);
    DAMAGE.outgoing = 0;
    knockback = 1;
    player.invincibilityTimer = 2;
    CHECK(Player_ApplyHitDamage(&play, &player, 4, &large));
    CHECK(!DAMAGE.send.count);
    player.invincibilityTimer = 0;
    CHECK(Player_ApplyHitDamage(&play, &player, 8, &large));
    CHECK(Player_ApplyHitDamage(&play, &player, 4, &small));
    CHECK(Play_ApplyPlayerDamage(&play, &player, -3));
    CHECK(HP == 301 && DAMAGE.send.count == 3 && !rolls);
    reconnect(400);
    for (int i = 0; i < 2; ++i)
    {
        forces[i] = sent;
        checkpoint = gSharedCustomSave;
        Multi_Disconnect();
        memset(&gSharedCustomSave, 0, sizeof(gSharedCustomSave));
        gSharedCustomSave = checkpoint;
        reconnect(300 + i);
        CHECK(sent.eventId == forces[i].eventId && sent.wal.token == forces[i].wal.token);
        ack(sent.wal.token);
        hits[i] = sent;
        CHECK(hits[i].eventId != forces[i].eventId && hits[i].wal.token != forces[i].wal.token);
        ack(sent.wal.token);
    }
    u32 plain = sent.eventId;
    ack(sent.wal.token);
    CHECK(!DAMAGE.send.count && !DAMAGE.eventId);
    play.pauseCtx.state = 1;
    replay(0, Multi_WorldID(), 0, forces[0].eventId);
    replay(1, Multi_WorldID(), 0, hits[0].eventId);
    CHECK(!DAMAGE.receive.count);
    replay(2, Multi_WorldID(), 'A', forces[0].eventId);
    replay(3, Multi_WorldID(), 'B', forces[1].eventId);
    checkpoint = gSharedCustomSave;
    Multi_Disconnect();
    memset(&gSharedCustomSave, 0, sizeof(gSharedCustomSave));
    gSharedCustomSave = checkpoint;
    reconnect(200);
    CHECK(query.index == 4);
    replay(4, Multi_WorldID(), 'A', hits[0].eventId);
    replay(4, Multi_WorldID(), 'A', hits[0].eventId);
    replay(5, Multi_WorldID(), 'B', hits[1].eventId);
    replay(6, 2, 'A', plain);
    CHECK(DAMAGE.receive.count == 3 && !launches && !rolls && HP == 301);
    checkpoint = gSharedCustomSave;
    connected = 0;
    Multi_Disconnect();
    memset(&gSharedCustomSave, 0, sizeof(gSharedCustomSave));
    gSharedCustomSave = checkpoint;
    play.pauseCtx.state = 0;
    player.actor.colChkInfo.damage = 17;
    gSave.info.playerData.doubleDefense = 1;
    gloom = CFG_GLOOM_HEARTS_ONE;
    Multi_Update(&play);
    CHECK(HP == 293 && CAPACITY == 304 && launches == 1 && rolls == 1);
    CHECK(lastHit.type == 1 && lastHit.speed == 9.5f && lastHit.velocityY == 4.25f);
    CHECK(lastHit.yaw == 0x1234 && player.invincibilityTimer == 20 && player.actor.colChkInfo.damage == 17);
    Multi_Update(&play);
    CHECK(DAMAGE.receive.count == 2 && launches == 1 && rolls == 1);
    player.invincibilityTimer = 0;
    Multi_Update(&play);
    CHECK(HP == 288 && CAPACITY == 288 && launches == 2 && rolls == 2);
    CHECK(lastHit.type == 2 && lastHit.yaw == 0x2468 && player.invincibilityTimer == 12);
    player.invincibilityTimer = 0;
    Multi_Update(&play);
    CHECK(HP == 272 && CAPACITY == 272 && launches == 2 && rolls == 2);
    CHECK(!DAMAGE.receive.count && !DAMAGE.send.count && !DAMAGE.outgoing && WAL.walIndex == 7);

    gloom = 0;
    reconnect(100);
    play.pauseCtx.state = 1;
    for (int i = 0; i < ARRAY_COUNT(DAMAGE.receive.hits); ++i)
        replay(WAL.walIndex, 2, 'A', plain);
    replay(WAL.walIndex, 2, 'A', forces[0].eventId);
    u32 blocked = WAL.walIndex;
    replay(blocked, 2, 'A', hits[0].eventId);
    CHECK(WAL.walIndex == blocked && query.index == blocked);
    play.pauseCtx.state = 0;
    Multi_Update(&play);
    replay(blocked, 2, 'A', hits[0].eventId);
    CHECK(WAL.walIndex == blocked + 1);
    for (int i = 2; i < ARRAY_COUNT(DAMAGE.receive.hits); ++i)
    {
        HP = CAPACITY;
        Multi_Update(&play);
    }
    CHECK(DAMAGE.receive.count == 1 && launches == 2 && rolls == 2);
    Multi_Update(&play);
    CHECK(launches == 3 && rolls == 3 && lastHit.speed == 9.5f && lastHit.yaw == 0x369c);
    player.invincibilityTimer = 0;
    return 0;
}

static int checkSharedTraps(void)
{
    int traps[] = { TRAP_ICE, TRAP_FIRE, TRAP_SHOCK, TRAP_KNOCKBACK };
    sharedTraps = 1;
    gloom = 0;
    gSave.info.playerData.doubleDefense = 0;
    for (int mode = 0; mode < 2; ++mode)
    {
        knockback = mode;
        for (int i = 0; i < ARRAY_COUNT(traps); ++i)
        {
            memset(&DAMAGE, 0, sizeof(DAMAGE));
            int before = HP;
            gSharedCustomSave.traps[traps[i]] = 1;
            Play_UpdateTraps(&play);
            CHECK(!gSharedCustomSave.traps[traps[i]] && !g.sharedTrapActive);
            player.invincibilityTimer = 0;
            if (traps[i] != TRAP_KNOCKBACK)
            {
                Play_ApplyPlayerDamage(&play, &player, -1);
                CHECK(HP == before - 1);
            }
            CHECK(!DAMAGE.outgoing && !DAMAGE.send.count);
            PlayerHitParams attack = { 1, 4.f, 5.f, 0, 20 };
            Player_ApplyHitDamage(&play, &player, 1, &attack);
            CHECK(mode ? DAMAGE.send.count == 1 : DAMAGE.outgoing == 1);
            player.isBurning = 0;
            player.actionFunc = NULL;
            Play_UpdateTraps(&play);
            CHECK(!g.sharedTrapAction && !g.sharedTrapBurning);
            Play_ApplyPlayerDamage(&play, &player, -1);
            CHECK(mode ? DAMAGE.send.count == 2 : DAMAGE.outgoing == 2);
        }
    }
    sharedTraps = 0;
    gSharedCustomSave.traps[TRAP_FIRE] = 1;
    Play_UpdateTraps(&play);
    player.invincibilityTimer = 0;
    Play_ApplyPlayerDamage(&play, &player, -1);
    CHECK(DAMAGE.send.count == 3);

    sharedTraps = 1;
    gloom = CFG_GLOOM_HEARTS_EXACT;
    HP = 32;
    CAPACITY = 80;
    gSharedCustomSave.traps[TRAP_DRAIN] = 1;
    Play_UpdateTraps(&play);
    CHECK(HP == 1 && CAPACITY == 49 && DAMAGE.send.count == 3 && !DAMAGE.outgoing);
    return 0;
}

int main(void)
{
    play.actorCtx.actors[2].first = &player.actor;
    player.actor.id = ACTOR_PLAYER;
    player.actor.category = ACTORCAT_PLAYER;
    player.actor.world.pos.x = 101;
#if defined(GAME_MM)
    player.ageProperties = &age;
#endif
    CAPACITY = HP = 48;
    Play_ApplyPlayerDamage(&play, &player, -4);
    CHECK(HP == 44 && !DAMAGE.outgoing);
    enabled = 1;
    player.invincibilityTimer = 1;
    Play_ApplyPlayerDamage(&play, &player, -4);
    CHECK(HP == 44 && !DAMAGE.outgoing);
    player.invincibilityTimer = 0;
    Play_ApplyPlayerDamage(&play, &player, 4);
    CHECK(HP == 48 && !DAMAGE.outgoing);
    doubled = 1;
    gSave.info.playerData.doubleDefense = 1;
    CHECK(Play_ApplyPlayerDamage(&play, &player, -12));
    Multi_Update(&play);
    CHECK(HP == 36 && DAMAGE.outgoing == 12 && !sends);
    SharedCustomSave checkpoint = gSharedCustomSave;
    reconnect(0xabcdef01);
    CHECK(sends == 1 && positions == 1 && !DAMAGE.outgoing);
    CHECK(sent.wal.type == WAL_EVENT && (sent.eventId & MULTI_EVENT_DAMAGE) && (sent.eventId & 511) == 12);
    MultiPacketWalEventOut first = sent;
    Multi_Disconnect();
    gSharedCustomSave = checkpoint;
    reconnect(4321);
    CHECK(sent.eventId == first.eventId && sent.wal.token == first.wal.token);
    int beforeRetry = sends;
    for (int i = 0; i < TTL_RESEND; ++i)
        Multi_Update(&play);
    CHECK(sends == beforeRetry);
    Multi_Update(&play);
    CHECK(sends == beforeRetry + 1 && sent.eventId == first.eventId && sent.wal.token == first.wal.token);
    Multi_SendEvent(MULTI_EVENT_BOSS(1));
    CHECK(sent.eventId == MULTI_EVENT_BOSS(1) && WAL.sendBufferSize);
    ack(sent.wal.token);
    CHECK(!WAL.sendBufferSize && DAMAGE.eventId == first.eventId);

    connected = 0;
    Multi_Update(&play);
    CHECK(!gComboCtx.isMultiConnected && DAMAGE.eventId == first.eventId);
    reconnect(12345);
    CHECK(sent.eventId == first.eventId && sent.wal.token == first.wal.token);
    Play_ApplyPlayerDamage(&play, &player, -12);
    CHECK(HP == 24 && DAMAGE.outgoing == 12);
    ack(first.wal.token);
    CHECK(sent.eventId != first.eventId && (sent.eventId & 511) == 12);
    MultiPacketWalEventOut second = sent;
    ack(second.wal.token);
    CHECK(!DAMAGE.eventId && !DAMAGE.outgoing);
    replay(0, Multi_WorldID(), 0, first.eventId);
    CHECK(WAL.walIndex == 1 && HP == 24 && !sounds);

    connected = 0;
    Multi_Update(&play);
    reconnect(5555);
    CHECK(query.index == 1);
    doubled = 0;
    play.pauseCtx.state = 1;
    replay(1, 2, 'A', first.eventId);
    replay(1, 2, 'A', first.eventId);
    replay(2, 2, 'A', second.eventId);
    CHECK(query.index == 3 && DAMAGE.incoming == 24 && HP == 24);
    connected = 0;
    Multi_Update(&play);
    checkpoint = gSharedCustomSave;
    memset(&gSharedCustomSave, 0, sizeof(gSharedCustomSave));
    gSharedCustomSave = checkpoint;
    play.pauseCtx.state = 0;
    safe = 0;
    Multi_Update(&play);
    CHECK(HP == 24 && DAMAGE.incoming == 24);
    safe = 1;
    Multi_Update(&play);
    CHECK(!HP && sounds == 1 && !DAMAGE.incoming && !DAMAGE.outgoing);

    HP = 48;
    reconnect(7777);
    CHECK(query.index == 3);
    replay(2, 2, 'A', second.eventId);
    CHECK(HP == 48 && sounds == 1);
    replay(3, Multi_WorldID(), 'B', first.eventId);
    CHECK(HP == 36 && sounds == 2);
    replay(4, 2, 'A', MULTI_EVENT_DAMAGE | 321);
    replay(5, 2, 'A', MULTI_EVENT_BOSS(1));
    enabled = 0;
    replay(6, 2, 'A', second.eventId);
    CHECK(query.index == 7 && HP == 36 && !DAMAGE.incoming);
    enabled = 1;
    CHECK(!Play_ApplyPlayerDamage(&play, &player, -100));
    Multi_Update(&play);
    CHECK(!HP && (sent.eventId & 511) == 36);
    replay(7, 2, 'A', second.eventId);
    CHECK(DAMAGE.incoming == 12);
    HP = 48;
    Multi_Update(&play);
    CHECK(HP == 36 && !DAMAGE.incoming && !DAMAGE.outgoing);
    CHECK(CAPACITY == 48);
    ack(sent.wal.token);
    Multi_Disconnect();
    multiplayer = 0;
    enabled = 0;
    gloom = CFG_GLOOM_HEARTS_ONE;
    gSave.info.playerData.doubleDefense = 0;
    CAPACITY = HP = 96;
    player.invincibilityTimer = 1;
    Play_ApplyPlayerDamage(&play, &player, -32);
    CHECK(CAPACITY == 96 && HP == 96);
    player.invincibilityTimer = 0;
    Play_ApplyPlayerDamage(&play, &player, -32);
    CHECK(CAPACITY == 80 && HP == 64 && !DAMAGE.outgoing);
    Play_ApplyPlayerDamage(&play, &player, 32);
    CHECK(CAPACITY == 80 && HP == 80);
    Play_ApplyPlayerDamage(&play, &player, -4);
    CHECK(CAPACITY == 64 && HP == 64);
    gloom = CFG_GLOOM_HEARTS_DAMAGE;
    gSave.info.playerData.doubleDefense = 1;
    Play_ApplyPlayerDamage(&play, &player, -32);
    CHECK(CAPACITY == 48 && HP == 48);
    Play_ApplyPlayerDamage(&play, &player, -34);
    CHECK(CAPACITY == 16 && HP == 16);
    Play_ApplyPlayerDamage(&play, &player, -4);
    CHECK(CAPACITY == 16 && HP == 14);
    CHECK(!Play_ApplyPlayerDamage(&play, &player, -100));
    CHECK(CAPACITY == 16 && HP == 0);
    HP = 48;
    Player_ClampHealth();
    CHECK(HP == 16);

    multiplayer = 1;
    enabled = 1;
    gSave.info.playerData.doubleDefense = 0;
    connected = 0;
    Multi_Update(&play);
    CAPACITY = HP = 160;
    Play_ApplyPlayerDamage(&play, &player, -4);
    Play_ApplyPlayerDamage(&play, &player, -17);
    CHECK(CAPACITY == 112 && HP == 112 && DAMAGE.outgoing == 21);
    reconnect(2468);
    CHECK((sent.eventId & 511) == 21);
    ack(sent.wal.token);
    play.pauseCtx.state = 1;
    replay(8, 2, 'A', sent.eventId);
    replay(8, 2, 'A', sent.eventId);
    CHECK(DAMAGE.incoming == 21 && DAMAGE.incomingGloom == 3);
    checkpoint = gSharedCustomSave;
    Multi_Disconnect();
    gSharedCustomSave = checkpoint;
    play.pauseCtx.state = 0;
    Multi_Update(&play);
    CHECK(HP == 64 && CAPACITY == 64 && !DAMAGE.incoming && !DAMAGE.incomingGloom && !DAMAGE.outgoing);

    reconnect(8080);
    gloom = CFG_GLOOM_HEARTS_ONE;
    Play_ApplyPlayerDamage(&play, &player, -4);
    Multi_Update(&play);
    CHECK(HP == 48 && CAPACITY == 48 && (sent.eventId & 511) == 4);
    int beforeFlush = sends;
    u32 pending = sent.wal.token;
    CHECK(!Play_ApplyPlayerDamage(&play, &player, -96));
    CHECK(DAMAGE.outgoing == 48 && DAMAGE.eventId);
    Multi_FlushDamage();
    CHECK(sends == beforeFlush + 2 && sent.wal.token != pending && (sent.eventId & 511) == 48);
    CHECK(!DAMAGE.eventId && !DAMAGE.outgoing);
    CHECK(!checkExactGloom());
    CHECK(!checkKnockback());
    CHECK(!checkSharedTraps());
    return 0;
}
