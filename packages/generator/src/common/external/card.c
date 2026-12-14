#include "device.h"
#include <string.h>

#define SC_CMD      0x1fff0000
#define SC_DATA0    0x1fff0004
#define SC_DATA1    0x1fff0008
#define SC_ID       0x1fff000c
#define SC_KEY      0x1fff0010
#define SC_BUFFER   0x1ffe0000

#define X_BOOT      0x1f800010
#define X_ID        0x1f800014
#define X_CFG       0x1f808000
#define X_KEY       0x1f808004
#define X_CMD_RD    0x1f808020
#define X_CMD_WR    0x1f808024
#define X_DATA_RD   0x1f808028
#define X_STATUS    0x1f808030
#define X_DMA       0x1f808200

#define ED_CART_CFG 0x08040000
#define ED_STATUS   0x08040004
#define ED_SPI      0x08040018
#define ED_CFG      0x0804001c
#define ED_KEY      0x08040020
#define ED_VERSION  0x0804002c
#define ROM_TITLE   0x10000020

static int scWait(void)
{
    while (!Pack_TimedOut())
    {
        uint32_t status = Pack_RegRead(SC_CMD);
        if (!(status & 0x80000000))
            return !(status & 0x40000000);
    }
    return 0;
}

static int scRead(uint32_t lba, uint8_t* dst)
{
    Pack_RegWrite(SC_DATA0, lba);
    Pack_RegWrite(SC_CMD, 'I');
    if (!scWait())
        return 0;
    Pack_RegWrite(SC_DATA0, SC_BUFFER);
    Pack_RegWrite(SC_DATA1, 1);
    Pack_RegWrite(SC_CMD, 's');
    return scWait() && Pack_Dma(dst, SC_BUFFER, 512);
}

static int sX;
static int sSpi;
static uint32_t sMode;
static uint32_t sSpeed;
static int sHighCapacity;
static uint8_t sResponse[17];

static int ready(void)
{
    while (!Pack_TimedOut())
        if (!(Pack_RegRead(sX ? X_STATUS : ED_STATUS) & (sX ? 0x80 : 0x10)))
            return 1;
    return 0;
}

static void mode(uint32_t reg, uint32_t bits)
{
    if (sX)
    {
        if (reg != sMode)
        {
            sMode = reg;
            Pack_RegWrite(X_STATUS, sSpeed);
            Pack_RegWrite(reg, 0xffff);
            if (!ready())
                return;
        }
        Pack_RegWrite(X_STATUS, sSpeed | (reg == X_DATA_RD ? bits / 4 : bits));
    }
    else
    {
        uint32_t cfg = reg == X_CMD_WR ? 0 : (reg == X_CMD_RD ? 8 : 24);
        Pack_RegWrite(ED_CFG, sSpeed | cfg | (bits < 8 ? 32 : 0));
    }
}

static uint32_t exchange(uint32_t reg, uint32_t val)
{
    if (Pack_TimedOut())
        return ~0u;
    if (!sX)
        reg = ED_SPI;
    Pack_RegWrite(reg, val);
    if (reg != X_DATA_RD && !ready())
        return ~0u;
    return reg == X_CMD_WR ? 0 : Pack_RegRead(reg);
}

static uint8_t readData(void)
{
    return exchange(X_DATA_RD, sX ? 0xffff : 0xff);
}

static int command(uint8_t cmd, uint32_t arg)
{
    uint8_t bytes[5] = { 0x40 | cmd, arg >> 24, arg >> 16, arg >> 8, arg };
    uint32_t crc = 0;
    mode(X_CMD_WR, 8);
    exchange(X_CMD_WR, 0xff);
    for (int i = 0; i < 5; ++i)
    {
        exchange(X_CMD_WR, bytes[i]);
        crc ^= bytes[i];
        for (int n = 0; n < 8; ++n)
            if ((crc <<= 1) & 0x100)
                crc ^= 0x12;
    }
    exchange(X_CMD_WR, (crc & 0xfe) | 1);
    if (sX && cmd == 18)
        return !Pack_TimedOut();

    sResponse[0] = 0xff;
    if (sX)
    {
        mode(X_CMD_RD, 8);
        sResponse[0] = exchange(X_CMD_RD, 0xffff);
    }
    mode(X_CMD_RD, 1);
    for (int n = 0; sResponse[0] & 0xc0; ++n)
    {
        if (n == 2048 || Pack_TimedOut())
            return 0;
        sResponse[0] = exchange(X_CMD_RD, sX ? 0xffff : sResponse[0]);
    }
    mode(X_CMD_RD, 8);
    int length = cmd == 2 || cmd == 9 ? 17 : 6;
    if (sSpi)
        length = (cmd == 8 || cmd == 58) && !(sResponse[0] & 4) ? 5 : 1;
    for (int i = 1; i < length; ++i)
        sResponse[i] = exchange(X_CMD_RD, sX ? 0xffff : 0xff);
    return !Pack_TimedOut();
}

static int spiInit(void)
{
    if (!command(0, 0) || sResponse[0] != 1)
        return 0;
    int v2 = command(8, 0x1aa) && !(sResponse[0] & 4);
    if (v2 && (sResponse[0] != 1 || sResponse[3] != 1 || sResponse[4] != 0xaa))
        return 0;

    int mmc = 0;
    for (int n = 0; n < 1024 && !Pack_TimedOut(); ++n)
    {
        if (!mmc)
        {
            if (!command(55, 0))
                return 0;
            if (sResponse[0] <= 1 && !command(41, v2 ? 0x40000000 : 0))
                return 0;
            mmc = !v2 && (sResponse[0] & 4);
        }
        if (mmc && !command(1, 0))
            return 0;
        if (sResponse[0] == 1)
            continue;
        if (sResponse[0])
            return 0;

        sHighCapacity = 0;
        if (v2)
        {
            if (!command(58, 0) || sResponse[0] || !(sResponse[1] & 0x80))
                return 0;
            sHighCapacity = sResponse[1] & 0x40;
        }
        if (!sHighCapacity && (!command(16, 512) || sResponse[0]))
            return 0;
        sSpeed = 1;
        return 1;
    }
    return 0;
}

static int edInit(void)
{
    uint32_t boot = sX ? Pack_RegRead(X_BOOT) : 0;
    if (boot & 2)
        sHighCapacity = boot & 4;
    else
    {
        sSpeed = sX ? 0 : (sSpi ? 2 : 6);
        mode(X_CMD_WR, 8);
        for (int i = 0; i < 10; ++i)
            exchange(X_CMD_WR, 0xff);
        if (sSpi)
            return spiInit();
        command(0, 0);
        int v2 = command(8, 0x1aa);
        for (int n = 0; ; ++n)
        {
            if (n == 1024 || !command(55, 0))
                return 0;
            if (v2 && !(sResponse[3] & 1))
                continue;
            if (!command(41, 0x40300000))
                return 0;
            if (sResponse[1] & 0x80)
                break;
        }
        sHighCapacity = v2 && (sResponse[1] & 0x40);
        if (!command(2, 0) || !command(3, 0))
            return 0;
        uint32_t rca = ((uint32_t)sResponse[1] << 24) | (sResponse[2] << 16);
        if (!command(9, rca) || !command(7, rca) || !command(55, rca) || !command(6, 2))
            return 0;
    }
    sSpeed = sX ? 0x10 : 4;
    return 1;
}

static int spiRead(uint32_t address, uint8_t* dst)
{
    if (!command(17, address) || sResponse[0])
        return 0;
    mode(X_DATA_RD, 8);
    for (int n = 0; n < 65536 && !Pack_TimedOut(); ++n)
    {
        uint8_t token = readData();
        if (token == 0xff)
            continue;
        if (token != 0xfe)
            return 0;
        for (int i = 0; i < 512; ++i)
            dst[i] = readData();
        readData();
        readData();
        return !Pack_TimedOut();
    }
    return 0;
}

static int edRead(uint32_t lba, uint8_t* dst)
{
    if (Pack_TimedOut() || (!sHighCapacity && lba > 0x7fffff))
        return 0;
    uint32_t address = sHighCapacity ? lba : lba * 512;
    if (sSpi)
        return spiRead(address, dst);
    if (!command(18, address))
        return 0;

    int ok = 0;
    mode(X_DATA_RD, 4);
    for (int n = 0; n < 65536 && !Pack_TimedOut(); ++n)
    {
        if (readData() & (sX ? 15 : 1))
            continue;
        if (sX)
        {
            mode(X_DATA_RD, 16);
            ok = Pack_Dma(dst, X_DMA, 512) && Pack_Dma(0, X_DMA, 8);
        }
        else
        {
            mode(X_DATA_RD, 8);
            for (int i = 0; i < 512; ++i)
                dst[i] = readData();
            for (int i = 0; i < 8; ++i)
                readData();
            ok = 1;
        }
        break;
    }
    if (!command(12, 0))
        return 0;
    if (sX)
    {
        mode(X_DATA_RD, 4);
        readData();
    }
    mode(X_DATA_RD, 8);
    if (sX)
        readData();
    for (int i = 0; i < 65536 && !Pack_TimedOut(); ++i)
        if (readData() == 0xff)
            return ok;
    return 0;
}

static int sSummerCart;

static int everDriveAccess(uint32_t lba, uint8_t* dst)
{
    uint32_t base = sX ? 0x04600014 : 0x04600024;
    uint32_t timing[4] = { 4, sX ? 12 : 4, 7, 3 };
    uint32_t saved[4];
    for (int i = 0; i < 4; ++i)
    {
        saved[i] = Pack_RegRead(base + 4 * i);
        Pack_RegWrite(base + 4 * i, timing[i]);
    }
    int ok = dst ? edRead(lba, dst) : edInit();
    for (int i = 0; i < 4; ++i)
        Pack_RegWrite(base + 4 * i, saved[i]);
    return ok;
}

static int cardSector(uint32_t lba, uint8_t* dst)
{
    if (Pack_TimedOut())
        return 0;
    Pack_Lock();
    int ok;
    if (sSummerCart)
    {
        Pack_RegWrite(SC_KEY, 0);
        Pack_RegWrite(SC_KEY, 0x5f554e4c);
        Pack_RegWrite(SC_KEY, 0x4f434b5f);
        ok = scRead(lba, dst);
        Pack_RegWrite(SC_KEY, ~0u);
    }
    else
    {
        uint32_t key = sX ? X_KEY : ED_KEY;
        Pack_RegWrite(key, sX ? 0xaa55 : 0x1234);
        ok = everDriveAccess(lba, dst);
        Pack_RegWrite(key, 0);
    }
    Pack_Unlock();
    return ok;
}

static int detectEdx(void)
{
    if ((Pack_RegRead(X_ID) >> 16) == 0xed64)
        return 1;
    Pack_RegWrite(X_CFG, 1);
    uint8_t title[20];
    for (int i = 0; i < 5; ++i)
    {
        uint32_t word = Pack_RegRead(ROM_TITLE + 4 * i);
        for (int j = 0; j < 4; ++j)
            title[4 * i + j] = word >> (24 - 8 * j);
    }
    Pack_RegWrite(X_CFG, 0);
    return !memcmp(title, "ED64 SD boot", 12) || !memcmp(title, "EverDrive bootloader", 20);
}

int Pack_ReadCard(PackBuffer* buf, const uint8_t* descriptor)
{
    int ok = 0;
    Pack_RegWrite(SC_KEY, 0);
    Pack_RegWrite(SC_KEY, 0x5f554e4c);
    Pack_RegWrite(SC_KEY, 0x4f434b5f);
    sSummerCart = Pack_RegRead(SC_ID) == 0x53437632;
    if (sSummerCart)
    {
        if (scWait())
        {
            Pack_RegWrite(SC_DATA1, 1);
            Pack_RegWrite(SC_CMD, 'i');
            ok = scWait() && Pack_ReadFat32(buf, descriptor, cardSector);
        }
        Pack_RegWrite(SC_KEY, ~0u);
        return ok;
    }

    sMode = 0;
    sSpi = 0;
    Pack_RegWrite(X_KEY, 0xaa55);
    sX = detectEdx();
    if (sX)
        ok = everDriveAccess(0, 0) && Pack_ReadFat32(buf, descriptor, cardSector);
    Pack_RegWrite(X_KEY, 0);
    if (sX)
        return ok;

    Pack_RegWrite(ED_KEY, 0x1234);
    uint32_t version = Pack_RegRead(ED_VERSION) & 0xffff;
    if (version >= 0x100 && version < 0x400)
    {
        sSpi = 1;
        if (version >= 0x116)
        {
            Pack_RegWrite(ED_CART_CFG, 0);
            sSpi = Pack_RegRead(ROM_TITLE + 4) != 0x20534420;
            Pack_RegWrite(ED_CART_CFG, 1);
        }
        ok = everDriveAccess(0, 0) && Pack_ReadFat32(buf, descriptor, cardSector);
    }
    Pack_RegWrite(ED_KEY, 0);
    return ok;
}
