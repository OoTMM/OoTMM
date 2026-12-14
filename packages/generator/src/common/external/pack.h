#ifndef COMBO_EXTERNAL_PACK_H
#define COMBO_EXTERNAL_PACK_H

#include <stdint.h>

#define PACK_DISK_BYTES 0x03dec800u
#define PACK_OFFSET     (64 * 85 * 232)
#define PACK_HEADER     16
#define PACK_START      (65 * 85 * 232)
#define PACK_MAX_BLOCK  (85 * 232)
#define PACK_TAG        0x40000000u
#define PACK_INDEX      0xf1110000u
#define PACK_SEEK_STEP  0x80000u

typedef struct
{
    uint32_t offset, length, index;
    uint32_t track, block, sector;
} PackBlock;

typedef int (*ReadSector)(uint32_t lba, uint8_t* dst);

typedef struct
{
    union {
        uint8_t record[512];
        struct {
            uint8_t header[PACK_HEADER];
            uint32_t checkpoints[PACK_DISK_BYTES / PACK_SEEK_STEP];
        } sd;
    };
    uint8_t directory[512];
    uint8_t fat[512];
} PackBuffer;

int Pack_Validate(const PackBuffer* buf, const uint8_t* descriptor);
int Pack_ReadFat32(PackBuffer* buf, const uint8_t* descriptor, ReadSector read);
int Pack_ReadSdRange(uint8_t* dst, uint32_t offset, uint32_t length);
int Pack_Locate(uint32_t offset, PackBlock* block);
uint32_t Pack_Crc(const uint8_t* p, uint32_t size);

#endif
