#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define COMBO_COMBO_H
#define PATCH_FUNC(a,b)
#define ALIGNED(n) __attribute__((aligned(n)))
#define ARRAY_COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define OS_MESG_BLOCK 1
#define OS_MESG_NOBLOCK 0
#define OS_READ 0
typedef uintptr_t u32;
typedef uint8_t u8;
typedef int32_t s32;
typedef int OSThread;
typedef int OSPiHandle;
typedef void* OSMesg;
typedef struct { OSMesg* messages; int used, capacity; } OSMesgQueue;
typedef struct {
    struct { OSMesgQueue* retQueue; } hdr;
    u32 devAddr, size;
    void* dramAddr;
} OSIoMesg;

static void osCreateMesgQueue(OSMesgQueue* q, OSMesg* messages, int count)
{
    *q = (OSMesgQueue){ messages, 0, count };
}
static int osSendMesg(OSMesgQueue* q, OSMesg msg, int mode);
static int osRecvMesg(OSMesgQueue* q, OSMesg* msg, int mode);
static int osEPiStartDma(OSPiHandle* handle, OSIoMesg* msg, s32 direction);
#define osCreateThread(thread,id,func,...) ((void)(func))
#define osStartThread(thread) ((void)0)
#define osWritebackDCache(ptr,size) ((void)0)
#define Fault_AddHungupAndCrashImpl(a,b) abort()

#define Pack_ReadDiskBlock testReadBlock
#include "../src/common/external/stream.c"
#undef Pack_ReadDiskBlock

#define CLIP_OFFSET 0x263410
#define CLIP_SIZE 50058
#define PREFIX 12672
#define BASE (CLIP_OFFSET / PACK_MAX_BLOCK * PACK_MAX_BLOCK)
static u8 disk[0x730000 - BASE];
static u8* clip = disk + (CLIP_OFFSET - BASE);
static uint32_t indexData[12 + 4251];
static int locked, reads, waits, corrupt;
static OSMesgQueue done;

u32 __osDisableInt(void) { assert(!locked); locked = 1; return 1; }
void __osRestoreInt(u32 mask) { assert(locked && mask); locked = 0; }
void Pack_Begin(void) { assert(!locked); }
int testReadBlock(const PackBlock* b, uint8_t* dst)
{
    assert(!locked && b->offset >= BASE && b->offset + b->length <= BASE + sizeof(disk));
    ++reads;
    memcpy(dst, disk + (b->offset - BASE), b->length);
    if (corrupt)
    {
        dst[0] ^= 1;
        corrupt = 0;
    }
    return 1;
}
int Pack_TimedOut(void) { return 0; }
void Pack_Lock(void) {}
void Pack_Unlock(void) {}
void Pack_Poll(int sleep) { (void)sleep; }
uint32_t Pack_RegRead(uint32_t addr) { (void)addr; abort(); }
void Pack_RegWrite(uint32_t addr, uint32_t value) { (void)addr; (void)value; abort(); }
int Pack_Dma(uint8_t* dst, uint32_t addr, uint32_t size) { (void)dst; (void)addr; (void)size; abort(); }

static int osSendMesg(OSMesgQueue* q, OSMesg msg, int mode)
{
    assert(!locked);
    if (q->used == q->capacity)
    {
        assert(mode == OS_MESG_NOBLOCK);
        return -1;
    }
    q->messages[q->used++] = msg;
    return 0;
}

static void tick(void)
{
    OSMesgQueue* q = &sWorker->queue;
    if (!q->used)
        return;
    OSMesg req = q->messages[0];
    --q->used;
    memmove(q->messages, q->messages + 1, q->used * sizeof(OSMesg));
    if ((uintptr_t)req >= PACK_TAG + BASE && (uintptr_t)req < PACK_TAG + BASE + sizeof(disk))
        processRequest(sWorker, req);
    else
        transfer(req);
}

static int osRecvMesg(OSMesgQueue* q, OSMesg* msg, int mode)
{
    assert(!locked && mode == OS_MESG_BLOCK && q != &done);
    ++waits;
    while (!q->used)
    {
        assert(sWorker->queue.used);
        tick();
    }
    if (msg)
        *msg = q->messages[0];
    --q->used;
    return 0;
}

static int osEPiStartDma(OSPiHandle* handle, OSIoMesg* msg, s32 direction)
{
    (void)handle;
    assert(direction == OS_READ && msg->devAddr + msg->size <= sizeof(disk));
    memcpy(msg->dramAddr, disk + msg->devAddr, msg->size);
    return osSendMesg(msg->hdr.retQueue, msg, OS_MESG_NOBLOCK);
}

static void replay(int delay, int size, int badFirstRead)
{
    assert(Pack_StartWorker(indexData, 1));
    reads = waits = 0;
    corrupt = badFirstRead;
    int deadline = delay;
    for (int pos = 0; pos < CLIP_SIZE; pos += size - 0x90)
    {
        if (pos >= deadline)
        {
            tick();
            deadline += delay;
        }
        u8 data[0x1000];
        memset(data, 0xcc, sizeof(data));
        OSIoMesg msg = { { &done }, PACK_TAG + CLIP_OFFSET + pos, size, data };
        assert(!audioDma(NULL, &msg, OS_READ));
        assert(done.used == 1 && done.messages[0] == &msg);
        done.used = 0;
        assert(!memcmp(data, clip + pos, size));
    }
    assert(!sWorker->queue.used && !locked);
    assert(reads == 3 + badFirstRead);
    if (delay == 2500)
        assert(!waits);
    else
        assert(waits > 0);
    free(sWorker);
}

static void checksums(void)
{
    for (unsigned pos = BASE; pos < BASE + sizeof(disk); )
    {
        PackBlock b;
        assert(Pack_Locate(pos, &b));
        if (pos + b.length > BASE + sizeof(disk))
            break;
        indexData[4 + indexData[3] * 4 + b.index] = Pack_Crc(disk + pos - BASE, b.length);
        pos += b.length;
    }
}

static void cachedNotes(void)
{
    assert(Pack_StartWorker(indexData, 1));
    reads = waits = 0;
    for (int full = 0; full < 2; ++full)
    {
        if (full)
            indexData[6] = indexData[5];
        for (unsigned note = 0; note < 16; ++note)
        {
            for (unsigned pos = 0; pos < (full ? CLIP_SIZE : 0x800); pos += 0x400)
            {
                u8 data[0x400];
                OSIoMesg msg = { { &done }, PACK_TAG + CLIP_OFFSET + pos, sizeof(data), data };
                assert(!audioDma(NULL, &msg, OS_READ));
                assert(done.used == 1 && done.messages[0] == &msg);
                done.used = 0;
                assert(!memcmp(data, clip + pos, sizeof(data)));
                assert(!sWorker->queue.used && !reads && !waits);
            }
        }
    }
    indexData[6] = indexData[4] + PREFIX;
    free(sWorker);
}

static void stereo(unsigned left, unsigned right, int length, int size, int delay, int maxReads)
{
    unsigned starts[2] = {left, right};
    indexData[1] = right + length + 0x1000;
    indexData[3] = 2;
    for (int ch = 0; ch < 2; ch++)
    {
        uint32_t* span = indexData + 4 + ch * 4;
        span[0] = PACK_TAG + starts[ch];
        span[1] = span[0] + length;
        span[2] = span[0] + PREFIX;
        span[3] = starts[ch] - BASE;
    }
    checksums();
    assert(Pack_StartWorker(indexData, 1));
    reads = waits = corrupt = 0;
    int deadline = delay;
    for (int pos = 0; pos < length; pos += size - 0x90)
    {
        while (pos >= deadline)
        {
            tick();
            deadline += delay;
        }
        for (int ch = 0; ch < 2; ch++)
        {
            u8 data[0x1000];
            OSIoMesg msg = { { &done }, PACK_TAG + starts[ch] + pos, size, data };
            memset(data, 0xcc, sizeof(data));
            assert(!audioDma(NULL, &msg, OS_READ));
            assert(done.used == 1 && done.messages[0] == &msg);
            done.used = 0;
            int valid = length - pos < size ? length - pos : size;
            assert(!memcmp(data, disk + starts[ch] - BASE + pos, valid));
        }
    }
    while (sWorker->queue.used)
        tick();
    fprintf(stderr, "stereo %d x 2, window %d, interval %d: %d disk reads, %d blocking requests\n",
            length, size, delay, reads, waits);
    assert(!waits && reads <= maxReads);
    free(sWorker);
}

int main(void)
{
    OSMesg completion;
    osCreateMesgQueue(&done, &completion, 1);
    assert(fread(clip, 1, CLIP_SIZE, stdin) == CLIP_SIZE);
    indexData[1] = CLIP_OFFSET + CLIP_SIZE + 0x1000;
    indexData[2] = 4251;
    indexData[3] = 1;
    indexData[4] = PACK_TAG + CLIP_OFFSET;
    indexData[5] = indexData[4] + CLIP_SIZE;
    indexData[6] = indexData[4] + PREFIX;
    indexData[7] = CLIP_OFFSET - BASE;
    checksums();
    cachedNotes();
    replay(2500, 0x400, 0);
    replay(2500, 0x600, 1);
    replay(100000, 0x400, 0);
    size_t count = fread(disk + 0x68ce30 - BASE, 1, 0x72b000 - 0x68ce30, stdin);
    assert(!count || count == 0x72b000 - 0x68ce30);
    if (!count)
        for (int i = 0x68ce30; i < 0x72b000; ++i)
            disk[i - BASE] = (i ^ (i >> 11)) & 0xff;
    stereo(0x68ce30, 0x6a42d0, 91296, 0x400, 2500, 11);
    stereo(0x68ce30, 0x6a42d0, 91296, 0x600, 2500, 11);
    stereo(0x68ce30, 0x6a42d0, 91296, 0x2d0, 2700, 11);
    stereo(0x68ce30, 0x6a42d0, 91296, 0x200, 2700, 11);
    stereo(0x6f7c30, 0x7065e0, 55728, 0x400, 2500, 7);
    stereo(0x7165e0, 0x720ab0, 38088, 0x400, 2500, 6);
    stereo(0x6dc1b0, 0x6e93c0, 49680, 0x400, 2500, 6);
    return 0;
}
