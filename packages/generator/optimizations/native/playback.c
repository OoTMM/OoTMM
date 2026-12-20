typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#define HALF(p, off) (*(u16*)((p) + (off)))
#define WORD(p, off) (*(u32*)((p) + (off)))
#define FLOAT(p, off) (*(float*)((p) + (off)))
#define PTR(p, off) (*(u8**)((p) + (off)))
#define CONSTANT(addr) (*(const float*)(addr))

__attribute__((section(".sampleState")))
void sampleState(const u8 *note, u8 *out, const u8 *params)
{
    const int mode = *(const signed char*)0x8020352e;
    const int pan = params[2] & 127;
    const int effects = params[4];
    int flags = (note[216] & 0xf0) | (effects & 3);
    int mix = note[217];
    float rate = FLOAT(params, 8);
    float volume = FLOAT(params, 12);
    const float *curve = (const float*)0x801d5d28;
    float left, right;

    if (rate < 2.0f) {
        mix &= ~2;
        if (rate > CONSTANT(0x801e04e8))
            rate = CONSTANT(0x801e04e8);
    } else {
        mix |= 2;
        rate = rate > CONSTANT(0x801e04ec) ? CONSTANT(0x801e04f0) : rate * 0.5f;
    }
    HALF(out, 12) = (int)(rate * 32768.0f);
    if (note[57] && mode == 1) {
        const u16 *delay = (const u16*)0x801d5824;
        out[4] = delay[pan >> 1];
        out[3] = delay[63 - (pan >> 1)];
        mix |= 1;
        curve = (const float*)0x801d5928;
    } else if (note[57] && mode == 0) {
        int stereo = pan < 32 ? 4 : pan > 96 ? 8 : 0;
        out[3] = out[4] = 0;
        mix &= ~1;
        curve = (const float*)0x801d5b28;
        switch ((effects >> 4) & 3) {
        case 1: stereo = effects & 12; break;
        case 2: stereo |= effects & 12; break;
        case 3: stereo ^= effects & 12; break;
        }
        flags |= stereo;
    } else if (mode == 3) {
        flags &= ~3;
    } else {
        flags |= effects & 12;
    }
    if (mode == 3) {
        left = right = CONSTANT(0x801e04e0);
    } else {
        left = curve[pan];
        right = curve[127 - pan];
    }
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    HALF(out, 8) = (int)(volume * left * CONSTANT(0x801e04e4));
    HALF(out, 10) = (int)(volume * right * CONSTANT(0x801e04e4));
    out[0] = flags;
    out[1] = mix;
    out[2] = params[1];
    out[5] = params[0];
    out[6] = note[222];
    out[7] = params[24];
    HALF(out, 14) = HALF(params, 26);
    WORD(out, 16) = WORD(note, 232);
    WORD(out, 20) = WORD(params, 20);
    out[25] = params[3];
}

__attribute__((section(".channelSound")))
void channelSound(u8 *channel, int updateVolume, int updateFrequency)
{
    const u8 *player = PTR(channel, 80);
    const int volume = (channel[1] & 0x40) || updateVolume;
    const int pan = channel[1] & 0x20;
    float frequency = FLOAT(channel, 60);
    if (volume) {
        float gain = FLOAT(channel, 48) * FLOAT(channel, 44) * FLOAT(player, 48);
        if ((player[0] & 0x20) && (channel[3] & 0x20))
            gain *= FLOAT(player, 40);
        FLOAT(channel, 56) = gain * gain;
    }
    if (pan)
        WORD(channel, 52) = channel[10] * channel[11];
    if (updateFrequency) {
        channel[1] |= 0x80;
        frequency *= FLOAT(player, 52);
    }
    for (int i = 0; i < 4; i++) {
        u8 *layer = PTR(channel, 84 + 4 * i);
        if (!layer || !(layer[0] & 128) || !PTR(layer, 60))
            continue;
        int init = layer[0] & 1;
        if ((channel[1] & 128) || init)
            FLOAT(layer, 84) = FLOAT(layer, 64) * frequency;
        if (volume || init)
            FLOAT(layer, 80) = FLOAT(layer, 72) * FLOAT(channel, 56);
        if (init) layer[0] &= ~1;
        if (pan || init)
            layer[7] = (WORD(channel, 52) + layer[6] * (128 - channel[11])) >> 7;
    }
    channel[1] = 0;
}
