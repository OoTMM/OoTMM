#include <combo/oot/form.h>
#include <combo/item.h>

static int EnNiw_CanCarry(void)
{
    u8 form = OotPlayerForm();

    return form == ITEM_NONE || form == ITEM_OOT_FORM_GORON || form == ITEM_OOT_FORM_ZORA;
}

static int EnNiw_OfferGetItem(Actor* actor, PlayState* play, s16 item, f32 xzRange, f32 yRange)
{
    if (!EnNiw_CanCarry())
        return 0;
    return Actor_OfferGetItem(actor, play, item, xzRange, yRange);
}
PATCH_CALL(0x8088b324, EnNiw_OfferGetItem);

static void EnNiw_OfferCarry(Actor* actor, PlayState* play)
{
    if (EnNiw_CanCarry())
        Actor_OfferCarry(actor, play);
}
PATCH_CALL(0x8088b408, EnNiw_OfferCarry);
PATCH_CALL(0x8088bc6c, EnNiw_OfferCarry);
