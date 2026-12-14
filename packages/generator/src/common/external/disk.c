#include "device.h"

#define DD_BUFFER       0x05000400
#define DD_DATA         0x05000500
#define DD_CMD_STATUS   0x05000508
#define DD_BM_CTL       0x05000510
#define DD_SEQ_CTL      0x05000518
#define DD_HOST_SECBYTE 0x05000528
#define DD_SEC_BYTE     0x05000530
#define DD_ID           0x05000540

#define REQUEST         0x40000000
#define BM_ERROR        0x08000000
#define BM_IRQ          0x04000000
#define MECHA_IRQ       0x02000000
#define PRESENT         0x01000000
#define MECHA_ERROR     0x00020000

int Pack_Locate(uint32_t offset, PackBlock* block)
{
    static const uint16_t starts[] = {0, 158, 316, 465, 614, 763, 912, 1061, 1175};
    static const uint8_t sizes[] = {232, 216, 208, 192, 176, 160, 144, 128, 112};
    uint32_t pos = 0;
    uint32_t lba = 0;
    if (offset < PACK_START || offset >= PACK_DISK_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
    {
        int head = i >= 8;
        int zone = head ? 15 - i : i;
        uint32_t tracks = starts[zone + 1] - starts[zone] - 12;
        uint32_t sector = sizes[zone + head];
        uint32_t length = sector * 85;
        if (offset < pos + length * tracks * 2)
        {
            uint32_t n = (offset - pos) / length;
            block->offset = pos + n * length;
            block->length = length;
            block->sector = sector;
            block->index = lba + n - 65;
            block->track = head ? 0x1000 + starts[zone] + tracks - 1 - n / 2 : starts[zone] + n / 2;
            block->block = ((lba + n) ^ ((lba + n) >> 1)) & 1;
            return 1;
        }
        pos += length * tracks * 2;
        lba += tracks * 2;
    }
    return 0;
}

int Pack_DrivePresent(void)
{
    uint32_t id = Pack_RegRead(DD_ID) >> 16;
    return id == 3 || id == 4;
}

static int command(uint32_t cmd, uint32_t data)
{
    Pack_RegWrite(DD_DATA, data);
    Pack_RegWrite(DD_CMD_STATUS, cmd);
    while (!Pack_TimedOut())
    {
        uint32_t status = Pack_RegRead(DD_CMD_STATUS);
        if (status & MECHA_IRQ)
        {
            Pack_RegWrite(DD_BM_CTL, 0x01000000);
            return !(status & MECHA_ERROR);
        }
        Pack_Poll(1);
    }
    return 0;
}

static int readBlock(uint8_t* data, uint32_t track, uint32_t block, uint32_t sector, uint32_t size, int reset)
{
    uint32_t offset = 0;
    Pack_Lock();
    Pack_RegWrite(DD_BM_CTL, 0x10000000);
    Pack_RegWrite(DD_BM_CTL, 0x01000000);
    if ((!reset || command(0x00090000, 0)) &&
        (Pack_RegRead(DD_CMD_STATUS) & PRESENT) &&
        (!reset || command(0x00080000, 0)) &&
        command(0x00010001, track << 16))
    {
        Pack_RegWrite(DD_SEC_BYTE, (0x5900 + sector + 7) << 16);
        Pack_RegWrite(DD_HOST_SECBYTE, (sector - 1) << 16);
        Pack_RegWrite(DD_SEQ_CTL, 0x40000000);
        Pack_RegWrite(DD_BM_CTL, 0xc0000000 | (block * 90 << 16));
        while (offset < size && !Pack_TimedOut())
        {
            uint32_t status = Pack_RegRead(DD_CMD_STATUS);
            if ((status & (BM_ERROR | MECHA_ERROR)) || !(status & PRESENT))
                break;
            if (!(status & BM_IRQ))
            {
                Pack_Poll(0);
                continue;
            }
            if (!(status & REQUEST) || !Pack_Dma(data + offset, DD_BUFFER, sector))
                break;
            offset += sector;
            Pack_Poll(0);
        }
    }
    Pack_RegWrite(DD_BM_CTL, 0x10000000);
    Pack_RegWrite(DD_BM_CTL, 0x01000000);
    Pack_RegWrite(DD_SEQ_CTL, 0);
    Pack_Unlock();
    return offset >= size;
}

int Pack_ReadDisk(PackBuffer* buf)
{
    return readBlock(buf->record, 32, 0, 232, PACK_HEADER + PACK_TEXTURE, 1);
}

int Pack_ReadDiskBlock(const PackBlock* b, uint8_t* data)
{
    return readBlock(data, b->track, b->block, b->sector, b->length, 0);
}
