#include <combo/dark_link.h>
#include <combo/custom.h>
#include <combo/object_id.h>

Gfx* DarkLink_DrawModel(PlayState* play, void** skeleton, Vec3s* joints, s32 count,
                        void* override, void* post, Actor* actor, Gfx* gfx)
{
    int adult = !!comboIsLinkAdult();
#if defined(GAME_OOT)
    u16 id = adult ? OBJECT_LINK_BOY : OBJECT_LINK_CHILD;
    int index = adult;
#else
    u16 id = adult ? CUSTOM_OBJECT_ID_MM_ADULT_LINK : OBJECT_LINK_CHILD;
    int index = 2 + adult;
#endif
    int slot = Object_GetSlot(&play->objectCtx, id);
#if defined(GAME_OOT)
    void* player = slot >= 0 && slot < OBJECT_EXCHANGE_BANK_MAX ? play->objectCtx.status[slot].segment : NULL;
#else
    void* player = slot >= 0 && slot < OBJECT_EXCHANGE_BANK_MAX ? play->objectCtx.slots[slot].segment : NULL;
#endif
    if (!player)
        player = comboGetObject(id);
    const u32* table = comboCacheGetFile(CUSTOM_DARK_LINK_LIST_TABLE);
    u8* mesh = table && player ? comboCacheGetFile(table[index]) : NULL;
    if (!mesh)
        return SkelAnime_DrawFlex(play, skeleton, joints, count, override, post, actor, gfx);

    u32 saved = gSegments[11];
    gSegments[11] = (u32)mesh & 0x1fffffff;
    gSPSegment(gfx++, 14, player);
    gSPSegment(gfx++, 10, table + 4);
    gSPSegment(gfx++, 11, mesh);
    gfx = SkelAnime_DrawFlex(play, (void**)(mesh + 16), joints, mesh[0], override, post, actor, gfx);
    gSegments[11] = saved;
    gSPSegment(gfx++, 10, gSegments[10]);
    gSPSegment(gfx++, 11, saved);
    gSPSegment(gfx++, 14, gSegments[14]);
    return gfx;
}

#if defined(GAME_OOT)
PATCH_CALL(0x808bf840, DarkLink_DrawModel);
PATCH_CALL(0x808bf8e0, DarkLink_DrawModel);
#endif
