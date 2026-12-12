#ifndef FORM_INSTRUMENT_SCALE_H
#define FORM_INSTRUMENT_SCALE_H

typedef struct
{
    s16 frame, x, y, z;
} InstrumentScale;

static Vec3f sampleScale(const InstrumentScale* keys, unsigned count, f32 frame)
{
    unsigned i = 1;
    while (i + 1 < count && keys[i].frame < (int)frame)
        ++i;
    const InstrumentScale* a = &keys[i - 1];
    const InstrumentScale* b = &keys[i];
    f32 t = (MIN(frame, (f32)keys[count - 1].frame) - a->frame) / (b->frame - a->frame);
    return (Vec3f){ (a->x + (b->x - a->x) * t) * .01f, (a->y + (b->y - a->y) * t) * .01f,
                    (a->z + (b->z - a->z) * t) * .01f };
}
#define SAMPLE(keys, frame) sampleScale(keys, ARRAY_COUNT(keys), frame)

#endif
