#include <combo.h>
#include <combo/custom.h>
#include <combo/dma.h>
#include <combo/external.h>
#include "device.h"

extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32);
extern void __osPiGetAccess(void);
extern void __osPiRelAccess(void);
extern void __osResetGlobalIntMask(u32);

static u32 sDescriptor[4] __attribute__((section(".data"))) = { 0 };
EXPORT_SYMBOL(EXTERNAL_DPAD, sDescriptor);
static u32 sPackDescriptor[4] __attribute__((section(".data"))) = { 0 };
EXPORT_SYMBOL(EXTERNAL_PACK, sPackDescriptor);

static PackBuffer* sPending;
static int sCardMounted;
static u32 sMask;
static int sLive;
static char sStatus[] = "Pack DD 00000000";
static const char* sMessage;
static u32 sStart;
static int sPiError;
static ALIGNED(16) u8 sDma[512];

static u32 count(void)
{
    u32 value;
    __asm__ volatile("mfc0 %0,$9" : "=r"(value));
    return value;
}

int Pack_TimedOut(void)
{
    return sPiError || count() - sStart > 2 * 46875000u;
}

static int waitPi(void)
{
    for (int i = 0; i < 65536; ++i)
        if (!(IO_READ(PI_STATUS_REG) & (PI_STATUS_DMA_BUSY | PI_STATUS_IO_BUSY)))
            return 1;
    sPiError = 1;
    return 0;
}

void Pack_Begin(void)
{
    sStart = count();
    sPiError = 0;
}

void Pack_Lock(void)
{
    if (sLive)
    {
        __osPiGetAccess();
        sMask = __osDisableInt();
    }
}

void Pack_Unlock(void)
{
    if (sLive)
    {
        waitPi();
        __osRestoreInt(sMask);
        __osPiRelAccess();
    }
}

void Pack_Poll(int sleep)
{
    if (!sLive)
        return;
    Pack_Unlock();
    if (sleep)
        Sleep_Usec(200);
    Pack_Lock();
}

uint32_t Pack_RegRead(uint32_t address)
{
    return waitPi() ? IO_READ(address) : ~0u;
}

void Pack_RegWrite(uint32_t address, uint32_t value)
{
    if (waitPi())
        IO_WRITE(address, value);
}

int Pack_Dma(u8* dst, uint32_t address, uint32_t size)
{
    if (size > sizeof(sDma) || !size || !waitPi())
        return 0;
    osInvalDCache(sDma, sizeof(sDma));
    IO_WRITE(PI_DRAM_ADDR_REG, (u32)sDma & 0x1fffffff);
    IO_WRITE(PI_CART_ADDR_REG, address);
    IO_WRITE(PI_WR_LEN_REG, size - 1);
    if (!waitPi())
    {
        IO_WRITE(PI_STATUS_REG, PI_STATUS_RESET | PI_STATUS_CLR_INTR);
        return 0;
    }
    IO_WRITE(PI_STATUS_REG, PI_STATUS_CLR_INTR);
    if (dst)
        memcpy(dst, sDma, size);
    return 1;
}

void External_Init(void)
{
    int required = sPackDescriptor[0] == 0x4f455832 && sPackDescriptor[1] == 0x5041434b;
    const u8* descriptor = (const u8*)(required ? sPackDescriptor : sDescriptor);
    if (!required && (sDescriptor[0] != 0x4f455831 || sDescriptor[1] != 0x44504144 || sDescriptor[2] != PACK_TEXTURE))
        return;

    sMessage = "Pack unavailable";
    PackBuffer* buf = malloc(sizeof(PackBuffer));
    if (!buf)
        goto failed;

    u32 mask = __osDisableInt();
    int ok = 0;
    int disk = 0;
    Pack_Begin();
    if (waitPi() && !(IO_READ(MI_INTR_REG) & MI_INTR_PI))
    {
        disk = Pack_DrivePresent();
        if (disk)
            ok = Pack_ReadDisk(buf) && Pack_Validate(buf, descriptor);
        else
        {
            sStatus[5] = 'S';
            ok = Pack_ReadCard(buf, descriptor);
        }
        waitPi();
    }
    if (ok && disk && required)
        __osResetGlobalIntMask(0x800);
    __osRestoreInt(mask);
    if (!ok || sPiError)
        goto failed;
    if (!required)
    {
        sPending = buf;
        return;
    }

    u32 size = comboDmaLoadFile(NULL, PACK_INDEX);
    if (size != sPackDescriptor[2] || size < 16 || size > 0x8000)
        goto failed;
    uint32_t* index = malloc(size);
    if (!index)
        goto failed;
    comboDmaLoadFile(index, PACK_INDEX);
    if (Pack_Crc((const u8*)index, size) != sPackDescriptor[3] ||
        index[1] < PACK_START || index[1] > PACK_DISK_BYTES ||
        index[2] > size / 4 || index[3] > size / 16 ||
        16 + index[2] * 4 + index[3] * 16 > size ||
        (index[0] && Pack_Crc(buf->record + PACK_HEADER, PACK_TEXTURE) != index[0]))
        goto failed;
    sLive = 1;
    sCardMounted = !disk;
    if (!Pack_StartWorker(index, disk))
        goto failed;
    if (index[0])
        sPending = buf;
    else if (disk)
        free(buf);
    sMessage = sStatus;
    return;

failed:
    if (required)
        Fault_AddHungupAndCrashImpl("External assets", "Check matching NDD file");
    if (buf)
        free(buf);
}

void External_Apply(void* keep)
{
    if (!sPending && !sLive)
        return;
    if (sPending)
    {
        void* texture = (u8*)keep + CUSTOM_KEEP_DPAD;
        memcpy(texture, sPending->record + PACK_HEADER, PACK_TEXTURE);
        osWritebackDCache(texture, PACK_TEXTURE);
        if (!sCardMounted)
            free(sPending);
        sPending = NULL;
    }
    u32 crc = sLive ? sPackDescriptor[3] : sDescriptor[3];
    for (int i = 0; i < 8; ++i)
        sStatus[8 + i] = "0123456789abcdef"[(crc >> (28 - 4 * i)) & 15];
    sMessage = sStatus;
}

const char* External_Status(void)
{
    return sMessage;
}
