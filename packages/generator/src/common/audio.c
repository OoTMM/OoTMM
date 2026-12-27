#include <combo.h>
#include <combo/audio.h>
#include <combo/context.h>
#include <combo/dungeon.h>
#include <combo/entrance.h>
#include <combo/dma.h>
#include <combo/io.h>
#include <combo/global.h>
#include <combo/custom.h>
#if defined(GAME_MM)
#include <combo/mm/sequence.h>
#endif

#if defined(GAME_OOT)
# define MUSIC_NAMES_OFFSET 0
#else
# define MUSIC_NAMES_OFFSET 256
#endif

#if defined(GAME_OOT)
# define CUSTOM_SEQ_BANKS_NATIVE_VROM       CUSTOM_SEQ_BANKS_OOT_VROM
# define CUSTOM_SEQ_BANKS_FOREIGN_VROM      CUSTOM_SEQ_BANKS_MM_VROM
# define CUSTOM_SEQ_TABLE_NATIVE_VROM       CUSTOM_SEQ_TABLE_OOT_VROM
# define CUSTOM_SEQ_TABLE_FOREIGN_VROM      CUSTOM_SEQ_TABLE_MM_VROM
# define CUSTOM_AUDIO_TABLE_NATIVE_VROM     CUSTOM_AUDIO_TABLE_OOT_VROM
# define CUSTOM_AUDIO_TABLE_FOREIGN_VROM    CUSTOM_AUDIO_TABLE_MM_VROM
# define CUSTOM_BANK_TABLE_NATIVE_VROM      CUSTOM_BANK_TABLE_OOT_VROM
# define CUSTOM_BANK_TABLE_FOREIGN_VROM     CUSTOM_BANK_TABLE_MM_VROM
#endif

#if defined(GAME_MM)
# define CUSTOM_SEQ_BANKS_NATIVE_VROM       CUSTOM_SEQ_BANKS_MM_VROM
# define CUSTOM_SEQ_BANKS_FOREIGN_VROM      CUSTOM_SEQ_BANKS_OOT_VROM
# define CUSTOM_SEQ_TABLE_NATIVE_VROM       CUSTOM_SEQ_TABLE_MM_VROM
# define CUSTOM_SEQ_TABLE_FOREIGN_VROM      CUSTOM_SEQ_TABLE_OOT_VROM
# define CUSTOM_AUDIO_TABLE_NATIVE_VROM     CUSTOM_AUDIO_TABLE_MM_VROM
# define CUSTOM_AUDIO_TABLE_FOREIGN_VROM    CUSTOM_AUDIO_TABLE_OOT_VROM
# define CUSTOM_BANK_TABLE_NATIVE_VROM      CUSTOM_BANK_TABLE_MM_VROM
# define CUSTOM_BANK_TABLE_FOREIGN_VROM     CUSTOM_BANK_TABLE_OOT_VROM
#endif

static u8 sMusicCustom;
EXPORT_SYMBOL(MUSIC_CUSTOM, sMusicCustom);
static u8 sDisplayMusicNames;
EXPORT_SYMBOL(MUSIC_NAMES, sDisplayMusicNames);
ALIGNED(16) static char sAudioNameBuffer[49];
static u8 sAudioNameTTL;
static u16 sAudioNameSeq = 0xffff;

typedef struct
{
    AudioTable* seq;
    AudioTable* bank;
    AudioTable* audio;
    u8*         seqBanks;
}
CustomAudioTables;

CustomAudioTables gCustomAudioTables;

#define SEQ_BANK_LIST_OFFSET(id) (256 * sizeof(u16) + (id) * 2)

u8 gAudioLoadStatusSeq[0x100];
u8 gAudioLoadStatusFont[0xf0];
extern u8 gAudioLoadStatusFontSample[0x30];

void AudioHeap_ResetLoadStatus(void)
{
    for (int i = 0; i < ARRAY_COUNT(gAudioLoadStatusSeq); ++i)
    {
        if (gAudioLoadStatusSeq[i] != 5)
            gAudioLoadStatusSeq[i] = 0;
    }

    for (int i = 0; i < ARRAY_COUNT(gAudioLoadStatusFont); ++i)
    {
        if (gAudioLoadStatusFont[i] != 5)
            gAudioLoadStatusFont[i] = 0;
    }

    for (int i = 0; i < ARRAY_COUNT(gAudioLoadStatusFontSample); ++i)
    {
        if (gAudioLoadStatusFontSample[i] != 5)
            gAudioLoadStatusFontSample[i] = 0;
    }
}

void AudioLoad_SetFontLoadStatus(int fontId, int status)
{
    if (fontId != 0xff && gAudioLoadStatusFont[fontId] != 5)
        gAudioLoadStatusFont[fontId] = (u8)status;
}

void AudioLoad_SetSeqLoadStatus(int seqId, int status)
{
    if (seqId != 0xff && gAudioLoadStatusSeq[seqId] != 5)
        gAudioLoadStatusSeq[seqId] = (u8)status;
}

static AudioTable* allocTable(int count)
{
    AudioTable* table;

    table = malloc(sizeof(AudioTableHeader) + count * sizeof(AudioTableEntry));
    memset(table, 0, sizeof(AudioTableHeader) + count * sizeof(AudioTableEntry));
    table->header.count = count;

    return table;
}

static u8 foreignSampleTable(u8 sampleTableId)
{
    if (sampleTableId == 0xff)
        return 0xff;
    return sampleTableId ^ 8;
}

static u8 customSampleTable(u8 sampleTableId)
{
    if (sampleTableId == 0xff)
        return 0xff;

#if defined(GAME_MM)
    sampleTableId ^= 0x08;
#endif

    return sampleTableId;
}

static u8 foreignBank(u8 bankId)
{
    if (bankId < 2)
        return bankId;
    if (bankId >= 0x60)
        return bankId;
    if (bankId >= 0x30)
        return bankId - 0x30;
    else
        return bankId + 0x30;
}

int EnemyAudio_Init(AudioTableEntry* sequence);

static void resolveAudioTable(AudioTable* table, const DmaEntry* files, u32 count)
{
    for (int i = 0; i < table->header.count; ++i)
    {
        AudioTableEntry* e = &table->entries[i];
        u32 addr = e->romAddr;
        if (addr < VROM_CUSTOM_OFFSET || (!e->size && table != gCustomAudioTables.seq))
            continue;
        for (u32 j = 0; j < count; ++j)
        {
            const DmaEntry* file = &files[j];
            if (addr == file->vstart || (addr > file->vstart && addr < file->vend))
            {
                e->romAddr = file->pstart + (addr - file->vstart);
                break;
            }
        }
    }
}

static void resolveCustomAudio(void)
{
    ALIGNED(16) DmaEntry files[16];
    u32 addr = IO_ReadPhysU32(COMBO_META_ROM + 0x00);
    u32 count = IO_ReadPhysU32(COMBO_META_ROM + 0x04);

    while (count)
    {
        u32 n = count < ARRAY_COUNT(files) ? count : ARRAY_COUNT(files);
        DMARomToRam(addr | PI_DOM1_ADDR2, files, n * sizeof(DmaEntry));
        resolveAudioTable(gCustomAudioTables.seq, files, n);
        resolveAudioTable(gCustomAudioTables.bank, files, n);
        resolveAudioTable(gCustomAudioTables.audio, files, n);
        addr += n * sizeof(DmaEntry);
        count -= n;
    }
}

void AudioCustom_Init(void)
{
    AudioTableEntry* e;
    ALIGNED(16) u8 banks[0x80];
    u16* tmp;
    int foreignEnemyAudio;

    /* Init the tables */
    gCustomAudioTables.seq = allocTable(0x100);
    gCustomAudioTables.bank = allocTable(0xf0);
    gCustomAudioTables.audio = allocTable(0x10);
    u8* seqBanks = malloc(256 * 4 + 16);
    memset(seqBanks, 0, 256 * 4 + 16);
    gCustomAudioTables.seqBanks = seqBanks;

    /* Load the tables */
    LoadFile(gCustomAudioTables.seq->entries + 0x00, CUSTOM_SEQ_TABLE_NATIVE_VROM, 0x80 * sizeof(AudioTableEntry));
    LoadFile(gCustomAudioTables.seq->entries + 0x80, CUSTOM_SEQ_TABLE_FOREIGN_VROM, 0x80 * sizeof(AudioTableEntry));
    LoadFile(gCustomAudioTables.bank->entries + 0x00, CUSTOM_BANK_TABLE_NATIVE_VROM, 0x30 * sizeof(AudioTableEntry));
    LoadFile(gCustomAudioTables.bank->entries + 0x30, CUSTOM_BANK_TABLE_FOREIGN_VROM, 0x30 * sizeof(AudioTableEntry));
    LoadFile(gCustomAudioTables.bank->entries + 0x60, CUSTOM_BANK_TABLE_CUSTOM_VROM, (0xf0 - 0x60) * sizeof(AudioTableEntry));
    LoadFile(gCustomAudioTables.audio->entries + 0, CUSTOM_AUDIO_TABLE_NATIVE_VROM, 8 * sizeof(AudioTableEntry));
    LoadFile(gCustomAudioTables.audio->entries + 8, CUSTOM_AUDIO_TABLE_FOREIGN_VROM, 8 * sizeof(AudioTableEntry));

    gCustomAudioTables.seq->entries[FANFARE_MASK].cachePolicy =
        gCustomAudioTables.seq->entries[FANFARE_MAJOR].cachePolicy;

    /* Fix foreign audio tables */
    for (int i = 0; i < 8; ++i)
    {
        e = gCustomAudioTables.audio->entries + 8 + i;
        if (e->medium && !e->size)
        {
            /* Alias */
            e->romAddr += 8;
        }
    }

    /* Foreign banks need to point to their correct audiotable */
    for (int i = 0; i < 0x30; ++i)
    {
        e = gCustomAudioTables.bank->entries + 0x30 + i;
        if (e->medium)
        {
            e->data[0] = foreignSampleTable(e->data[0]);
            e->data[1] = foreignSampleTable(e->data[1]);
        }
    }

    for (int i = 0; i < (0xf0 - 0x60); ++i)
    {
        e = gCustomAudioTables.bank->entries + 0x60 + i;
        if (e->medium)
        {
            e->data[0] = customSampleTable(e->data[0]);
            e->data[1] = customSampleTable(e->data[1]);
        }
    }

    foreignEnemyAudio = EnemyAudio_Init(gCustomAudioTables.seq->entries);
    resolveCustomAudio();

    /* Build the custom bank table */
    for (int i = 0; i < 256; ++i)
    {
        tmp = (u16*)(seqBanks + i * 2);
        *tmp = SEQ_BANK_LIST_OFFSET(i);
    }

    /* Load native banks */
    LoadFile(banks, CUSTOM_SEQ_BANKS_NATIVE_VROM, 0x80);
    for (int i = 0; i < 0x80; ++i)
    {
        seqBanks[SEQ_BANK_LIST_OFFSET(i)] = 1;
        seqBanks[SEQ_BANK_LIST_OFFSET(i) + 1] = banks[i];
    }

    /* Load foreign banks */
    LoadFile(banks, CUSTOM_SEQ_BANKS_FOREIGN_VROM, 0x80);
    for (int i = 0; i < 0x80; ++i)
    {
        seqBanks[SEQ_BANK_LIST_OFFSET(0x80 + i)] = 1;
        seqBanks[SEQ_BANK_LIST_OFFSET(0x80 + i) + 1] = foreignBank(banks[i]);
    }

    /* Sequence 0 is special */
    tmp = (u16*)(seqBanks + 0x00 * 2);
    *tmp = 1024;
    seqBanks[1024] = 2;
    seqBanks[1025] = 1;
    seqBanks[1026] = 0;
    if (foreignEnemyAudio)
    {
        seqBanks[1024] = 4;
        seqBanks[1025] = 0x31;
        seqBanks[1026] = 0x30;
        seqBanks[1027] = 1;
        seqBanks[1028] = 0;
    }
}

#define MUSIC_FINAL_HOURS 30
static const u8 kHomeMusic[] = {
    [MUSIC_FINAL_HOURS] = MASK_FOREIGN_BGM | NA_BGM_MM_FINAL_HOURS,
    [DUNGEONID_DEKU_TREE] = 0x1c,
    [DUNGEONID_DODONGOS_CAVERN] = 0x18,
    [DUNGEONID_JABU_JABU] = 0x26,
    [DUNGEONID_TEMPLE_FOREST] = 0x2c,
    [DUNGEONID_TEMPLE_FIRE] = 0x2a,
    [DUNGEONID_TEMPLE_WATER] = 0x5c,
    [DUNGEONID_TEMPLE_SHADOW] = 0x5b,
    [DUNGEONID_TEMPLE_SPIRIT] = 0x3f,
    [DUNGEONID_TEMPLE_WOODFALL] = 0x80 | 0x1c,
    [DUNGEONID_TEMPLE_SNOWHEAD] = 0x80 | 0x65,
    [DUNGEONID_TEMPLE_GREAT_BAY] = 0x80 | 0x66,
    [DUNGEONID_TEMPLE_STONE_TOWER_INVERTED] = 0x80 | 0x07,
    [DUNGEONID_TEMPLE_STONE_TOWER] = 0x80 | 0x06,
    [DUNGEONID_SPIDER_HOUSE_SWAMP] = 0x80 | 0x3b,
    [DUNGEONID_SPIDER_HOUSE_OCEAN] = 0x80 | 0x3b,
    [DUNGEONID_BOTTOM_OF_THE_WELL] = 0x5b,
    [DUNGEONID_ICE_CAVERN] = 0x58,
    [DUNGEONID_GERUDO_TRAINING_GROUNDS] = 0x70,
    [DUNGEONID_BENEATH_THE_WELL] = 0x80 | 0x3b,
    [DUNGEONID_IKANA_CASTLE] = 0x80 | 0x6f,
    [DUNGEONID_SECRET_SHRINE] = 0x80 | 0x3b,
    [DUNGEONID_GANON_CASTLE] = 0x63,
    [DUNGEONID_GANON_TOWER] = 0x2e,
};

#if defined(GAME_OOT)
# define MAIN_PLAYER ((u8*)(0x80125630 + 0x3530))
# define AUDIO_THREAD_PRI 12
# define GRAPH_THREAD_PRI 11
# define ROOM_AUDIO
# define FONT_CACHE ((AudioPersistentCache*)(0x80125630 + 0x2b30))
# define POP_CACHE 0x800b3a70
# define INIT_SEQUENCE 0x800b7694
# define SET_LAYER 0x800bec98
# define SET_INSTRUMENT 0x800c0558
# define GET_INSTRUMENT 0x800c04e4
# define GET_TUNED_SAMPLE 0x800bca1c
# define START_LAYER_NOTE 0x800bf524
# define CHANNEL_OFFSET 0
# define LAYER_OFFSET 0
# define NATIVE_GAME_BIT 0
#else
# define MAIN_PLAYER ((u8*)(0x80200c70 + 0x4460))
# define AUDIO_THREAD_PRI 11
# define GRAPH_THREAD_PRI 9
# define ROOM_AUDIO __attribute__((section(".room_audio")))
# define FONT_CACHE ((AudioPersistentCache*)(0x80200c70 + 0x2b60))
# define POP_CACHE 0x8018b7bc
# define INIT_SEQUENCE 0x8018fad0
# define SET_LAYER 0x80197880
# define SET_INSTRUMENT 0x80199198
# define GET_INSTRUMENT 0x80199124
# define GET_TUNED_SAMPLE 0x801954cc
# define START_LAYER_NOTE 0x8019815c
# define CHANNEL_OFFSET 4
# define LAYER_OFFSET 16
# define NATIVE_GAME_BIT 0x80
#endif

typedef struct
{
    u32 count;
    u8 pool[0x10];
    struct
    {
        u32 addr;
        u32 size;
        s16 type;
        s16 id;
    } entries[16];
}
AudioPersistentCache;

static void Audio_PopFanfareCache(int table)
{
    if (table == 1 && FONT_CACHE->count)
    {
        int font = FONT_CACHE->entries[FONT_CACHE->count - 1].id;
        u8* sub = MAIN_PLAYER + SEQ_PLAYER_BGM_SUB * 0x160;
        if (((MAIN_PLAYER[0] & 0x80) && MAIN_PLAYER[5] == font) ||
            ((sub[0] & 0x80) && sub[5] == font))
            return;
    }
    ((void (*)(int))POP_CACHE)(table);
}

#if defined(GAME_OOT)
PATCH_CALL(0x800baefc, Audio_PopFanfareCache);
#else
PATCH_CALL(0x80193684, Audio_PopFanfareCache);
#endif

typedef struct
{
    u32 pc;
    u32 stack[4];
    u8 loops[4];
    u8 depth;
    s8 value;
}
RoomScript;

typedef struct
{
    RoomScript script;
    u8 flags[8];
    u16 delays[7];
    f32 pitch[4];
}
RoomLayer;

typedef struct
{
    RoomScript script;
    u8 flags[16];
    u16 params[12];
    f32 volume[5];
    u32 tableOffset;
    s8 io[8];
    RoomLayer layers[4];
}
RoomChannel;

typedef struct
{
    RoomScript script;
    u16 tempo[5];
    u8 policy[2];
    f32 volume[4];
    u32 counter;
    s8 io[8];
    RoomChannel channels[16];
    u32 pcmOffset;
}
RoomPlayback;

_Static_assert(sizeof(RoomPlayback) <= 0x1800, "Room music handoff overlaps the game switch stack");

#if defined(GAME_OOT)
static RoomPlayback sPlayback;
static RoomPlayback* const sRoomPlayback = &sPlayback;
#else
static RoomPlayback* sRoomPlayback;
#endif

static int sMusicHome = -1;
static int sSavedHome = -1;
static u8 sRoomSequence;
static u8 sSceneSequence;

#define ROOM_SEQUENCE_PROXY 0x1c

static int RoomFinalHours(int home)
{
    return home >= 0 && home < ARRAY_COUNT(kHomeMusic) &&
        (kHomeMusic[home] & MASK_FOREIGN_BGM) && gMmSave.day == 3 && gMmSave.time < 0x4000;
}

enum
{
    BRIDGE_IDLE,
    BRIDGE_REQUEST,
    BRIDGE_RENDER,
    BRIDGE_READY,
    BRIDGE_PLAY,
    BRIDGE_PRIME,
    BRIDGE_WAIT,
    BRIDGE_BLEND,
};

static volatile int sBridge;
static u32 sMusicDestination = ENTR_INVALID;
#define PCM_START ((u8*)ROOM_PCM_BASE + 0x10)
static u8* sPcm;
static u32 sWritten;
static u32 sQueued;
static int sLiveReady;

static s32 sBlendOffset;

void Audio_InitRoomMusic(void)
{
#if defined(GAME_MM)
    sRoomPlayback = malloc(sizeof(RoomPlayback));
#endif
    const RoomPlayback* src = (const RoomPlayback*)ROOM_MUSIC_HANDOFF;
    if (gComboCtx.musicBuffered)
    {
        sPcm = PCM_START + src->pcmOffset;
        sBridge = BRIDGE_PLAY;
    }
    if (gComboCtx.musicDungeon && sRoomPlayback && src->counter && src->script.pc)
    {
        memcpy(sRoomPlayback, src, sizeof(RoomPlayback));
        sSavedHome = gComboCtx.musicDungeon - 1;
    }
    gComboCtx.musicDungeon = 0;
}

ROOM_AUDIO int Audio_RoomMusicPlaying(void)
{
    return sMusicHome >= 0 && gSaveContext.seqId == sSceneSequence &&
        (MAIN_PLAYER[0] & 0x80) && MAIN_PLAYER[4] == sRoomSequence;
}

ROOM_AUDIO void Audio_SetRoomMusic(PlayState* play, int home)
{
    sMusicDestination = ENTR_INVALID;
    if (RoomFinalHours(home))
        home = MUSIC_FINAL_HOURS;
    if (home < 0 || home >= ARRAY_COUNT(kHomeMusic) || !kHomeMusic[home])
    {
        if (sMusicHome == MUSIC_FINAL_HOURS)
            gSaveContext.seqId = (u8)NA_BGM_DISABLED;
        sMusicHome = sSavedHome = -1;
        sRoomSequence = 0;
    }
    else
    {
        if (sMusicHome != home || !(MAIN_PLAYER[0] & 0x80))
            gSaveContext.seqId = 0xff;
        sMusicHome = home;
        sRoomSequence = kHomeMusic[home] ^ NATIVE_GAME_BIT;
        sSceneSequence = (sRoomSequence & MASK_FOREIGN_BGM) ? ROOM_SEQUENCE_PROXY : sRoomSequence;
        play->sceneSequences.seqId = sSceneSequence;
        if (sSavedHome != home || Audio_RoomMusicPlaying())
            sSavedHome = -1;
    }
#if defined(GAME_MM)
    u16* banks = (u16*)gCustomAudioTables.seqBanks;
    banks[ROOM_SEQUENCE_PROXY] = (sRoomSequence & MASK_FOREIGN_BGM) ?
        banks[sRoomSequence] : SEQ_BANK_LIST_OFFSET(ROOM_SEQUENCE_PROXY);
#endif
}

#if defined(GAME_OOT)
void Audio_FinalHours(PlayState* play)
{
    if (sMusicHome != MUSIC_FINAL_HOURS)
        Audio_SetRoomMusic(play, MUSIC_FINAL_HOURS);
    else if (Audio_GetActiveSeqId(SEQ_PLAYER_BGM_MAIN) == ROOM_SEQUENCE_PROXY &&
             (!(MAIN_PLAYER[0] & 0x80) || MAIN_PLAYER[4] == sRoomSequence))
        return;

    gSaveContext.seqId = sSceneSequence;
    Audio_PlaySequenceWithSeqPlayerIO(SEQ_PLAYER_BGM_MAIN, sSceneSequence, 2, 7, -1);
}
#endif

static ROOM_AUDIO void transferScript(RoomScript* saved, u8* live, int restore)
{
    u32 base = *(u32*)(MAIN_PLAYER + 0x18);
    RoomScript* dst = restore ? (RoomScript*)live : saved;
    RoomScript* src = restore ? saved : (RoomScript*)live;
    *dst = *src;
    if (!restore)
        base = -base;
    dst->pc += base;
    for (int i = 0; i < dst->depth && i < 4; ++i)
        dst->stack[i] += base;
}

static ROOM_AUDIO void transferField(void* saved, void* live, size_t size, int restore)
{
    if (restore)
        memcpy(live, saved, size);
    else
        memcpy(saved, live, size);
}

static ROOM_AUDIO void restoreHeldNote(u8* channel, u8* layer, int channelInst)
{
    int inst = layer[2] == 0xff ? channelInst : layer[2];
    u8* instrument;
    void* tuned;
    u8* sample;
    u32* loop;

    if (sBridge < BRIDGE_PLAY || (layer[0] & 0x28) != 8)
        return;
    if (layer[2] == 0xff && !(channel[0] & 8))
        return;
    if (inst < 2 || inst >= 128)
        return;
    instrument = layer[2] == 0xff ? *(u8**)(channel + 0x48 + CHANNEL_OFFSET)
                                 : *(u8**)(layer + 0x48 + LAYER_OFFSET);
    if (!instrument)
        return;
    tuned = ((void* (*)(void*, int))GET_TUNED_SAMPLE)(instrument, layer[4]);
    sample = *(u8**)tuned;
    if (!sample || !(sample[0] & 1))
        return;
    loop = *(u32**)(sample + 8);
    if (!loop || !loop[2])
        return;
    *(void**)(layer + 0x4c + LAYER_OFFSET) = tuned;
    layer[0] &= ~2;
    ((int (*)(void*, int))START_LAYER_NOTE)(layer, 1);
}

static ROOM_AUDIO __attribute__((noinline)) void transferPlayback(int restore)
{
    RoomPlayback* p = sRoomPlayback;
#define TRANSFER(field, ptr) transferField(&field, ptr, sizeof(field), restore)
    transferScript(&p->script, MAIN_PLAYER + 0x78, restore);
    TRANSFER(p->policy, MAIN_PLAYER + 2);
    TRANSFER(p->tempo, MAIN_PLAYER + 8);
    TRANSFER(p->volume, MAIN_PLAYER + 0x1c);
    TRANSFER(p->counter, MAIN_PLAYER + 0xe0);
    TRANSFER(p->io, MAIN_PLAYER + 0x158);
    u32 base = *(u32*)(MAIN_PLAYER + 0x18);
    if (restore)
        MAIN_PLAYER[0] |= 4;
    for (int i = 0; i < 16; ++i)
    {
        RoomChannel* c = &p->channels[i];
        u8* channel = ((u8**)(MAIN_PLAYER + 0x38))[i];
        TRANSFER(c->flags, channel);
        if (restore)
        {
            channel[0] &= ~0x10;
            channel[7] = MAIN_PLAYER[5];
        }
        if (!(channel[0] & 0x80))
            continue;
        TRANSFER(c->params, channel + 0x10 + CHANNEL_OFFSET / 2);
        TRANSFER(c->volume, channel + 0x28 + CHANNEL_OFFSET);
        TRANSFER(c->io, channel + 0xc4 + CHANNEL_OFFSET);
        transferScript(&c->script, channel + 0x60 + CHANNEL_OFFSET, restore);
        u32* table = (u32*)(channel + 0x3c + CHANNEL_OFFSET);
        if (!restore)
            c->tableOffset = *table - base;
        else
        {
            *table = c->tableOffset < 0x10000 ? base + c->tableOffset : 0;
            channel[1] = 0xe0;
            int inst = c->params[10];
            if (channel[0] & 8)
                ((void (*)(void*, int))SET_INSTRUMENT)(channel, inst >= 128 ? inst : inst < 2 ? 127 - inst : inst - 2);
        }
        for (int j = 0; j < 4; ++j)
        {
            RoomLayer* l = &c->layers[j];
            if (restore && (!(l->flags[0] & 0x80) || ((int (*)(void*, int))SET_LAYER)(channel, j) < 0))
                continue;
            u8* layer = ((u8**)(channel + 0x50 + CHANNEL_OFFSET))[j];
            if (!layer || !(layer[0] & 0x80))
            {
                l->flags[0] = 0;
                continue;
            }
            TRANSFER(l->flags, layer);
            TRANSFER(l->delays, layer + (LAYER_OFFSET ? 0x1a : 8));
            TRANSFER(l->pitch, layer + 0x30 + LAYER_OFFSET);
            transferScript(&l->script, layer + 0x54 + LAYER_OFFSET, restore);
            if (restore && layer[2] >= 2 && layer[2] < 128)
                ((int (*)(void*, int, void*, void*))GET_INSTRUMENT)(channel, layer[2] - 2,
                    layer + 0x48 + LAYER_OFFSET, layer + 0x18 + LAYER_OFFSET);
            if (restore)
                restoreHeldNote(channel, layer, c->params[10]);
        }
    }
#undef TRANSFER
}

ROOM_AUDIO void Audio_SaveRoomMusic(void)
{
    sSavedHome = -1;
    if (!sRoomPlayback || sMusicHome < 0)
        return;
    u32 mask = osSetIntMask(1);
    if (Audio_RoomMusicPlaying())
    {
        transferPlayback(0);
        sSavedHome = sMusicHome;
    }
    osSetIntMask(mask);
}

#define PCM_BLOCK ((MULTI_LINK_HANDOFF - ROOM_PCM_BASE) / 2 - 0x40)
#define PCM_HEAD (PCM_START + PCM_BLOCK)
#define PCM_MAX_FRAME (560 * 2 * sizeof(s16))
#define PCM_OVERLAP_MM  0x8000
#define PCM_OVERLAP_OOT 0x10000
#if defined(GAME_OOT)
# define PCM_OVERLAP PCM_OVERLAP_OOT
# define PCM_RENDER_OVERLAP PCM_OVERLAP_MM
#else
# define PCM_OVERLAP PCM_OVERLAP_MM
# define PCM_RENDER_OVERLAP PCM_OVERLAP_OOT
#endif

typedef struct
{
    u32 next;
    u32 end;
    u32 tail;
    u32 tailEnd;
}
RoomPcmQueue;
#define PCM_QUEUE ((volatile RoomPcmQueue*)ROOM_PCM_QUEUE_READ)
#define PCM_LOW ((u32)PCM_START & 0x1fffffff)
#define PCM_HIGH_RELEASE (PCM_LOW + 2 * ROOM_PCM_CHUNK)
static u32 sHeadSize;
_Static_assert((PCM_BLOCK | ROOM_PCM_CHUNK) % 64 == 0, "PCM buffer alignment");
_Static_assert(ROOM_PCM_BASE + PCM_BLOCK < 0x807da800, "Second block overlaps MM framebuffer");

static inline u32 roomPcmCapacity(void)
{
#if defined(GAME_OOT)
    const u32 limit = 0x807da800 - (u32)PCM_START;
    if (sPcm == PCM_START && sQueued > 2 * ROOM_PCM_CHUNK)
    {
        u32 capacity = PCM_BLOCK + sQueued - 2 * ROOM_PCM_CHUNK;
        return capacity < limit ? capacity : limit;
    }
#endif
    return PCM_BLOCK;
}

void AudioMgr_HandleRetrace(void* mgr);
void AudioThread_SetFadeOutTimer(s32 player, s32 ticks);
void Audio_SequencePlayerProcessSequence(u8* player);
void Audio_SequencePlayerProcessSound(u8* player);

static ROOM_AUDIO int waitForSlot(void)
{
    u32 start = osGetCount();
    while (IO_READ(AI_STATUS_REG) & AI_STATUS_FIFO_FULL)
    {
        if (osGetCount() - start > OS_USEC_TO_CYCLES(100000))
            return 0;
    }
    return 1;
}

static ROOM_AUDIO void takeRoomAudio(void)
{
    u32 mask = osSetIntMask(1);
    u32 next = PCM_QUEUE->next;
    u32 remaining = PCM_QUEUE->end - next;
#if defined(GAME_OOT)
    if (PCM_QUEUE->tail)
        remaining += PCM_QUEUE->tailEnd - PCM_QUEUE->tail;
#else
    if (PCM_QUEUE->tail || next < PCM_HIGH_RELEASE)
        next = 0;
#endif
    if (next && remaining > ROOM_PCM_PRIME)
    {
        sBlendOffset = -(s32)remaining;
        PCM_QUEUE->next = 0;
    }
    osSetIntMask(mask);
}

static __attribute__((noinline)) s16* blendRoomAudio(s16* data, u32 size)
{
    u32 bytes = PCM_OVERLAP - sBlendOffset;
    s16* tail = (s16*)((u32)sPcm + sBlendOffset);
    s16* out = bytes > 3 * PCM_MAX_FRAME ? tail : data;
#if defined(GAME_OOT)
    s16* highEnd = NULL;
    if ((u32)tail < (u32)PCM_START)
    {
        highEnd = (s16*)(PCM_QUEUE->end | 0x80000000);
        tail = (s16*)((u32)highEnd - ((u32)PCM_START - (u32)tail));
        out = (u32)highEnd - (u32)tail < size ? (s16*)PCM_HEAD : tail;
    }
#endif
    if (bytes > size)
        bytes = size;
    osInvalDCache(data, size);
    for (int i = 0; i < bytes / 2; ++i)
    {
        s32 pos = sBlendOffset / 2 + i;
#if defined(GAME_OOT)
        if (tail == highEnd)
            tail = (s16*)PCM_START;
#endif
        s32 old = *tail++;
        if (pos > 0)
            old -= old * pos / (PCM_OVERLAP / 2);
        out[i] = CLAMP(old + data[i], -32768, 32767);
    }
    sBlendOffset += bytes;
    osWritebackDCache(out, bytes);
    if (sBlendOffset == PCM_OVERLAP)
    {
#if defined(GAME_OOT)
        Audio_ReleasePcm();
#endif
        sBridge = BRIDGE_IDLE;
    }
    return out;
}

ROOM_AUDIO int Audio_RoomSubmit(void* data, u32 size)
{
    int state = sBridge;
    if (state == BRIDGE_RENDER)
    {
        if (!size || (size & 7) || size > roomPcmCapacity() - sWritten)
            return -1;
        osInvalDCache(data, size);
        memcpy(sPcm + sWritten, data, size);
        osWritebackDCache(sPcm + sWritten, size);
        sWritten += size;
        if (!(IO_READ(AI_STATUS_REG) & AI_STATUS_FIFO_FULL))
        {
            u32 chunk = (sPcm == PCM_HEAD ? sWritten : sHeadSize) - sQueued;
            if (chunk > ROOM_PCM_CHUNK)
                chunk = ROOM_PCM_CHUNK;
            if (chunk && !osAiSetNextBuffer(PCM_HEAD + sQueued, chunk))
                sQueued += chunk;
        }
        return 0;
    }
    if (state >= BRIDGE_PLAY)
    {
        if (state == BRIDGE_PLAY && sLiveReady && !sBlendOffset)
            takeRoomAudio();
        if (state != BRIDGE_BLEND && sBlendOffset >= 0)
            return 0;
        if (!waitForSlot())
            return -1;
        data = blendRoomAudio(data, size);
    }
    return osAiSetNextBuffer(data, size);
}

void Audio_RoomProcessSequence(u8* player)
{
    int state = sBridge;
    if (state < BRIDGE_PLAY || player != MAIN_PLAYER || sMusicHome < 0 || player[4] != sRoomSequence)
    {
        Audio_SequencePlayerProcessSequence(player);
        Audio_SequencePlayerProcessSound(player);
        return;
    }

    if (state != BRIDGE_PLAY)
        Audio_SequencePlayerProcessSequence(player);
    f32* scale = (f32*)(player + 0x2c);
    f32 saved = *scale;
    s32 pos = state == BRIDGE_PLAY ? 0 : sBlendOffset + ROOM_PCM_PRIME / 2;
    *scale = saved * sqrtf(CLAMP(pos, 0, PCM_OVERLAP) * (1.f / PCM_OVERLAP));
    player[0] |= 4;
    Audio_SequencePlayerProcessSound(player);
    *scale = saved;
    player[0] |= 4;
}

static ROOM_AUDIO int renderRoomAudio(void* mgr)
{
    AudioThread_SetFadeOutTimer(SEQ_PLAYER_SFX, 18);
    AudioThread_SetFadeOutTimer(SEQ_PLAYER_BGM_SUB, 18);
#if defined(GAME_MM)
    AudioThread_SetFadeOutTimer(SEQ_PLAYER_AMBIENCE, 18);
#endif
    sQueued = 0;
    for (int block = 1; block >= 0; --block)
    {
        sPcm = block ? PCM_HEAD : PCM_START;
        sWritten = 0;
        u32 reserve = block ? PCM_MAX_FRAME : PCM_RENDER_OVERLAP + 4 * PCM_MAX_FRAME;
        while (sWritten < roomPcmCapacity() - reserve)
        {
            u32 prev = sWritten;
            AudioMgr_HandleRetrace(mgr);
            if (sWritten == prev || !Audio_RoomMusicPlaying())
                return 0;
            if (block && !prev && (!sQueued || !waitForSlot()))
                return 0;
        }
        if (!block)
        {
            Audio_SaveRoomMusic();
            AudioMgr_HandleRetrace(mgr);
            AudioMgr_HandleRetrace(mgr);
            sRoomPlayback->pcmOffset = sWritten;
            u32 target = sWritten + PCM_RENDER_OVERLAP;
            while (sWritten < target)
            {
                u32 prev = sWritten;
                AudioMgr_HandleRetrace(mgr);
                if (sWritten == prev)
                    return 0;
            }
            sWritten = sRoomPlayback->pcmOffset;
        }
        else
            sHeadSize = sWritten;
    }
#if defined(GAME_MM)
    const u32 bootSize = 0x3800;
#else
    const u32 bootSize = 0x1000;
#endif
    if (sQueued + bootSize >= sHeadSize || !waitForSlot() ||
        osAiSetNextBuffer(PCM_HEAD + sQueued, bootSize))
        return 0;
    sQueued += bootSize;
    return 1;
}

ROOM_AUDIO void Audio_RoomRetrace(void* mgr)
{
    int state = sBridge;
    if (state == BRIDGE_REQUEST)
    {
        sBridge = BRIDGE_RENDER;
        osSetThreadPri(NULL, GRAPH_THREAD_PRI - 1);
        gComboCtx.musicBuffered = waitForSlot() && renderRoomAudio(mgr);
        osSetThreadPri(NULL, AUDIO_THREAD_PRI);
        sBridge = BRIDGE_READY;
        return;
    }
    if (state == BRIDGE_READY)
        return;
    if (state == BRIDGE_PLAY)
    {
        u32 next = PCM_QUEUE->next;
        u32 remaining = PCM_QUEUE->tailEnd - next;
        if (sBlendOffset < 0)
        {
            if (sBlendOffset >= -2 * (s32)PCM_MAX_FRAME)
                sBridge = BRIDGE_PRIME;
        }
        else if (!next || (remaining <= ROOM_PCM_PRIME &&
            remaining + (IO_READ(AI_STATUS_REG) & AI_STATUS_FIFO_FULL ? ROOM_PCM_CHUNK : 0) +
            IO_READ(AI_LEN_REG) <= ROOM_PCM_PRIME))
            sBridge = BRIDGE_PRIME;
    }
    else if (state == BRIDGE_PRIME || state == BRIDGE_WAIT)
        sBridge = state + 1;
    AudioMgr_HandleRetrace(mgr);
}

ROOM_AUDIO void Audio_SetRoomMusicDestination(u32 entrance)
{
    sMusicDestination = entrance;
}

#if defined(GAME_MM)
extern volatile u8 gViConfigUseBlack;
extern void* volatile gSchedPendingSwap;
void Sched_FlushTaskQueue(void);

ROOM_AUDIO int Audio_RoomBridgeIdle(void)
{
    return sBridge == BRIDGE_IDLE;
}

ROOM_AUDIO void Audio_WaitForRoomFramebuffer(void)
{
    u32 start = osGetCount();
    while (PCM_QUEUE->tail || (PCM_QUEUE->next && PCM_QUEUE->next < PCM_HIGH_RELEASE))
    {
        if (osGetCount() - start > OS_USEC_TO_CYCLES(2200000))
            break;
        Sleep_Usec(8000);
    }
}

static int parkRoomFramebuffer(void)
{
    void* low = (void*)0x80000500;
    const u32 size = 320 * 240 * sizeof(u16);

    gViConfigUseBlack = 1;
    osViBlack(1);
    Sched_FlushTaskQueue();
    for (int i = 0; i < 100 && gSchedPendingSwap; ++i)
        Sleep_Usec(1000);
    if (gSchedPendingSwap)
        return 0;
    bzero(low, size);
    osWritebackDCache(low, size);
    osViSwapBuffer(low);
    for (int i = 0; i < 50; ++i)
    {
        if (osViGetCurrentFramebuffer() == low)
            return 1;
        Sleep_Usec(1000);
    }
    return 0;
}
#endif

void Audio_BeginRoomMusicBuffer(u32 entrance)
{
    if (!sRoomPlayback || sMusicDestination != (entrance | MASK_FOREIGN_ENTRANCE) ||
        sMusicDestination == ENTR_INVALID || sBridge != BRIDGE_IDLE ||
        !Audio_RoomMusicPlaying() || (MAIN_PLAYER[SEQ_PLAYER_FANFARE * 0x160] & 0x80))
        return;
#if defined(GAME_OOT)
    if (!Audio_ReservePcm())
        return;
#else
    if (!parkRoomFramebuffer())
        return;
#endif
    sBridge = BRIDGE_REQUEST;
}

ROOM_AUDIO void Audio_FinishRoomMusicBuffer(void)
{
    for (int i = 0; i < 100 && sBridge == BRIDGE_REQUEST; ++i)
        Sleep_Usec(1000);
    if (sBridge == BRIDGE_REQUEST)
    {
        u32 mask = osSetIntMask(1);
        if (sBridge == BRIDGE_REQUEST)
            sBridge = BRIDGE_IDLE;
        osSetIntMask(mask);
    }
    while (sBridge == BRIDGE_RENDER)
        Sleep_Usec(1000);
    if (!gComboCtx.musicBuffered && Audio_RoomMusicPlaying())
        Audio_SaveRoomMusic();
}

void Audio_ExportRoomMusic(void)
{
    if (gComboCtx.musicBuffered)
    {
        RoomPcmQueue* queue = (RoomPcmQueue*)ROOM_PCM_QUEUE_WRITE;
        u32 head = (u32)PCM_HEAD & 0x1fffffff;
        u32 tail = (u32)PCM_START & 0x1fffffff;
        queue->next = head + sQueued;
        queue->end = head + sHeadSize;
        queue->tail = tail;
        queue->tailEnd = tail + sRoomPlayback->pcmOffset;
    }
    gComboCtx.musicDungeon = sSavedHome + 1;
    if (sSavedHome >= 0)
        memcpy((void*)ROOM_MUSIC_HANDOFF, sRoomPlayback, sizeof(RoomPlayback));
}

ROOM_AUDIO void Audio_InitRoomSequence(int player, int seq, int arg)
{
#if defined(GAME_MM)
    if (player == SEQ_PLAYER_BGM_MAIN && seq == NA_BGM_MM_FINAL_HOURS &&
        sMusicHome != MUSIC_FINAL_HOURS && RoomFinalHours(sMusicHome))
    {
        sMusicHome = MUSIC_FINAL_HOURS;
        sSavedHome = -1;
        sRoomSequence = sSceneSequence = NA_BGM_MM_FINAL_HOURS;
        gSaveContext.seqId = sSceneSequence;
    }
#endif
    int room = player == SEQ_PLAYER_BGM_MAIN && sMusicHome >= 0 && seq == sSceneSequence;
    if (room)
        seq = sRoomSequence;
    ((void (*)(int, int, int))INIT_SEQUENCE)(player, seq, arg);
    if (sBridge == BRIDGE_PLAY && sMusicHome >= 0 && (room || player == SEQ_PLAYER_SFX))
        sLiveReady = 1;
    if (room && sSavedHome == sMusicHome && (MAIN_PLAYER[0] & 0x80) && MAIN_PLAYER[4] == seq)
    {
        transferPlayback(1);
        sSavedHome = -1;
    }
}

static void Audio_UpdateMusicName(PlayState* play)
{
    u16 currentSeq;

    currentSeq = Audio_GetActiveSeqId(0);
    if (currentSeq == 0xffff)
    {
        /* Keep the last known name while paused: seq lookup often returns invalid then. */
        if (play->pauseCtx.state != 0 && sAudioNameBuffer[0] != 0)
            return;

        sAudioNameSeq = 0xffff;
        sAudioNameBuffer[0] = 0;
        sAudioNameTTL = 0;
        return;
    }

    if (sMusicHome >= 0 && currentSeq == sSceneSequence)
        currentSeq = (sRoomSequence & 0x7f) + ((sRoomSequence ^ NATIVE_GAME_BIT) & 0x80) * 2;
    else
        currentSeq += MUSIC_NAMES_OFFSET;

    /* Same sequence */
    if (currentSeq == sAudioNameSeq)
    {
        if (sAudioNameTTL)
            --sAudioNameTTL;
        return;
    }

    /* Different sequence, need to load the name */
    sAudioNameSeq = currentSeq;
    if (comboDmaLoadFilePartial(sAudioNameBuffer, COMBO_VROM_MUSIC_NAMES, currentSeq * 48, 48))
    {
        sAudioNameTTL = 60;
    }
    else
    {
        sAudioNameBuffer[0] = 0;
        sAudioNameTTL = 0;
    }
}

static const Gfx kDlistLoadIA4_8x12[] = {
    gsDPLoadTextureTile_4b(
        0x09000000,
        G_IM_FMT_IA,
        8, 12,
        0, 0,
        7, 11,
        0,
        G_TX_WRAP, G_TX_WRAP,
        G_TX_NOMASK, G_TX_NOMASK,
        G_TX_NOLOD, G_TX_NOLOD
    ),
    gsDPTileSync(),
    gsSPEndDisplayList(),
};

static const float kScale = 0.75f;
static const float kScaleInv = 1.0f / kScale;

static void drawChar(int x, int y, char c)
{
    OPEN_DISPS(gPlay->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 0x09, (char*)g.customKeep + CUSTOM_KEEP_FONT + ((c - ' ') * 0x30));
    gSPDisplayList(POLY_OPA_DISP++, kDlistLoadIA4_8x12);
    gSPTextureRectangle(
        POLY_OPA_DISP++,
        x * 4 * kScale, y * 4 * kScale,
        (x + 8) * 4 * kScale, (y + 12) * 4 * kScale,
        0,
        0, 0,
        (1 << 10) * kScaleInv, (1 << 10) * kScaleInv
    );
    CLOSE_DISPS();
}

static void drawStr(int x, int y, const char* str)
{
    int i;
    char c;

    i = 0;
    for (;;)
    {
        c = str[i];
        if (c == 0)
            break;
        /* 7 instead of 8 for tighter text */
        drawChar(x + i * 7, y, c);
        i++;
    }
}

static void Audio_DrawMusicName(PlayState* play)
{
    u8 alpha;
    GraphicsContext* ctx;
    Gfx* opaOriginal;
    Gfx* opaTarget;
    Gfx* opaNew;

    ctx = gPlay->state.gfxCtx;
    opaOriginal = ctx->polyOpa.append;
    ctx->polyOpa.append++;
    opaTarget = ctx->polyOpa.append;

    if (sAudioNameTTL >= 10)
        alpha = 0xff;
    else
        alpha = sAudioNameTTL * 0x19;

    OPEN_DISPS(gPlay->state.gfxCtx);
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCycleType(POLY_OPA_DISP++, G_CYC_1CYCLE);
    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0xff, 0xff, 0xff, alpha);
    gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);
    CLOSE_DISPS();
    drawStr(10, 10, sAudioNameBuffer);
    gSPEndDisplayList(ctx->polyOpa.append++);

    opaNew = ctx->polyOpa.append;
    gSPBranchList(opaOriginal, opaNew);
    gSPDisplayList(ctx->overlay.append++, opaTarget);
}

void Audio_DisplayMusicName(PlayState* play)
{
    static u8 sIsInitialized;
    DmaEntry e;

    if (!sDisplayMusicNames)
        return;

#if defined(GAME_OOT)
    /* Don't show music name on the Song of Soaring map screen */
    if (play->pauseCtx.state >= PAUSE_STATE_OWLWARP_0 && play->pauseCtx.state <= PAUSE_STATE_OWLWARP_6)
        return;
#elif defined(GAME_MM)
    /* Don't show music name on the Song of Soaring map screen */
    if (play->pauseCtx.state >= 0x13 && play->pauseCtx.state <= 0x19)
        return;
#endif

    if (!sIsInitialized)
    {
        sIsInitialized = 1;
        if (!comboDmaLookup(&e, COMBO_VROM_MUSIC_NAMES))
        {
            sDisplayMusicNames = 0;
            return;
        }
    }

    /* Update the music name */
    Audio_UpdateMusicName(play);

    /* Show music name while paused */
    if (play->pauseCtx.state != 0 && sAudioNameSeq != 0xffff && sAudioNameBuffer[0] != 0)
    {
        sAudioNameTTL = 60;
    }

    /* Check for no music name */
    if (!sAudioNameTTL || sAudioNameBuffer[0] == 0)
        return;

    /* Draw the music name */
    Audio_DrawMusicName(play);
}

#if defined(GAME_OOT)
void Audio_UpdateMalonSingingWrapper(f32 dist, u16 seqId)
{
    if (sMusicCustom)
        return;
    Audio_UpdateMalonSinging(dist, seqId);
}

PATCH_CALL(0x809ce6a0, Audio_UpdateMalonSingingWrapper);
PATCH_CALL(0x809f18a0, Audio_UpdateMalonSingingWrapper);
PATCH_CALL(0x80b771b0, Audio_UpdateMalonSingingWrapper);

void Audio_ToggleMalonSingingWrapper(u8 malonSingingDisabled)
{
    if (sMusicCustom)
        return;
    Audio_ToggleMalonSinging(malonSingingDisabled);
}

PATCH_CALL(0x809cddf4, Audio_ToggleMalonSingingWrapper);
PATCH_CALL(0x809cde18, Audio_ToggleMalonSingingWrapper);
PATCH_CALL(0x809f0f44, Audio_ToggleMalonSingingWrapper);
PATCH_CALL(0x809f0f68, Audio_ToggleMalonSingingWrapper);

#endif

static u32 sAudioLoadingSequenceId = 0xffffffffu;

void Audio_SetLoadingSequenceId(u32 seqId)
{
    sAudioLoadingSequenceId = seqId;
}

void Audio_ClearLoadingSequenceId(void)
{
    sAudioLoadingSequenceId = 0xffffffffu;
}

s8 Audio_GetLoadCachePolicy(s8 defaultPolicy, u32 tableType)
{
    AudioTable* seqTable;
    if (tableType != 1 ||
        defaultPolicy == 0 ||
        sAudioLoadingSequenceId == 0xffffffffu)
    {
        return defaultPolicy;
    }

    seqTable = gCustomAudioTables.seq;

    if (seqTable == NULL ||
        sAudioLoadingSequenceId >= seqTable->header.count)
    {
        return defaultPolicy;
    }
    return seqTable->entries[sAudioLoadingSequenceId].cachePolicy;
}

#if defined(GAME_MM)

void Audio_PlaySequenceAtPos_Hook(u8 seqPlayerIndex, Vec3f* pos, u16 seqId, f32 maxDist)
{
    u16 mainBgmSeqId = AudioSeq_GetActiveSeqId(SEQ_PLAYER_BGM_MAIN);

    if (sAudioCutsceneFlag || (mainBgmSeqId & 0xff) == NA_BGM_SONG_OF_SOARING || gAudioSpecId == 0xC || pos == NULL)
        return;

    if (seqPlayerIndex == SEQ_PLAYER_BGM_MAIN && mainBgmSeqId == NA_BGM_FINAL_HOURS)
        return;

    sSpatialSeqFilterPos.x = pos->x;
    sSpatialSeqFilterPos.y = pos->y;
    sSpatialSeqFilterPos.z = pos->z;
    sSpatialSeqMaxDist = maxDist;
    sSpatialSeqFadeTimer = 2;
    sSpatialSeqSeqId = seqId & 0xff;
    sSpatialSeqPlayerIndex = seqPlayerIndex;
}

void Audio_UpdateSequenceAtPos_Hook(void)
{
    u16 mainBgmSeqId;
    u8 volumeFadeTimer;

    if (!sSpatialSeqFadeTimer || sAudioPauseState != 0)
        return;

    mainBgmSeqId = AudioSeq_GetActiveSeqId(SEQ_PLAYER_BGM_MAIN);

    if (sSpatialSeqPlayerIndex == SEQ_PLAYER_BGM_MAIN && mainBgmSeqId == NA_BGM_FINAL_HOURS) {
        sSpatialSeqFadeTimer = 0;
        sSpatialSeqSeqId = NA_BGM_GENERAL_SFX;
        sSpatialSeqIsActive[SEQ_PLAYER_BGM_MAIN] = 0;
        return;
    }

    if (sSpatialSeqSeqId == NA_BGM_GENERAL_SFX || mainBgmSeqId == NA_BGM_SONG_OF_SOARING) {
        volumeFadeTimer = 10;

        if (mainBgmSeqId == NA_BGM_SONG_OF_SOARING) {
            sSpatialSeqFadeTimer = 0;
            volumeFadeTimer = 1;
        } else if (sSpatialSeqFadeTimer < 128) {
            sSpatialSeqFadeTimer--;
        }

        if (!sSpatialSeqFadeTimer) {
            Audio_StopSequenceAtPos(sSpatialSeqPlayerIndex, volumeFadeTimer);
            sSpatialSeqIsActive[sSpatialSeqPlayerIndex] = 0;
        }
    } else {
        Audio_StartSubBgmAtPos(sSpatialSeqPlayerIndex, &sSpatialSeqFilterPos, sSpatialSeqSeqId, 0x20, 200.0f, sSpatialSeqMaxDist, 1.0f);

        if (!sSpatialSeqIsActive[sSpatialSeqPlayerIndex])
            sSpatialSeqFadeTimer = 0;
    }

    if (sSpatialSeqFadeTimer < 128)
        sSpatialSeqSeqId = NA_BGM_GENERAL_SFX;
}

#endif
