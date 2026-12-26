#include <combo.h>
#include <combo/actor_ovl.h>
#include <combo/oot_gameplay_memory.h>

typedef struct EnemyArenaNode EnemyArenaNode;
struct EnemyArenaNode
{
    u16 magic;
    u16 isFree;
    u32 size;
    EnemyArenaNode* next;
    EnemyArenaNode* previous;
    const char* file;
    s32 line;
    u32 thread;
    void* owner;
    u64 time;
    u8 padding[8];
};
typedef struct
{
    EnemyArenaNode* head;
    void* start;
    u32 size;
    u32 failures;
} EnemyArena;
_Static_assert(sizeof(EnemyArenaNode) == 48, "Native OoT arena node");
_Static_assert(sizeof(EnemyArena) == 16, "Native OoT arena");

#ifndef EnemyArenaExtensionBase
#define EnemyArenaExtensionBase 0x80480000u
#endif
#define ENEMY_ARENA_EXTENSION_SIZE OOT_GAMEPLAY_ARENA_BYTES
_Static_assert(0x80480000u + ENEMY_ARENA_EXTENSION_SIZE == OOT_GAMEPLAY_CUSTOM_BASE, "OoT arena and gameplay pool boundary");
_Static_assert(OOT_GAMEPLAY_CUSTOM_BASE + OOT_GAMEPLAY_CUSTOM_RESERVE <= 0x80600000u, "OoT audio heap boundary");
#ifndef EnemyGameplayEffects
#define EnemyGameplayEffects ((const u32 (*)[7])0x800e7c40u)
#endif
#ifndef EnemyArenaNative
#define EnemyArenaNative ((EnemyArena*)0x8011bef0u)
#endif
#ifndef EnemyArenaOriginalInit
#define EnemyArenaOriginalInit ((void (*)(void*, u32))0x80066d6cu)
#endif
#ifndef EnemyArenaBlockInit
#define EnemyArenaBlockInit ((void (*)(EnemyArena*, void*, s32))0x800cdd90u)
#endif
#ifndef EnemyArenaFramebufferEnd
#define EnemyArenaFramebufferEnd ((void* (*)(void))0x800a4400u)
#endif
#ifndef EnemyArenaPayloadEnd
extern u8 __combo_payload_end[];
#define EnemyArenaPayloadEnd ((u32)__combo_payload_end)
#endif
#ifndef EnemyArenaMemorySize
#define EnemyArenaMemorySize (*(volatile u32*)0x80000318u)
#endif

static u32 sEnemyArenaEnabled __attribute__((section(".data"))) = 0;
EXPORT_SYMBOL(ENEMY_NATIVE_ARENA_OOT_ENABLE, sEnemyArenaEnabled);
static u32 sEnemyArenaBytes;
EXPORT_SYMBOL(ENEMY_NATIVE_ARENA_OOT_BYTES, sEnemyArenaBytes);

_Static_assert(OOT_RECLAIM_ARENA_OVERHEAD == 2 * sizeof(EnemyArenaNode), "Reclaimed arena overhead");
static EnemyArenaNode* enemyArenaAppend(EnemyArena* arena, EnemyArenaNode* tail, u32 base, u32 bytes)
{
    EnemyArena extra;
    EnemyArenaNode* barrier = (EnemyArenaNode*)base;
    if ((base & 15) || (bytes & 15) || bytes < 2 * sizeof(*barrier) + 16)
        return NULL;
    memset(barrier, 0, sizeof(*barrier));
    EnemyArenaBlockInit(&extra, barrier + 1, bytes - sizeof(*barrier));
    if (extra.head != barrier + 1 || extra.head->magic != 0x7373 || !extra.head->isFree ||
        extra.head->size != bytes - 2 * sizeof(*barrier) || extra.head->next || extra.head->previous)
        return NULL;
    barrier->magic = 0x7373;
    barrier->previous = tail;
    barrier->next = extra.head;
    barrier->owner = arena;
    extra.head->previous = barrier;
    tail->next = barrier;
    arena->size += bytes;
    return extra.head;
}

static void enemyArenaInit(void* start, u32 size)
{
    EnemyArena* arena = EnemyArenaNative;
    EnemyArenaNode* tail;
    EnemyArenaNode* previous = NULL;
    u32 begin, end, payloadEnd, highStart, arenaBytes;
    sEnemyArenaBytes = 0;
    EnemyArenaOriginalInit(start, size);
    payloadEnd = EnemyArenaPayloadEnd;
    if (EnemyArenaMemorySize < 0x800000u ||
        (u32)EnemyArenaFramebufferEnd() > PAYLOAD_RAM ||
        payloadEnd < PAYLOAD_RAM || payloadEnd > PAYLOAD_RAM + PAYLOAD_SIZE)
        return;
    begin = (u32)arena->start;
    if (!begin || size > 0x400000u || begin >= PAYLOAD_RAM ||
        arena->size > PAYLOAD_RAM - begin)
        return;
    end = begin + arena->size;
    tail = arena->head;
    for (u32 count = 0;; ++count)
    {
        u32 address = (u32)tail;
        if (count >= 4096 || !tail || address < begin || address > end ||
            sizeof(*tail) > end - address || tail->magic != 0x7373 ||
            tail->previous != previous || tail->size > end - address - sizeof(*tail))
            return;
        if (!tail->next)
            break;
        previous = tail;
        tail = tail->next;
    }

    if (begin >= OOT_AUDIO_RECLAIM_END)
    {
        EnemyArenaNode* reclaimed = enemyArenaAppend(arena, tail, OOT_AUDIO_RECLAIM_BASE, OOT_AUDIO_RECLAIM_SIZE);
        if (reclaimed)
        {
            tail = reclaimed;
            sEnemyArenaBytes = OOT_AUDIO_RECLAIM_SIZE;
        }
    }

    if (sEnemyArenaEnabled != 1)
        return;
    highStart = MAX(EnemyArenaExtensionBase, ALIGN16(payloadEnd));
    if (highStart > EnemyArenaExtensionBase && sEnemyArenaBytes != OOT_AUDIO_RECLAIM_SIZE)
        return;
    arenaBytes = ENEMY_ARENA_EXTENSION_SIZE - (highStart - EnemyArenaExtensionBase);
    if (!enemyArenaAppend(arena, tail, highStart, arenaBytes))
        return;
    sEnemyArenaBytes += arenaBytes;
}
PATCH_CALL(0x8009ade8, enemyArenaInit);
ALIGNED(16) static const u32 kEnemyArenaOotV1[] = {
    0x45415231,
    3,
    EnemyArenaExtensionBase,
    ENEMY_ARENA_EXTENSION_SIZE,
    0x8009ade8,
    (u32)enemyArenaInit,
    OOT_AUDIO_RECLAIM_BASE,
    OOT_AUDIO_RECLAIM_END,
    PAYLOAD_SIZE,
    OOT_RECLAIM_ARENA_OVERHEAD,
};
EXPORT_SYMBOL(ENEMY_NATIVE_ARENA_OOT_V1, kEnemyArenaOotV1);

int comboEnemyOotHeadroomEnabled(void)
{
    return sEnemyArenaEnabled == 1;
}

u32 comboEnemyOotGameplayReserve(void)
{
    static const u16 sizes[][2] = {

    { 0x5, 316 },
    { 0x10, 504 },
    { 0x16, 592 },
    { 0x17, 396 },
    { 0x18, 712 },
    { 0x1f, 404 },
    { 0x20, 796 },
    { 0x21, 580 },
    { 0x22, 508 },
    { 0x31, 320 },
    { 0x32, 492 },
    { 0x36, 320 },
    { 0x53, 320 },
    { 0x57, 444 },
    { 0x66, 520 },
    { 0x8b, 400 },
    { 0x8c, 1524 },
    { 0x9e, 356 },
    { 0x9f, 412 },
    { 0xda, 468 },
    { 0xee, 508 },
    { 0xf0, 428 },
    { 0xf4, 340 },
    { 0x10a, 348 },
    { 0x10b, 348 },
    { 0x10c, 348 },
    { 0x13b, 11900 },
    { 0x17e, 368 },
    { 0x18a, 320 },
    { 0x18b, 328 },
    { 0x198, 320 },
    { 0x199, 320 },
    { 0x1cb, 320 },

    };
    const u32 (*effects)[7] = EnemyGameplayEffects;
    u32 used = 0;
    if (!comboEnemyOotHeadroomEnabled())
        return OOT_GAMEPLAY_CONTIGUOUS_RESERVE;
    for (u32 i = 0; i < ARRAY_COUNT(sizes); ++i)
    {
        ActorOvl* ovl = &gActorOvl[sizes[i][0]];
        if (ovl->data && ovl->vramStart && !(ovl->type & 1))
            used += ((ovl->vramEnd - ovl->vramStart + 15) & ~15u) + 48;
    }
    if (gPlay)
    {
        if (gPlay->actorCtx.absoluteSpace)
            used += 0x24e0 + 48;
        for (u32 category = 0; category < 12; ++category)
        {
            Actor* actor = gPlay->actorCtx.actors[category].first;
            for (u32 n = 0; actor && n < 201; ++n, actor = actor->next)
            {
                u32 low = 0, high = ARRAY_COUNT(sizes);
                while (low < high)
                {
                    u32 mid = (low + high) / 2;
                    if ((u16)actor->id > sizes[mid][0])
                        low = mid + 1;
                    else
                        high = mid;
                }
                if (low < ARRAY_COUNT(sizes) && actor->id == sizes[low][0])
                    used += ((sizes[low][1] + 15) & ~15u) + 48;
            }
        }
    }
    for (u32 i = 0; i < 37; ++i)
        if (effects[i][4] && effects[i][2])
            used += ((effects[i][3] - effects[i][2] + 15) & ~15u) + 48;
    return MAX(OOT_GAMEPLAY_FRAGMENT_RESERVE,
        OOT_GAMEPLAY_NATIVE_RESERVE - MIN(used, OOT_GAMEPLAY_NATIVE_RESERVE));
}

ALIGNED(16) static const u32 kGameplayReserveOotV1[] = {
    0x47504d31,
    1,
    OOT_GAMEPLAY_NATIVE_RESERVE,
    OOT_GAMEPLAY_CUSTOM_RESERVE,
    OOT_GAMEPLAY_FRAGMENT_RESERVE,
    OOT_GAMEPLAY_CONTIGUOUS_RESERVE,
    OOT_GAMEPLAY_ACTOR_SLOTS,
    OOT_GAMEPLAY_CUSTOM_BASE,
};
EXPORT_SYMBOL(ENEMY_GAMEPLAY_RESERVE_OOT_V1, kGameplayReserveOotV1);
