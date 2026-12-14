#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "device.h"

void Pack_Lock(void) {}
void Pack_Unlock(void) {}
void Pack_Poll(int sleep) { (void)sleep; }

static uint8_t record[5 * 512];
static uint8_t descriptor[PACK_HEADER];
static PackBuffer buf;
static uint32_t start, reads, failAt, missing, loop, badBpb;
static enum { OOTMM, ROOT, GAMES, NESTED_OOTMM } location;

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

static void diskEntries(uint8_t* b)
{
    entry(b, "LONGNAME   ", 15, 0);
    entry(b + 32, "OOTMM-~1NDD", 32, 1024);
    if (!missing)
        entry(b + 64, "OOTMM-~2ndd", 32, 4);
}

static int sector(uint32_t lba, uint8_t* b)
{
    assert(++reads <= 4096);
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
    {
        if (location == ROOT)
            diskEntries(b);
        else if (location == GAMES)
        {
            entry(b, "GAMES      ", 16, 3);
            entry(b + 32, "OOTMM      ", 16, 9000);
        }
        else
            entry(b, "OOTMM      ", 16, 3);
    }
    else if (lba == 549)
    {
        if (location == OOTMM)
            diskEntries(b);
        else
        {
            entry(b, ".          ", 16, 3);
            entry(b + 32, "..         ", 16, 2);
            entry(b + 64, "LOOP       ", 16, 3);
            entry(b + 96, "ZELDA~1    ", 16, 9001);
        }
    }
    else if (lba == 545 + (9000 - 2) * 4)
        entry(b, "OTHER   NDD", 32, 1024);
    else if (lba == 545 + (9001 - 2) * 4)
        diskEntries(b);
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
enum Interface { ED_X, ED_SD, ED_SPI };
enum Card { SDHC, SDSC, SD_V1, MMC };
typedef struct {
    enum Interface bus;
    uint32_t version;
    const char* boot;
    enum Card card;
} Cart;

static const Cart carts[] = {
    { ED_SPI, 0x100, NULL, SD_V1 },
    { ED_SPI, 0x115, NULL, MMC },
    { ED_SPI, 0x116, "ED64 SPI boot", SDHC },
    { ED_SD,  0x116, "ED64 SD boot", SDHC },
    { ED_SPI, 0x200, "ED64Plus", SDSC },
    { ED_SPI, 0x200, "Super 64", SDHC },
    { ED_SD,  0x200, "ED64 SD boot", SDSC },
    { ED_SD,  0x250, "ED64 SD boot", SDHC },
    { ED_SD,  0x300, "ED64 SD boot", SDHC },
    { ED_X, 0, "ED64 SD boot", SDHC },
    { ED_X, 0, "EverDrive bootloader", SDHC },
    { ED_X, 0, NULL, SDHC },
};

static const Cart* cart;
static uint32_t cfg, key, ncmd, response, pos, reading, completed;
static uint32_t bootMapped, initPolls, tokenPolls, blockLength, badToken, badEcho;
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
    uint32_t arg = 0;
    for (int i = 1; i < 5; ++i)
        arg = (arg << 8) | bytes[i];
    uint8_t cmd = bytes[0] & 63;
    if (cart->bus == ED_SPI)
        assert((cfg & 7) == (cmd == 17 ? 1u : 2u));
    switch (cmd)
    {
    case 0:
        assert(bytes[5] == 0x95);
        initPolls = blockLength = 0;
        break;
    case 8:
        assert(arg == 0x1aa && bytes[5] == 0x87);
        break;
    case 2: case 3: case 6: case 7: case 9:
        assert(cart->bus != ED_SPI);
        break;
    case 1:
        assert(cart->card == MMC);
        ++initPolls;
        break;
    case 41:
        if (cart->bus == ED_SPI)
            assert(arg == (cart->card == SD_V1 ? 0 : 0x40000000));
        ++initPolls;
        break;
    case 55:
        break;
    case 58:
        assert(cart->bus == ED_SPI && (cart->card == SDHC || cart->card == SDSC));
        break;
    case 16:
        assert(cart->bus == ED_SPI && cart->card != SDHC && arg == 512);
        blockLength = arg;
        break;
    case 17:
    case 18:
        assert(!reading && (cmd == 17) == (cart->bus == ED_SPI));
        assert(cart->card == SDHC || !(arg & 511));
        if (cart->bus == ED_SPI)
            assert(initPolls >= 2 && (cart->card == SDHC || blockLength == 512));
        lba = cart->card == SDHC ? arg : arg / 512;
        assert(sector(lba, block));
        reading = 1;
        pos = tokenPolls = 0;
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
    if (cart->bus == ED_SPI)
    {
        int cmd = bytes[0] & 63;
        assert(index < (cmd == 8 || cmd == 58 ? 5 : 1));
        switch (cmd)
        {
        case 0: return 1;
        case 8:
            if (cart->card == SD_V1 || cart->card == MMC)
                return 5;
            if (index == 4)
                return badEcho ? 0 : 0xaa;
            return index == 0 || index == 3;
        case 55: return cart->card == MMC ? 5 : 1;
        case 1: case 41: return initPolls < 2;
        case 58: return index == 1 ? (cart->card == SDHC ? 0xc0 : 0x80) : 0;
        case 16: case 17: return 0;
        default: assert(0 && "unexpected SPI command");
        }
    }
    if (bytes[0] == (0x40 | 55) && index == 3)
        return 1;
    if (bytes[0] == (0x40 | 41) && index == 1)
        return cart->card == SDHC ? 0xc0 : 0x80;
    return 0;
}

int Pack_TimedOut(void)
{
    return ++polls > 200000 || timedOut;
}

uint32_t Pack_RegRead(uint32_t address)
{
    if (address >= 0x10000020 && address < 0x10000034)
    {
        if (!bootMapped)
            return 0;
        uint32_t value = 0;
        for (int i = 0; i < 4; ++i)
        {
            size_t off = address - 0x10000020 + i;
            value = (value << 8) | (off < strlen(cart->boot) ? cart->boot[off] : 0);
        }
        return value;
    }
    switch (address)
    {
    case 0x05000540: return dd ? 0x30000 : 0;
    case 0x05000508: return mounted | irq | (active ? 0x44000000 : 0);
    case 0x1fff000c: return sc ? 0x53437632 : 0;
    case 0x1fff0000: return 0;
    case 0x1f800014: return cart && cart->bus == ED_X && !cart->boot && key == 0xaa55 ? 0xed640000 : 0;
    case 0x1f800010: return 6;
    case 0x1f808020: return sdResponse();
    case 0x1f808028: return reading ? 0 : 0xff;
    case 0x0804002c: return cart && key == 0x1234 ? cart->version : 0;
    case 0x08040018:
        if ((cfg & 24) == 8)
            return sdResponse();
        if ((cfg & 24) != 24 || !reading)
            return 0xff;
        if (cart->bus == ED_SPI)
        {
            assert(cfg == 25 && response == 1);
            if (!tokenPolls++)
                return 0xff;
            if (tokenPolls == 2)
            {
                if (badToken)
                {
                    reading = 0;
                    return 0x0d;
                }
                return 0xfe;
            }
            if (++pos == 514)
            {
                ++completed;
                reading = 0;
            }
            return pos <= 512 ? block[pos - 1] : 0;
        }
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
    case 0x1f808004: case 0x08040020:
        assert(!bootMapped);
        key = value;
        break;
    case 0x1f808000:
        assert(key == 0xaa55);
        if (cart && cart->bus == ED_X)
            bootMapped = value;
        break;
    case 0x08040000:
        assert(cart && key == 0x1234 && cart->version >= 0x116 && cart->version < 0x400);
        bootMapped = !value;
        break;
    case 0x1f808024: sdCommand(value); break;
    case 0x0804001c: cfg = value; break;
    case 0x08040018:
        assert(cart && key == 0x1234 && !bootMapped);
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
    if (cart && cart->bus == ED_X)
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
    for (uint32_t offset = 0x800000; offset < PACK_DISK_BYTES; offset += 0x800000)
    {
        polls = 0;
        assert(Pack_ReadSdRange(bytes, offset, 512));
    }
    polls = 0;
    assert(Pack_ReadSdRange(bytes, PACK_DISK_BYTES - 512, 512));
    int before = reads;
    assert(Pack_ReadSdRange(bytes, PACK_OFFSET + 12, 515));
    assert(!memcmp(bytes, record + 12, 515));
    assert(reads - before <= 4);
    before = reads;
    assert(Pack_ReadSdRange(bytes, PACK_DISK_BYTES - 512, 512));
    assert(reads - before <= 4);
    assert(Pack_Validate(&buf, descriptor));
    assert(!Pack_ReadSdRange(bytes, PACK_DISK_BYTES - 1, 2));
    if (cart)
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
    assert(!memcmp(buf.record, record, sizeof(buf.record)));
    for (location = ROOT; location <= NESTED_OOTMM; ++location)
    {
        assert(fat() && !memcmp(buf.record, record, sizeof(buf.record)));
        missing = 1;
        assert(!fat() && reads < 100);
        missing = 0;
    }
    location = OOTMM;
    assert(fat());
    failAt = reads;
    assert(!fat());
    failAt = 0;
    missing = 1;
    assert(!fat());
    missing = 0;
    descriptor[12] ^= 1;
    assert(!fat());
    descriptor[12] ^= 1;
    loop = 1;
    assert(!fat() && reads == 4096);
    loop = 0;
    badBpb = 1;
    assert(!fat());
    badBpb = 0;

    reads = 0;
    sc = 1;
    assert(!Pack_DrivePresent());
    assert(Pack_ReadCard(&buf, descriptor));
    sc = 0;
    for (size_t i = 0; i < sizeof(carts) / sizeof(*carts); ++i)
    {
        cart = &carts[i];
        polls = reads = completed = 0;
        memset(&buf, 0, sizeof(buf));
        assert(Pack_ReadCard(&buf, descriptor));
        assert(!key && !reading && completed == reads && reads > 0);
    }
    cart = &carts[2];
    polls = reads = 0;
    badEcho = 1;
    assert(!Pack_ReadCard(&buf, descriptor) && !key && !reads);
    badEcho = 0;
    badToken = 1;
    assert(!Pack_ReadCard(&buf, descriptor) && !key && reads == 1);
    badToken = 0;
    const Cart unknown = { ED_SPI, 0x400, NULL, SDHC };
    cart = &unknown;
    assert(!Pack_ReadCard(&buf, descriptor) && !key);
    cart = NULL;
    assert(!Pack_ReadCard(&buf, descriptor));
    dd = 2;
    assert(Pack_DrivePresent());
    assert(!Pack_ReadDisk(&buf) && !active && !irq);
    dd = 1;
    memset(&buf, 0, sizeof(buf));
    assert(Pack_ReadDisk(&buf) && Pack_Validate(&buf, descriptor));
    assert(transferred == 232 && !active && !irq);
    timedOut = 1;
    assert(!Pack_ReadDisk(&buf) && !active && !irq);
    timedOut = dd = 0;
    location = GAMES;
    sc = 1;
    checkRanges();
    sc = 0;
    for (size_t i = 0; i < sizeof(carts) / sizeof(*carts); ++i)
    {
        cart = &carts[i];
        checkRanges();
    }
    return 0;
}
