#include <combo.h>
#include <combo/dma.h>

int comboMultibyteCharSize(u8 c)
{
    switch (c)
    {
    case 0x14:
        return 2;
    case 0x1b:
    case 0x1c:
    case 0x1d:
    case 0x1e:
    case 0x1f:
        return 3;
    }
    return 1;
}

static u32 convertEnemyHint(u8* dst, const u8* src, u32 size)
{
    u8* out = dst;
    static const u8 header[] = { 8, 0, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
    static const u8 colors[] = { 0, 1, 2, 3, 5, 6, 4, 7 };
    memcpy(out, header, sizeof(header));
    out += sizeof(header);
    for (u32 i = 0; i < size; ++i)
    {
        u8 c = src[i];
        switch (c)
        {
        case 0x01: *out++ = 0x11; break;
        case 0x02: goto end;
        case 0x04: *out++ = 0x10; break;
        case 0x05:
            if (++i < size)
                *out++ = colors[src[i] & 7];
            break;
        case 0x08: *out++ = 0x17; break;
        case 0x09: *out++ = 0x18; break;
        case 0x0f: *out++ = 0x16; break;
        case 0x1a: dst[1] = 1; break;
        case 0x96: *out++ = 0x9d; break;
        case 0xa4: *out++ = 0xb5; break;
        default: *out++ = c; break;
        }
    }
end:
    *out++ = 0xbf;
    return out - dst;
}

/* Instant text */
static int DisplayTextBox_LoadFile(u8* dst, u32 vromAddr, u32 size)
{
    u8 buffer[1024];
    int ret;
    u32 i;
    u8 c;
    int len;

    if (vromAddr & VROM_FOREIGN_OFFSET)
    {
        ret = LoadFile(dst, vromAddr, size);
        size = convertEnemyHint(buffer, dst, size);
        gPlay->msgCtx.msgLength = size;
        gPlay->msgCtx.font.messageEnd = (u8*)size;
    }
    else
    {
        ret = LoadFile(buffer, vromAddr, size);
    }
    i = 0;

    /* Copy header */
    while (i < 11)
        *dst++ = buffer[i++];

    /* Set fast text */
    *dst++ = 0x17;
    while (i < size)
    {
        c = buffer[i++];
        if (c == 0x1e)
        {
            /* Disable fast text */
            *dst++ = 0x18;
        }
        *dst++ = c;

        len = comboMultibyteCharSize(c);
        while (len-- > 1)
            *dst++ = buffer[i++];

        switch (c)
        {
        case 0x10:
        case 0x12:
        case 0x1e:
            /* Inject extra fast text marker */
            *dst++ = 0x17;
            break;
        }
    }
    return ret;
}

PATCH_CALL(0x80151200, DisplayTextBox_LoadFile);
PATCH_CALL(0x8015126c, DisplayTextBox_LoadFile);
