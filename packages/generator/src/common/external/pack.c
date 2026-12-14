#include "pack.h"
#include <stdlib.h>

static uint32_t le16(const uint8_t* p)
{
    return p[0] | (p[1] << 8);
}

static uint32_t le32(const uint8_t* p)
{
    return le16(p) | (le16(p + 2) << 16);
}

uint32_t Pack_Crc(const uint8_t* p, uint32_t size)
{
    static const uint32_t table[16] = {
        0, 0x1db71064, 0x3b6e20c8, 0x26d930ac, 0x76dc4190, 0x6b6b51f4, 0x4db26158, 0x5005713c,
        0xedb88320, 0xf00f9344, 0xd6d6a3e8, 0xcb61b38c, 0x9b64c2b0, 0x86d3d2d4, 0xa00ae278, 0xbdbdf21c,
    };
    uint32_t crc = ~0u;
    while (size--)
    {
        crc ^= *p++;
        crc = (crc >> 4) ^ table[crc & 15];
        crc = (crc >> 4) ^ table[crc & 15];
    }
    return ~crc;
}

int Pack_Validate(const PackBuffer* buf, const uint8_t* descriptor)
{
    for (int i = 0; i < PACK_HEADER; ++i)
        if (buf->record[i] != descriptor[i])
            return 0;
    return 1;
}

typedef struct
{
    PackBuffer* buf;
    ReadSector read;
    uint32_t budget;
    uint32_t fat;
    uint32_t cached;
    uint32_t data;
    uint32_t clusters;
    uint32_t spc;
} Volume;

static Volume sVolume;
static uint32_t sFirst, sCluster, sIndex, sCheckpoints;

static int readSector(Volume* v, uint32_t sector, uint8_t* dst)
{
    if (!v->budget)
        return 0;
    --v->budget;
    if (v->read(sector, dst))
        return 1;
    v->budget = 0;
    return 0;
}

static uint32_t mount(Volume* v)
{
    uint8_t* b = v->buf->directory;
    uint32_t start = 0;
    uint32_t limit = ~0u;

    if (!readSector(v, 0, b) || le16(b + 510) != 0xaa55)
        return 0;
    if (le16(b + 11) != 512 || le16(b + 22))
    {
        for (int i = 446; i < 510; i += 16)
        {
            if (b[i + 4] == 0x0b || b[i + 4] == 0x0c)
            {
                start = le32(b + i + 8);
                limit = le32(b + i + 12);
                break;
            }
        }
        if (!start || !readSector(v, start, b) || le16(b + 510) != 0xaa55)
            return 0;
    }

    uint32_t reserved = le16(b + 14);
    uint32_t sectors = le32(b + 32);
    uint32_t fatSize = le32(b + 36);
    v->spc = b[13];
    if (le16(b + 11) != 512 || !v->spc || (v->spc & (v->spc - 1)) ||
        !reserved || !b[16] || b[16] > 2 || le16(b + 17) || le16(b + 22) ||
        sectors > limit || sectors > ~start || !fatSize || fatSize > 0x200000)
        return 0;
    uint32_t skip = reserved + b[16] * fatSize;
    if (skip >= sectors)
        return 0;
    v->fat = start + reserved;
    v->data = start + skip;
    v->clusters = (sectors - skip) / v->spc;
    if (v->clusters > fatSize * 128 - 2 || v->clusters > 0x0fffffee)
        return 0;
    return le32(b + 44);
}

static int valid(const Volume* v, uint32_t cluster)
{
    return cluster - 2 < v->clusters;
}

static uint32_t next(Volume* v, uint32_t cluster)
{
    uint32_t sector = v->fat + cluster / 128;
    if (sector != v->cached)
    {
        if (!readSector(v, sector, v->buf->fat))
            return 0;
        v->cached = sector;
    }
    return le32(v->buf->fat + (cluster % 128) * 4) & 0x0fffffff;
}

static uint32_t firstSector(const Volume* v, uint32_t cluster)
{
    return v->data + (cluster - 2) * v->spc;
}

static int readRecord(Volume* v, uint32_t cluster, const uint8_t* descriptor)
{
    uint32_t first = cluster;
    uint32_t offset = PACK_OFFSET / 512;
    while (offset >= v->spc && valid(v, cluster))
    {
        offset -= v->spc;
        cluster = next(v, cluster);
    }
    if (!valid(v, cluster) || !readSector(v, firstSector(v, cluster) + offset, v->buf->record) ||
        !Pack_Validate(v->buf, descriptor))
        return 0;
    sFirst = sCluster = first;
    sIndex = 0;
    sCheckpoints = 0;
    sVolume = *v;
    return 1;
}

static int matches(const uint8_t* p, const char* name)
{
    for (; *name; ++name, ++p)
    {
        int c = *p;
        if (c >= 'a' && c <= 'z')
            c -= 'a' - 'A';
        if (c != *name)
            return 0;
    }
    return 1;
}

typedef struct
{
    uint32_t count;
    uint32_t clusters[512];
} Directories;

static void enqueue(Directories* dirs, uint32_t cluster)
{
    if (!dirs || dirs->count == sizeof(dirs->clusters) / sizeof(*dirs->clusters))
        return;
    for (uint32_t i = 0; i < dirs->count; ++i)
        if (dirs->clusters[i] == cluster)
            return;
    dirs->clusters[dirs->count++] = cluster;
}

static uint32_t scan(Volume* v, uint32_t dir, const uint8_t* descriptor, Directories* dirs)
{
    uint8_t* b = v->buf->directory;
    for (; valid(v, dir); dir = next(v, dir))
    {
        for (uint32_t s = 0; s < v->spc; ++s)
        {
            if (!readSector(v, firstSector(v, dir) + s, b))
                return 0;
            for (uint8_t* e = b; e < b + 512; e += 32)
            {
                if (!e[0])
                    return 0;
                if (e[0] == 0xe5 || e[0] == '.' || (e[11] & 8))
                    continue;
                uint32_t cluster = le16(e + 26) | (le16(e + 20) << 16);
                if (!valid(v, cluster))
                    continue;
                if (e[11] & 16)
                {
                    if (!descriptor && matches(e, "OOTMM      "))
                        return cluster;
                    enqueue(dirs, cluster);
                }
                else if (descriptor && matches(e + 8, "NDD") &&
                         le32(e + 28) == PACK_DISK_BYTES && readRecord(v, cluster, descriptor))
                    return 1;
            }
        }
    }
    return 0;
}

int Pack_ReadFat32(PackBuffer* buf, const uint8_t* descriptor, ReadSector read)
{
    sFirst = 0;
    Volume volume = { .buf = buf, .read = read, .budget = 4096 };
    uint32_t root = mount(&volume);
    if (!valid(&volume, root))
        return 0;
    uint32_t folder = scan(&volume, root, 0, 0);
    if (!volume.budget)
        return 0;

    Directories* dirs = malloc(sizeof(*dirs));
    if (!dirs)
        return (folder && scan(&volume, folder, descriptor, 0)) || scan(&volume, root, descriptor, 0);
    dirs->count = 0;
    if (folder)
        enqueue(dirs, folder);
    enqueue(dirs, root);
    int found = 0;
    for (uint32_t i = 0; i < dirs->count && volume.budget; ++i)
    {
        if (scan(&volume, dirs->clusters[i], descriptor, dirs))
        {
            found = 1;
            break;
        }
    }
    free(dirs);
    return found;
}

int Pack_ReadSdRange(uint8_t* dst, uint32_t offset, uint32_t length)
{
    Volume* v = &sVolume;
    if (!sFirst || offset >= PACK_DISK_BYTES || length > PACK_DISK_BYTES - offset)
        return 0;
    v->budget = 4096;
    uint32_t stride = PACK_SEEK_STEP / 512 / v->spc;
    uint32_t checkpoint = offset / PACK_SEEK_STEP;
    if (checkpoint > sCheckpoints)
        checkpoint = sCheckpoints;
    if (offset / 512 / v->spc < sIndex || checkpoint * stride > sIndex)
    {
        sCluster = checkpoint ? v->buf->sd.checkpoints[checkpoint - 1] : sFirst;
        sIndex = checkpoint * stride;
    }
    while (length)
    {
        uint32_t sector = offset / 512;
        while (sIndex < sector / v->spc && valid(v, sCluster))
        {
            sCluster = next(v, sCluster);
            ++sIndex;
            if (sIndex == (sCheckpoints + 1) * stride && valid(v, sCluster))
                v->buf->sd.checkpoints[sCheckpoints++] = sCluster;
        }
        if (!valid(v, sCluster))
        {
            sIndex = 0;
            sCluster = sFirst;
            return 0;
        }
        uint32_t skip = offset & 511;
        uint32_t n = 512 - skip;
        if (n > length)
            n = length;
        uint8_t* data = n == 512 ? dst : v->buf->directory;
        if (!readSector(v, firstSector(v, sCluster) + sector % v->spc, data))
            return 0;
        if (data != dst)
            for (uint32_t i = 0; i < n; ++i)
                dst[i] = data[skip + i];
        offset += n;
        dst += n;
        length -= n;
    }
    return 1;
}
