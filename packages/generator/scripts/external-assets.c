#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "device.h"

void Pack_Lock(void) {}
void Pack_Unlock(void) {}
void Pack_Poll(int sleep) { (void)sleep; }

static uint8_t record[PACK_SECTORS * 512];
static uint8_t descriptor[PACK_HEADER];
static PackBuffer buf;
static uint32_t start, reads, failAt, missing, loop, badBpb;

static void put32(uint8_t* p, uint32_t n)
{
    for (int i = 0; i < 4; ++i)
        p[i] = n >> (8 * i);
}

static void entry(uint8_t* e, const char* name, int attr, int cluster)
{
    memcpy(e, name, 11);
    e[11] = attr;
    e[26] = cluster;
    e[27] = cluster >> 8;
    put32(e + 28, PACK_DISK_BYTES);
}

static int sector(uint32_t lba, uint8_t* b)
{
    assert(++reads <= 512);
    if (reads == failAt)
        return 0;
    memset(b, 0, 512);
    if (start && !lba)
    {
        b[450] = 0x0c;
        put32(b + 454, start);
        put32(b + 458, 262700);
        b[510] = 0x55;
        b[511] = 0xaa;
        return 1;
    }
    assert(lba >= start && lba < start + 262700);
    lba -= start;
    if (!lba)
    {
        b[12] = 2;
        b[13] = badBpb ? 3 : 4;
        b[14] = 32;
        b[16] = 1;
        put32(b + 32, 262689);
        put32(b + 36, 513);
        put32(b + 44, 2);
        b[510] = 0x55;
        b[511] = 0xaa;
    }
    else if (lba >= 32 && lba < 545)
    {
        for (int i = 0; i < 128; ++i)
        {
            uint32_t c = (lba - 32) * 128 + i;
            uint32_t next = c == 620 ? 8000 : c + 1;
            if (c == 2 || c == 3)
                next = loop ? c : 0x0fffffff;
            put32(b + i * 4, next);
        }
    }
    else if (loop)
        memset(b, 0xe5, 512);
    else if (lba == 545)
        entry(b, "OOTMM      ", 16, 3);
    else if (lba == 549)
    {
        entry(b, "LONGNAME   ", 15, 0);
        entry(b + 32, "OOTMM-~1NDD", 32, 1024);
        if (!missing)
            entry(b + 64, "OOTMM-~2NDD", 32, 4);
    }
    else
    {
        const int first = 545 + (620 - 2) * 4 + 1;
        const int second = 545 + (8000 - 2) * 4;
        if (lba >= first && lba < first + 3)
            memcpy(b, record + (lba - first) * 512, 512);
        if (lba >= second && lba < second + 2)
            memcpy(b, record + (lba - second + 3) * 512, 512);
    }
    return 1;
}

static int fat(void)
{
    reads = 0;
    return Pack_ReadFat32(&buf, descriptor, sector);
}

static uint32_t dd, sc, data, irq, active, transferred, lba, timedOut, polls, mounted;
static uint32_t ed, cfg, key, ncmd, response, pos, reading, completed;
static uint8_t bytes[6], block[512];

static void sdCommand(uint32_t value)
{
    if (ncmd == 0 && (value & 255) == 255)
        return;
    bytes[ncmd++] = value;
    if (ncmd != 6)
        return;
    ncmd = response = 0;
    assert((bytes[0] & 0xc0) == 0x40 && (bytes[5] & 1));
    switch (bytes[0] & 63)
    {
    case 0: case 2: case 3: case 6: case 7: case 8:
    case 9: case 41: case 55:
        break;
    case 18:
        assert(!reading);
        lba = 0;
        for (int i = 1; i < 5; ++i)
            lba = (lba << 8) | bytes[i];
        assert(sector(lba, block));
        reading = 1;
        pos = 0;
        break;
    case 12:
        assert(reading && pos == 520);
        reading = 0;
        ++completed;
        break;
    default:
        assert(0 && "unexpected SD command");
    }
}

static uint8_t sdResponse(void)
{
    int index = response++;
    if (bytes[0] == (0x40 | 55) && index == 3)
        return 1;
    if (bytes[0] == (0x40 | 41) && index == 1)
        return 0xc0;
    return 0;
}

int Pack_TimedOut(void)
{
    return ++polls > 200000 || timedOut;
}

uint32_t Pack_RegRead(uint32_t address)
{
    switch (address)
    {
    case 0x05000540: return dd ? 0x30000 : 0;
    case 0x05000508: return mounted | irq | (active ? 0x44000000 : 0);
    case 0x1fff000c: return sc ? 0x53437632 : 0;
    case 0x1fff0000: return 0;
    case 0x1f800014: return ed == 7 && key == 0xaa55 ? 0xed640000 : 0;
    case 0x1f800010: return 6;
    case 0x1f808020: return sdResponse();
    case 0x1f808028: return reading ? 0 : 0xff;
    case 0x0804002c: return ed == 3 && key == 0x1234 ? 0x0300 : 0;
    case 0x08040018:
        if ((cfg & 24) == 8)
            return sdResponse();
        if ((cfg & 24) != 24 || !reading)
            return 0xff;
        if (cfg & 32)
            return 0;
        return pos++ < 512 ? block[pos - 1] : 0xff;
    default: return 0;
    }
}

void Pack_RegWrite(uint32_t address, uint32_t value)
{
    switch (address)
    {
    case 0x05000500: data = value; break;
    case 0x05000508:
        assert(value == 0x90000 || value == 0x80000 || (value == 0x10001 && data == 32 << 16));
        if (value == 0x90000 && dd == 1)
            mounted = 0x01000000;
        irq = 0x02000000;
        break;
    case 0x05000510:
        if (value & 0x01000000)
            irq = 0;
        active = value == 0xc0000000;
        break;
    case 0x1fff0004: data = value; break;
    case 0x1f808004: case 0x08040020: key = value; break;
    case 0x1f808024: sdCommand(value); break;
    case 0x0804001c: cfg = value; break;
    case 0x08040018:
        if (!(cfg & 24))
            sdCommand(value);
        break;
    case 0x1fff0000:
        assert(value == 'i' || value == 'I' || (value == 's' && data == 0x1ffe0000));
        if (value == 'I')
            lba = data;
        break;
    }
}

int Pack_Dma(uint8_t* dst, uint32_t address, uint32_t size)
{
    if (ed == 7)
    {
        assert(address == 0x1f808200 && reading);
        assert((!pos && size == 512) || (pos == 512 && size == 8));
        if (dst)
            memcpy(dst, block, size);
        pos += size;
        return 1;
    }
    if (sc)
    {
        assert(address == 0x1ffe0000 && size == 512);
        return sector(lba, dst);
    }
    assert(active && address == 0x05000400 && size == 232);
    assert(PACK_OFFSET == 32 * 2 * 85 * 232);
    memcpy(dst, record + transferred, size);
    transferred += size;
    return 1;
}

static void checkGeometry(void)
{
    PackBlock b;
    uint32_t count = 0, offset = PACK_START;
    assert(!Pack_Locate(offset - 1, &b));
    while (offset < PACK_DISK_BYTES)
    {
        assert(Pack_Locate(offset, &b));
        assert(b.index == count && b.offset == offset);
        assert(b.length == 85 * b.sector && b.length <= PACK_MAX_BLOCK);
        assert((b.track & 0xfff) < 1175 && b.block < 2);
        PackBlock end;
        assert(Pack_Locate(offset + b.length - 1, &end));
        assert(end.offset == b.offset && end.index == b.index);
        if (!count)
            assert(b.track == 32 && b.block == 1 && b.sector == 232);
        offset += b.length;
        ++count;
    }
    assert(offset == PACK_DISK_BYTES && count == 4251);
    assert(b.track == 0x1000 && b.sector == 216);
    assert(!Pack_Locate(offset, &b));
}

static void checkRanges(void)
{
    uint8_t bytes[1800];
    reads = polls = completed = 0;
    assert(Pack_ReadCard(&buf, descriptor));
    assert(Pack_ReadSdRange(bytes, PACK_OFFSET + 99, sizeof(bytes)));
    assert(!memcmp(bytes, record + 99, sizeof(bytes)));
    assert(Pack_ReadSdRange(bytes, PACK_START + 97, 722));
    assert(Pack_ReadSdRange(bytes, PACK_OFFSET + 12, 515));
    assert(!memcmp(bytes, record + 12, 515));
    assert(!Pack_ReadSdRange(bytes, PACK_DISK_BYTES - 1, 2));
    if (ed)
        assert(!key && !reading && completed == reads);
}

int main(void)
{
    checkGeometry();
    assert(fread(record, 1, sizeof(record), stdin) == sizeof(record));
    memcpy(descriptor, record, sizeof(descriptor));
    assert(fat());
    start = 2048;
    assert(fat());
    assert(!memcmp(buf.record, record, sizeof(record)));
    failAt = reads;
    assert(!fat());
    failAt = 0;
    missing = 1;
    assert(!fat());
    missing = 0;
    record[PACK_HEADER + 2047] ^= 1;
    assert(!fat());
    record[PACK_HEADER + 2047] ^= 1;
    descriptor[12] ^= 1;
    assert(!fat());
    descriptor[12] ^= 1;
    loop = 1;
    assert(!fat() && reads == 512);
    loop = 0;
    badBpb = 1;
    assert(!fat());
    badBpb = 0;

    reads = 0;
    sc = 1;
    assert(!Pack_DrivePresent());
    assert(Pack_ReadCard(&buf, descriptor));
    sc = 0;
    for (ed = 3; ed <= 7; ed += 4)
    {
        polls = reads = completed = 0;
        memset(&buf, 0, sizeof(buf));
        assert(Pack_ReadCard(&buf, descriptor));
        assert(!key && !reading && completed == reads && reads >= PACK_SECTORS);
    }
    ed = 0;
    assert(!Pack_ReadCard(&buf, descriptor));
    dd = 2;
    assert(Pack_DrivePresent());
    assert(!Pack_ReadDisk(&buf) && !active && !irq);
    dd = 1;
    memset(&buf, 0, sizeof(buf));
    assert(Pack_ReadDisk(&buf) && Pack_Validate(&buf, descriptor));
    assert(transferred == 9 * 232 && !active && !irq);
    timedOut = 1;
    assert(!Pack_ReadDisk(&buf) && !active && !irq);
    timedOut = dd = 0;
    memcpy(record, "OEX2PACK", 8);
    memcpy(descriptor, record, sizeof(descriptor));
    sc = 1;
    checkRanges();
    sc = 0;
    for (ed = 3; ed <= 7; ed += 4)
        checkRanges();
    return 0;
}
