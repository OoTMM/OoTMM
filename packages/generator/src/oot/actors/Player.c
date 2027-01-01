#include <combo.h>
#include <combo/custom.h>
#include <combo/player.h>
#include <combo/mask.h>
#include <combo/oot/form.h>
#include <combo/oot/form_combat.h>
#include <combo/config.h>
#include <combo/global.h>
#include <combo/dpad.h>
#include <combo/multi.h>
#include <combo/actor.h>
#include <combo/hint.h>
#include <combo/entrance.h>
#include <combo/door_cargo.h>
#include <combo/souls.h>
#include <assets/oot/objects/object_ru1.h>
#include <actors/En_Kanban/En_Kanban.h>
#include <combo/oot/player_action.h>
#include <actors/Custom_En_Bom/Custom_En_Bom.h>
#include <combo/inventory.h>

s16 Camera_GetInputDirYaw(Camera* camera);

void ArrowCycle_Handle(Player* link, PlayState* play);
void Ocarina_HandleCustomSongs(Player* link, PlayState* play);

void Player_UpdateKamaroMaskOoT(PlayState* play, Player* link, Input* input);
void Player_StopKamaroMaskOoT(PlayState* play, Player* link);
void Player_ResetKamaroMaskStateOoT(Player* link);
s32 Player_IsKamaroMaskActiveOoT(Player* link);

static Input sKamaroInput;
static s32 sKamaroInputValid;
static s8 sRutoRoom;

static void Door_CheckRutoPickup(PlayState* play);

void* Player_AllocObjectBuffer(u32 size)
{
    static void* sBuffer;

    if (!sBuffer)
        sBuffer = malloc(size);
    return sBuffer;
}

static void maskToggle(PlayState* play, Player* player, u8 maskId)
{
    /* Set the mask */
    if (player->mask)
        player->mask = 0;
    else
        player->mask = maskId;

    /* Play a sfx */
    PlaySound(0x835);
}

static void Player_UseBoots(PlayState* play, Player* this, int bootsId)
{
    if (gSave.info.equips.equipment.boots == bootsId)
        gSave.info.equips.equipment.boots = 1;
    else
        gSave.info.equips.equipment.boots = bootsId;
    UpdateEquipment(play, GET_PLAYER(play));
    PlaySound(0x835);
}

void Player_UseItem(PlayState* play, Player* link, s16 itemId)
{
    void (*Player_UseItemImpl)(PlayState* play, Player* link, s16 itemId);
    u8 prevMask;

    if (itemId == ITEM_OOT_FORM_ATTACK)
    {
        if (link != GET_PLAYER(play) || OotPlayerForm() == ITEM_NONE)
            return;
        itemId = ITEM_NONE;
    }
    if (OotForm_ItemBlocked(itemId))
        return;
    prevMask = link->mask;
    switch (itemId)
    {
    case ITEM_OOT_FORM_DEKU:
    case ITEM_OOT_FORM_GORON:
    case ITEM_OOT_FORM_ZORA:
    case ITEM_OOT_FORM_FIERCE_DEITY:
        OotForm_Use(play, link, itemId);
        break;
    case ITEM_OOT_WEIRD_EGG:
        g.triggerWeirdEgg = 1;
        break;
    case ITEM_OOT_POCKET_EGG:
        g.triggerPocketEgg = 1;
        break;
    case ITEM_OOT_MASK_BLAST:
        maskToggle(play, link, MASK_BLAST);
        break;
    case ITEM_OOT_MASK_STONE:
        maskToggle(play, link, MASK_STONE);
        break;
    case ITEM_OOT_MASK_KAMARO:
        maskToggle(play, link, MASK_KAMARO);
        break;
    case ITEM_OOT_BOOTS_IRON:
        Player_UseBoots(play, link, 2);
        break;
    case ITEM_OOT_BOOTS_HOVER:
        Player_UseBoots(play, link, 3);
        break;
    case ITEM_OOT_TUNIC_GORON:
    case ITEM_OOT_TUNIC_ZORA:
    {
        int tunic = itemId - ITEM_OOT_TUNIC_KOKIRI + 1;
        gSave.info.equips.equipment.tunics = gSave.info.equips.equipment.tunics == tunic ? 1 : tunic;
        UpdateEquipment(play, link);
        PlaySound(0x835);
        break;
    }
    default:
    {
        Player_UseItemImpl = OverlayAddr(0x80834000);
        int waterOcarina = link == GET_PLAYER(play) && OotPlayerForm() == ITEM_OOT_FORM_ZORA &&
            (link->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
            (itemId == ITEM_OOT_OCARINA_FAIRY || itemId == ITEM_OOT_OCARINA_TIME);
        if (waterOcarina)
        {
            if (!gOotFormZoraSink || !(link->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
                play->interfaceCtx.restrictions.ocarina)
                return;
            link->stateFlags1 &= ~PLAYER_ACTOR_STATE_WATER;
        }
        Player_UseItemImpl(play, link, itemId);
        if (waterOcarina)
            link->stateFlags1 |= PLAYER_ACTOR_STATE_WATER;
        break;
    }
    }

    if (prevMask != link->mask)
        Interface_LoadItemIconImpl(play, 0);
}

PATCH_CALL(0x8083212c, Player_UseItem);

s32 Player_CustomActionToMeleeWeapon(s32 itemAction) {
    if (itemAction == PLAYER_CUSTOM_IA_GREAT_FAIRY_SWORD) {
        return 3; // PLAYER_IA_SWORD_BIGGORON
    }

    s32 meleeWeapon = itemAction - PLAYER_IA_FISHING_POLE;

    if ((meleeWeapon > 0) && (meleeWeapon < 6)) {
        return meleeWeapon;
    } else {
        return 0;
    }
}

PATCH_FUNC(0x80079C2C, Player_CustomActionToMeleeWeapon)

static s32 Player_FormMeleeWeaponHeld(Player* player)
{
    if (player->actor.id == ACTOR_PLAYER && OotPlayerForm() == ITEM_OOT_FORM_GORON)
        return 0;
    return Player_CustomActionToMeleeWeapon(player->equippedItemAction);
}
PATCH_FUNC(0x80079c54, Player_FormMeleeWeaponHeld);

static int prepareMask(PlayState* play, u16 objectId, int needsMatrix)
{
    void* obj;

    obj = comboGetObject(objectId);
    if (!obj)
        return 0;

    OPEN_DISPS(play->state.gfxCtx);
    if (needsMatrix)
        gSPMatrix(POLY_OPA_DISP++, 0x0d0001c0, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPSegment(POLY_OPA_DISP++, 0x0a, obj);
    CLOSE_DISPS();

    return 1;
}

typedef struct {
    u16 objectId;
    u32 displayList;
    u8 needsMatrix;
} ExtendedMaskDraw;

static const ExtendedMaskDraw sExtendedMaskDraws[] = {
    { CUSTOM_OBJECT_ID_MASK_OOT_KEATON, CUSTOM_OBJECT_MASK_OOT_KEATON_0, 1 },
    { CUSTOM_OBJECT_ID_MASK_OOT_SKULL,  CUSTOM_OBJECT_MASK_OOT_SKULL_0,  1 },
    { CUSTOM_OBJECT_ID_MASK_OOT_SPOOKY, CUSTOM_OBJECT_MASK_OOT_SPOOKY_0, 1 },
    { CUSTOM_OBJECT_ID_MASK_OOT_BUNNY,  CUSTOM_OBJECT_MASK_OOT_BUNNY_0,  0 },
    { CUSTOM_OBJECT_ID_MASK_OOT_GORON,  CUSTOM_OBJECT_MASK_OOT_GORON_0,  1 },
    { CUSTOM_OBJECT_ID_MASK_OOT_ZORA,   CUSTOM_OBJECT_MASK_OOT_ZORA_0,   1 },
    { CUSTOM_OBJECT_ID_MASK_OOT_GERUDO, CUSTOM_OBJECT_MASK_OOT_GERUDO_0, 1 },
    { CUSTOM_OBJECT_ID_MASK_OOT_TRUTH,  CUSTOM_OBJECT_MASK_OOT_TRUTH_0,  1 },
    { 0, 0, 0 }, // Blast
    { 0x24e | MASK_FOREIGN_OBJECT, 0x0a000820, 1 }, // Stone
    { 0x25f | MASK_FOREIGN_OBJECT, 0x0a000ef0, 1 }, // Kamaro
};

static void DrawExtendedMaskStandard(PlayState* play, const ExtendedMaskDraw* mask)
{
    if (!prepareMask(play, mask->objectId, mask->needsMatrix))
        return;

    OPEN_DISPS(play->state.gfxCtx);
    gSPDisplayList(POLY_OPA_DISP++, mask->displayList);
    CLOSE_DISPS();
}

static void DrawExtendedMaskBlast(PlayState* play, Player* link)
{
    u8 opacity;

    if (!prepareMask(play, 0x01dd | MASK_FOREIGN_OBJECT, 1))
        return;
    if (gBlastMaskDelayAcc > 0x11)
        opacity = 0;
    else
        opacity = 0xff - (gBlastMaskDelayAcc * 0x0f);

    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 0x09, kDListEmpty);

    if (opacity)
    {
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, opacity);
        gSPDisplayList(POLY_OPA_DISP++, 0x0a0005c0);
    }
    else
    {
        gSPSegment(POLY_OPA_DISP++, 0x08, kDListEmpty);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0xff);
        gSPDisplayList(POLY_OPA_DISP++, 0x0a000440);
    }
    CLOSE_DISPS();
}

void comboDrawExtendedMask(void)
{
    PlayState* play;
    Player* link;
    int index;

    play = gPlay;
    link = GET_PLAYER(play);
    if (!link->mask)
        return;

    index = link->mask - 1;
    if (index >= ARRAY_COUNT(sExtendedMaskDraws))
        return;

    if (index == 8)
        DrawExtendedMaskBlast(play, link);
    else
        DrawExtendedMaskStandard(play, &sExtendedMaskDraws[index]);
}

u8 gOotChildSwordVariant = 0xff;
u8 gOotChildSwordEquippedVariant = 0xff;
u8 gOotChildShieldEquippedVariant = 0xff;

u8 OotChildSword_GetVariant(void)
{
    u8 owned = OotChildSword_GetOwnedMask();

    if (gOotChildSwordVariant >= 3 ||
        !(owned & (1u << gOotChildSwordVariant)))
    {
        if (owned & 0x04)
            gOotChildSwordVariant = 2;
        else if (owned & 0x02)
            gOotChildSwordVariant = 1;
        else
            gOotChildSwordVariant = 0;
    }

    return gOotChildSwordVariant;
}

u8 OotChildSword_GetEquippedVariant(void)
{
    u8 owned;
    if (gSave.info.equips.equipment.swords != 1)
        return 0xff;
    owned = OotChildSword_GetOwnedMask() & 0x07;
    if (gOotChildSwordEquippedVariant >= 3 ||
        !(owned & (1u << gOotChildSwordEquippedVariant)))
        gOotChildSwordEquippedVariant = OotChildSword_GetVariant();
    return gOotChildSwordEquippedVariant;
}

u8 OotChildSword_GetDamageVariant(void)
{
    u8 variant;

    variant = OotChildSword_GetEquippedVariant();
    return variant < 3 ? variant : 0;
}

u8 OotChildShield_GetEquippedVariant(void)
{
    u8 owned;
    u8 selected;
    u8 shield;

    if (gSave.info.equips.equipment.shields != 1)
        return 0xff;
    owned = gSharedCustomSave.ootChildShields;
    if (gOotChildShieldEquippedVariant >= OOT_CHILD_SHIELD_MAX || !(owned & (1u << gOotChildShieldEquippedVariant)))
    {
        selected = OotChildShield_GetVariant();

        if (selected < OOT_CHILD_SHIELD_MAX && (owned & (1u << selected)))
            gOotChildShieldEquippedVariant = selected;
        else
        {
            for (shield = 0;
                 shield < OOT_CHILD_SHIELD_MAX;
                 shield++)
            {
                if (owned & (1u << shield))
                {
                    gOotChildShieldEquippedVariant = shield;
                    return shield;
                }
            }

            return 0xff;
        }
    }

    return gOotChildShieldEquippedVariant;
}

static void updateKokiriSwordLength(void)
{
    float* dst;

    dst = (float*)0x800f7bb8;

    switch (OotChildSword_GetEquippedVariant())
    {
    case 0: *dst = 3000.f; break;
    case 1: *dst = 3000.f; break;
    case 2: *dst = 4000.f; break;
    }
}

typedef int (*Player_HoldsBrokenKnifeFunc)(Player* player);

static int Player_HoldsBrokenKnifeWrapper(Player* player)
{
    Player_HoldsBrokenKnifeFunc Player_HoldsBrokenKnifeImpl;

    if (player->heldItemId == ITEM_OOT_GREAT_FAIRY_SWORD)
        return 0;

    Player_HoldsBrokenKnifeImpl = (Player_HoldsBrokenKnifeFunc)0x80079ca4;
    return Player_HoldsBrokenKnifeImpl(player);
}

PATCH_CALL(0x8007b8f4, Player_HoldsBrokenKnifeWrapper);
PATCH_CALL(0x80835b34, Player_HoldsBrokenKnifeWrapper);

s32 Player_CanSpinAttackWrapper(Player* this) {
    typedef s32 (*Player_HoldsBrokenKnifeFunc)(Player* player);
    Player_HoldsBrokenKnifeFunc Player_HoldsBrokenKnife =
        (Player_HoldsBrokenKnifeFunc)0x80079ca4;

    s8 sp3C[4];
    s8* iter;
    s8* iter2;
    s8 temp1;
    s8 temp2;
    s32 i;

    if (this->heldItemAction == PLAYER_IA_DEKU_STICK) {
        return false;
    }

    if (this->heldItemId != ITEM_OOT_GREAT_FAIRY_SWORD && Player_HoldsBrokenKnife(this)) {
        return false;
    }

    iter = &this->controlStickSpinAngles[0];
    iter2 = &sp3C[0];

    for (i = 0; i < 4; i++, iter++, iter2++) {
        if ((*iter2 = *iter) < 0) {
            return false;
        }

        *iter2 *= 2;
    }

    temp1 = sp3C[0] - sp3C[1];

    if (ABS(temp1) < 10) {
        return false;
    }

    iter2 = &sp3C[1];

    for (i = 1; i < 3; i++, iter2++) {
        temp2 = *iter2 - *(iter2 + 1);

        if ((ABS(temp2) < 10) || (temp2 * temp1 < 0)) {
            return false;
        }
    }

    return true;
}

PATCH_FUNC(0x808356bc, Player_CanSpinAttackWrapper);

s32 Player_BiggoronSwordHealthWrapper(PlayState* play, Player* this)
{
    typedef void (*func_800849EC_t)(PlayState*);
    func_800849EC_t func_800849EC_addr;

    func_800849EC_addr = (func_800849EC_t)0x8006fad0;

    if (this->heldItemAction != PLAYER_IA_SWORD_BIGGORON)
        return 0;
    if (this->heldItemId == ITEM_OOT_GREAT_FAIRY_SWORD)
        return 1;
    if (gSaveContext.save.info.isBiggoronSword)
        return 1;
    if (gComboConfig.giantsKnifeDurabilityOot == 101)
        return 1;
    if (gSaveContext.save.info.playerData.swordHealth > 0)
    {
        if (--gSaveContext.save.info.playerData.swordHealth == 0)
        {
            EffectSsStick_Spawn(play, &this->bodyPartsPos[PLAYER_BODYPART_R_HAND], this->actor.shape.rot.y + 0x8000);
            func_800849EC_addr(play);
            Player_PlaySfx(this, NA_SE_IT_MAJIN_SWORD_BROKEN);
        }
    }
    return 1;
}

PATCH_FUNC(0x80840c3c, Player_BiggoronSwordHealthWrapper);

void Player_NativeSetupRoll(Player* this, PlayState* play, void* continuation);

static void Player_FormSetupRoll(Player* this, PlayState* play)
{
    u8 form = this->actor.id == ACTOR_PLAYER ? OotPlayerForm() : ITEM_NONE;
    if (form == ITEM_OOT_FORM_DEKU || form == ITEM_OOT_FORM_GORON)
        return;
    Player_NativeSetupRoll(this, play, OverlayAddr(0x80839cd4));
}
PATCH_FUNC(0x80839ccc, Player_FormSetupRoll);

static void Player_FormTargetRoll(Player* player, PlayState* play)
{
    if (player == GET_PLAYER(play) && OotPlayerForm() == ITEM_OOT_FORM_ZORA)
    {
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (combat && combat->tryZoraJumpKick && combat->tryZoraJumpKick(combat, play, player))
            return;
    }
    Player_FormSetupRoll(player, play);
}
PATCH_CALL(0x80839fe0, Player_FormTargetRoll);

static void Player_FormForwardRoll(Player* player, PlayState* play)
{
    if (player == GET_PLAYER(play) && OotPlayerForm() == ITEM_OOT_FORM_ZORA)
    {
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (combat && combat->zoraFinArmed &&
            ((s32 (*)(Player*, PlayState*))OverlayAddr(0x80839e84))(player, play))
            return;
    }
    Player_FormSetupRoll(player, play);
}
PATCH_CALL(0x80839d78, Player_FormForwardRoll);

static void Player_FormUpdateZTargeting(Player* player, PlayState* play)
{
    TargetContext* target = &play->actorCtx.targetCtx;
    int sameTarget = player == GET_PLAYER(play) && OotPlayerForm() == ITEM_OOT_FORM_ZORA &&
        player->focusActor && target->arrowPointedActor == player->focusActor && !target->unk_94;
    if (sameTarget)
        target->unk_94 = player->focusActor;
    ((void (*)(Player*, PlayState*))OverlayAddr(0x80834cb0))(player, play);
    if (sameTarget)
        target->unk_94 = NULL;
}
PATCH_CALL(0x80847184, Player_FormUpdateZTargeting);

int OotForm_NativeRolling(Player* player)
{
    return player->actionFunc == OverlayAddr(0x808427bc);
}

static void Player_FormAirborneLanding(PlayState* play, SkelAnime* skel, LinkAnimationHeader* animation,
                                       f32 speed, f32 start, f32 end, u8 mode, f32 morph)
{
    if (skel == &GET_PLAYER(play)->skelAnime && OotForm_CombatAction(play) == FORM_ACTION_DEKU_HOP_SPIN)
        animation = (LinkAnimationHeader*)&gPlayerAnim_form_deku_landing;
    LinkAnimation_Change(play, skel, animation, speed, start, end, mode, morph);
}
PATCH_CALL(0x808423fc, Player_FormAirborneLanding);

static s32 Player_FormHandleSlopes(PlayState* play, Player* player, CollisionPoly* floorPoly)
{
    const f32* age = player->ageProperties;
    if (player == GET_PLAYER(play) && OotForm_ZoraSwimming() && !gOotFormZoraSink &&
        player->actor.depthInWater >= age[0x24 / 4])
        return 0;
    return ((s32 (*)(PlayState*, Player*, CollisionPoly*))OverlayAddr(0x8083c3dc))(play, player, floorPoly);
}
PATCH_CALL(0x80846760, Player_FormHandleSlopes);

void Player_NativeWaterUpdate(PlayState* play, Player* player, void* continuation);

static void Player_FormWaterUpdate(PlayState* play, Player* player)
{
    int formSwim = player == GET_PLAYER(play) && OotForm_ZoraSwimming();
    if (player == GET_PLAYER(play))
    {
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (combat && combat->actor.update && combat->waterOwnsAction &&
            combat->waterOwnsAction(combat, play, player))
            formSwim = 1;
    }
    void* action = player->actionFunc;
    if (formSwim)
        player->actionFunc = OverlayAddr(0x80843728);
    Player_NativeWaterUpdate(play, player, OverlayAddr(0x8083b5f8));
    if (formSwim)
        player->actionFunc = action;
    if (player == GET_PLAYER(play) && OotPlayerForm() == ITEM_OOT_FORM_ZORA)
        player->underwaterTimer = 0;
}
PATCH_FUNC(0x8083b5f0, Player_FormWaterUpdate);

s32 Player_NativeEnvironmentalHazard(PlayState* play);

static s32 Player_FormEnvironmentalHazard(PlayState* play)
{
    if (play->roomCtx.curRoom.behaviorType2 == ROOM_BEHAVIOR_TYPE2_HOT &&
        OotPlayerForm() == ITEM_OOT_FORM_GORON)
        return 0;
    return Player_NativeEnvironmentalHazard(play);
}
PATCH_FUNC(0x80079dd0, Player_FormEnvironmentalHazard);

s32 Player_BlockJumpLedgeGrab(Player* player)
{
    if (!(player->stateFlags2 & PLAYER_STATE2_19))
        return 0;
    if (player != GET_PLAYER(gPlay))
        return 1;

    u8 form = OotPlayerForm();
    int backflip = player->av1.actionVar1 == 2;
    if (form == ITEM_OOT_FORM_DEKU)
    {
        int sideHop = player->av1.actionVar1 == 1 || player->av1.actionVar1 == 3;
        int waterSideHop = sideHop && gOotFormWaterHopActive && player->ledgeClimbType >= 2;
        return !gOotFormRemainingHops || !(backflip || waterSideHop);
    }
    return !backflip || (form != ITEM_OOT_FORM_ZORA && form != ITEM_OOT_FORM_FIERCE_DEITY);
}

static void Player_FormAction(Player* player, PlayState* play)
{
    if (player == GET_PLAYER(play) && !(player->stateFlags2 & PLAYER_STATE2_GRABBED))
    {
        if (OotForm_CutsceneFrame())
        {
            player->actor.speed = player->speedXZ = 0.f;
            return;
        }
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (combat && combat->actor.update && combat->playerAction)
        {
            if (combat->playerAction(combat, play, player))
                return;
        }
    }
    ((void (*)(Player*, PlayState*))player->actionFunc)(player, play);
}
PATCH_CALL(0x80847cd0, Player_FormAction);

static void Player_FormWaterEffects(PlayState* play, Player* player)
{
    if (player == GET_PLAYER(play))
    {
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (combat && combat->actor.update && combat->waterEffects &&
            combat->waterEffects(combat, play, player))
            return;
    }
    ((void (*)(PlayState*, Player*))OverlayAddr(0x8083b7a0))(play, player);
}
PATCH_CALL(0x80847bc8, Player_FormWaterEffects);

f32 OotForm_DekuJumpVelocity(f32 speedXZ, u8 remainingHops, int waterHop)
{
    f32 speed = speedXZ > IREG(66) / 100.f ? IREG(67) / 100.f :
        IREG(68) / 100.f + IREG(69) * speedXZ / 1000.f;
    if ((waterHop || Config_Flag(CFG_OOT_AIR_PHYSICS_MM)) && speedXZ <= IREG(66) / 100.f)
        speed = MAX(8.f, speed);
    return MAX(4.f, speed * (0.3f + (5 - remainingHops) * 0.18f));
}

static void Player_FormLedgeTakeoff(Player* player, LinkAnimationHeader* animation, f32 speed, PlayState* play, u16 sfx)
{
    u8 form = player == GET_PLAYER(play) ? OotPlayerForm() : ITEM_NONE;
    if (form == ITEM_OOT_FORM_DEKU)
        speed = OotForm_DekuJumpVelocity(player->speedXZ, gOotFormRemainingHops, 0);
    else if ((form == ITEM_OOT_FORM_FIERCE_DEITY || form == ITEM_OOT_FORM_ZORA) &&
             Config_Flag(CFG_OOT_AIR_PHYSICS_MM) && player->speedXZ <= IREG(66) / 100.f)
        speed = MAX(5.f, speed);

    ((void (*)(Player*, LinkAnimationHeader*, f32, PlayState*, u16))OverlayAddr(0x80836a40))(
        player, animation, speed, play, sfx);
}
PATCH_CALL(0x808386c0, Player_FormLedgeTakeoff);

static s32 Player_FormLedgeDiveWater(PlayState* play, CollisionContext* colCtx, f32 x, f32 z,
                                     f32* surfaceY, WaterBox** box)
{
    u8 form = OotPlayerForm();
    if (form != ITEM_NONE && form != ITEM_OOT_FORM_ZORA)
        return 0;
    return WaterBox_GetSurface1(play, colCtx, x, z, surfaceY, box);
}
PATCH_CALL(0x80838d90, Player_FormLedgeDiveWater);

static void Player_FormLeaveGround(Player* player, PlayState* play)
{
    u16 leave = 0;
    int ownsFall = 0;
    void* action = player->actionFunc;
    if (player == GET_PLAYER(play) && OotPlayerForm() == ITEM_OOT_FORM_GORON)
    {
        leave = player->actor.bgCheckFlags & BGCHECKFLAG_GROUND_LEAVE;
        player->actor.bgCheckFlags &= ~BGCHECKFLAG_GROUND_LEAVE;
        FormCombatActor* combat = OotForm_CombatActor(play);
        ownsFall = Config_Flag(CFG_OOT_AIR_PHYSICS_MM) && combat && combat->roll && combat->roll->curlFrame &&
            !(player->state3 & PLAYER_STATE3_1);
        if (ownsFall)
            player->state3 |= PLAYER_STATE3_1;
    }
    ((void (*)(Player*, PlayState*))OverlayAddr(0x80838b3c))(player, play);
    if (ownsFall && player->actionFunc == action)
        player->state3 &= ~PLAYER_STATE3_1;
    player->actor.bgCheckFlags |= leave;
}
PATCH_CALL(0x80847a74, Player_FormLeaveGround);

static s32 Player_FormCatchLedge(Player* player, PlayState* play)
{
    u8 form = player == GET_PLAYER(play) ? OotPlayerForm() : ITEM_NONE;
    if (form == ITEM_OOT_FORM_GORON || form == ITEM_OOT_FORM_DEKU)
        return 0;
    return ((s32 (*)(Player*, PlayState*))OverlayAddr(0x808387dc))(player, play);
}
PATCH_CALL(0x80838e38, Player_FormCatchLedge);

static s32 Player_FormShieldOnBack(Player* player)
{
    u8 form = player->actor.id == ACTOR_PLAYER ? OotPlayerForm() : ITEM_NONE;
    if (form != ITEM_NONE)
        return form == ITEM_OOT_FORM_DEKU || form == ITEM_OOT_FORM_GORON;
    return gSave.age != AGE_ADULT && player->currentShield == 2;
}
PATCH_FUNC(0x80079488, Player_FormShieldOnBack);

static s32 Player_FormTwoHanded(Player* player)
{
    if (player->actor.id == ACTOR_PLAYER && OotPlayerForm() == ITEM_OOT_FORM_FIERCE_DEITY &&
        OotForm_DeitySwordInHand(player))
        return 1;

    return player->heldItemAction == PLAYER_CUSTOM_IA_GREAT_FAIRY_SWORD ||
        (player->heldItemAction >= PLAYER_IA_SWORD_BIGGORON && player->heldItemAction <= PLAYER_IA_HAMMER);
}
PATCH_FUNC(0x80079c78, Player_FormTwoHanded);

s32 Player_NativeGuardEntry(void* first, void* second, void* continuation);

static int Player_FormGuardBlocked(PlayState* play, Player* player)
{
    if (player == GET_PLAYER(play) && OotPlayerForm() != ITEM_NONE)
    {
        FormCombatActor* combat = OotForm_CombatActor(play);
        return combat && combat->actor.update && combat->guardBlocked;
    }
    return 0;
}

static s32 Player_FormFullGuard(Player* player, PlayState* play)
{
    if ((player == GET_PLAYER(play) && OotPlayerForm() == ITEM_OOT_FORM_FIERCE_DEITY) ||
        Player_FormGuardBlocked(play, player))
        return 0;
    return Player_NativeGuardEntry(player, play, OverlayAddr(0x8083a38c));
}
PATCH_FUNC(0x8083a384, Player_FormFullGuard);

static s32 Player_FormUpperGuard(PlayState* play, Player* player)
{
    if (Player_FormGuardBlocked(play, player))
        return 0;
    if (player == GET_PLAYER(play) && OotPlayerForm() == ITEM_OOT_FORM_FIERCE_DEITY &&
        player->heldItemAction == PLAYER_IA_NONE && player->itemAction == PLAYER_IA_NONE)
    {
        u32 parallel = player->stateFlags1 & PLAYER_STATE1_PARALLEL;
        player->stateFlags1 |= PLAYER_STATE1_PARALLEL;
        s32 result = Player_NativeGuardEntry(play, player, OverlayAddr(0x808327bc));
        player->stateFlags1 = (player->stateFlags1 & ~PLAYER_STATE1_PARALLEL) | parallel;
        return result;
    }
    return Player_NativeGuardEntry(play, player, OverlayAddr(0x808327bc));
}
PATCH_FUNC(0x808327b4, Player_FormUpperGuard);

static void Player_FormBgCheck(PlayState* play, Actor* actor, f32 wallHeight, f32 wallRadius,
                               f32 ceilingHeight, u32 flags)
{
    if (Door_IsShaftLaunch() && actor->velocity.y > 0.f && actor == &GET_PLAYER(play)->actor)
        flags &= ~(UPDBGCHECKINFO_FLAG_WALL | UPDBGCHECKINFO_FLAG_CEILING | UPDBGCHECKINFO_FLAG_FLOOR);
    gFormPlayerBgCheck(play, actor, wallHeight, wallRadius, ceilingHeight, flags);
}
PATCH_CALL(0x80845e28, Player_FormBgCheck);

s32 Player_FormLedgeClimbType(PlayState* play, Player* player)
{
    const f32* age = player->ageProperties;

    if (player->yDistToLedge >= age[0x14 / 4] ||
        (player == GET_PLAYER(play) && (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
         !gOotFormZoraSink && OotForm_ZoraSwimming() >= FORM_SWIM_ENTER))
        return 4;
    return player->yDistToLedge >= age[0x18 / 4] ? 3 : 2;
}

typedef s32 (*RegisterCollider)(PlayState*, CollisionCheckContext*, Collider*);

static s32 Player_FormSetBody(PlayState* play, CollisionCheckContext* ctx, Collider* collider, RegisterCollider reg)
{
    Player* player = GET_PLAYER(play);
    if (collider == &player->cylinder.base && OotPlayerForm() != ITEM_NONE)
    {
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (combat && combat->skipBodyCollision &&
            combat->skipBodyCollision(combat, play, player, reg == CollisionCheck_SetOC))
            return -1;
    }
    return reg(play, ctx, collider);
}

static s32 Player_FormSetBodyOC(PlayState* play, CollisionCheckContext* ctx, Collider* collider)
{
    return Player_FormSetBody(play, ctx, collider, CollisionCheck_SetOC);
}
PATCH_CALL(0x80847ec0, Player_FormSetBodyOC);

static s32 Player_FormSetBodyAC(PlayState* play, CollisionCheckContext* ctx, Collider* collider)
{
    return Player_FormSetBody(play, ctx, collider, CollisionCheck_SetAC);
}
PATCH_CALL(0x80847efc, Player_FormSetBodyAC);

static s32 Player_FormSetBodyAT(PlayState* play, CollisionCheckContext* ctx, Collider* collider)
{
    return Player_FormSetBody(play, ctx, collider, CollisionCheck_SetAT);
}
PATCH_CALL(0x80847f18, Player_FormSetBodyAT);

void Player_UpdateWrapper(Player* this, PlayState* play)
{
    Input* kamaroInput;
    updateKokiriSwordLength();

    if (gBlastMaskDelayAcc)
    {
        gBlastMaskDelayAcc--;
        if (!gBlastMaskDelayAcc)
            Interface_LoadItemIconImpl(play, 0);
    }

    if (!gSave.info.playerData.isMagicAcquired)
        gSave.info.playerData.magic = 0;
    ArrowCycle_Handle(this, play);
    sKamaroInputValid = 0;
    int formInput = OotForm_ControlsInput();
    Input savedInput = play->state.input[0];
    Input nativeInput = savedInput;
    if (g.jinxTimer)
    {
        --g.jinxTimer;
        u8 item = gSave.info.equips.buttonItems[0];
        if (OotPlayerForm() == ITEM_NONE && !this->rideActor &&
            ((item >= ITEM_OOT_SWORD_KOKIRI && item <= ITEM_OOT_SWORD_KNIFE_BIGGORON) ||
             item == ITEM_OOT_SWORD_KNIFE_BROKEN || item == ITEM_OOT_GREAT_FAIRY_SWORD))
        {
            if (nativeInput.press.button & B_BUTTON)
                PlaySound(NA_SE_SY_ERROR);
            nativeInput.press.button &= ~B_BUTTON;
            nativeInput.cur.button &= ~B_BUTTON;
            formInput = 1;
        }
    }
    Dpad_Update(play);
    OotForm_BeforeUpdate(play, this, &nativeInput);
    formInput = formInput || nativeInput.press.button != savedInput.press.button;
    if (formInput)
        play->state.input[0] = nativeInput;
    void* actionBeforeUpdate = this->actionFunc;
    int formSwim = OotForm_ZoraSwimming();
    int formOwnsFall = (OotForm_GoronRolling() || formSwim) && !(this->state3 & PLAYER_STATE3_1);
    if (formOwnsFall)
        this->state3 |= PLAYER_STATE3_1;
    Player_Update(this, play);
    Door_UpdatePlayerArrival(play);
    Door_UpdateLaunch(this);
    if (play->sceneId == SCE_OOT_INSIDE_JABU_JABU && sRutoRoom != play->roomCtx.curRoom.num)
        Door_CheckRutoPickup(play);

    if (formOwnsFall && this->actionFunc == actionBeforeUpdate)
        this->state3 &= ~PLAYER_STATE3_1;
    OotForm_AfterUpdate(play, this);
    kamaroInput = sKamaroInputValid ? &sKamaroInput : &nativeInput;
    if (!(this->stateFlags1 & (PLAYER_ACTOR_STATE_HOLD_ITEM | PLAYER_ACTOR_STATE_CUTSCENE_FROZEN)) && !Player_UsingItem(this) && GET_PLAYER(play)->rideActor == NULL)
    {
        Player_UpdateKamaroMaskOoT(play, this, kamaroInput);
    }
    Player_HandleBronzeScale(this, play);
    Ocarina_HandleCustomSongs(this, play);
    Dpad_Use(play, DPF_EQUIP);
    if (formInput)
        play->state.input[0] = savedInput;
}

int Player_DpadHook(Player* this, PlayState* play)
{
    if (Player_UsingItem(this))
        return 1;
    return Dpad_Use(play, DPF_ITEMS);
}

void EnGs_TalkedTo(Actor*, PlayState*);
void EnGm_TalkedTo(Actor*, PlayState*);
void EnMs_TalkedTo(Actor*, PlayState*);
void EnSsh_TalkedTo(Actor*, PlayState*);
void EnDs_TalkedTo(Actor*, PlayState*, s16);
void EnJs_TalkedTo(Actor*, PlayState*, s16);
void EnTa_TalkedTo(Actor*, PlayState*, s16);

void DemoEffect_TextRutoSapphire(PlayState*);

void (*gEnKanban_TalkedTo)(Actor*, PlayState*);

void Player_TalkDisplayTextBox(PlayState* play, s16 textId, Actor* actor)
{
    if (actor && actor->id == ACTOR_EN_RU1 && (textId == 0x404c || textId == 0x404d) &&
        Config_Flag(CFG_ER_DOORS))
    {
        BITMAP16_SET(gSave.info.eventsMisc, EV_OOT_INF_RUTO_TALKED);
        textId = 0x404e;
    }

    PlayerDisplayTextBox(play, textId, actor);
    if (actor)
    {
        switch (actor->id)
        {
        case ACTOR_EN_GS:
            EnGs_TalkedTo(actor, play);
            break;
        case ACTOR_EN_GM:
            EnGm_TalkedTo(actor, play);
            break;
        case ACTOR_EN_MS:
            EnMs_TalkedTo(actor, play);
            break;
        case ACTOR_EN_SSH:
            EnSsh_TalkedTo(actor, play);
            break;
        case ACTOR_EN_KANBAN:
            gEnKanban_TalkedTo(actor, play);
            break;
        case ACTOR_EN_DS:
            EnDs_TalkedTo(actor, play, textId);
            break;
        case ACTOR_EN_JS:
            EnJs_TalkedTo(actor, play, textId);
            break;
        case ACTOR_EN_TA:
            EnTa_TalkedTo(actor, play, textId);
            break;
        }
    }

    /* Ruto's Sapphire */
    if (textId == 0x4050)
        DemoEffect_TextRutoSapphire(play);

    /* Navi */
    if (textId == 0x0141)
        Hint_DisplayJunkRandom(play);
}

PATCH_CALL(0x80838464, Player_TalkDisplayTextBox);
PATCH_CALL(0x80055d50, Player_TalkDisplayTextBox);

u16 gBlastMaskDelayAcc;

static u16 blastMaskDelay(void)
{
    if (Config_Flag(CFG_BLAST_MASK_DELAY_INSTANT)) return 0x001;
    if (Config_Flag(CFG_BLAST_MASK_DELAY_VERYSHORT)) return 0x020;
    if (Config_Flag(CFG_BLAST_MASK_DELAY_SHORT)) return 0x80;
    if (Config_Flag(CFG_BLAST_MASK_DELAY_LONG)) return 0x200;
    if (Config_Flag(CFG_BLAST_MASK_DELAY_VERYLONG)) return 0x400;
    return 0x136;
}

static void Player_BlastMask(PlayState* play, Player* link)
{
    EnBomMM* bomb;

    if (gBlastMaskDelayAcc)
        return;
    bomb = (EnBomMM*)Actor_Spawn(&play->actorCtx, play, ACTOR_CUSTOM_EN_BOM, link->actor.focus.pos.x, link->actor.focus.pos.y, link->actor.focus.pos.z, BOMB_EXPLOSIVE_TYPE_BLAST, 0, 0, 0);
    if (!bomb)
        return;
    bomb->timer = 0;
    gBlastMaskDelayAcc = blastMaskDelay();
    Interface_LoadItemIconImpl(play, 0);
}

s32 Player_GetBButtonItem(void)
{
    return gSave.info.equips.buttonItems[0];
}

s32 Player_GetItemOnButton(PlayState* play, s32 button)
{
    s32 item;

    if (button >= 4)
        return ITEM_NONE;
    if (play->bombchuBowlingStatus != 0)
        return play->bombchuBowlingStatus > 0 ? ITEM_OOT_BOMBCHU_10 : ITEM_NONE;
    if (button == 0)
    {
        item = gSave.info.equips.buttonItems[0];
        if (gSaveContext.buttonStatus[0] == BTN_DISABLED)
            return item == ITEM_OOT_FISHING_POLE ? item : ITEM_NONE;
        if (OotPlayerForm() != ITEM_NONE)
            return ITEM_OOT_FORM_ATTACK;
        return item == ITEM_OOT_SWORD_KNIFE_BROKEN ? ITEM_OOT_SWORD_KNIFE_BIGGORON : item;
    }
    if (button != 1 && button != 2)
        button = 3;
    return gSaveContext.buttonStatus[button] == BTN_DISABLED ? ITEM_NONE : gSave.info.equips.buttonItems[button];
}

PATCH_FUNC(0x80831d48, Player_GetItemOnButton);

void Player_ProcessItemButtonsWrapper(Player* link, PlayState* play)
{
    void (*Player_ProcessItemButtons)(Player* link, PlayState* play);
    Input* input;
    int bPress;

    input = *(Input**)(OverlayAddr(0x80856734));
    Player_ProcessItemButtons = OverlayAddr(0x80831e64);
    bPress = !!(input->press.button & B_BUTTON);

    /* Handle masks that have B actions */
    if (bPress && !(link->stateFlags1 & (PLAYER_ACTOR_STATE_HOLD_ITEM | PLAYER_ACTOR_STATE_CUTSCENE_FROZEN)) && !Player_UsingItem(link) && GET_PLAYER(play)->rideActor == NULL)
    {
        switch (link->mask)
        {
            case MASK_KAMARO:
                sKamaroInput = *input;
                sKamaroInputValid = 1;

                input->press.button &= ~B_BUTTON;
                break;

            case MASK_BLAST:
                Player_BlastMask(play, link);
                input->press.button &= ~B_BUTTON;
                break;
        }
    }

    Player_ProcessItemButtons(link, play);
}

void Player_DrawDekuStick(void)
{
    PlayState* play;
    void* obj;

    play = gPlay;
    obj = comboGetObject(CUSTOM_OBJECT_ID_EQ_DEKU_STICK);
    if (!obj)
        return;

    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 0x0a, obj);
    gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_EQ_DEKU_STICK_0);
    CLOSE_DISPS();
}

static u8* sActionModelGroups = (u8*)0x800f7714;

static u8 sCustomActionModelGroups[] = {
    0xe, /* PLAYER_MODELGROUP_BOTTLE, PLAYER_CUSTOM_IA_MAGIC_MUSHROOM */
    0xe, /* PLAYER_MODELGROUP_BOTTLE, PLAYER_CUSTOM_IA_CHATEAU */
    0xe, /* PLAYER_MODELGROUP_BOTTLE, PLAYER_CUSTOM_IA_GOLD_DUST */
    0xe, /* PLAYER_MODELGROUP_BOTTLE, PLAYER_CUSTOM_IA_SEAHORSE */
    0xe, /* PLAYER_MODELGROUP_BOTTLE, PLAYER_CUSTOM_IA_DEKU_PRINCESS */
    0xe, /* PLAYER_MODELGROUP_BOTTLE, PLAYER_CUSTOM_IA_SPRING_WATER */
    0xe, /* PLAYER_MODELGROUP_BOTTLE, PLAYER_CUSTOM_IA_SPRING_WATER_HOT */
    0xe, /* PLAYER_MODELGROUP_BOTTLE, PLAYER_CUSTOM_IA_ZORA_EGG */
    0x7, /* PLAYER_MODELGROUP_EXPLOSIVES, PLAYER_CUSTOM_IA_POWDER_KEG */
};

s32 Player_ActionToModelGroup(Player* this, s32 itemAction) {
    s32 modelGroup;

    if (itemAction == PLAYER_CUSTOM_IA_GREAT_FAIRY_SWORD)
    {
        return 5; /* Two-handed/BGS-ish model group */
    }

    s8 customItemAction = itemAction - PLAYER_CUSTOM_IA_MIN;
    if (customItemAction >= 0 && customItemAction < ARRAY_COUNT(sCustomActionModelGroups))
    {
        modelGroup = sCustomActionModelGroups[customItemAction];
    }
    else
    {
        modelGroup = sActionModelGroups[itemAction];
    }

    /* PLAYER_MODELGROUP_SWORD_AND_SHIELD */
    if ((modelGroup == 2) && Player_IsChildWithHylianShield(this)) {
        // child, using kokiri sword with hylian shield equipped
        return 1; /* PLAYER_MODELGROUP_CHILD_HYLIAN_SHIELD */
    } else {
        return modelGroup;
    }
}

PATCH_FUNC(0x800794b0, Player_ActionToModelGroup);

void Player_AfterSetEquipmentData(PlayState* play)
{
    Player* player = GET_PLAYER(play);
    u8 form = OotPlayerForm();
    if (form != ITEM_NONE)
    {
        int boots = form == ITEM_OOT_FORM_ZORA && gOotFormZoraSink;
        player->currentTunic = form == ITEM_OOT_FORM_GORON ? 1 : form == ITEM_OOT_FORM_ZORA ? 2 : 0;
        if (player->currentBoots != boots)
        {
            player->currentBoots = boots;
            ((void (*)(PlayState*, Player*))0x80079200)(play, player);
        }
    }
    if (player->rightHandType != 0xd && /* PLAYER_MODELTYPE_RH_OCARINA */
        player->rightHandType != 0xe && /* PLAYER_MODELTYPE_RH_OOT */
        (player->heldItemAction == 0x1c || /* PLAYER_IA_OCARINA_FAIRY */
        player->heldItemAction == 0x1d)) /* PLAYER_IA_OCARINA_OF_TIME */
    {
        Player_SetModels(player, Player_ActionToModelGroup(player, player->heldItemAction));
    }
}

#define DLIST_INDIRECT(x)           (*(u32*)((x)))
#define DLIST_CHILD_LHAND_CLOSED    DLIST_INDIRECT(0x800f78ec)
#define DLIST_CHILD_RHAND_CLOSED    DLIST_INDIRECT(0x800f77c4)
#define DLIST_ADULT_LHAND_CLOSED    DLIST_INDIRECT(0x800f78e8)
#define DLIST_ADULT_RHAND_CLOSED    DLIST_INDIRECT(0x800f77b8)
#define DLIST_ADULT_RHAND_OPEN      DLIST_INDIRECT(0x800f7918)
#define DLIST_CHILD_STRING          DLIST_INDIRECT(0x800f7c14)
#define CHILD_HAS_FPS_ARM (DLIST_INDIRECT(0x800f7a0c) == 0x060053a0)
#define CHILD_FPS_GRIP (CHILD_HAS_FPS_ARM ? 0x060051d8 : DLIST_CHILD_RHAND_CLOSED)
#define DLIST_ADULT_STRING          DLIST_INDIRECT(0x800f7c04)

static void* Player_CustomEquipmentDlist(u32 handDlist, s32 includeHand, void* eqData, u32 eqDlist)
{
    Gfx* dlist;
    Gfx* d;

    if (!eqData)
        return (void*)kDListEmpty;

    d = dlist = GRAPH_ALLOC(gPlay->state.gfxCtx, sizeof(Gfx) * (includeHand ? 3 : 2));
    if (includeHand)
        gSPDisplayList(d++, handDlist);
    gSPSegment(d++, 0x0a, eqData);
    gSPBranchList(d++, eqDlist);

    return dlist;
}

static void* Player_OffsetHeldShield(void* original)
{
    PlayState* play = gPlay;
    Gfx* dlist;
    Gfx* d;
    Mtx* mtx;

    if (!original)
        return original;
    mtx = GRAPH_ALLOC(play->state.gfxCtx, sizeof(Mtx));
    dlist = GRAPH_ALLOC(play->state.gfxCtx, sizeof(Gfx) * 4);
    if (!mtx || !dlist)
        return original;
    guTranslate(mtx, 0.0f, 0.0f, -110.0f);
    d = dlist;
    gSPMatrix(d++, mtx, G_MTX_MODELVIEW | G_MTX_MUL | G_MTX_PUSH);
    gSPDisplayList(d++, original);
    gSPPopMatrix(d++, G_MTX_MODELVIEW);
    gSPEndDisplayList(d++);
    return dlist;
}

#define Player_CustomHandEq(hand, object, dl) Player_CustomEquipmentDlist((hand), 1, (object), (dl))

const Gfx* gDlistHookshotEnd;
const Gfx* gDlistHookshotChain;
const Gfx* gDlistHookshotReticle;
const Gfx* gDlistHookshotBodyFP;
const Gfx* gDlistHookshotBodyTP;

#define Player_CustomEq(object, dl) Player_CustomEquipmentDlist(0, 0, (object), (dl))

static void* dlistOrNothing(void* dlist)
{
    if (!dlist)
        return (void*)kDListEmpty;
    return dlist;
}

static void* Player_CustomPair(void* a, void* b)
{
    Gfx* dlist;
    Gfx* d;

    d = dlist = GRAPH_ALLOC(gPlay->state.gfxCtx, sizeof(Gfx) * 2);
    gSPDisplayList(d++, dlistOrNothing(a));
    gSPBranchList(d++, dlistOrNothing(b));

    return dlist;
}

static void* Player_DrawChildShieldInHand(u32 handDlist)
{
    void* dlist;
    if (OotChildShield_GetEquippedVariant() == OOT_CHILD_SHIELD_HERO)
        return Player_CustomHandEq(handDlist, comboGetObject(CUSTOM_OBJECT_ID_EQ_SHIELD_HERO), CUSTOM_OBJECT_EQ_SHIELD_HERO_0);

    dlist = Player_CustomHandEq(handDlist, comboGetObject(CUSTOM_OBJECT_ID_EQ_SHIELD_DEKU), CUSTOM_OBJECT_EQ_SHIELD_DEKU_2);
    if (gSave.age == AGE_ADULT)
        dlist = Player_OffsetHeldShield(dlist);
    return dlist;
}

static u16 Player_EquippedSwordObject(void)
{
    static const u16 childSwords[] = {
        CUSTOM_OBJECT_ID_EQ_KOKIRI_SWORD, CUSTOM_OBJECT_ID_EQ_RAZOR_SWORD, CUSTOM_OBJECT_ID_EQ_GILDED_SWORD,
    };
    switch (gSave.info.equips.equipment.swords)
    {
    case 1: return childSwords[OotChildSword_GetEquippedVariant()];
    case 2: return CUSTOM_OBJECT_ID_EQ_MASTER_SWORD;
    case 3: return gSave.info.playerData.swordHealth ? CUSTOM_OBJECT_ID_EQ_BIGGORON_SWORD : CUSTOM_OBJECT_ID_EQ_BIGGORON_SWORD_BROKEN;
    default: return 0;
    }
}

static u16 Player_EquippedShieldObject(void)
{
    switch (gSave.info.equips.equipment.shields)
    {
    case 1: return OotChildShield_GetEquippedVariant() == OOT_CHILD_SHIELD_HERO ? CUSTOM_OBJECT_ID_EQ_SHIELD_HERO : CUSTOM_OBJECT_ID_EQ_SHIELD_DEKU;
    case 2: return CUSTOM_OBJECT_ID_EQ_SHIELD_HYLIAN_ADULT;
    case 3: return CUSTOM_OBJECT_ID_EQ_SHIELD_MIRROR;
    default: return 0;
    }
}

static void* Player_CustomBackEquipment(u16 id)
{
    if (!comboHasEquipmentOverride(id))
        return NULL;
    return Player_CustomEq(comboGetObject(id), comboBackEquipmentDlist(id, gSave.age == AGE_ADULT));
}

static void* Player_StockSwordSheath(int swordInUse)
{
    void* sword = NULL;
    switch (gSave.info.equips.equipment.swords)
    {
    case 1:
        switch (OotChildSword_GetEquippedVariant())
        {
        case 0:
            if (swordInUse)
                sword = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SWORD_OOT_CHILD_EMPTY), CUSTOM_OBJECT_EQ_SHEATH_SWORD_OOT_CHILD_EMPTY_0);
            else
                sword = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SWORD_OOT_CHILD_FULL), CUSTOM_OBJECT_EQ_SHEATH_SWORD_OOT_CHILD_FULL_0);
            break;
        case 1:
            sword = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SWORD_RAZOR), swordInUse ? CUSTOM_OBJECT_EQ_SHEATH_SWORD_RAZOR_0 : CUSTOM_OBJECT_EQ_SHEATH_SWORD_RAZOR_1);
            break;
        case 2:
            sword = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SWORD_GILDED), swordInUse ? CUSTOM_OBJECT_EQ_SHEATH_SWORD_GILDED_0 : CUSTOM_OBJECT_EQ_SHEATH_SWORD_GILDED_1);
            break;
        }
        break;
    case 2:
    case 3:
        if (swordInUse)
            sword = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SWORD_OOT_ADULT_EMPTY), CUSTOM_OBJECT_EQ_SHEATH_SWORD_OOT_ADULT_EMPTY_0);
        else
            sword = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SWORD_OOT_ADULT_FULL), CUSTOM_OBJECT_EQ_SHEATH_SWORD_OOT_ADULT_FULL_0);
        break;
    }

    return sword;
}

static void Player_OverrideCustomSheath(PlayState* play, Player* this, Gfx** dlist, int isPause)
{
    void*   shield;
    void*   sword;
    void*   hilt;
    u16     swordId;
    u32     sheath;
    u8      swordInUse;
    u8      shieldOnBack;

    shield = NULL;
    sword = NULL;
    swordInUse = !!isPause;

    if (!isPause)
        switch (this->leftHandType)
    {
    case PLAYER_MODELTYPE_LH_SWORD:
    case PLAYER_MODELTYPE_LH_SWORD_2:
    case PLAYER_MODELTYPE_LH_BGS:
        swordInUse = 1;
        break;
    }

    if (isPause)
    {
        shieldOnBack = 0;
        if (gSave.age == AGE_CHILD && gSave.info.equips.equipment.shields > 1)
            shieldOnBack = 1;
    }
    else
        shieldOnBack = this->rightHandType != PLAYER_MODELTYPE_RH_SHIELD ||
            (gSave.age == AGE_CHILD && this->currentShield == 2);
    if (shieldOnBack)
        shield = Player_CustomBackEquipment(Player_EquippedShieldObject());
    if (shieldOnBack && !shield)
    {
        /* Shield on back */
        switch (gSave.info.equips.equipment.shields)
        {
        case 1:
            {
                u8 variant;
                variant = OotChildShield_GetEquippedVariant();
                if (variant == OOT_CHILD_SHIELD_HERO)
                    shield = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHIELD_HERO), CUSTOM_OBJECT_EQ_SHIELD_HERO_1);
                else
                    shield = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHIELD_DEKU), CUSTOM_OBJECT_EQ_SHIELD_DEKU_1);
                break;
            }
        case 2:
            if (gSave.age == AGE_CHILD)
                shield = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SHIELD_HYLIAN_CHILD), CUSTOM_OBJECT_EQ_SHEATH_SHIELD_HYLIAN_CHILD_0);
            else
                shield = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SHIELD_HYLIAN_ADULT), CUSTOM_OBJECT_EQ_SHEATH_SHIELD_HYLIAN_ADULT_0);
            break;
        case 3:
            shield = Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SHIELD_MIRROR), CUSTOM_OBJECT_EQ_SHEATH_SHIELD_MIRROR_0);
            break;
        }
    }

    swordId = Player_EquippedSwordObject();
    sheath = comboSwordSheathDlist(swordId, swordInUse, gSave.age == AGE_ADULT);
    if (sheath)
        sword = Player_CustomEq(comboGetObject(swordId), sheath);
    else
    {
        hilt = swordInUse ? NULL : Player_CustomBackEquipment(swordId);
        sword = Player_StockSwordSheath(swordInUse || hilt);
        if (hilt)
            sword = Player_CustomPair(sword, hilt);
    }
    if (shieldOnBack && gSave.info.equips.equipment.shields == 1 && OotChildShield_GetEquippedVariant() == OOT_CHILD_SHIELD_HERO)
        *dlist = Player_CustomPair(sword, shield);
    else
        *dlist = Player_CustomPair(shield, sword);
}

static void fixTunicColoLimb(PlayState* play, int limb)
{
    static const u8* kColors = (const u8*)0x800f7ad8;
    int index;
    u8 cr;
    u8 cg;
    u8 cb;

    if (limb != PLAYER_LIMB_R_SHOULDER && limb != PLAYER_LIMB_TORSO)
        return;

    index = gSave.info.equips.equipment.tunics - 1;
    cr = kColors[index * 3 + 0];
    cg = kColors[index * 3 + 1];
    cb = kColors[index * 3 + 2];
    OPEN_DISPS(play->state.gfxCtx);
    gDPSetEnvColor(POLY_OPA_DISP++, cr, cg, cb, 0xff);
    CLOSE_DISPS();
}

static void Player_OverrideAdult(PlayState* play, Player* this, int limb, Gfx** dlist, int isPause)
{
    fixTunicColoLimb(play, limb);

    if (limb == PLAYER_LIMB_L_HAND)
    {
        if (this->heldItemAction == PLAYER_CUSTOM_IA_GREAT_FAIRY_SWORD)
            *dlist = Player_CustomHandEq(DLIST_ADULT_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_GREAT_FAIRY_SWORD), CUSTOM_OBJECT_EQ_GREAT_FAIRY_SWORD_0);
        if ((this->leftHandType == PLAYER_MODELTYPE_LH_SWORD || this->leftHandType == PLAYER_MODELTYPE_LH_SWORD_2 || isPause) &&
            gSave.info.equips.equipment.swords == 1)
        {
            u8 sword = OotChildSword_GetEquippedVariant();

            if (sword == 0)
                *dlist = Player_CustomHandEq(DLIST_ADULT_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_KOKIRI_SWORD), CUSTOM_OBJECT_EQ_KOKIRI_SWORD_0);
            else if (sword == 1)
                *dlist = Player_CustomHandEq(DLIST_ADULT_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_RAZOR_SWORD), CUSTOM_OBJECT_EQ_RAZOR_SWORD_0);
            else if (sword == 2)
                *dlist = Player_CustomHandEq(DLIST_ADULT_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_GILDED_SWORD), CUSTOM_OBJECT_EQ_GILDED_SWORD_0);
        }

        if (this->leftHandType == PLAYER_MODELTYPE_LH_BOOMERANG)
            *dlist = Player_CustomHandEq(DLIST_ADULT_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_BOOMERANG), CUSTOM_OBJECT_EQ_BOOMERANG_0);
    }

    if (limb == PLAYER_LIMB_R_HAND)
    {
        if ((this->rightHandType == PLAYER_MODELTYPE_RH_SHIELD) && gSave.info.equips.equipment.shields == 1)
            *dlist = Player_DrawChildShieldInHand(DLIST_ADULT_RHAND_CLOSED);
        if ((isPause || this->rightHandType == PLAYER_MODELTYPE_RH_SHIELD) && gSave.info.equips.equipment.shields == 2 &&
            comboHasEquipmentOverride(CUSTOM_OBJECT_ID_EQ_SHIELD_HYLIAN_ADULT))
            *dlist = Player_CustomHandEq(DLIST_ADULT_RHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_SHIELD_HYLIAN_ADULT), CUSTOM_OBJECT_EQ_SHIELD_HYLIAN_ADULT_1);


        if (this->rightHandType == PLAYER_MODELTYPE_RH_OCARINA)
            *dlist = Player_CustomHandEq(DLIST_ADULT_RHAND_OPEN, comboGetObject(CUSTOM_OBJECT_ID_EQ_OCARINA_FAIRY), CUSTOM_OBJECT_EQ_OCARINA_FAIRY_0);

        if (this->rightHandType == PLAYER_MODELTYPE_RH_BOW_SLINGSHOT || this->rightHandType == PLAYER_MODELTYPE_RH_BOW_SLINGSHOT_2)
        {
            if (this->heldItemAction == 15)
                *dlist = Player_CustomHandEq(DLIST_ADULT_RHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_SLINGSHOT), CUSTOM_OBJECT_EQ_SLINGSHOT_2);
        }
    }
}

static void Player_OverrideChild(PlayState* play, Player* this, int limb, Gfx** dlist, int isPause)
{
    fixTunicColoLimb(play, limb);

    if (limb == PLAYER_LIMB_L_HAND)
    {
        if (this->leftHandType == PLAYER_MODELTYPE_LH_SWORD || this->leftHandType == PLAYER_MODELTYPE_LH_SWORD_2 || isPause)
        {
            if (gSave.info.equips.equipment.swords == 1)
            {
                u8 sword = OotChildSword_GetEquippedVariant();
                if (sword == 1)
                    *dlist = Player_CustomHandEq(DLIST_CHILD_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_RAZOR_SWORD), CUSTOM_OBJECT_EQ_RAZOR_SWORD_0);
                else if (sword == 2)
                    *dlist = Player_CustomHandEq(DLIST_CHILD_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_GILDED_SWORD), CUSTOM_OBJECT_EQ_GILDED_SWORD_0);
            }
            else if (gSave.info.equips.equipment.swords == 2)
            {
                *dlist = Player_CustomHandEq(DLIST_CHILD_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_MASTER_SWORD), CUSTOM_OBJECT_EQ_MASTER_SWORD_0);
            }
        }
        if (this->heldItemAction == PLAYER_CUSTOM_IA_GREAT_FAIRY_SWORD)
            *dlist = Player_CustomHandEq(DLIST_CHILD_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_GREAT_FAIRY_SWORD), CUSTOM_OBJECT_EQ_GREAT_FAIRY_SWORD_0);
        else if (this->heldItemId != ITEM_OOT_GREAT_FAIRY_SWORD &&(this->leftHandType == PLAYER_MODELTYPE_LH_BGS || isPause) && gSave.info.equips.equipment.swords == 3)
        {
            if (gSave.info.playerData.swordHealth)
                *dlist = Player_CustomHandEq(DLIST_CHILD_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_BIGGORON_SWORD), CUSTOM_OBJECT_EQ_BIGGORON_SWORD_0);
            else
                *dlist = Player_CustomHandEq(DLIST_CHILD_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_BIGGORON_SWORD_BROKEN), CUSTOM_OBJECT_EQ_BIGGORON_SWORD_BROKEN_0);
        }
        else if (this->leftHandType == PLAYER_MODELTYPE_LH_HAMMER)
            *dlist = Player_CustomHandEq(DLIST_CHILD_LHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_HAMMER), CUSTOM_OBJECT_EQ_HAMMER_0);
    }

    if (limb == PLAYER_LIMB_R_HAND)
    {
        if (this->rightHandType == PLAYER_MODELTYPE_RH_HOOKSHOT)
            *dlist = (Gfx*)gDlistHookshotBodyTP;

        if ((this->rightHandType == PLAYER_MODELTYPE_RH_SHIELD) && gSave.info.equips.equipment.shields == 1)
            *dlist = Player_DrawChildShieldInHand(DLIST_CHILD_RHAND_CLOSED);
        if ((this->rightHandType == PLAYER_MODELTYPE_RH_SHIELD) && gSave.info.equips.equipment.shields == 3)
            *dlist = Player_CustomHandEq(DLIST_CHILD_RHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_SHIELD_MIRROR), CUSTOM_OBJECT_EQ_SHIELD_MIRROR_0);

        if (this->rightHandType == PLAYER_MODELTYPE_RH_BOW_SLINGSHOT || this->rightHandType == PLAYER_MODELTYPE_RH_BOW_SLINGSHOT_2)
        {
            if (this->heldItemAction != 15)
                *dlist = Player_CustomHandEq(DLIST_CHILD_RHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_BOW), CUSTOM_OBJECT_EQ_BOW_2);
        }
    }
}

static void Player_BurnDekuShieldCustom(Player* this, PlayState* play)
{
    if (this->currentShield != 1)
        return;

    if (OotChildShield_GetEquippedVariant() != OOT_CHILD_SHIELD_DEKU)
        return;
    Actor_Spawn(&play->actorCtx, play, ACTOR_ITEM_SHIELD, this->actor.world.pos.x, this->actor.world.pos.y, this->actor.world.pos.z, 0, 0, 0, 1);
    OotShield_Lose(play, MM_SHIELD_DEKU);
    Message_StartTextbox(play, 0x305f, NULL);
}

PATCH_FUNC(0x80836298, Player_BurnDekuShieldCustom);

static void Player_OverrideCustom(PlayState* play, Player* this, int limb, Gfx** dlist, int isPause)
{
    if (limb == PLAYER_LIMB_SHEATH)
    {
        if (gSave.info.equips.equipment.shields == 1 || gSave.info.equips.equipment.shields == 3 || gSave.info.equips.equipment.swords != 1 || gSharedCustomSave.extraSwordsOot ||
            comboHasEquipmentOverride(Player_EquippedSwordObject()) || comboHasEquipmentOverride(Player_EquippedShieldObject()))
            Player_OverrideCustomSheath(play, this, dlist, isPause);
    }
    if (gSave.age == AGE_CHILD)
        Player_OverrideChild(play, this, limb, dlist, isPause);
    else
        Player_OverrideAdult(play, this, limb, dlist, isPause);
}

int Player_OverrideLimbDrawGameplayDefaultWrapper(PlayState* play, s32 limbIndex, Gfx** dList, Vec3f* pos, Vec3s* rot, Player* player)
{
    /* Forward */
    if (Player_OverrideLimbDrawGameplayDefault(play, limbIndex, dList, pos, rot, player))
        return 0;

    Player_OverrideCustom(play, player, limbIndex, dList, 0);
    return 0;
}

int Player_OverrideLimbDrawPauseWrapper(PlayState* play, s32 limbIndex, Gfx** dList, Vec3f* pos, Vec3s* rot, Player* player)
{
    int ret;
    ret = Player_OverrideLimbDrawPause(play, limbIndex, dList, pos, rot, player);
    if (limbIndex == PLAYER_LIMB_R_HAND && gSave.info.equips.equipment.shields == 1)
    {
        if (OotChildShield_GetEquippedVariant() == OOT_CHILD_SHIELD_HERO || gSave.age == AGE_ADULT)
        {
            *dList = Player_DrawChildShieldInHand(gSave.age == AGE_CHILD ? DLIST_CHILD_RHAND_CLOSED : DLIST_ADULT_RHAND_CLOSED);
            return 0;
        }
    }
    if (ret)
        return 0;

    Player_OverrideCustom(play, player, limbIndex, dList, 1);
    return 0;
}

int Player_OverrideLimbDrawGameplayFirstPersonWrapper(PlayState* play, s32 limbIndex, Gfx** dList, Vec3f* pos, Vec3s* rot, Player* player)
{
    if (!(gSave.age == AGE_CHILD && limbIndex == PLAYER_LIMB_R_FOREARM && !CHILD_HAS_FPS_ARM && player->heldItemAction != 15 && play->sceneId != SCE_OOT_SHOOTING_GALLERY))
    {
        /* Forward */
        if (Player_OverrideLimbDrawGameplayFirstPerson(play, limbIndex, dList, pos, rot, player))
            return 0;
    }

    /* Handle adult slingshot */
    if (gSave.age == AGE_ADULT && limbIndex == PLAYER_LIMB_R_HAND && (player->rightHandType == PLAYER_MODELTYPE_RH_BOW_SLINGSHOT || player->rightHandType == PLAYER_MODELTYPE_RH_BOW_SLINGSHOT_2) && player->heldItemAction == 15)
        *dList = Player_CustomHandEq(DLIST_ADULT_RHAND_OPEN, comboGetObject(CUSTOM_OBJECT_ID_EQ_SLINGSHOT), CUSTOM_OBJECT_EQ_SLINGSHOT_0);

    /* Handle child bow */
    if (gSave.age == AGE_CHILD && limbIndex == PLAYER_LIMB_R_HAND && (player->rightHandType == PLAYER_MODELTYPE_RH_BOW_SLINGSHOT || player->rightHandType == PLAYER_MODELTYPE_RH_BOW_SLINGSHOT_2) && player->heldItemAction != 15 && play->sceneId != SCE_OOT_SHOOTING_GALLERY)
        *dList = Player_CustomHandEq(CHILD_FPS_GRIP, comboGetObject(CUSTOM_OBJECT_ID_EQ_BOW), CUSTOM_OBJECT_EQ_BOW_0);

    return 0;
}

static Color_RGB8 sGauntletColors[] = {
    { 255, 255, 255 },
    { 254, 207, 15 },
};

void DrawChildGauntlets(PlayState* play);

typedef void (*PlayerPostLimb)(PlayState*, s32, Gfx**, Vec3s*, void*);
static PlayerPostLimb sNativePostLimb;

static void Player_PostLimbWithFormMask(PlayState* play, s32 limb, Gfx** dl, Vec3s* rot, void* arg)
{
    if (sNativePostLimb)
        sNativePostLimb(play, limb, dl, rot, arg);
    OotForm_DrawMask(play, limb);
}

static int Player_DrawFlexLodImpl(PlayState* play, void** skeleton, Vec3s* jointTable, s32 dListCount, void* overrideLimbDraw, void* postLimbDraw, void* arg, s32 lod)
{
    Color_RGB8* c;
    void* hookshotObj;
    void* bootsData;
    u32 bootsList;
    u32 bootsList2;

    if (arg == GET_PLAYER(play))
    {
        if (OotForm_Draw(play, arg, jointTable, lod, overrideLimbDraw))
            return 1;
        Vec3s* pose = OotForm_HumanPose(jointTable);
        if (pose != jointTable)
        {
            jointTable = pose;
            sNativePostLimb = postLimbDraw;
            postLimbDraw = Player_PostLimbWithFormMask;
        }
    }

    /* Load hookshot data if child */
    if (gSave.age == AGE_CHILD)
    {
        hookshotObj = comboGetObject(CUSTOM_OBJECT_ID_EQ_HOOKSHOT);
        if (hookshotObj)
        {
            gDlistHookshotEnd = Player_CustomEq(hookshotObj, CUSTOM_OBJECT_EQ_HOOKSHOT_0);
            gDlistHookshotChain = Player_CustomEq(hookshotObj, CUSTOM_OBJECT_EQ_HOOKSHOT_1);
            gDlistHookshotReticle = Player_CustomEq(hookshotObj, CUSTOM_OBJECT_EQ_HOOKSHOT_2);
            gDlistHookshotBodyFP = Player_CustomHandEq(CHILD_FPS_GRIP, hookshotObj, CUSTOM_OBJECT_EQ_HOOKSHOT_3);
            gDlistHookshotBodyTP = Player_CustomHandEq(DLIST_CHILD_RHAND_CLOSED, hookshotObj, CUSTOM_OBJECT_EQ_HOOKSHOT_4);
        }
        else
        {
            gDlistHookshotEnd = kDListEmpty;
            gDlistHookshotChain = kDListEmpty;
            gDlistHookshotReticle = kDListEmpty;
            gDlistHookshotBodyFP = kDListEmpty;
            gDlistHookshotBodyTP = kDListEmpty;
        }
    }

    /* Forward */
    SkelAnime_DrawFlexLod(play, skeleton, jointTable, dListCount, overrideLimbDraw, postLimbDraw, arg, lod);

    /* Boots */
    if (gSave.age == AGE_CHILD)
    {
        bootsData = NULL;
        if (gSave.info.equips.equipment.boots == 2)
        {
            bootsData = comboGetObject(CUSTOM_OBJECT_ID_BOOTS_IRON);
            bootsList = CUSTOM_OBJECT_BOOTS_IRON_0;
            bootsList2 = CUSTOM_OBJECT_BOOTS_IRON_1;
        }
        else if (gSave.info.equips.equipment.boots == 3)
        {
            bootsData = comboGetObject(CUSTOM_OBJECT_ID_BOOTS_HOVER);
            bootsList = CUSTOM_OBJECT_BOOTS_HOVER_0;
            bootsList2 = CUSTOM_OBJECT_BOOTS_HOVER_1;
        }

        if (bootsData)
        {
            OPEN_DISPS(play->state.gfxCtx);
            gSPSegment(POLY_OPA_DISP++, 0x0a, bootsData);
            gSPDisplayList(POLY_OPA_DISP++, bootsList);
            gSPDisplayList(POLY_OPA_DISP++, bootsList2);
            CLOSE_DISPS();
        }

        if (Config_Flag(CFG_OOT_AGELESS_STRENGTH) && gSave.info.inventory.upgrades.strength > 1)
        {
            c = &sGauntletColors[gSave.info.inventory.upgrades.strength > 2 ? 1 : 0];
            OPEN_DISPS(play->state.gfxCtx);
            gDPPipeSync(POLY_OPA_DISP++);
            gDPSetEnvColor(POLY_OPA_DISP++, c->r, c->g, c->b, 0);
            CLOSE_DISPS();
            DrawChildGauntlets(play);
        }
    }
    return 0;
}

static int Player_DrawFlexLod(PlayState* play, void** skeleton, Vec3s* jointTable, s32 dListCount, void* overrideLimbDraw, void* postLimbDraw, void* arg, s32 lod)
{
    Player* player = GET_PLAYER(play);
    int jinx = arg == player && g.jinxTimer && player->invincibilityTimer <= 0;

    if (jinx)
    {
        u8 phase = player->damageFlickerAnimCounter + 10;
        if (player->actor.scale.y >= 0.f)
            player->damageFlickerAnimCounter = phase;

        OPEN_DISPS(play->state.gfxCtx);
        POLY_OPA_DISP = Gfx_SetFog(POLY_OPA_DISP, 0, 0, 255, 0, 0, 4000 - (s32)(Math_CosS(phase << 8) * 2000.f));
        CLOSE_DISPS();
    }

    int result = Player_DrawFlexLodImpl(play, skeleton, jointTable, dListCount, overrideLimbDraw, postLimbDraw, arg, lod);
    if (jinx)
    {
        OPEN_DISPS(play->state.gfxCtx);
        POLY_OPA_DISP = Play_SetFog(play, POLY_OPA_DISP);
        CLOSE_DISPS();
    }
    return result;
}

PATCH_CALL(0x8007a0d0, Player_DrawFlexLod);

static void Player_AddMasterSwordGanonFight(PlayState* play)
{
    if (gSharedCustomSave.foundMasterSword)
        Item_Give(play, ITEM_OOT_SWORD_MASTER);
}

PATCH_CALL(0x80850758, Player_AddMasterSwordGanonFight);

int Player_GetStrength(void)
{
    u8 form = OotPlayerForm();
    if (form == ITEM_OOT_FORM_DEKU)
        return 0;
    if (form == ITEM_OOT_FORM_GORON)
        return 3;

    int level = gSave.info.inventory.upgrades.strength;
    if (level > 3)
        level = 3;
    if (gSave.age == AGE_CHILD && level > 1 && !Config_Flag(CFG_OOT_AGELESS_STRENGTH))
        level = 1;
    if (form == ITEM_OOT_FORM_ZORA && level < 2)
        return 2;
    return level;
}

PATCH_FUNC(0x80079af8, Player_GetStrength);

static int Player_IsStrengthGoronBracelet(void)
{
    return Player_GetStrength() == 1;
}

PATCH_CALL(0x8007a2b4, Player_IsStrengthGoronBracelet);

static int Player_ItemAndArrowType(PlayState* play, Player* this, int* outItem, int* outArrow)
{
    if (this->heldItemAction == 15 || (gSave.age == AGE_CHILD && play->sceneId == SCE_OOT_SHOOTING_GALLERY))
    {
        /* Slingshot */
        *outItem = ITEM_OOT_SLINGSHOT;
        *outArrow = 9;
    }
    else
    {
        /* Bow, maybe with magical arrow */
        *outItem = ITEM_OOT_BOW;
        if (this->stateFlags1 & (1 << 23))
            *outArrow = 1;
        else
            *outArrow = this->heldItemAction - 6;
    }

    if (gSaveContext.minigameState == 1)
        return play->interfaceCtx.hbaAmmo;
    else if (play->shootingGalleryStatus != 0)
        return play->shootingGalleryStatus;
    return gSave.info.inventory.ammo[*outItem];
}

PATCH_FUNC(0x808323dc, Player_ItemAndArrowType);

typedef struct
{
    u32 dlist;
    float x;
    float y;
    float z;
}
BowSlingshotString;

const BowSlingshotString* Player_GetBowSlingshotStringData(void)
{
    static BowSlingshotString bss;
    Player* link;

    link = GET_PLAYER(gPlay);
    if (link->heldItemAction == 15 || (gSave.age == AGE_CHILD && gPlay->sceneId == SCE_OOT_SHOOTING_GALLERY))
    {
        /* Slingshot */
        bss.x = 606.f;
        bss.y = 236.f;
        bss.z = 0.f;
        bss.dlist = (u32)kDListEmpty;

        if (gSave.age == AGE_CHILD)
        {
            bss.dlist = DLIST_CHILD_STRING;
        }
        else
        {
            bss.dlist = (u32)Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_SLINGSHOT), CUSTOM_OBJECT_EQ_SLINGSHOT_1);
        }
    }
    else
    {
        /* Bow */
        bss.x = 0.f;
        bss.y = -360.4f;
        bss.z = 0.f;

        if (gSave.age == AGE_ADULT)
        {
            bss.dlist = DLIST_ADULT_STRING;
        }
        else
        {
            bss.dlist = (u32)Player_CustomEq(comboGetObject(CUSTOM_OBJECT_ID_EQ_BOW), CUSTOM_OBJECT_EQ_BOW_1);
        }
    }

    return &bss;
}

void Player_RumbleAgony(void)
{
    Interface_AgonyIconTick();
    Rumble_Request(0, 120, 20, 10);
}

void Player_ChargeSword(Player* this)
{
    float max;

    if (!Config_Flag(CFG_OOT_SPIN_UPGRADE) || gOotExtraFlags.spinUpgrade)
        max = 1.f;
    else
        max = 0.5f;

    Math_StepToF(&this->unk_858, max, 0.02f);
}

PATCH_FUNC(0x80842ef8, Player_ChargeSword);

void Player_SetFaroresWindRespawnPoint(PlayState* play, s32 respawnMode, s32 playerParams)
{
    /* Displaced code: */
    Play_SetupRespawnPoint(play, respawnMode, playerParams);
    /* End displaced code */

    OotRespawnData* down = &gSaveContext.respawn[RESPAWN_MODE_DOWN];
    if (Config_Flag(CFG_ER_DOORS) && !g.inGrotto &&
        (!down->playerParams || (u16)down->entrance != gSave.entrance || down->roomIndex != play->roomCtx.curRoom.num))
        Play_SetupRespawnPoint(play, RESPAWN_MODE_DOWN, 0xdff);

    memcpy(&gCustomSave.fwRespawnDungeonEntrance[gSave.age], &gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE], sizeof(OotRespawnData));
}

PATCH_CALL(0x8084e7b0, Player_SetFaroresWindRespawnPoint)

void Player_AfterBeginFaroresWindTransition(PlayState* play)
{
    /* Displaced code: */
    Interface_SetSubTimerToFinalSecond(play);
    /* End displaced code */

    gIsEntranceOverride = 0;
    if (play->nextEntrance == 0xffff)
    {
        if (gSave.info.fw.set > 0 && (u16)gSave.info.fw.entrance != 0xffff)
        {
            Play_RestoreFaroresWind(&gSave.info.fw);
            play->nextEntrance = gSave.info.fw.entrance;
        }
        else
        {
            gSave.info.fw.set = 0;
            gSaveContext.respawn[RESPAWN_MODE_TOP].data = 0;
            gSaveContext.respawnFlag = 0;
            if (!Entrance_TryReturnToDungeon(play))
                play->nextEntrance = gSave.entrance;
            return;
        }
    }
    if (play->nextEntrance != ENTR_FW_CROSS)
        memcpy(&gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE], &gCustomSave.fwRespawnDungeonEntrance[gSave.age], sizeof(OotRespawnData));
}

PATCH_CALL(0x8084e540, Player_AfterBeginFaroresWindTransition);

/* Fixes a vanilla bug where the frozen link effect would sometimes get distorded */
void Player_SetupMatrixFrozenEffect(float scale)
{
    Player* player;

    player = GET_PLAYER(gPlay);
    Matrix_Translate(player->actor.world.pos.x, player->actor.world.pos.y, player->actor.world.pos.z, MTXMODE_NEW);
    Matrix_RotateY(player->actor.world.rot.y * (M_PI / 0x8000), MTXMODE_APPLY);
    Matrix_Scale(scale * player->actor.scale.x, scale * player->actor.scale.y, scale * player->actor.scale.z, MTXMODE_APPLY);
}

PATCH_CALL(0x80848b10, Player_SetupMatrixFrozenEffect);

static s32 sCustomItemActions[] =
{
    0,                                  /* ITEM_OOT_MASK_BLAST */
    0,                                  /* ITEM_OOT_MASK_STONE */
    0,                                  /* ITEM_OOT_MASK_KAMARO */
    PLAYER_CUSTOM_IA_MAGIC_MUSHROOM,    /* ITEM_OOT_MAGIC_MUSHROOM */
    PLAYER_CUSTOM_IA_CHATEAU,           /* ITEM_OOT_CHATEAU */
    PLAYER_CUSTOM_IA_GOLD_DUST,         /* ITEM_OOT_GOLD_DUST */
    PLAYER_CUSTOM_IA_SEAHORSE,          /* ITEM_OOT_SEAHORSE */
    PLAYER_CUSTOM_IA_DEKU_PRINCESS,     /* ITEM_OOT_DEKU_PRINCESS */
    PLAYER_CUSTOM_IA_SPRING_WATER,      /* ITEM_OOT_SPRING_WATER */
    PLAYER_CUSTOM_IA_SPRING_WATER_HOT,  /* ITEM_OOT_SPRING_WATER_HOT */
    PLAYER_CUSTOM_IA_ZORA_EGG,          /* ITEM_OOT_ZORA_EGG */
    PLAYER_CUSTOM_IA_POWDER_KEG,        /* ITEM_OOT_POWDER_KEG */
    PLAYER_CUSTOM_IA_GREAT_FAIRY_SWORD, /* ITEM_GFS_MM */
};

s32 Player_CustomItemToItemAction(s32 item, s32 itemAction)
{
    if (item == ITEM_OOT_FORM_ATTACK)
        return PLAYER_IA_NONE;
    s32 customItem = item - ITEM_OOT_CUSTOM_MIN;
    if (customItem < 0)
    {
        return itemAction;
    }
    if (customItem >= ARRAY_COUNT(sCustomItemActions))
    {
        return 0;
    }
    return sCustomItemActions[customItem];
}

s32 Player_ShouldNotHandleCutsceneItem(Player* player, s32 _unused, s8 itemAction)
{
    if (itemAction >= PLAYER_CUSTOM_IA_MAGIC_MUSHROOM && itemAction <= PLAYER_CUSTOM_IA_ZORA_EGG)
    {
        return 0;
    }
    return Player_CheckHostileLockOn(player);
}

PATCH_CALL(0x80834358, Player_ShouldNotHandleCutsceneItem)

static Color_RGB8 sCustomBottleColors[] = {
    { 131, 0, 174 },    /* PLAYER_CUSTOM_IA_MAGIC_MUSHROOM */
    { 255, 255, 255 },  /* PLAYER_CUSTOM_IA_CHATEAU */
    { 255, 180, 0 },    /* PLAYER_CUSTOM_IA_GOLD_DUST */
    { 252, 238, 0 },    /* PLAYER_CUSTOM_IA_SEAHORSE */
    { 248, 200, 0 },    /* PLAYER_CUSTOM_IA_DEKU_PRINCESS */
    { 136, 192, 255 },  /* PLAYER_CUSTOM_IA_SPRING_WATER */
    { 136, 192, 255 },  /* PLAYER_CUSTOM_IA_SPRING_WATER_HOT */
    { 184, 232, 232 },  /* PLAYER_CUSTOM_IA_ZORA_EGG     */
};

Color_RGB8* Player_ActionToBottleColor(Player* this, s32 itemAction, Color_RGB8* vanillaColors)
{
    s32 customBottleIndex = itemAction - PLAYER_CUSTOM_IA_MIN;
    if (customBottleIndex >= 0 && customBottleIndex < ARRAY_COUNT(sCustomBottleColors))
    {
        return &sCustomBottleColors[customBottleIndex];
    }
    return &vanillaColors[Player_ActionToBottle(this, itemAction)];
}

s32 Player_CustomActionToBottleExchange(Player* this, s32 itemAction)
{
    s32 customBottle = itemAction - PLAYER_CUSTOM_IA_MIN;
    if (customBottle >= 0 && customBottle < 8)
    {
        return customBottle + 6;
    }
    s32 bottleExchange = Player_ActionToBottle(this, itemAction) - 1;
    if (bottleExchange >= 6)
    {
        return -1;
    }
    return bottleExchange;
}

PATCH_CALL(0x8083921c, Player_CustomActionToBottleExchange)

s32 Player_ShouldAlwaysExchangeBottle(s8 itemAction)
{
    switch (itemAction)
    {
    case 0x23: /* PLAYER_IA_BOTTLE_BIG_POE */
    case 0x24: /* PLAYER_IA_BOTTLE_RUTOS_LETTER */
    case PLAYER_CUSTOM_IA_MAGIC_MUSHROOM:
    case PLAYER_CUSTOM_IA_GOLD_DUST:
    case PLAYER_CUSTOM_IA_SEAHORSE:
    case PLAYER_CUSTOM_IA_DEKU_PRINCESS:
    case PLAYER_CUSTOM_IA_ZORA_EGG:
        return 1;
    default:
        return 0;
    }
}

s32 Player_ShouldInitiateItemExchange(Player* this, s32 exchangingItemId)
{
    if (this->talkActor == NULL)
    {
        return 0;
    }

    if (this->exchangeItemId == EXCH_ITEM_MAGIC_BEAN && this->heldItemAction != 0x2e) /* PLAYER_IA_MAGIC_BEAN */
    {
        return 0;
    }

    if (this->exchangeItemId == exchangingItemId)
    {
        return 1;
    }

    if (this->exchangeItemId == EXCH_ITEM_BOTTLE_BLUE_FIRE)
    {
        return 1;
    }

    if (this->exchangeItemId == EXCH_ITEM_BOTTLE_POE && this->heldItemAction == 0x23) /* PLAYER_IA_BOTTLE_BIG_POE */
    {
        return 1;
    }

    /* why? doesn't this already return false above? */
    if (this->exchangeItemId == EXCH_ITEM_MAGIC_BEAN && this->heldItemAction == 0x21) /* PLAYER_IA_BOTTLE_BUG */
    {
        return 1;
    }

    if (this->exchangeItemId == EXCH_ITEM_ODD_MUSHROOM && exchangingItemId == EXCH_CUSTOM_ITEM_MAGIC_MUSHROOM)
    {
        return 1;
    }

    return 0;
}

s32 Player_CustomActionToBottleType(Player* this, s32 itemAction)
{
    switch (itemAction)
    {
    case PLAYER_CUSTOM_IA_MAGIC_MUSHROOM:
    case PLAYER_CUSTOM_IA_CHATEAU:
    case PLAYER_CUSTOM_IA_GOLD_DUST:
    case PLAYER_CUSTOM_IA_SEAHORSE:
    case PLAYER_CUSTOM_IA_DEKU_PRINCESS:
    case PLAYER_CUSTOM_IA_ZORA_EGG:
        return 0; /* Drink bottle. Non-chateau should never reach here anyway. */
    case PLAYER_CUSTOM_IA_SPRING_WATER:
    case PLAYER_CUSTOM_IA_SPRING_WATER_HOT:
        return 1; /* Drop an actor out of the bottle */
    default:
        return Player_ActionToBottle(this, itemAction);
    }
}

PATCH_CALL(0x808394b8, Player_CustomActionToBottleType)

s32 Player_ActionToDrinkType(Player* this, s32 drinkType)
{
    if (this->heldItemAction == PLAYER_CUSTOM_IA_CHATEAU)
    {
        gCustomSave.chateauActive = 1;
        return 3; /* Refill health and magic */
    }
    return drinkType;
}

void Player_SpawnBottleDropActor(ActorContext* actorCtx, PlayState* play, s16 actorId, float x, float y, float z, s16 rx, s16 ry, s16 rz, u16 variable)
{
    Player* player = GET_PLAYER(play);
    switch (player->heldItemAction)
    {
    case PLAYER_CUSTOM_IA_SPRING_WATER:
        actorId = ACTOR_CUSTOM_OBJ_AQUA;
        variable = 0;
        break;
    case PLAYER_CUSTOM_IA_SPRING_WATER_HOT:
        variable = 1;
        actorId = ACTOR_CUSTOM_OBJ_AQUA;
        break;
    }
    Actor_Spawn(actorCtx, play, actorId, x, y, z, rx, ry, rz, variable);
}

PATCH_CALL(0x8084d1bc, Player_SpawnBottleDropActor)

static void itemExchangeMessage(PlayState* play, s8 exchangeItemId)
{
    char* b;

    b = play->msgCtx.font.msgBuf;
    comboTextAppendHeader(&b);
    comboTextAppendStr(&b, "Oh, ");
    switch (exchangeItemId)
    {
        case EXCH_ITEM_BOTTLE_FISH:
            comboTextAppendStr(&b, "a " TEXT_COLOR_PINK "Fish" TEXT_CZ "!" TEXT_NL);
            break;
        case EXCH_ITEM_BOTTLE_BLUE_FIRE:
            comboTextAppendStr(&b, "that's " TEXT_COLOR_TEAL "Blue Fire" TEXT_CZ "!" TEXT_NL);
            break;
        case EXCH_ITEM_BOTTLE_BUG:
            comboTextAppendStr(&b, "it's a cute little " TEXT_COLOR_GREEN "Bug" TEXT_CZ "!" TEXT_NL);
            break;
        case EXCH_CUSTOM_ITEM_MAGIC_MUSHROOM:
            comboTextAppendStr(&b, "an exotic " TEXT_COLOR_GREEN "Mushroom" TEXT_CZ "!" TEXT_NL);
            break;
        case EXCH_CUSTOM_ITEM_CHATEAU:
            comboTextAppendStr(&b, "the forbidden " TEXT_COLOR_YELLOW "Chateau Romani" TEXT_CZ "!" TEXT_NL);
            break;
        /*
        case EXCH_CUSTOM_ITEM_GOLD_DUST:
            comboTextAppendStr(&b, "top quality " TEXT_COLOR_TEAL "Gold Dust" TEXT_CZ "!" TEXT_NL);
            break;
        */
        case EXCH_CUSTOM_ITEM_SPRING_WATER:
            comboTextAppendStr(&b, "fresh " TEXT_COLOR_TEAL "Spring Water" TEXT_CZ "!" TEXT_NL);
            break;
        case EXCH_CUSTOM_ITEM_SPRING_WATER_HOT:
            comboTextAppendStr(&b, "refreshing " TEXT_COLOR_TEAL "Hot Spring Water" TEXT_CZ "!" TEXT_NL);
            break;
        case EXCH_CUSTOM_ITEM_ZORA_EGG:
            comboTextAppendStr(&b, "isn't this a " TEXT_COLOR_TEAL "Zora Egg" TEXT_CZ "!" TEXT_NL);
            break;
    }
    comboTextAppendStr(&b, "I'll buy it for " TEXT_COLOR_RED);
    switch (exchangeItemId)
    {
        case EXCH_ITEM_BOTTLE_FISH:
            comboTextAppendStr(&b, "100");
            break;
        case EXCH_ITEM_BOTTLE_BLUE_FIRE:
            comboTextAppendStr(&b, "150");
            break;
        case EXCH_ITEM_BOTTLE_BUG:
            comboTextAppendStr(&b, "50");
            break;
        case EXCH_CUSTOM_ITEM_MAGIC_MUSHROOM:
            comboTextAppendStr(&b, "5");
            break;
        /* case EXCH_CUSTOM_ITEM_GOLD_DUST:  */
        case EXCH_CUSTOM_ITEM_CHATEAU:
            comboTextAppendStr(&b, "200");
            break;
        case EXCH_CUSTOM_ITEM_SPRING_WATER:
        case EXCH_CUSTOM_ITEM_SPRING_WATER_HOT:
        case EXCH_CUSTOM_ITEM_ZORA_EGG:
            comboTextAppendStr(&b, "20");
            break;
    }
    comboTextAppendStr(&b, " Rupees" TEXT_CZ "!" TEXT_NL);
    comboTextAppendStr(&b, "All sales final, OK?" TEXT_END);
}

static void kingRutoLetterReturn(PlayState* play)
{
    char* b;

    b = &play->msgCtx.font.msgBuf[0x1b3];
    comboTextAppendStr(&b, "Keep this letter and the " TEXT_COLOR_RED "bottle" TEXT_CZ TEXT_NL);
    comboTextAppendStr(&b, "it was in, in case you need it." TEXT_NL );
    comboTextAppendStr(&b, "Take it respectfully!\x07\x40\x1c" TEXT_END);
}

static void alterRutosLetter(PlayState* play)
{
    char* b;

    b = &play->msgCtx.font.msgBuf[0xe4];
    comboTextAppendStr(&b, TEXT_NL TEXT_CZ TEXT_SPACE("\x0c") TEXT_COLOR_PINK "PPS: Don't flush this letter!" TEXT_CZ "\"" TEXT_FAST_END TEXT_END);
}

void Player_StartExchangeItemTextbox(PlayState* play, u16 textId, Player* player)
{
    PlayerDisplayTextBox(play, textId, player);

    switch (textId)
    {
    case 0x4005:
        if (Config_Flag(CFG_SHARED_BOTTLES))
        {
            alterRutosLetter(play);
        }
        break;
    case 0x70f0:
        itemExchangeMessage(play, player->exchangeItemId);
        break;
    case 0x401B:
        if (!(gOotExtraFlags.rutoLetterUsed & 2) && Config_Flag(CFG_SHARED_BOTTLES))
        {
            kingRutoLetterReturn(play);
        }
        break;
    }
}

PATCH_CALL(0x8084d2f4, Player_StartExchangeItemTextbox)

void Inventory_AfterUpdateBottleItem(PlayState* play, u16 button)
{
    Interface_LoadItemIconImpl(play, button);
    u8 slot = gSaveContext.save.info.equips.cButtonSlots[button - 1];
    if (slot == ITS_OOT_TRADE_ADULT && (gOotExtraTrade.adult & (1 << XITEM_OOT_ADULT_BOTTLE)))
    {
        gOotExtraItems.bottleAdultSlot = gSave.info.inventory.items[slot];
    }
    if (slot == ITS_OOT_TRADE_CHILD && (gOotExtraTrade.child & (1 << XITEM_OOT_CHILD_BOTTLE)))
    {
        gOotExtraItems.bottleChildSlot = gSave.info.inventory.items[slot];
    }
}

PATCH_CALL(0x80071be0, Inventory_AfterUpdateBottleItem)

Vec3f gPlayerLastSafePos;
s16 gPlayerLastSafeRot;
s8 gPlayerLastSafeRoom;
s32 gPlayerLastSafeExists;

void Player_SetLastSafePos(PlayState* play, Player* this)
{
    if ((play->roomCtx.curRoom.num >= 0) && (play->roomCtx.prevRoom.num < 0))
    {
        Math_Vec3f_Copy(&gPlayerLastSafePos, &this->actor.world.pos);
        gPlayerLastSafeRot = this->actor.shape.rot.y;
        gPlayerLastSafeRoom = play->roomCtx.curRoom.num;
        gPlayerLastSafeExists = 1;
    }
}

void Player_UpdateBgId(PlayState* play, Player* this, CollisionPoly* floorPoly)
{
    if (this->actor.floorBgId != BGCHECK_SCENE)
    {
        DynaPoly_SetPlayerOnTop(&play->colCtx, this->actor.floorBgId);
    }
    else if (!(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH) && this->actor.depthInWater <= 24.0f)
    {
        f32 floorPolyNormalY = COLPOLY_GET_NORMAL(floorPoly->normal.y);
        if (floorPolyNormalY > 0.5f)
        {
            s32 sFloorType = *(s32*)OverlayAddr(0x808514a4);
            if (sFloorType != 1 /* FLOOR_EFFECT_1 */)
            {
                s32 sConveyorSpeed = *(u32*)OverlayAddr(0x808514b4);
                if (sConveyorSpeed == 0 /* CONVEYOR_SPEED_DISABLED */)
                {
                    /* if (CutsceneManager_GetCurrentCsId() != play->playerCsIds[PLAYER_CS_ID_SONG_WARP]) */
                    {
                        Player_SetLastSafePos(play, this);
                    }
                }
            }
        }
    }
}

void Player_Actor_RequestHorseCameraSetting(PlayState* play, Player* this)
{
    if (this->rideActor->bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        Player_SetLastSafePos(play, this);
    }
    Actor_RequestHorseCameraSetting(play, this);
}

PATCH_CALL(0x8084ae6c, Player_Actor_RequestHorseCameraSetting)

s32 Player_HandleRespawnFlag(PlayState* play, Player* player)
{
    s32 respawnFlag = gSaveContext.respawnFlag;
    s32 respawnMode;

    if (respawnFlag != 0)
    {
        if (respawnFlag == -3)
        {
            player->actor.params = gSaveContext.respawn[RESPAWN_MODE_RETURN].playerParams;
        }
        else
        {
            if ((respawnFlag == 1) || (respawnFlag == -1))
            {
                player->unk_a86 = -2;
            }

            if (respawnFlag == -4)
            {
                respawnFlag = 1;
            }

            if (respawnFlag < 0)
            {
                respawnMode = RESPAWN_MODE_DOWN;
            }
            else
            {
                respawnMode = respawnFlag - 1;
                Math_Vec3f_Copy(&player->actor.world.pos, &gSaveContext.respawn[respawnMode].pos);
                Math_Vec3f_Copy(&player->actor.home.pos, &player->actor.world.pos);
                Math_Vec3f_Copy(&player->actor.prevPos, &player->actor.world.pos);
                player->fallStartHeight = player->actor.world.pos.y;
                player->yaw = player->actor.shape.rot.y = gSaveContext.respawn[respawnMode].yaw;
                player->actor.params = gSaveContext.respawn[respawnMode].playerParams;
            }

            play->actorCtx.flags.tempSwch = gSaveContext.respawn[respawnMode].tempSwitchFlags & 0xFFFFFF;
            play->actorCtx.flags.tempCollect = gSaveContext.respawn[respawnMode].tempCollectFlags;
        }
    }

    return respawnFlag;
}

typedef struct
{
    Actor actor;
    SkelAnime skelAnime;
    Vec3s jointTable[17];
    Vec3s morphTable[17];
    s16 eyes;
    s16 blinkTimer;
    s16 mouth;
    s32 action;
    s32 drawConfig;
} EnRu1;

ASSERT_OFFSET(EnRu1, action, 0x254);
ASSERT_OFFSET(EnRu1, drawConfig, 0x258);

enum {
    RUTO_SITTING = 27,
    RUTO_CARRIED = 31,
};

PATCH_CALL(0x8095fd78, Ruto_UpdateBgCheckInfo);

static Actor* Door_SpawnRuto(PlayState* play, Vec3f pos, s16 yaw, int action)
{
    u16 params = BITMAP16_GET(gSave.info.eventsMisc, EV_OOT_INF_RUTO_ON_BLUE_SWITCH) ? 0x0206 :
                 BITMAP16_GET(gSave.info.eventsMisc, EV_OOT_INF_RUTO_TOP_FLOOR) ? 0x0202 : 0x0203;
    Actor* actor = Actor_Spawn(&play->actorCtx, play, ACTOR_EN_RU1, pos.x, pos.y, pos.z, 0, yaw, 0, params);
    if (!actor || actor->init || !actor->update)
        return NULL;

    EnRu1* ruto = (EnRu1*)actor;
    u32 segment = gSegments[6];
    Actor_SetObjectDependency(play, actor);
    Animation_PlayLoop(&ruto->skelAnime, (AnimationHeader*)gRutoChildSittingAnim);
    gSegments[6] = segment;
    ruto->action = action;
    ruto->drawConfig = 1;
    actor->flags &= ~(ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_FRIENDLY);
    return actor;
}

static int Door_AllowsRutoPickup(int room)
{
    return room >= 0 && room != 4 && room != 5 && room != 15;
}

static void Door_CheckRutoPickup(PlayState* play)
{
    int room = play->roomCtx.curRoom.num;
    if (room < 0 || play->roomCtx.status || play->numActorEntries)
        return;

    Player* player = GET_PLAYER(play);
    if (room == 2 && (!(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
        (player->stateFlags1 & (PLAYER_ACTOR_STATE_CLIMB | PLAYER_ACTOR_STATE_CLIMB2))))
        return;

    sRutoRoom = room;
    if (!Config_Flag(CFG_ER_DOORS) || !BITMAP16_GET(gSave.info.eventsMisc, EV_OOT_INF_RUTO_ESCORT) ||
        !Door_AllowsRutoPickup(room) || gSaveContext.gameMode != GAMEMODE_NORMAL ||
        !comboHasSoulOot(GI_OOT_SOUL_NPC_RUTO) ||
        (player->heldActor && (player->heldActor->id == ACTOR_EN_RU1 || player->heldActor->id == ACTOR_DOOR_CARGO)))
        return;

    for (Actor* actor = play->actorCtx.actors[ACTORCAT_NPC].first; actor; actor = actor->next)
    {
        if (actor->id != ACTOR_EN_RU1)
            continue;
        if (actor->init)
        {
            sRutoRoom = -1;
            return;
        }
        if (actor->update)
            return;
    }

    int slot = Object_GetSlot(&play->objectCtx, OBJECT_RU1);
    if (slot < 0 || !Object_IsLoaded(&play->objectCtx, slot))
    {
        sRutoRoom = -1;
        return;
    }
    Vec3f origin = player->actor.world.pos;
    s16 yaw = player->actor.shape.rot.y;
    origin.y += 24.f;
    for (int distance = 50; distance >= 0; distance -= 25)
    {
        CollisionPoly* poly;
        Vec3f hit;
        s32 bgId;
        Vec3f pos = origin;
        pos.x += Math_SinS(yaw) * distance;
        pos.z += Math_CosS(yaw) * distance;
        if (distance && BgCheck_EntityLineTest1(&play->colCtx, &origin, &pos, &hit, &poly, 1, 0, 0, 0, &bgId))
            continue;
        pos.y = BgCheck_EntityRaycastDown1(&play->colCtx, &poly, &pos);
        if (pos.y < player->actor.world.pos.y - 24.f)
            continue;
        Door_SpawnRuto(play, pos, yaw + 0x8000, RUTO_SITTING);
        return;
    }
    sRutoRoom = -1;
}

static void Door_RestoreRuto(PlayState* play, Player* player)
{
    Actor* held = play->sceneId == SCE_OOT_INSIDE_JABU_JABU ?
        Door_SpawnRuto(play, player->actor.world.pos, player->actor.shape.rot.y, RUTO_CARRIED) :
        Door_SpawnPortableRuto(play, player);
    if (held != NULL)
    {
        held->room = player->actor.room;
        held->parent = &player->actor;
        player->actor.child = held;

        player->heldActor = held;
        player->interactRangeActor = held;
        player->gi = GI_NONE;
        player->unk_3BC.y = held->shape.rot.y - player->actor.shape.rot.y;
        player->stateFlags1 |= PLAYER_ACTOR_STATE_HOLD_ITEM;

        void (*startCarry)(Player*, PlayState*) = OverlayAddr(0x80833710);
        startCarry(player, play);
    }
}

void Player_AfterInit(PlayState* play)
{
    /* Displaced code: */
    Map_SetAreaEntrypoint(play);

    Player* player = GET_PLAYER(play);

    Player_ResetKamaroMaskStateOoT(player);
    OotForm_Init(play, player);
    Door_StartCrawl(play);
    sRutoRoom = -1;

    Player_SetLastSafePos(play, player);
    gPlayerLastSafeExists = 0;

    if (Config_Flag(CFG_ER_DOORS) && player->actor.draw && gSaveContext.gameMode == GAMEMODE_NORMAL)
    {
        if (gSharedCustomSave.storedRuto && !player->heldActor)
            Door_RestoreRuto(play, player);
        gSharedCustomSave.storedRuto = 0;
        int stickButton = Door_StickButton();
        if (stickButton != EQUIP_SLOT_NONE && !player->heldActor && OotPlayerForm() == ITEM_NONE)
        {
            void (*initItem)(PlayState*, Player*, s8) = OverlayAddr(0x80831a04);
            player->nextModelGroup = Player_ActionToModelGroup(player, PLAYER_IA_DEKU_STICK);
            player->heldItemButton = stickButton;
            player->heldItemId = ITEM_OOT_STICK;
            initItem(play, player, PLAYER_IA_DEKU_STICK);
            player->unk_860 = gSharedCustomSave.stickTimer;
        }
        gSharedCustomSave.heldStick = 0;
        gSharedCustomSave.stickTimer = 0;
    }
}

PATCH_CALL(0x808452cc, Player_AfterInit);

s16 Player_MmAtan2S(f32 x, f32 y)
{
    f32 ax = fabsf(x);
    f32 ay = fabsf(y);
    f32 minor;

    if (ax >= ay)
    {
        if (ax == 0.f)
            return 0;
        minor = (s32)((ay / ax) * 1024.f);
        return Math_Atan2S(x < 0.f ? -1024.f : 1024.f, y < 0.f ? -minor : minor);
    }

    minor = (s32)((ax / ay) * 1024.f);
    return Math_Atan2S(x < 0.f ? -minor : minor, y < 0.f ? -1024.f : 1024.f);
}

static void Player_FormShapeYaw(Player* player, PlayState* play)
{
    s16 previous = player->actor.shape.rot.y;
    if (!(player->stateFlags2 & (PLAYER_STATE2_5 | PLAYER_STATE2_6)))
    {
        Actor* focus = player->focusActor;
        if (focus && (play->actorCtx.targetCtx.unk_4B || player->actor.category != ACTORCAT_PLAYER))
        {
            u8 form = player == GET_PLAYER(play) ? OotPlayerForm() : ITEM_NONE;
            int mmYaw = form == ITEM_OOT_FORM_ZORA;
            if (!mmYaw && form != ITEM_NONE && Config_Flag(CFG_OOT_AIR_PHYSICS_MM))
            {
                FormCombatActor* combat = OotForm_CombatActor(play);
                mmYaw = !(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) ||
                    (combat && combat->meleeRootMotion == FORM_ROOT_MOTION_MM);
            }
            s16 target = mmYaw ?
                Player_MmAtan2S(focus->focus.pos.z - player->actor.world.pos.z,
                                focus->focus.pos.x - player->actor.world.pos.x) :
                Math_Vec3f_Yaw(&player->actor.world.pos, &focus->focus.pos);
            Math_ScaledStepToS(&player->actor.shape.rot.y, target, 4000);
        }
        else if (player->stateFlags1 & PLAYER_STATE1_PARALLEL)
            Math_ScaledStepToS(&player->actor.shape.rot.y, player->parallelYaw, 4000);
    }
    else if (!(player->stateFlags2 & PLAYER_STATE2_6))
        Math_ScaledStepToS(&player->actor.shape.rot.y, player->yaw, 2000);
    player->unk_87C = player->actor.shape.rot.y - previous;
}

PATCH_FUNC(0x808349b4, Player_FormShapeYaw);

static void Player_FormFinishAnimMovement(Player* player)
{
    SkelAnime* skel = &player->skelAnime;
    if (!skel->moveFlags)
        return;
    FormCombatActor* combat = gPlay && player == GET_PLAYER(gPlay) ? OotForm_CombatActor(gPlay) : NULL;
    if (!combat || combat->meleeRootMotion != FORM_ROOT_MOTION_MM)
        player->actor.shape.rot.y += skel->jointTable[1].y;
    skel->jointTable[1].y = 0;
    skel->jointTable[0].x = skel->baseTransl.x;
    skel->jointTable[0].z = skel->baseTransl.z;
    if (skel->moveFlags & 8)
    {
        if (skel->moveFlags & 2)
            skel->jointTable[0].y = skel->prevTransl.y;
    }
    else
        skel->jointTable[0].y = skel->baseTransl.y;
    skel->prevTransl = skel->baseTransl;
    skel->prevRot = player->actor.shape.rot.y;
    skel->moveFlags = 0;
}

PATCH_FUNC(0x80830d94, Player_FormFinishAnimMovement);

static void Player_FormControlStickData(f32* magnitude, s16* angle, Input* input, Player* player)
{
    if (player != GET_PLAYER(gPlay) || OotPlayerForm() != ITEM_OOT_FORM_ZORA ||
        !((s32 (*)(Player*))OverlayAddr(0x80831c24))(player))
    {
        ((void (*)(f32*, s16*, Input*))0x80063b74)(magnitude, angle, input);
        return;
    }

    f32 x = input->rel.stick_x;
    f32 y = input->rel.stick_y;
    f32 length = sqrtf(x * x + y * y);
    *magnitude = length < 8.f ? 0.f : MIN(length, 60.f);
    *angle = length > 0.f ? Player_MmAtan2S(input->cur.stick_y, -input->cur.stick_x) : 0;
}
PATCH_CALL(0x80831180, Player_FormControlStickData);

s8 OotForm_GetAirStickDirection(Player* player, PlayState* play)
{
    if (player != GET_PLAYER(play) || OotPlayerForm() == ITEM_NONE || !Config_Flag(CFG_OOT_AIR_PHYSICS_MM))
        return player->controlStickDirections[player->controlStickDataIndex];

    const Input* input = *(Input**)OverlayAddr(0x80856734);
    f32 x = input->rel.stick_x;
    f32 y = input->rel.stick_y;
    if (sqrtf(x * x + y * y) < 55.f)
        return -1;

    s16 yaw = Player_MmAtan2S(input->cur.stick_y, -input->cur.stick_x) +
        Camera_GetInputDirYaw(GET_ACTIVE_CAM(play));
    return ((u16)((s16)(yaw - player->actor.shape.rot.y) + 0x2000)) >> 14;
}

static int Player_UseMmAirMovement(Player* player, u8 form)
{
    if (form == ITEM_OOT_FORM_ZORA &&
        ((player->stateFlags2 & PLAYER_STATE2_19) || player->actionFunc == OverlayAddr(0x80842ba8)))
        return 1;
    return Config_Flag(CFG_OOT_AIR_PHYSICS_MM);
}

s32 OotForm_GetAirMovement(Player* player, f32* speedTarget, s16* yawTarget, PlayState* play)
{
    u8 form = player == GET_PLAYER(play) ? OotPlayerForm() : ITEM_NONE;

    if (form == ITEM_NONE || !Player_UseMmAirMovement(player, form) ||
        (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND))
        return ((s32 (*)(Player*, f32*, s16*, f32, PlayState*))OverlayAddr(0x80835338))(
            player, speedTarget, yawTarget, 0.f, play);

    *speedTarget = 0.f;
    if (!player->unk_6ad && !play->transitionTrigger && !play->transitionMode &&
        !(player->stateFlags1 & PLAYER_STATE1_0))
    {
        const Input* input = *(Input**)OverlayAddr(0x80856734);
        f32 x = input->rel.stick_x;
        f32 y = input->rel.stick_y;
        f32 magnitude = sqrtf(x * x + y * y);

        magnitude = MIN(magnitude, 60.f);
        if (magnitude >= 8.f)
        {
            f32 floorPitchInfluence = Math_SinS(player->floorPitch);
            f32 speedCap = player->unk_880;

            *speedTarget = magnitude * 0.8f;
            if (form == ITEM_OOT_FORM_FIERCE_DEITY)
                *speedTarget *= 1.5f;
            if (player->unk_6c4 != 0.f)
            {
                speedCap -= player->unk_6c4 * (player->focusActor ? 0.002f : 0.008f);
                speedCap = MAX(speedCap, 2.f);
            }
            *speedTarget = (*speedTarget * 0.14f) -
                (8.f * floorPitchInfluence * floorPitchInfluence);
            *speedTarget = CLAMP(*speedTarget, 0.f, speedCap);
            *yawTarget = Player_MmAtan2S(input->cur.stick_y, -input->cur.stick_x) +
                Camera_GetInputDirYaw(GET_ACTIVE_CAM(play));
            return 1;
        }
    }

    *yawTarget = player->actor.shape.rot.y;
    if (player->focusActor)
    {
        if (play->actorCtx.targetCtx.unk_4B && !(player->stateFlags2 & PLAYER_STATE2_6))
            *yawTarget = Player_MmAtan2S(
                player->focusActor->focus.pos.z - player->actor.world.pos.z,
                player->focusActor->focus.pos.x - player->actor.world.pos.x);
    }
    else if (player->stateFlags1 & (PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS |
                                   PLAYER_STATE1_PARALLEL | PLAYER_STATE1_LOCK_ON_FORCED_TO_RELEASE))
    {
        *yawTarget = player->parallelYaw;
    }
    return 0;
}

void Player_CapSpeedXZ(Player* this, f32* speedTarget, s16* yawTarget)
{
    if (this == GET_PLAYER(gPlay) && (OotForm_GoronRolling() || OotForm_ZoraSwimming()))
        return;

    u8 form = this == GET_PLAYER(gPlay) ? OotPlayerForm() : ITEM_NONE;
    int deku = form == ITEM_OOT_FORM_DEKU;
    int dekuAir = deku && this->actionFunc == OverlayAddr(0x808421c8);
    int mmAir = Player_UseMmAirMovement(this, form);
    int directionalJump = this->stateFlags2 & PLAYER_STATE2_19;
    int dekuSideHop = deku && directionalJump &&
        (this->av1.actionVar1 == 1 || this->av1.actionVar1 == 3);
    s16 targetYaw = *yawTarget;

    if (mmAir && form != ITEM_NONE)
    {
        OotForm_GetAirMovement(this, speedTarget, &targetYaw, gPlay);
        if (yawTarget == &this->yaw)
            targetYaw = this->yaw;
    }

    if (dekuAir && mmAir && !((s32 (*)(Player*))OverlayAddr(0x80831c60))(this))
        this->stateFlags2 |= PLAYER_STATE2_5;

    if (dekuAir && (mmAir || dekuSideHop) &&
        this->actor.velocity.y < 0.f && this->actor.depthInWater > 0.f &&
        gOotFormRemainingHops && gSave.info.playerData.health &&
        (!this->talkActor || !(this->talkActor->flags & ACTOR_FLAG_TALK_OFFER_AUTO_ACCEPTED)))
    {
        FormCombatActor* combat = OotForm_CombatActor(gPlay);
        if (combat && combat->actor.update && combat->waterHop)
            combat->waterHop(&combat->actor, gPlay, this, &gOotFormRemainingHops);
    }

    if (directionalJump && (!mmAir || form == ITEM_NONE) && !(dekuSideHop && gOotFormWaterHopActive))
        return;
    if (dekuAir && !mmAir && dekuSideHop &&
        !(this->stateFlags1 & (PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS |
                               PLAYER_STATE1_PARALLEL | PLAYER_STATE1_LOCK_ON_FORCED_TO_RELEASE)))
        this->stateFlags2 |= PLAYER_STATE2_5;

    int dekuMmAir = dekuAir && mmAir;
    f32 step = dekuMmAir ? 2.0f : 1.0f;
    f32 acceleration = dekuMmAir ? 0.2f : 0.05f;
    f32 stepInverse = 0.1f;
    s16 turnStep = dekuMmAir ? 400 : 200;
    if (dekuMmAir)
        *speedTarget *= 0.5f;

    if (mmAir)
    {
        if ((this->unk_880 * 1.5f) < fabsf(this->speedXZ)) {
            step *= 4.0f;
            stepInverse *= 4.0f;
        }
    }
    else if (this->meleeWeaponState == 0)
    {
        this->speedXZ = CLAMP(this->speedXZ, -(R_RUN_SPEED_LIMIT / 100.0f), (R_RUN_SPEED_LIMIT / 100.0f));
    }

    s16 yawDiff = this->yaw - targetYaw;
    if (ABS(yawDiff) > 0x6000)
    {
        if (Math_StepToF(&this->speedXZ, 0.0f, step))
        {
            this->yaw = targetYaw;
        }
    }
    else
    {
        Math_AsymStepToF(&this->speedXZ, *speedTarget, acceleration, stepInverse);
        Math_ScaledStepToS(&this->yaw, targetYaw, turnStep);
    }
    if (deku && !mmAir && gOotFormWaterHopActive && !directionalJump && !this->focusActor)
        this->actor.shape.rot.y = this->yaw;
}

PATCH_FUNC(0x8083c0a4, Player_CapSpeedXZ)

Actor* Player_SpawnExplosive(ActorContext* actorCtx, Player* player, PlayState* play, s16 actorId, f32 posX, f32 posY, f32 posZ, s16 rotX, s16 rotY, s16 rotZ, s32 params)
{
    switch (player->itemAction)
    {
    case 0x12: /* PLAYER_IA_BOMB */
        actorId = ACTOR_EN_BOM; /* ACTOR_CUSTOM_EN_BOM ACTOR_EN_BOM */
        break;
    case 0x13: /* PLAYER_IA_BOMBCHU */
        actorId = ACTOR_EN_BOM_CHU;
        break;
    case PLAYER_CUSTOM_IA_POWDER_KEG:
        actorId = ACTOR_CUSTOM_EN_BOM;
        if (gCustomSave.powderKegTimer == 0)
        {
            gCustomSave.powderKegTimer = 200;
        }
        rotX = BOMB_EXPLOSIVE_TYPE_POWDER_KEG;
        break;
    }
    Actor* result = Actor_SpawnAsChild(actorCtx, &player->actor, play, actorId, posX, posY, posZ, rotX, rotY, rotZ, params);
    if (result == NULL && player->itemAction == PLAYER_CUSTOM_IA_POWDER_KEG)
    {
        gCustomSave.powderKegTimer = 0;
    }
    return result;
}

PATCH_CALL(0x808318cc, Player_SpawnExplosive)

s32 Player_ShouldExplosiveError(Player* this, s32 itemAction)
{
    s32 ammo;
    switch (itemAction)
    {
    case 0x12: /* PLAYER_IA_BOMB */
        ammo = gSaveContext.save.info.inventory.ammo[ITS_OOT_BOMBS];
        break;
    case 0x13: /* PLAYER_IA_BOMBCHU */
        ammo = gSaveContext.save.info.inventory.ammo[ITS_OOT_BOMBCHU];
        break;
    case PLAYER_CUSTOM_IA_POWDER_KEG:
        if (Player_GetStrength() < 3)
            return 1;
        ammo = gOotExtraAmmo.kegAmmo;
        break;
    default:
        return 0;
    }
    return ammo == 0 || gPlay->actorCtx.actors[ACTORCAT_EXPLOSIVE].count >= 3;
}

/* Original is no longer uses the return value the same way. */
s32 Player_ActionToExplosive(Player* this, s32 itemAction)
{
    switch (itemAction)
    {
    case 0x12: /* PLAYER_IA_BOMB */
    case PLAYER_CUSTOM_IA_POWDER_KEG:
        return 0;
    case 0x13: /* PLAYER_IA_BOMBCHU */
        return 1;
    default:
        return -1;
    }
}

PATCH_FUNC(0x80079d48, Player_ActionToExplosive)

void Player_DeductExplosiveAmmo(Player* player)
{
    switch (player->itemAction)
    {
    case 0x12: /* PLAYER_IA_BOMB */
        Inventory_ChangeAmmo(ITEM_BOMB, -1);
        break;
    case 0x13: /* PLAYER_IA_BOMBCHU */
        Inventory_ChangeAmmo(ITEM_BOMBCHU_10, -1);
        break;
    case PLAYER_CUSTOM_IA_POWDER_KEG:
        DECR(gOotExtraAmmo.kegAmmo);
        break;
    }
}

s32 Player_IsActionCutsceneItem(s8 itemAction)
{
    if (itemAction >= 0x1c && itemAction <= 0x1d) /* PLAYER_IA_OCARINA_FAIRY PLAYER_IA_OCARINA_OF_TIME*/
    {
        return 1;
    }
    if (itemAction >= 0x1f && itemAction <= 0x39) /* PLAYER_IA_BOTTLE_FISH PLAYER_IA_CLAIM_CHECK */
    {
        return 1;
    }
    if (itemAction >= PLAYER_CUSTOM_IA_MAGIC_MUSHROOM && itemAction <= PLAYER_CUSTOM_IA_ZORA_EGG)
    {
        return 1;
    }
    return 0;
}

typedef void (*ItemActionInitFunc)(PlayState*, Player*);

void Player_InvokeItemActionInitFunc(PlayState* play, Player* this, ItemActionInitFunc func)
{
    switch (this->itemAction)
    {
        case PLAYER_CUSTOM_IA_POWDER_KEG:
            ItemActionInitFunc Player_InitExplosiveIA = OverlayAddr(0x80831838);
            Player_InitExplosiveIA(play, this);
            break;
        case PLAYER_CUSTOM_IA_GREAT_FAIRY_SWORD:
            ItemActionInitFunc Player_InitDefaultIA = OverlayAddr(0x808317a4);
            Player_InitDefaultIA(play, this);
            break;
        default:
            func(play, this);
            break;
    }
}

typedef s32 (*Player_ActionToSwordFunc)(Player* player, s32 itemAction);

s32 Player_CustomActionToSword(Player* player, s32 itemAction)
{
    Player_ActionToSwordFunc Player_ActionToSwordImpl;

    if (itemAction == PLAYER_CUSTOM_IA_GREAT_FAIRY_SWORD)
        return 2; /* PLAYER_IA_SWORD_BIGGORON - PLAYER_IA_SWORD_MASTER */

    Player_ActionToSwordImpl = (Player_ActionToSwordFunc)0x80079d94;
    return Player_ActionToSwordImpl(player, itemAction);
}

PATCH_CALL(0x80832614, Player_CustomActionToSword);
PATCH_CALL(0x80832654, Player_CustomActionToSword);

typedef void (*UpperActionFunc)(Player*, PlayState*);
typedef void (*Player_SetUpperActionFunc)(Player*, UpperActionFunc);

void Player_SetUpperActionFuncToHeldItemAction(Player* this, UpperActionFunc upperActionFunc)
{
    Player_SetUpperActionFunc Player_SetUpperActionFunc = OverlayAddr(0x8083164c);
    switch (this->itemAction)
    {
    case PLAYER_CUSTOM_IA_POWDER_KEG:
        upperActionFunc = OverlayAddr(0x80833770); /* Player_UpperAction_CarryActor */
        break;
    case PLAYER_CUSTOM_IA_GREAT_FAIRY_SWORD:
        upperActionFunc = OverlayAddr(0x80832a40); /* Player_UpperAction_Sword */
        break;
    default:
        break;
    }
    Player_SetUpperActionFunc(this, upperActionFunc);
}

PATCH_CALL(0x808326e4, Player_SetUpperActionFuncToHeldItemAction)
PATCH_CALL(0x80832b28, Player_SetUpperActionFuncToHeldItemAction)
PATCH_CALL(0x80832d3c, Player_SetUpperActionFuncToHeldItemAction)

s32 Player_ShouldDamageRecoil(Player* this, s32* shieldHit)
{
    *shieldHit = 0;
    if (this->shieldQuad.base.acFlags & AC_BOUNCED)
    {
        *shieldHit = 1;
        return 1;
    }

    if (this->invincibilityTimer < 0 && this->cylinder.base.acFlags & AC_HIT)
    {
        if (this->cylinder.elem.atHit != NULL && this->cylinder.elem.atHit->atFlags & 0x20000000)
        {
            return 1;
        }
        if (this->cylinder.base.ac != NULL && this->cylinder.base.ac->id == ACTOR_CUSTOM_EN_BOM
            && this->cylinder.elem.acHitElem != NULL && this->cylinder.elem.acHitElem->atDmgInfo.dmgFlags != DMG_UNBLOCKABLE)
        {
            return 1;
        }
    }

    return 0;
}
