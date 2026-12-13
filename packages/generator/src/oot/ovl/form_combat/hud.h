#ifndef OOT_FORM_COMBAT_HUD_H
#define OOT_FORM_COMBAT_HUD_H

#include <combo/oot/form_combat.h>
#include <combo/oot/regs.h>
#include <combo/custom.h>
#include <combo/item.h>
#include <combo/player.h>

enum
{
    LABEL_ATTACK, LABEL_RETURN, LABEL_JUMP, LABEL_DIVE, LABEL_DOWN,
    LABEL_ONE, LABEL_TWO, LABEL_THREE, LABEL_FOUR, LABEL_FIVE,
    LABEL_CURL, LABEL_SURFACE, LABEL_SWIM, LABEL_PUNCH, LABEL_POUND, LABEL_SHOOT
};

static u8 sNativeButtons[5];
static u8 sPreviousButtons[5];
static u8 sOwnedButtons;
static u8 sCustomA;

static void restoreALabel(PlayState* play)
{
    if (sCustomA)
    {
        InterfaceContext* hud = &play->interfaceCtx;
        u16 action = hud->unk_1f0;
        hud->unk_1f0 = 0xffff;
        Interface_SetDoAction(play, action);
        sCustomA = 0;
    }
}

static void* labelTexture(u8* object, int label)
{
    return object + 0x2000 + label * 0x180;
}

static int actionLabelA(PlayState* play, Player* p, u8 form, u8 action)
{
    InterfaceContext* hud = &play->interfaceCtx;
    int native = hud->unk_1f0;
    int grounded = p->actor.bgCheckFlags & BGCHECKFLAG_GROUND;
    int water = !!(p->stateFlags1 & PLAYER_ACTOR_STATE_WATER);

    if (native == DO_ACTION_PUTAWAY && p->leftHandType == PLAYER_MODELTYPE_LH_BOTTLE)
        return -1;
    if (native != DO_ACTION_NONE && native != DO_ACTION_ATTACK && native != DO_ACTION_PUTAWAY &&
        native != DO_ACTION_DIVE && native != DO_ACTION_DOWN)
        return -1;
    if (p->stateFlags1 & (PLAYER_ACTOR_STATE_TALKING | PLAYER_ACTOR_STATE_GET_ITEM |
                          PLAYER_ACTOR_STATE_CUTSCENE_FROZEN | PLAYER_ACTOR_STATE_HOLD_ITEM))
        return -1;
    if (form == ITEM_OOT_FORM_DEKU)
    {
        if (action == FORM_ACTION_GLIDE || action == FORM_ACTION_GLIDE_STRUGGLE)
            return LABEL_DOWN;
        if (action == FORM_ACTION_BURROW)
            return LABEL_JUMP;
        if (gOotFormWaterHopActive && gOotFormRemainingHops < 5)
            return LABEL_ONE + gOotFormRemainingHops;
        if (grounded)
        {
            if (dekuFlowerForEntry(play, p))
                return LABEL_DIVE;
            if (!water && !(p->stateFlags1 & PLAYER_STATE1_SHIELDING))
                return LABEL_ATTACK;
        }
    }
    else if (form == ITEM_OOT_FORM_GORON && action != FORM_ACTION_GORON_POUND)
    {
        if (OotForm_GoronRolling())
            return LABEL_RETURN;
        if (!(p->stateFlags1 & PLAYER_STATE1_SHIELDING))
            return LABEL_CURL;
    }
    else if (form == ITEM_OOT_FORM_ZORA && water)
    {
        return gOotFormZoraSink ? LABEL_SURFACE : LABEL_SWIM;
    }
    return -1;
}

static void Form_UpdateHud(PlayState* play, int after)
{
    InterfaceContext* hud = &play->interfaceCtx;
    if (after <= 0)
    {
        int changed = 0;
        for (unsigned i = 0; i < 5; ++i)
        {
            sPreviousButtons[i] = gSaveContext.buttonStatus[i];
            if (sOwnedButtons & (1 << i))
            {
                changed |= gSaveContext.buttonStatus[i] != sNativeButtons[i];
                gSaveContext.buttonStatus[i] = sNativeButtons[i];
            }
        }
        sOwnedButtons = 0;
        if (after < 0)
        {
            restoreALabel(play);
            if (changed && gSaveContext.hudVisibilityMode == 50)
            {
                gSaveContext.hudVisibilityMode = 0;
                Interface_ChangeHudVisibilityMode(50);
            }
        }
        return;
    }
    Player* p = GET_PLAYER(play);
    u8 form = FORM_MASK;
    if (!p || play->pauseCtx.state || play->msgCtx.msgMode || OotForm_CutsceneFrame() ||
        p->csAction || p->rideActor || play->transitionTrigger || play->shootingGalleryStatus > 1 ||
        (p->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_TALKING | PLAYER_ACTOR_STATE_GET_ITEM |
         PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2 | PLAYER_ACTOR_STATE_CUTSCENE_FROZEN)) ||
        (p->stateFlags2 & (PLAYER_STATE2_USING_OCARINA | PLAYER_STATE2_CRAWLING)) ||
        play->sceneId == SCE_OOT_FISHING_POND ||
        (play->sceneId == SCE_OOT_BOMBCHU_BOWLING_ALLEY && Flags_GetSwitch(play, 0x38)))
    {
        restoreALabel(play);
        return;
    }

    for (unsigned i = 0; i < 5; ++i)
        sNativeButtons[i] = gSaveContext.buttonStatus[i];
    for (unsigned i = 1; i < 4; ++i)
    {
        u8 item = gSave.info.equips.buttonItems[i];
        if (OotForm_ItemBlocked(item))
            gSaveContext.buttonStatus[i] = BTN_DISABLED;
    }
    int inWater = (p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) != 0;
    if (form != ITEM_NONE && !hud->restrictions.buttonB && !hud->unk_1fa &&
        (!inWater || form == ITEM_OOT_FORM_ZORA))
        gSaveContext.buttonStatus[0] = BTN_ENABLED;
    if (form == ITEM_OOT_FORM_ZORA && inWater && !hud->restrictions.buttonA)
        gSaveContext.buttonStatus[4] = BTN_ENABLED;
    int changed = 0;
    for (unsigned i = 0; i < 5; ++i)
    {
        if (gSaveContext.buttonStatus[i] != sNativeButtons[i])
            sOwnedButtons |= 1 << i;
        changed |= gSaveContext.buttonStatus[i] != sPreviousButtons[i];
    }
    if (changed)
    {
        gSaveContext.hudVisibilityMode = 0;
        Interface_ChangeHudVisibilityMode(50);
    }

    int label = actionLabelA(play, p, form, OotForm_CombatAction(play));
    if (label >= 0)
    {
        hud->unk_1ee = hud->unk_1f0;
        hud->unk_1ec = 0;
        hud->unk_1f4 = 0.f;
        sCustomA = 1;
    }
    else
        restoreALabel(play);
}

static void drawBLabel(PlayState* play, void* texture)
{
    int x = R_B_LABEL_X(1);
    int y = R_B_LABEL_Y(1);
    int step = 102400 / R_B_LABEL_SCALE(1);
    OPEN_DISPS(play->state.gfxCtx);
    gDPPipeSync(OVERLAY_DISP++);
    gDPSetCombineLERP(OVERLAY_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                     PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
    gDPLoadTextureBlock_4b(OVERLAY_DISP++, texture, G_IM_FMT_IA, 48, 16, 0, G_TX_WRAP, G_TX_WRAP, 0, 0, 0, 0);
    gSPTextureRectangle(OVERLAY_DISP++, x << 2, y << 2, (x + 48) << 2, (y + 16) << 2,
                        G_TX_RENDERTILE, 0, 0, step, step);
    CLOSE_DISPS();
}

static void drawNutCount(PlayState* play)
{
    int nuts = gSave.info.inventory.ammo[ITS_OOT_NUTS];
    int x = R_ITEM_AMMO_X(0);
    int y = R_ITEM_AMMO_Y(0);
    u8* digits = (u8*)0x020035c0;
    OPEN_DISPS(play->state.gfxCtx);
    gDPPipeSync(OVERLAY_DISP++);
    gDPSetCombineLERP(OVERLAY_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                     PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
    if (!nuts)
    {
        gDPSetPrimColor(OVERLAY_DISP++, 0, 0, 100, 100, 100, play->interfaceCtx.bAlpha);
    }
    else if (nuts == kMaxNuts[gSave.info.inventory.upgrades.dekuNut])
    {
        gDPSetPrimColor(OVERLAY_DISP++, 0, 0, 120, 255, 0, play->interfaceCtx.bAlpha);
    }
    if (nuts >= 10)
        OVERLAY_DISP = Gfx_TextureIA8(OVERLAY_DISP, digits + 64 * (nuts / 10), 8, 8, x, y, 8, 8, 1024, 1024);
    OVERLAY_DISP = Gfx_TextureIA8(OVERLAY_DISP, digits + 64 * (nuts % 10), 8, 8, x + 6, y, 8, 8, 1024, 1024);
    CLOSE_DISPS();
}

static int Form_DrawHud(PlayState* play)
{
    u8 form = FORM_MASK;
    Player* p = GET_PLAYER(play);
    if (form == ITEM_NONE || !p || play->pauseCtx.state || OotForm_CutsceneFrame() ||
        (p->stateFlags1 & PLAYER_ACTOR_STATE_EPONA) || play->shootingGalleryStatus > 1 ||
        (play->sceneId == SCE_OOT_BOMBCHU_BOWLING_ALLEY && Flags_GetSwitch(play, 0x38)))
        return 0;
    u8* object = comboGetObject(CUSTOM_OBJECT_ID_FORM_HUD);
    if (!object)
        return 0;
    u8 action = OotForm_CombatAction(play);
    int label = actionLabelA(play, p, form, action);
    if (label >= 0)
        gFormHudALabel = labelTexture(object, label);
    void (*drawItem)(PlayState*, void*, s16) = (void*)0x800748dc;
    if (form == ITEM_OOT_FORM_FIERCE_DEITY)
    {
        drawItem(play, object + 0x1000, 0);
    }
    else if (form == ITEM_OOT_FORM_DEKU)
    {
        if (action == FORM_ACTION_GLIDE || action == FORM_ACTION_GLIDE_STRUGGLE)
        {
            if (gSave.info.inventory.items[ITS_OOT_NUTS] == ITEM_OOT_NUT)
            {
                drawItem(play, object, 0);
                drawNutCount(play);
            }
        }
        else if (gSave.info.playerData.isMagicAcquired)
        {
            drawBLabel(play, labelTexture(object, LABEL_SHOOT));
        }
    }
    else if (form == ITEM_OOT_FORM_GORON)
    {
        if (action != FORM_ACTION_GORON_POUND)
            drawBLabel(play, labelTexture(object, OotForm_GoronRolling() ? LABEL_POUND : LABEL_PUNCH));
    }
    else if (form == ITEM_OOT_FORM_ZORA)
    {
        int swimming = (p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
            (!gOotFormZoraSink || !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND));
        drawBLabel(play, labelTexture(object, swimming ? LABEL_DIVE : LABEL_PUNCH));
    }
    return 1;
}

#endif
