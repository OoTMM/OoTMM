#include <combo.h>
#include <combo/common/animation.h>
#include <combo/enemy.h>
#include <combo/mm/dark_link.h>
#include <assets/mm/objects/gameplay_keep.h>
#include <combo/custom_animations.h>
#include <combo/custom.h>
#include <combo/entrance.h>
#include <combo/door_cargo.h>
#include <combo/player.h>
#include <combo/inventory.h>
#include <combo/mask.h>
#include <combo/magic.h>
#include <combo/math.h>
#include <combo/config.h>
#include <combo/dpad.h>
#include <combo/global.h>
#include <combo/effect.h>
#include <combo/sfx.h>
#include "../actors.h"
#include <combo/mm/boomerang.h>
#include <combo/mm/adultmask.h>
#include "combo/age.h"

void ArrowCycle_Handle(Player* link, PlayState* play);

#define MM_AUDIO_CONTEXT_ADDR                  0x80200c70u
#define MM_AUDIO_CONTEXT_SEQ_PLAYERS_OFFSET    0x4460u
#define MM_SEQUENCE_PLAYER_SIZE                0x0160u
#define MM_SEQUENCE_PLAYER_SFX                 2u
#define MM_SEQUENCE_PLAYER_SEQ_ID_OFFSET       0x0004u
#define MM_SEQUENCE_PLAYER_SEQ_DATA_OFFSET     0x0018u
#define MM_HUMAN_VOICE_POINTER_COUNT           0x20u
#define MM_HUMAN_VOICE_POINTER_BYTES           (MM_HUMAN_VOICE_POINTER_COUNT * 2u)

static u8* PlayerVoice_GetSfxSequenceData(void)
{
    u8* seqPlayer;

    seqPlayer = (u8*)(
        MM_AUDIO_CONTEXT_ADDR +
        MM_AUDIO_CONTEXT_SEQ_PLAYERS_OFFSET +
        MM_SEQUENCE_PLAYER_SFX * MM_SEQUENCE_PLAYER_SIZE
    );

    if (seqPlayer[MM_SEQUENCE_PLAYER_SEQ_ID_OFFSET] != 0)
        return NULL;

    return *(u8**)(seqPlayer + MM_SEQUENCE_PLAYER_SEQ_DATA_OFFSET);
}

static s32 PlayerVoice_PointerTableEquals(const u8* a, const u8* b)
{
    u32 i;

    for (i = 0; i < MM_HUMAN_VOICE_POINTER_BYTES; ++i)
    {
        if (a[i] != b[i])
            return 0;
    }

    return 1;
}

static void PlayerVoice_UpdateHumanAgeRouting(void)
{
    u8* seqData;
    u8* dst;
    const u8* src;

    seqData = PlayerVoice_GetSfxSequenceData();
    if (!seqData)
        return;

    dst = seqData + CUSTOM_MM_HUMAN_VOICE_POINTER_TABLE_OFFSET;

    if (comboIsLinkAdult())
        src = seqData + CUSTOM_MM_ADULT_VOICE_POINTER_TABLE_OFFSET;
    else
        src = seqData + CUSTOM_MM_CHILD_VOICE_POINTER_TABLE_OFFSET;

    if (!PlayerVoice_PointerTableEquals(dst, src))
        memcpy(dst, src, MM_HUMAN_VOICE_POINTER_BYTES);
}

static void Player_TryBurnDekuShield(Player* this, PlayState* play)
{
    char* b;

    if (this->transformation == MM_PLAYER_FORM_HUMAN &&
        MmShield_GetEquipped() == MM_SHIELD_DEKU)
    {
        MmShield_Lose(play, MM_SHIELD_DEKU);
        PlayerDisplayTextBox(play, 0xf6, NULL);
        b = play->msgCtx.font.textBuffer.schar;
        b += 11;
        comboTextAppendStr(&b, TEXT_COLOR_BLUE "Your ");
        comboTextAppendClearColor(&b);
        comboTextAppendStr(&b, "shield" TEXT_COLOR_BLUE " is gone!\x1c\x00\x20" TEXT_END);
    }
}

static void Player_HandleBurningDekuShield(Player* this, PlayState* play)
{
    int shouldBurn;

    if (this->transformation != MM_PLAYER_FORM_HUMAN || MmShield_GetEquipped() != MM_SHIELD_DEKU)
        return;

    shouldBurn = 0;
    if (this->isBurning)
        shouldBurn = 1;
    else if ((this->shieldCylinder.base.acFlags & AC_HIT) && this->shieldCylinder.elem.acHitElem && this->shieldCylinder.elem.acHitElem->atDmgInfo.effect == 1)
        shouldBurn = 1;
    else if ((this->shieldQuad.base.acFlags & AC_HIT) && this->shieldQuad.elem.acHitElem && this->shieldQuad.elem.acHitElem->atDmgInfo.effect == 1)
        shouldBurn = 1;

    if (shouldBurn)
        Player_TryBurnDekuShield(this, play);
}

static s32 Player_IsNightTime(void)
{
    u16 time = gSaveContext.save.time;
    return (time >= CLOCK_TIME(18, 0)) || (time < CLOCK_TIME(6, 0));
}

static s32 sCustomMaskEffectiveMask = 0;

static s32 Player_GetCustomEffectiveMask(void)
{
    switch (gCustomSave.customMask)
    {
        case PLAYER_CUSTOM_MASK_SPOOKY:
            return Player_IsNightTime() ? MASK_GIBDO : 0;

        case PLAYER_CUSTOM_MASK_GERUDO:
        case PLAYER_CUSTOM_MASK_SKULL:
        default:
            return 0;
    }
}

static void Player_ClearCustomMaskSpoofBeforeUpdate(Player* player)
{
    if (sCustomMaskEffectiveMask > 0 &&
        gSaveContext.save.equippedMask == 0 &&
        player->currentMask == sCustomMaskEffectiveMask)
    {
        player->currentMask = 0;
    }
}

static void Player_UpdateCustomMaskBehavior(Player* player)
{
    s32 prevEffectiveMask = sCustomMaskEffectiveMask;
    s32 effectiveMask = 0;

    if (gCustomSave.customMask == PLAYER_CUSTOM_MASK_NONE || player->transformation != MM_PLAYER_FORM_HUMAN)
    {
        gCustomSave.customMask = PLAYER_CUSTOM_MASK_NONE;

        if (prevEffectiveMask > 0 && player->currentMask == prevEffectiveMask)
            player->currentMask = 0;

        sCustomMaskEffectiveMask = 0;
        return;
    }

    effectiveMask = Player_GetCustomEffectiveMask();
    if (prevEffectiveMask > 0 && player->currentMask == prevEffectiveMask)
        player->currentMask = 0;

    sCustomMaskEffectiveMask = effectiveMask;
    if (effectiveMask > 0)
        player->currentMask = effectiveMask;
}

static s8 sLoadedMaskObjectAdult = -1;

static void Player_RefreshMaskObjectForAge(Player* player)
{
    s32 isAdult;

    if (player->actor.id != ACTOR_PLAYER)
        return;

    if (player->transformation != MM_PLAYER_FORM_HUMAN)
        return;

    if (player->currentMask == 0)
        return;

    if (player->maskObjectLoadState != 0)
        return;

    if (sLoadedMaskObjectAdult < 0)
        return;

    isAdult = comboIsLinkAdult();

    if (sLoadedMaskObjectAdult == isAdult)
        return;
    player->maskId = player->currentMask;
    player->maskObjectLoadState = 1;
}

static void Player_UpdateHumanStrengthRestrictions(void)
{
    if (Config_Flag(CFG_MM_KEG_STRENGTH_3))
    {
        gPlayerFormItemRestrictions
            [MM_PLAYER_FORM_HUMAN]
            [ITEM_MM_POWDER_KEG] = Player_HasStrength(3) ? 1 : 0;
    }
}

static u8 Player_GetCustomSwordBItem(void)
{
    switch (MmSword_GetEquipped())
    {
        case MM_SWORD_MASTER:
            return ITEM_MM_SWORD_MASTER;

        case MM_SWORD_GIANTS_KNIFE:
            return ITEM_MM_SWORD_GIANTS_KNIFE;

        case MM_SWORD_BIGGORON:
            return ITEM_MM_SWORD_BIGGORON;

        default:
            return ITEM_NONE;
    }
}

static s32 Player_MaskUsesSpecialBAction(Player* player)
{
    switch (player->currentMask)
    {
        case MASK_BLAST:
        case MASK_BREMEN:
        case MASK_KAMARO:
            return 1;

        default:
            return 0;
    }
}

static u8 sCustomSwordHudDirty;

static s32 Player_IsTemporaryMinigameBItem(u8 item)
{
    switch (item)
    {
        case ITEM_MM_BOW:
        case ITEM_MM_BOMB:
        case ITEM_MM_BOMBCHU:
            return 1;

        default:
            return 0;
    }
}

static void Player_SyncCustomSwordSpecialMaskB(
    Player* player,
    PlayState* play,
    s32 allowHudRefresh)
{
    u8 extendedSwordItem;
    u8 desiredItem;
    u8 currentItem;

    if (player->transformation != MM_PLAYER_FORM_HUMAN)
        return;

    if (gSave.playerForm != MM_PLAYER_FORM_HUMAN)
        return;

    extendedSwordItem = Player_GetCustomSwordBItem();

    if (extendedSwordItem == ITEM_NONE)
    {
        sCustomSwordHudDirty = 0;
        return;
    }
    if (player->rideActor != NULL)
    {
        sCustomSwordHudDirty = 1;
        return;
    }

    currentItem =
        gMmSave.info.itemEquips.buttonItems[0][EQUIP_SLOT_B];
    if (Player_IsTemporaryMinigameBItem(currentItem))
    {
        sCustomSwordHudDirty = 1;
        return;
    }

    if (Player_MaskUsesSpecialBAction(player))
        desiredItem = ITEM_MM_SWORD_GILDED;
    else
        desiredItem = extendedSwordItem;

    if (currentItem != desiredItem)
    {
        gMmSave.info.itemEquips.buttonItems[0][EQUIP_SLOT_B] =
            desiredItem;
        sCustomSwordHudDirty = 1;
    }

    if (allowHudRefresh && sCustomSwordHudDirty && desiredItem == extendedSwordItem)
    {
        MmSword_RefreshHudIcon(play);
        sCustomSwordHudDirty = 0;
    }
}

static void Player_CheckEntranceWaterVoid(Player* player, PlayState* play)
{
    if (play->transitionTrigger != TRANS_TRIGGER_START ||
        (gSaveContext.respawnFlag != 1 && gSaveContext.respawnFlag != -5))
        return;

    if (player->transformation == MM_PLAYER_FORM_GORON &&
        player->skelAnime.animation == &gPlayerAnim_link_swimer_swim_down)
    {
        gSave.playerForm = MM_PLAYER_FORM_HUMAN;
        gSave.equippedMask = MASK_NONE;
        if (!player->unk_3CF && Entrance_TryWaterReturn(play))
            play->transitionType = TRANS_TYPE_FADE_BLACK_FAST;
    }
    else if (!player->unk_3CF && player->transformation == MM_PLAYER_FORM_DEKU && gSaveContext.respawnFlag == 1 &&
             !player->remainingHopsCounter && player->actor.depthInWater > player->ageProperties->unk_2C &&
             Entrance_TryWaterReturn(play))
    {
        player->stateFlags1 |= PLAYER_ACTOR_STATE_CUTSCENE_FROZEN;
    }
}

static s8 sNextForm = -1;
static void Player_ToggleForm(PlayState* play, Player* link, int form);

void Player_UpdateWrapper(Player* this, PlayState* play)
{
    if (!gSave.info.playerData.isMagicAcquired)
        gSave.info.playerData.magic = 0;
    ArrowCycle_Handle(this, play);
    Player_HandleBurningDekuShield(this, play);
    Player_ClearCustomMaskSpoofBeforeUpdate(this);
    Player_RefreshMaskObjectForAge(this);
    Player_UpdateHumanStrengthRestrictions();
    Player_SyncCustomSwordSpecialMaskB(this, play, 0);
    if (this->transformation == MM_PLAYER_FORM_FIERCE_DEITY)
    {
        Inventory_UpdateDeitySwordEquip(play);
    }

    Actor* hand = this->actor.parent;
    int heldByHand = hand && hand->id == 0xca5 && (this->stateFlags2 & PLAYER_STATE2_MM_80);
    Dpad_Update(play);
    comboMmDarkLinkUpdatePlayer(this, play);
    Door_UpdateLaunch(this);
    Player_CheckEntranceWaterVoid(this, play);
    if (heldByHand && this->actor.parent == hand && !(this->stateFlags2 & PLAYER_STATE2_MM_80))
    {
        this->actor.parent = NULL;
        if (this->invincibilityTimer > -30)
            this->invincibilityTimer = -30;
    }
    PlayerVoice_UpdateHumanAgeRouting();
    if (this->transformation == MM_PLAYER_FORM_HUMAN)
    {
        MmShieldId shield = MmShield_GetEquipped();

        if (shield != MM_SHIELD_NONE && gMmSave.info.itemEquips.shield == 0 && !(shield == MM_SHIELD_HYLIAN && !comboCheckItemAgeReqMm(ITEM_MM_SHIELD_HYLIAN)))
            MmShield_Lose(play, shield);
    }
    Player_UpdateCustomMaskBehavior(this);
    Player_SyncCustomSwordSpecialMaskB(this, play, 1);
    Player_HandleBronzeScale(this, play);
    Ocarina_HandleWarp(this, play);
    if (sNextForm != -1 && this == GET_PLAYER(play))
    {
        Player_ToggleForm(play, this, sNextForm);
        sNextForm = -1;
    }
}

int Player_DpadHook(Player* this, PlayState* play)
{
    if (Player_UsingItem(this))
        return 1;
    return Dpad_Use(play, DPF_ITEMS | DPF_EQUIP);
}

void Player_DrawHookshotReticleCustom(PlayState* play, Player* player)
{
    Player_DrawHookshotReticle(play, player, player->heldItemId == 0xF ? 77600.0f : 38600.0f);
}

PATCH_CALL(0x8082fe58, Player_DpadHook);

void (*gEnKanban_TalkedTo)(Actor*, PlayState*);

void Player_TalkDisplayTextBox(PlayState* play, s16 textId, Actor* actor)
{
    PlayerDisplayTextBox(play, textId, actor);
    if (actor)
    {
        switch (actor->id)
        {
        case ACTOR_EN_KANBAN:
            gEnKanban_TalkedTo(actor, play);
            break;
        }
    }
}

PATCH_CALL(0x80837bb0, Player_TalkDisplayTextBox);

static s32 sCustomItemActions[] =
{
    PLAYER_CUSTOM_IA_SPELL_WIND,
    PLAYER_CUSTOM_IA_SPELL_LOVE,
    PLAYER_CUSTOM_IA_SPELL_FIRE,
    PLAYER_CUSTOM_IA_BOOTS_IRON,
    PLAYER_CUSTOM_IA_BOOTS_HOVER,
    PLAYER_CUSTOM_IA_TUNIC_GORON,
    PLAYER_CUSTOM_IA_TUNIC_ZORA,
    PLAYER_CUSTOM_IA_HAMMER,
    PLAYER_CUSTOM_IA_BOOMERANG,
    PLAYER_CUSTOM_IA_SLINGSHOT,
    PLAYER_CUSTOM_IA_BOTTLE_RUTO_LETTER,
    PLAYER_CUSTOM_IA_MASK_GERUDO,
    PLAYER_CUSTOM_IA_MASK_SKULL,
    PLAYER_CUSTOM_IA_MASK_SPOOKY,
    PLAYER_CUSTOM_IA_MASK_ADULT,
};

static u8 sMagicSpellCosts[] =
{
    12,
    24,
    12,
};

static s16 sMagicSpellActorIds[] =
{
    ACTOR_CUSTOM_SPELL_WIND,
    ACTOR_CUSTOM_SPELL_LOVE,
    ACTOR_CUSTOM_SPELL_FIRE,
};

typedef enum {
    /* 1 */ ANIMSFX_TYPE_1 = 1,
    /* 2 */ ANIMSFX_TYPE_2,
    /* 3 */ ANIMSFX_TYPE_3,
    /* 4 */ ANIMSFX_TYPE_4,
    /* 5 */ ANIMSFX_TYPE_5,
    /* 6 */ ANIMSFX_TYPE_6,
    /* 7 */ ANIMSFX_TYPE_7,
    /* 8 */ ANIMSFX_TYPE_8,
    /* 9 */ ANIMSFX_TYPE_9
} AnimSfxType;

typedef struct AnimSfxEntry {
    /* 0x0 */ u16 sfxId;
    /* 0x2 */ s16 flags; /* negative marks the end */
} AnimSfxEntry;

#define ANIMSFX_SHIFT_TYPE(type) ((type) << 11)

#define ANIMSFX_DATA(type, frame) ((ANIMSFX_SHIFT_TYPE(type) | ((frame)&0x7FF)))

static AnimSfxEntry sMagicSpellStartSfx[] =
{
    { 0x83D, ANIMSFX_DATA(ANIMSFX_TYPE_1, 20) }, /* NA_SE_PL_SKIP */
    { 0x6800, ANIMSFX_DATA(ANIMSFX_TYPE_4, 20) }, /* NA_SE_VO_LI_SWORD_N */
    { 0, -ANIMSFX_DATA(ANIMSFX_TYPE_6, 26) },
};

static AnimSfxEntry sMagicSpellSfx[][2] =
{
    {
        { 0, ANIMSFX_DATA(ANIMSFX_TYPE_8, 20) },
        { 0x6817, -ANIMSFX_DATA(ANIMSFX_TYPE_4, 30) }, /* NA_SE_VO_LI_MAGIC_FROL */
    },
    {
        { 0, ANIMSFX_DATA(ANIMSFX_TYPE_8, 20) },
        { 0x6815, -ANIMSFX_DATA(ANIMSFX_TYPE_4, 44) }, /* NA_SE_VO_LI_MAGIC_NALE */
    },
    {
        { 0x681C, ANIMSFX_DATA(ANIMSFX_TYPE_4, 20) }, /* NA_SE_VO_LI_MAGIC_ATTACK */
        { 0x1818, -ANIMSFX_DATA(ANIMSFX_TYPE_1, 20) }, /* NA_SE_IT_SWORD_SWING_HARD */
    },
    {
        { 0x6801, ANIMSFX_DATA(ANIMSFX_TYPE_4, 20) }, /* NA_SE_VO_LI_SWORD_L */
        { 0x1818, -ANIMSFX_DATA(ANIMSFX_TYPE_1, 20) }, /* NA_SE_IT_SWORD_SWING_HARD */
    },
};

static PlayerAnimationHeader* sMagicSpellFirstAnimation[] =
{
    (PlayerAnimationHeader*)0x0400da28, /* &gPlayerAnim_link_magic_kaze1, */
    (PlayerAnimationHeader*)0x0400da10, /* &gPlayerAnim_link_magic_honoo1, */
    (PlayerAnimationHeader*)0x0400da40, /* &gPlayerAnim_link_magic_tamashii1, */
};

static PlayerAnimationHeader* sMagicSpellSecondAnimation[] =
{
    (PlayerAnimationHeader*)0x0400da30, /* &gPlayerAnim_link_magic_kaze2, */
    (PlayerAnimationHeader*)0x0400da18, /* &gPlayerAnim_link_magic_honoo2, */
    (PlayerAnimationHeader*)0x0400da48, /* &gPlayerAnim_link_magic_tamashii2, */
};

static PlayerAnimationHeader* sMagicSpellThirdAnimation[] =
{
    (PlayerAnimationHeader*)0x0400da38, /* &gPlayerAnim_link_magic_kaze3, */
    (PlayerAnimationHeader*)0x0400da20, /* &gPlayerAnim_link_magic_honoo3, */
    (PlayerAnimationHeader*)0x0400da50, /* &gPlayerAnim_link_magic_tamashii3, */
};

static u8 sMagicSpellLoopTimer[] = { 70, 10, 10 };

s32 Player_CustomItemToItemAction(Player* this, s32 item, s32 itemAction)
{
    if (this->transformation == MM_PLAYER_FORM_ZORA && gSave.playerForm == MM_PLAYER_FORM_HUMAN &&
        ((item >= ITEM_MM_SWORD_RAZOR && item <= ITEM_MM_SWORD_GILDED) ||
         (item >= ITEM_MM_SWORD_MASTER && item <= ITEM_MM_SWORD_BIGGORON)))
        return PLAYER_IA_ZORA_FINS;

    switch (item)
    {
        case ITEM_MM_SWORD_MASTER:
            return PLAYER_CUSTOM_IA_SWORD_MASTER;
        case ITEM_MM_SWORD_GIANTS_KNIFE:
            return PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE;
        case ITEM_MM_SWORD_BIGGORON:
            return PLAYER_CUSTOM_IA_SWORD_BIGGORON;
    }
    s32 customItem = item - ITEM_MM_CUSTOM_MIN;
    if (customItem < 0)
        return itemAction;

    if (item >= ITEM_MM_CUSTOM_USABLE_MAX)
        return PLAYER_IA_NONE;
    if (customItem >= ARRAY_COUNT(sCustomItemActions))
        return PLAYER_IA_NONE;
    return sCustomItemActions[customItem];
}

static s32 Player_ActionToMagicSpell(Player* this, s32 itemAction)
{
    s32 magicSpell = itemAction - PLAYER_CUSTOM_IA_SPELL_MIN;

    if ((magicSpell >= PLAYER_MAGIC_SPELL_MIN) && (magicSpell <= PLAYER_MAGIC_SPELL_MAX))
    {
        return magicSpell;
    }
    else
    {
        return -1;
    }
}

static s32 Player_ActionToBoots(Player* this, s32 itemAction)
{
    s32 boots = itemAction - PLAYER_CUSTOM_IA_BOOTS_MIN + 1;

    if ((boots >= PLAYER_BOOTS_IRON) && (boots <= PLAYER_BOOTS_HOVER))
    {
        return boots;
    }
    else
    {
        return -1;
    }
}

static s32 Player_ActionToTunic(Player* this, s32 itemAction)
{
    s32 tunic = itemAction - PLAYER_CUSTOM_IA_TUNIC_MIN + PLAYER_TUNIC_MIN;

    if ((tunic >= PLAYER_TUNIC_MIN) && (tunic <= PLAYER_TUNIC_MAX))
    {
        return tunic;
    }
    else
    {
        return -1;
    }
}

static s32 Player_ActionToCustomMask(Player* this, s32 itemAction)
{
    switch (itemAction)
    {
        case PLAYER_CUSTOM_IA_MASK_GERUDO:
            return PLAYER_CUSTOM_MASK_GERUDO;
        case PLAYER_CUSTOM_IA_MASK_SKULL:
            return PLAYER_CUSTOM_MASK_SKULL;
        case PLAYER_CUSTOM_IA_MASK_SPOOKY:
            return PLAYER_CUSTOM_MASK_SPOOKY;
        default:
            return PLAYER_CUSTOM_MASK_NONE;
    }
}

s32 Player_CustomSwordFromIA(Player* player, s32 itemAction)
{
    (void)player;

    switch (itemAction)
    {
        case PLAYER_IA_LAST_USED:
        case PLAYER_IA_SWORD_KOKIRI:
            return 0;

        case PLAYER_IA_SWORD_RAZOR:
            return 1;

        case PLAYER_IA_SWORD_GILDED:
        case PLAYER_CUSTOM_IA_SWORD_MASTER:
            return 2;

        case PLAYER_IA_SWORD_TWO_HANDED:
        case PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE:
        case PLAYER_CUSTOM_IA_SWORD_BIGGORON:
            return 3;

        default:
            return -1;
    }
}

PATCH_FUNC(0x80124278, Player_CustomSwordFromIA);

s32 Player_CustomBButtonSwordFromIA(Player* player, s32 itemAction)
{
    s32 bButtonSword;
    switch (itemAction)
    {
    case PLAYER_CUSTOM_IA_SWORD_MASTER:
    case PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE:
    case PLAYER_CUSTOM_IA_SWORD_BIGGORON:
        if (player->transformation != MM_PLAYER_FORM_GORON)
            return 3;
        return 0;

    default:
        break;
    }
    bButtonSword = itemAction - PLAYER_IA_SWORD_KOKIRI + 1;

    if (player->transformation != MM_PLAYER_FORM_GORON)
    {
        if (bButtonSword > 0 && bButtonSword < 4)
            return bButtonSword;
    }

    return 0;
}

PATCH_FUNC(0x80124110, Player_CustomBButtonSwordFromIA);

Actor* Player_SpawnMagicSpellActor(PlayState* play, Player* this, s8 magicSpell)
{
    return Actor_Spawn(&play->actorCtx, play, sMagicSpellActorIds[magicSpell], this->actor.world.pos.x, this->actor.world.pos.y, this->actor.world.pos.z, 0, 0, 0, 0);
}      /* size = 0x4 */

typedef void (*Player_PlayAnimSfx)(Player*, AnimSfxEntry*);
typedef void (*Player_func_80832F24)(Player*);
typedef void (*Player_func_8083249C)(Player*);
typedef void (*Player_StopCutscene)(Player*);

extern Vec3f gFwPointerPos;

void Player_Action_CastingSpell(Player* this, PlayState* play)
{
    PlayerActionFunc func_808369F4;
    Player_PlayAnimSfx Player_PlayAnimSfx;
    Player_func_80832F24 Player_func_80832F24;
    Player_func_8083249C Player_func_8083249C;
    Player_StopCutscene Player_StopCutscene;

    if (PlayerAnimation_Update(play, &this->skelAnime))
    {
        if (this->av1.actionVar1 < 0)
        {
            if ((this->itemAction == PLAYER_CUSTOM_IA_SPELL_LOVE) || (gSaveContext.magicState == MAGIC_STATE_IDLE))
            {
                func_808369F4 = OverlayAddr(0x808369F4);
                func_808369F4(this, play);

                Player_StopCutscene = OverlayAddr(0x80838760);
                Player_StopCutscene(this);
            }
        }
        else
        {
            if (this->av2.actionVar2 == 0)
            {
                PlayerAnimation_PlayOnceSetSpeed(play, &this->skelAnime, sMagicSpellFirstAnimation[this->av1.actionVar1], 0.83f);

                if (Player_SpawnMagicSpellActor(play, this, this->av1.actionVar1) != NULL)
                {
                    this->stateFlags1 |= 0x30000000; /* PLAYER_STATE1_20000000 | PLAYER_STATE1_10000000 */
                    if ((this->av1.actionVar1 != 0) || (gSaveContext.respawn[RESPAWN_MODE_HUMAN].data <= 0))
                    {
                        gSaveContext.magicState = MAGIC_STATE_CONSUME_SETUP;
                    }
                }
                else
                {
                    Magic_Reset(play);
                }
            }
            else
            {
                PlayerAnimation_PlayLoopSetSpeed(play, &this->skelAnime, sMagicSpellSecondAnimation[this->av1.actionVar1], 0.83f);

                if (this->av1.actionVar1 == 0)
                {
                    this->av2.actionVar2 = -10;
                }
            }

            this->av2.actionVar2++;
        }
    }
    else
    {
        if (this->av2.actionVar2 < 0)
        {
            this->av2.actionVar2++;

            if (this->av2.actionVar2 == 0)
            {
                u8 fwAge = comboMmFwAge();
                RespawnData* fw = &gCustomSave.fw[fwAge];
                gSaveContext.respawn[RESPAWN_MODE_HUMAN].data = 1;
                Play_SetupRespawnPoint(play, RESPAWN_MODE_HUMAN, 0x6ff);
                *fw = gSaveContext.respawn[RESPAWN_MODE_DOWN];
                fw->playerParams = 0x6ff;
                fw->data = 40;

                /* Copy Game Over / Soar to Entrance respawn data. */
                memcpy(&gCustomSave.fwRespawnTop[fwAge], &gSaveContext.respawn[RESPAWN_MODE_TOP], sizeof(RespawnData));
                memcpy(&gCustomSave.fwRespawnDungeonEntrance[fwAge], &gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE], sizeof(RespawnData));

                this->av2.actionVar2 = 2;
            }
        }
        else if (this->av1.actionVar1 >= 0)
        {
            Player_PlayAnimSfx = OverlayAddr(0x8082E224);
            if (this->av2.actionVar2 == 0)
            {
                Player_PlayAnimSfx(this, sMagicSpellStartSfx);
            }
            else if (this->av2.actionVar2 == 1)
            {
                s8 spellSfxIndex = this->av1.actionVar1;
                if (spellSfxIndex == 2 && comboIsLinkAdult())
                {
                    spellSfxIndex = 3;
                }
                Player_PlayAnimSfx(this, sMagicSpellSfx[spellSfxIndex]);
                if ((this->av1.actionVar1 == 2) && PlayerAnimation_OnFrame(&this->skelAnime, 30.0f))
                {
                    this->stateFlags1 &= ~0x30000000; /* PLAYER_STATE1_20000000 | PLAYER_STATE1_10000000 */
                }
            }
            else if (sMagicSpellLoopTimer[this->av1.actionVar1] < this->av2.actionVar2++)
            {
                PlayerAnimation_PlayOnceSetSpeed(play, &this->skelAnime, sMagicSpellThirdAnimation[this->av1.actionVar1], 0.83f);
                this->currentYaw = this->actor.shape.rot.y;
                this->av1.actionVar1 = -1;
            }
        }
    }

    Player_func_80832F24 = OverlayAddr(0x80832F24);
    Player_func_80832F24(this);

    Player_func_8083249C = OverlayAddr(0x8083249c);
    Player_func_8083249C(this);
}

typedef void (*Player_SetAction_PreserveItemAction)(PlayState*, Player*, PlayerActionFunc, s32);

void Player_CastSpell(PlayState* play, Player* this, s32 magicSpell)
{
    Player_SetAction_PreserveItemAction Player_SetAction_PreserveItemAction;
    Player_func_8083249C Player_func_8083249C;

    if (Magic_RequestChange(play, sMagicSpellCosts[magicSpell], MAGIC_CONSUME_WAIT_PREVIEW))
    {
        Player_SetAction_PreserveItemAction = OverlayAddr(0x80831760);
        Player_SetAction_PreserveItemAction(play, this, Player_Action_CastingSpell, 0);

        this->av1.actionVar1 = magicSpell; /* - 3? */

        PlayerAnimation_PlayOnceSetSpeed(play, &this->skelAnime, (PlayerAnimationHeader*)0x0400da58, 0.83f); /* gPlayerAnim_link_magic_tame */

        this->csId = 0x7B; /* CS_ID_GLOBAL_TALK */
        Player_func_8083249C = OverlayAddr(0x8083249c);
        Player_func_8083249C(this);

        this->stateFlags3 |= 0x80; /* PLAYER_STATE3_80 */
    }
}

typedef void (*Player_UpdateUpperBody)(Player*, PlayState*);
typedef void (*Player_func_8085B384)(Player*, PlayState*);

void Player_Action_FaroresWindText(Player* this, PlayState* play)
{
    Player_UpdateUpperBody Player_UpdateUpperBody = OverlayAddr(0x8083216c);
    Player_StopCutscene Player_StopCutscene;
    Player_func_8085B384 Player_func_8085B384;
    char* b;

    this->stateFlags3 |= 0x80; /* PLAYER_STATE3_80 */

    PlayerAnimation_Update(play, &this->skelAnime);
    Player_UpdateUpperBody(this, play);

    if (this->av2.actionVar2 == 0)
    {
        /* Message Id is the same as OoT, but here it's the Great Fairy's Sword get-item message. Doesn't matter though. */
        PlayerDisplayTextBox(play, 0x3B, &this->actor);
        b = play->msgCtx.font.textBuffer.schar;
        b[2] = 0xFE; /* Use No icon. */
        b += 11;
        comboTextAppendStr(&b, TEXT_FAST "You cast Farore's Wind!" TEXT_NL);
        comboTextAppendStr(&b, TEXT_COLOR_GREEN TEXT_CHOICE3 "     Return to the Warp Point" TEXT_NL "     Dispel the Warp Point" TEXT_NL "     Exit" TEXT_END);
        this->av2.actionVar2 = 1;
        return;
    }

    /* MSGMODE_TEXT_DONE */
    if (play->msgCtx.msgMode == 0x42 && Message_ShouldAdvance(play))
    {
        Audio_PlaySfx_MessageDecide();

        Message_Close(play);

        if (play->msgCtx.choiceIndex == 0)
        {
            gIsEntranceOverride = 0;
            gSaveContext.respawnFlag = 8;
            play->transitionTrigger = TRANS_TRIGGER_START;
            play->nextEntrance = gSaveContext.respawn[RESPAWN_MODE_HUMAN].entrance;
            play->transitionType = TRANS_TYPE_FADE_WHITE_FAST;
            u8 fwAge = comboMmFwAge();
            if (play->nextEntrance != ENTR_FW_CROSS)
            {
                memcpy(&gSaveContext.respawn[RESPAWN_MODE_TOP], &gCustomSave.fwRespawnTop[fwAge], sizeof(RespawnData));
                memcpy(&gSharedCustomSave.respawn[CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE], &gCustomSave.fwRespawnDungeonEntrance[fwAge], sizeof(RespawnData));
            }

            /* TODO cancel timers? */

            return;
        }

        if (play->msgCtx.choiceIndex == 1)
        {
            gSaveContext.respawn[RESPAWN_MODE_HUMAN].data = -gSaveContext.respawn[RESPAWN_MODE_HUMAN].data;
            RespawnData *fw = &gCustomSave.fw[comboMmFwAge()];
            fw->data = 0;
            Audio_PlaySfx_AtPos(&fw->pos, 0x8C8); /* NA_SE_PL_MAGIC_WIND_VANISH */
        }

        Player_func_8085B384 = OverlayAddr(0x8085B384);
        Player_func_8085B384(this, play);

        Player_StopCutscene = OverlayAddr(0x80838760);
        Player_StopCutscene(this);
    }
}

static s32 Player_HasValidFaroresWind(void)
{
    u8 fwAge = comboMmFwAge();
    RespawnData* fw = &gCustomSave.fw[fwAge];

    if (fw->data <= 0)
        return 0;
    if (fw->entrance != ENTR_FW_CROSS)
        return 1;
    return Play_GetCrossFarore(fwAge) != NULL;
}

typedef void (*Player_func_8082DAD4)(Player*);
typedef PlayerAnimationHeader* (*Player_GetWaitAnimation)(Player*);
typedef void (*Player_SetAction)(PlayState*, Player*, PlayerActionFunc, s32);

s32 Player_CustomCsItem(Player* this, PlayState* play)
{
    Player_func_8082DAD4 func_8082DAD4;
    Player_func_8083249C Player_func_8083249C;
    Player_GetWaitAnimation Player_GetWaitAnimation;
    Player_SetAction Player_SetAction;
    s32 magicSpell = Player_ActionToMagicSpell(this, this->itemAction);
    if (magicSpell >= PLAYER_MAGIC_SPELL_MIN)
    {
        if ((magicSpell != PLAYER_MAGIC_SPELL_WIND) || !Player_HasValidFaroresWind())
        {
            Player_CastSpell(play, this, magicSpell);
        }
        else
        {
            Player_SetAction = OverlayAddr(0x80831494);
            Player_SetAction(play, this, Player_Action_FaroresWindText, 1);
            this->stateFlags1 |= 0x30000000; /* PLAYER_STATE1_20000000 | PLAYER_STATE1_10000000 */
            Player_GetWaitAnimation = OverlayAddr(0x8082ED20);
            PlayerAnimation_PlayOnce(play, &this->skelAnime, Player_GetWaitAnimation(this));
            this->csId = 0x7B; /* CS_ID_GLOBAL_TALK */
            Player_func_8083249C = OverlayAddr(0x8083249c);
            Player_func_8083249C(this);
        }
        func_8082DAD4 = OverlayAddr(0x8082DAD4);
        func_8082DAD4(this);
        return 1;
    }
    if (AdultMask_IsCsItem(this))
    {
        AdultMask_StartCsItem(this, play);
        AdultMask_AfterStart(this);
        return 1;
    }
    else if (this->itemAction >= 0x3a && this->itemAction <= 0x51) /* PLAYER_IA_MASK_MIN // PLAYER_IA_MASK_MAX */
    {
        return -1;
    }
    return 0;
}

/* Written as a function because there are several uses for this */
u8 Player_IsHumanChild(Player* player) {
    return (player->transformation == MM_PLAYER_FORM_HUMAN && !comboIsLinkAdult());
}

s16 sBootData[7][18] = {
    /* Child Link - Iron Boots */
    { 200, 1000, 300, 700, 550, 270, 1000, 0, 120, 800, 300, -160, 600, 590, 750, 125, 200, 130 },

    /* Child Link - Hover Boots */
    { 200, 1000, 300, 700, 550, 270, 600, 600, 120, 800, 550, -100, 600, 540, 270, 25, 0, 130 },

    /* Child Link - Iron Boots (Underwater) */
    { 80, 800, 150, 700, 480, 270, 600, 50, 120, 800, 550, -40, 400, 540, 270, 25, 0, 80 },

    /* Adult Link - Kokiri Boots */
    { 200, 1000, 300, 700, 550, 270, 700, 300, 120, 800, 600, -100, 600, 590, 750, 125, 200, 130 },

    /* Adult Link - Iron Boots */
    { 200, 1000, 300, 700, 550, 270, 1000, 0, 120, 800, 300, -160, 600, 590, 750, 125, 200, 130 },

    /* Adult Link - Hover Boots */
    { 200, 1000, 300, 700, 550, 270, 600, 600, 120, 800, 550, -100, 600, 540, 270, 25, 0, 130 },

    /* Adult Link - Iron Boots (Underwater) */
    { 80, 800, 150, 700, 480, 270, 600, 50, 120, 800, 550, -40, 400, 540, 270, 25, 0, 80 },
};

void Player_CheckCustomBoots(PlayState* play)
{
    Player* player = GET_PLAYER(play);
    if (player->transformation == MM_PLAYER_FORM_HUMAN)
    {
        s32 isAdult = comboIsLinkAdult();
        player->actor.flags &= ~ACTOR_FLAG_CAN_PRESS_HEAVY_SWITCHES;
        player->actor.flags |= ACTOR_FLAG_CAN_PRESS_SWITCHES;

        if (gSaveContext.save.info.itemEquips.boots > 0 || isAdult)
        {
            s32 currentBoots = gSaveContext.save.info.itemEquips.boots;
            s16* bootRegs;

            REG(27) = 2000;
            REG(48) = 370;

            switch(currentBoots)
            {
            case PLAYER_BOOTS_IRON:
                player->currentBoots = 6; /* PLAYER_BOOTS_GORON */
                player->actor.flags |= ACTOR_FLAG_CAN_PRESS_HEAVY_SWITCHES;
                if (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER)
                {
                    currentBoots = 3; /* Iron Underwater */
                }
                REG(27) = 500;
                REG(48) = 100;
                break;
            case PLAYER_BOOTS_HOVER:
                player->currentBoots = 0; /* PLAYER_BOOTS_FIERCE_DEITY */
                player->actor.flags &= ~ACTOR_FLAG_CAN_PRESS_SWITCHES;
                break;
            }

            if (isAdult)
            {
                currentBoots += 4;
            }

            bootRegs = sBootData[currentBoots - 1];
            REG(19) = bootRegs[0];
            REG(30) = bootRegs[1];
            REG(32) = bootRegs[2];
            REG(34) = bootRegs[3];
            REG(35) = bootRegs[4];
            REG(36) = bootRegs[5];
            REG(37) = bootRegs[6];
            REG(38) = bootRegs[7];
            REG(39) = bootRegs[8];
            REG(43) = bootRegs[9];
            R_RUN_SPEED_LIMIT = bootRegs[10];
            REG(68) = bootRegs[11];
            REG(69) = bootRegs[12];
            IREG(66) = bootRegs[13];
            IREG(67) = bootRegs[14];
            IREG(68) = bootRegs[15];
            IREG(69) = bootRegs[16];
            MREG(95) = bootRegs[17];

            if (play->roomCtx.curRoom.behaviorType1 == ROOM_BEHAVIOR_TYPE1_2)
            {
                R_RUN_SPEED_LIMIT = 500;
            }
        }
    }
}

s32 Player_CustomUseItem(Player* this, PlayState* play, s32 itemAction)
{
    s32 magicSpell = Player_ActionToMagicSpell(this, itemAction);
    if (magicSpell >= 0)
    {
        if (((magicSpell == PLAYER_MAGIC_SPELL_WIND) && Player_HasValidFaroresWind()) ||
            ((gSaveContext.magicCapacity != 0) && (gSaveContext.magicState == MAGIC_STATE_IDLE) &&
             (gSaveContext.save.info.playerData.magic >= sMagicSpellCosts[magicSpell])))
        {
            this->unk_AA5 = 5;
            this->itemAction = itemAction;
        }
        else
        {
            PlaySound(0x4806); /* NA_SE_SY_ERROR */
        }
        /* Handled */
        return 1;
    }

    s32 boots = Player_ActionToBoots(this, itemAction);
    if (boots > 0)
    {
        if (this->transformation == MM_PLAYER_FORM_HUMAN)
        {
            if (gSaveContext.save.info.itemEquips.boots == boots)
            {
                boots = 0;
            }
            gSaveContext.save.info.itemEquips.boots = boots;

            if (!boots)
            {
                this->currentBoots = 1; /* PLAYER_BOOTS_HYLIAN */
            }

            Player_SetBootData(play, this);
            Player_PlaySfx(this, 0x835); /* NA_SE_PL_CHANGE_ARMS */
        }

        /* Handled */
        return 1;
    }

    s32 tunic = Player_ActionToTunic(this, itemAction);
    if (tunic >= 0)
    {
        if (this->transformation == MM_PLAYER_FORM_HUMAN)
        {
            u16 newTunic = tunic;
            if (gSaveContext.save.info.itemEquips.tunic == newTunic)
            {
                newTunic = 0;
            }
            gSaveContext.save.info.itemEquips.tunic = newTunic;

            Player_PlaySfx(this, 0x835); /* NA_SE_PL_CHANGE_ARMS */
        }

        /* Handled */
        return 1;
    }
    if (AdultMask_TryUse(this, play, itemAction))
    {
        return 1;
    }

    s32 customMask = Player_ActionToCustomMask(this, itemAction);
    if (customMask != PLAYER_CUSTOM_MASK_NONE)
    {
        if (this->transformation == MM_PLAYER_FORM_HUMAN)
        {
            if (gCustomSave.customMask == customMask)
            {
                customMask = PLAYER_CUSTOM_MASK_NONE;
            }

            gCustomSave.customMask = customMask;
            gSaveContext.save.equippedMask = 0;

            if (customMask == PLAYER_CUSTOM_MASK_NONE)
            {
                if (this->currentMask == MASK_GIBDO)
                    this->currentMask = 0;
            }
            else
            {
                this->currentMask = 0;
            }

            Player_PlaySfx(this, 0x835);
        }
        else
        {
            PlaySound(0x4806);
        }

        return 1;
    }

    if (itemAction == PLAYER_CUSTOM_IA_BOOMERANG || itemAction == PLAYER_CUSTOM_IA_SLINGSHOT)
    {
        if (this->transformation == MM_PLAYER_FORM_HUMAN)
            return 0;

        PlaySound(0x4806); /* NA_SE_SY_ERROR */
        return 1;
    }

    /* PLAYER_IA_MASK_MIN = 0x3A, */
    /* PLAYER_IA_MASK_MAX = 0x51, */
    /* PLAYER_IA_MASK_GIANT = 0x4D, */
    if (itemAction >= 0x3A && itemAction <= 0x51 && (this->transformation != MM_PLAYER_FORM_HUMAN || itemAction >= 0x4D))
    {
        /* Vanilla code doesn't need to check more conditions. */
        return -1;
    }

    return 0;
}

typedef void (*Player_func_80833AA0)(Player*, PlayState*);
typedef void (*Player_Draw)(Player*, PlayState*);

void Player_Action_FaroresWindSpawning(Player* this, PlayState* play)
{
    Player_func_80833AA0 Player_func_80833AA0;
    Player_Draw Player_Draw;
    if (this->av2.actionVar2 > 20)
    {
        Player_Draw = OverlayAddr(0x80846528);
        this->actor.draw = Player_Draw;
        this->actor.world.pos.y += 60.0f;
        Player_func_80833AA0 = OverlayAddr(0x80833AA0);
        Player_func_80833AA0(this, play);
        return;
    }

    if (this->av2.actionVar2++ == 20)
    {
        gSaveContext.respawn[RESPAWN_MODE_HUMAN].data++;
        Audio_PlaySfx_AtPos(&gCustomSave.fw[comboMmFwAge()].pos, 0x87B); /* NA_SE_PL_MAGIC_WIND_WARP */
    }
}

void Player_InitFaroresWindRespawn(PlayState* play, Player* this)
{
    Player_SetAction Player_SetAction = OverlayAddr(0x80831494);
    this->actor.draw = NULL;
    Player_SetAction(play, this, Player_Action_FaroresWindSpawning, 0);
    this->stateFlags1 |= 0x20000000; /* PLAYER_STATE1_20000000 */
}

void Player_AfterInit(PlayState* play)
{
    /* Displaced code: */
    Map_SetAreaEntrypoint(play);

    Player* player = GET_PLAYER(play);

    if (g.doorArrival && player->transformation == MM_PLAYER_FORM_DEKU &&
        (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER))
    {
        player->remainingHopsCounter = 5;
        player->stateFlags1 &= ~PLAYER_ACTOR_STATE_CUTSCENE_FROZEN;
    }

    if (gSaveContext.nayrusLoveTimer != 0)
    {
        gSaveContext.magicState = MAGIC_STATE_METER_FLASH_1;
        Player_SpawnMagicSpellActor(play, player, PLAYER_MAGIC_SPELL_LOVE);
    }

    Actor_InitFaroresWind(play);

    if (gSaveContext.respawnFlag == 8)
    {
        Player_InitFaroresWindRespawn(play, player);
    }

    if (Config_Flag(CFG_ER_DOORS))
    {
        for (int button = EQUIP_SLOT_C_LEFT; button <= EQUIP_SLOT_C_RIGHT; ++button)
        {
            u8 item = GET_CUR_FORM_BTN_ITEM(button);
            if (Mask_IsMoonTradeHidden(play, item))
                Inventory_UnequipItem(item);
        }
        if (gSave.equippedMask >= MASK_TRUTH && gSave.equippedMask <= MASK_GIANT &&
            Mask_IsMoonTradeHidden(play, Player_MaskIdToItemId(gSave.equippedMask - 1)))
        {
            gSave.equippedMask = MASK_NONE;
            player->currentMask = MASK_NONE;
        }
    }

    if (Config_Flag(CFG_ER_DOORS) && player->actor.draw && gSaveContext.gameMode == GAMEMODE_NORMAL)
    {
        if (gSharedCustomSave.storedRuto && !player->heldActor && gSave.playerForm == MM_PLAYER_FORM_HUMAN)
        {
            Actor* cargo = Door_SpawnPortableRuto(play, player);
            if (cargo)
            {
                cargo->parent = &player->actor;
                player->actor.child = cargo;
                void (*hold)(Player*, Actor*) = OverlayAddr(0x8082f5fc);
                void (*carry)(Player*, PlayState*) = OverlayAddr(0x808313f0);
                hold(player, cargo);
                carry(player, play);
            }
        }
        gSharedCustomSave.storedRuto = 0;
        int stickButton = Door_StickButton();
        if (stickButton != EQUIP_SLOT_NONE && !player->heldActor && gSave.playerForm == MM_PLAYER_FORM_HUMAN)
        {
            void (*initItem)(PlayState*, Player*, s8) = OverlayAddr(0x8082f8bc);
            player->nextModelGroup = 10;
            player->heldItemButton = stickButton;
            player->heldItemId = ITEM_MM_STICK;
            initItem(play, player, PLAYER_IA_DEKU_STICK);
            player->unk_B28 = gSharedCustomSave.stickTimer;
        }
        gSharedCustomSave.heldStick = 0;
        gSharedCustomSave.stickTimer = 0;
    }
}

PATCH_CALL(0x808424d8, Player_AfterInit);

const u32 gLinkAdultIronBootTex = 0x08000000 | CUSTOM_KEEP_BOOTS_IRON_TEXTURE;
const u32 gLinkAdultIronBootTLUT = 0x08000000 | CUSTOM_KEEP_BOOTS_IRON_TLUT;

const Vtx sIronBootsVtx[87] = {
#include "sIronBootsVtx.vtx.inc"
};

const Gfx gLinkAdultLeftIronBootDL[] = {
    gsSPMatrix(0x0D000180, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW),
    gsDPPipeSync(),
    gsDPSetTextureLUT(G_TT_RGBA16),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock(gLinkAdultIronBootTex, G_IM_FMT_CI, G_IM_SIZ_8b, 16, 16, 0, G_TX_NOMIRROR | G_TX_WRAP,
                         G_TX_NOMIRROR | G_TX_CLAMP, 4, 4, G_TX_NOLOD, G_TX_NOLOD),
    gsDPLoadTLUT_pal256(gLinkAdultIronBootTLUT),
    gsDPSetCombineLERP(TEXEL0, 0, SHADE, 0, 0, 0, 0, 1, COMBINED, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2),
    gsSPClearGeometryMode(G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsSPSetGeometryMode(G_FOG | G_LIGHTING),
    gsSPDisplayList(0x0C000000),
    gsDPSetPrimColor(0, 0, 255, 255, 255, 255),
    gsSPVertex(&sIronBootsVtx[0], 32, 0),
    gsSP2Triangles(0, 1, 2, 0, 2, 1, 3, 0),
    gsSP2Triangles(2, 3, 4, 0, 5, 6, 7, 0),
    gsSP2Triangles(5, 7, 8, 0, 4, 9, 10, 0),
    gsSP2Triangles(4, 10, 11, 0, 12, 13, 14, 0),
    gsSP2Triangles(12, 14, 15, 0, 12, 15, 5, 0),
    gsSP2Triangles(12, 5, 8, 0, 16, 17, 18, 0),
    gsSP2Triangles(19, 20, 21, 0, 18, 17, 22, 0),
    gsSP2Triangles(0, 23, 24, 0, 11, 25, 21, 0),
    gsSP2Triangles(23, 22, 26, 0, 26, 22, 17, 0),
    gsSP2Triangles(23, 26, 24, 0, 27, 28, 29, 0),
    gsSP2Triangles(29, 30, 31, 0, 29, 31, 27, 0),
    gsSP1Triangle(25, 19, 21, 0),
    gsSPVertex(&sIronBootsVtx[32], 11, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSP2Triangles(4, 5, 6, 0, 3, 7, 0, 0),
    gsSP1Triangle(8, 9, 10, 0),
    gsSPEndDisplayList(),
};

const Gfx gLinkAdultRightIronBootDL[] = {
    gsSPMatrix(0x0D0000C0, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW),
    gsDPPipeSync(),
    gsDPSetTextureLUT(G_TT_RGBA16),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock(gLinkAdultIronBootTex, G_IM_FMT_CI, G_IM_SIZ_8b, 16, 16, 0, G_TX_NOMIRROR | G_TX_WRAP,
                         G_TX_NOMIRROR | G_TX_CLAMP, 4, 4, G_TX_NOLOD, G_TX_NOLOD),
    gsDPLoadTLUT_pal256(gLinkAdultIronBootTLUT),
    gsDPSetCombineLERP(TEXEL0, 0, SHADE, 0, 0, 0, 0, 1, COMBINED, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2),
    gsSPClearGeometryMode(G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsSPSetGeometryMode(G_FOG | G_LIGHTING),
    gsSPDisplayList(0x0C000000),
    gsDPSetPrimColor(0, 0, 255, 255, 255, 255),
    gsSPVertex(&sIronBootsVtx[43], 32, 0),
    gsSP2Triangles(0, 1, 2, 0, 3, 1, 0, 0),
    gsSP2Triangles(4, 3, 0, 0, 5, 6, 7, 0),
    gsSP2Triangles(5, 7, 8, 0, 9, 3, 4, 0),
    gsSP2Triangles(10, 9, 4, 0, 5, 8, 11, 0),
    gsSP2Triangles(5, 11, 12, 0, 5, 12, 13, 0),
    gsSP2Triangles(5, 13, 14, 0, 15, 16, 17, 0),
    gsSP2Triangles(18, 15, 17, 0, 19, 16, 15, 0),
    gsSP2Triangles(20, 21, 2, 0, 18, 22, 10, 0),
    gsSP2Triangles(23, 24, 21, 0, 16, 19, 25, 0),
    gsSP2Triangles(20, 23, 21, 0, 26, 27, 28, 0),
    gsSP2Triangles(28, 29, 30, 0, 28, 30, 26, 0),
    gsSP1Triangle(18, 17, 22, 0),
    gsSPVertex(&sIronBootsVtx[74], 13, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSP2Triangles(4, 5, 6, 0, 7, 8, 9, 0),
    gsSP1Triangle(10, 11, 12, 0),
    gsSPEndDisplayList(),
};

const u32 gLinkAdultHoverBootsHeelTex = 0x08000000 | CUSTOM_KEEP_BOOTS_HOVER_HEEL_TEXTURE;
const u32 gLinkAdultHoverBootsJetTex = 0x08000000 | CUSTOM_KEEP_BOOTS_HOVER_JET_TEXTURE;
const u32 gLinkAdultHoverBootsFeatherTex = 0x08000000 | CUSTOM_KEEP_BOOTS_HOVER_FEATHER_TEXTURE;

const Vtx sHoverBootsVtx[154] = {
#include "sHoverBootsVtx.vtx.inc"
};

const Gfx gLinkAdultLeftHoverBootDL[] = {
    gsSPMatrix(0x0D000180, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW),
    gsDPPipeSync(),
    gsDPSetTextureLUT(G_TT_NONE),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock(gLinkAdultHoverBootsHeelTex, G_IM_FMT_RGBA, G_IM_SIZ_16b, 16, 8, 0, G_TX_NOMIRROR | G_TX_WRAP,
                         G_TX_NOMIRROR | G_TX_CLAMP, 4, 3, G_TX_NOLOD, G_TX_NOLOD),
    gsDPSetCombineLERP(TEXEL0, 0, SHADE, 0, 0, 0, 0, 1, COMBINED, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2),
    gsSPClearGeometryMode(G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsSPSetGeometryMode(G_FOG | G_LIGHTING),
    gsSPDisplayList(0x0C000000),
    gsDPSetPrimColor(0, 0, 255, 255, 255, 255),
    gsSPVertex(&sHoverBootsVtx[0], 32, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSP2Triangles(4, 5, 6, 0, 7, 8, 9, 0),
    gsSP2Triangles(10, 11, 12, 0, 8, 13, 9, 0),
    gsSP2Triangles(11, 14, 12, 0, 15, 16, 17, 0),
    gsSP2Triangles(18, 19, 20, 0, 21, 22, 23, 0),
    gsSP2Triangles(21, 23, 24, 0, 25, 26, 5, 0),
    gsSP2Triangles(25, 5, 4, 0, 27, 28, 29, 0),
    gsSPVertex(&sHoverBootsVtx[30], 12, 0),
    gsSP2Triangles(0, 1, 2, 0, 3, 4, 5, 0),
    gsSP2Triangles(6, 7, 8, 0, 6, 8, 9, 0),
    gsSP2Triangles(9, 10, 11, 0, 9, 11, 6, 0),
    gsDPPipeSync(),
    gsDPLoadTextureBlock(gLinkAdultHoverBootsJetTex, G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 32, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                         G_TX_NOMIRROR | G_TX_CLAMP, 5, 5, G_TX_NOLOD, G_TX_NOLOD),
    gsSPVertex(&sHoverBootsVtx[42], 27, 0),
    gsSP2Triangles(0, 1, 2, 0, 3, 4, 5, 0),
    gsSP2Triangles(6, 7, 8, 0, 9, 3, 6, 0),
    gsSP2Triangles(10, 11, 12, 0, 11, 13, 14, 0),
    gsSP2Triangles(15, 16, 17, 0, 18, 19, 20, 0),
    gsSP2Triangles(21, 14, 22, 0, 22, 14, 13, 0),
    gsSP2Triangles(9, 4, 3, 0, 13, 10, 23, 0),
    gsSP2Triangles(20, 19, 24, 0, 0, 20, 24, 0),
    gsSP2Triangles(5, 6, 3, 0, 10, 13, 11, 0),
    gsSP2Triangles(5, 7, 6, 0, 23, 22, 13, 0),
    gsSP2Triangles(24, 1, 0, 0, 8, 25, 9, 0),
    gsSP2Triangles(6, 8, 9, 0, 2, 26, 0, 0),
    gsSP2Triangles(0, 26, 20, 0, 26, 18, 20, 0),
    gsDPPipeSync(),
    gsDPLoadTextureBlock(gLinkAdultHoverBootsFeatherTex, G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 16, 0, G_TX_NOMIRROR |
                         G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, 5, 4, G_TX_NOLOD, G_TX_NOLOD),
    gsDPSetCombineLERP(TEXEL0, 0, SHADE, 0, 0, 0, 0, TEXEL0, COMBINED, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_TEX_EDGE2),
    gsSPClearGeometryMode(G_CULL_BOTH),
    gsSPVertex(&sHoverBootsVtx[69], 8, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSP2Triangles(4, 5, 6, 0, 4, 6, 7, 0),
    gsSPEndDisplayList(),
};

const Gfx gLinkAdultRightHoverBootDL[] = {
    gsSPMatrix(0x0D0000C0, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW),
    gsDPPipeSync(),
    gsDPSetTextureLUT(G_TT_NONE),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock(gLinkAdultHoverBootsHeelTex, G_IM_FMT_RGBA, G_IM_SIZ_16b, 16, 8, 0, G_TX_NOMIRROR | G_TX_WRAP,
                         G_TX_NOMIRROR | G_TX_CLAMP, 4, 3, G_TX_NOLOD, G_TX_NOLOD),
    gsDPSetCombineLERP(TEXEL0, 0, SHADE, 0, 0, 0, 0, 1, COMBINED, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2),
    gsSPClearGeometryMode(G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsSPSetGeometryMode(G_FOG | G_LIGHTING),
    gsSPDisplayList(0x0C000000),
    gsDPSetPrimColor(0, 0, 255, 255, 255, 255),
    gsSPVertex(&sHoverBootsVtx[77], 32, 0),
    gsSP2Triangles(0, 1, 2, 0, 3, 0, 2, 0),
    gsSP2Triangles(4, 5, 6, 0, 7, 8, 9, 0),
    gsSP2Triangles(10, 11, 12, 0, 7, 13, 8, 0),
    gsSP2Triangles(10, 14, 11, 0, 15, 16, 17, 0),
    gsSP2Triangles(18, 19, 20, 0, 21, 22, 23, 0),
    gsSP2Triangles(24, 21, 23, 0, 5, 25, 26, 0),
    gsSP2Triangles(6, 5, 26, 0, 27, 28, 29, 0),
    gsSPVertex(&sHoverBootsVtx[107], 12, 0),
    gsSP2Triangles(0, 1, 2, 0, 3, 4, 5, 0),
    gsSP2Triangles(6, 7, 8, 0, 9, 6, 8, 0),
    gsSP2Triangles(10, 11, 9, 0, 8, 10, 9, 0),
    gsDPPipeSync(),
    gsDPLoadTextureBlock(gLinkAdultHoverBootsJetTex, G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 32, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                         G_TX_NOMIRROR | G_TX_CLAMP, 5, 5, G_TX_NOLOD, G_TX_NOLOD),
    gsSPVertex(&sHoverBootsVtx[119], 27, 0),
    gsSP2Triangles(0, 1, 2, 0, 3, 4, 5, 0),
    gsSP2Triangles(6, 7, 8, 0, 8, 5, 9, 0),
    gsSP2Triangles(10, 11, 12, 0, 13, 14, 11, 0),
    gsSP2Triangles(15, 16, 17, 0, 18, 19, 20, 0),
    gsSP2Triangles(21, 13, 22, 0, 14, 13, 21, 0),
    gsSP2Triangles(5, 4, 9, 0, 23, 12, 14, 0),
    gsSP2Triangles(24, 19, 18, 0, 24, 18, 2, 0),
    gsSP2Triangles(5, 8, 3, 0, 11, 14, 12, 0),
    gsSP2Triangles(8, 7, 3, 0, 14, 21, 23, 0),
    gsSP2Triangles(2, 1, 24, 0, 9, 25, 6, 0),
    gsSP2Triangles(9, 6, 8, 0, 2, 26, 0, 0),
    gsSP2Triangles(18, 26, 2, 0, 18, 20, 26, 0),
    gsDPPipeSync(),
    gsDPLoadTextureBlock(gLinkAdultHoverBootsFeatherTex, G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 16, 0, G_TX_NOMIRROR |
                         G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, 5, 4, G_TX_NOLOD, G_TX_NOLOD),
    gsDPSetCombineLERP(TEXEL0, 0, SHADE, 0, 0, 0, 0, TEXEL0, COMBINED, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_TEX_EDGE2),
    gsSPClearGeometryMode(G_CULL_BOTH),
    gsSPVertex(&sHoverBootsVtx[146], 8, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSP2Triangles(4, 5, 6, 0, 4, 6, 7, 0),
    gsSPEndDisplayList(),
};

const Vtx sHoverBootsCircleVtx[] = {
#include "sHoverBootsCircleVtx.vtx.inc"
};

const u32 gEffUnknown13Tex = 0x08000000 | CUSTOM_KEEP_BOOTS_HOVER_CIRCLE_TEXTURE;
const u32 gEffUnknown14Tex = 0x04000000 | 0x1aab0;

const Gfx gHoverBootsCircleDL[] = {
    gsDPPipeSync(),
    gsDPSetTextureLUT(G_TT_NONE),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock(gEffUnknown13Tex, G_IM_FMT_I, G_IM_SIZ_8b, 16, 32, 0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR
                         | G_TX_CLAMP, 4, 5, G_TX_NOLOD, 1),
    gsDPLoadMultiBlock(gEffUnknown14Tex, 0x0100, 1, G_IM_FMT_I, G_IM_SIZ_8b, 16, 32, 0, G_TX_MIRROR | G_TX_WRAP,
                       G_TX_NOMIRROR | G_TX_WRAP, 4, 5, 15, 14),
    gsDPSetCombineLERP(TEXEL1, PRIMITIVE, ENV_ALPHA, TEXEL0, 0, 0, 0, TEXEL0, PRIMITIVE, 0, COMBINED, ENVIRONMENT,
                       COMBINED, 0, PRIMITIVE, 0),
    gsDPSetRenderMode(G_RM_PASS, G_RM_ZB_CLD_SURF2),
    gsSPClearGeometryMode(G_CULL_BACK | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsSPDisplayList(0x09000000),
    gsSPVertex(sHoverBootsCircleVtx, 13, 0),
    gsSP2Triangles(0, 1, 2, 0, 3, 4, 2, 0),
    gsSP2Triangles(5, 6, 2, 0, 7, 8, 2, 0),
    gsSP2Triangles(9, 10, 2, 0, 11, 12, 2, 0),
    gsSPEndDisplayList(),
};

const Vtx sGoronBraceletVtx[] = {
#include "sGoronBraceletVtx.vtx.inc"
};

const u32 gLinkChildGoronBraceletTex = 0x08000000 | CUSTOM_KEEP_GORON_BRACELET_TEXTURE;
const u32 gLinkChildGoronSymbolTex = 0x08000000 | CUSTOM_KEEP_GORON_SYMBOL_TEXTURE;

Gfx gLinkChildGoronBraceletDL[] = {
    gsSPMatrix(0x0D0002C0, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW),
    gsDPPipeSync(),
    gsDPSetTextureLUT(G_TT_NONE),
    gsSPTexture(0x012C, 0x0190, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock(gLinkChildGoronBraceletTex, G_IM_FMT_RGBA, G_IM_SIZ_16b, 8, 8, 0, G_TX_MIRROR | G_TX_WRAP,
                         G_TX_MIRROR | G_TX_WRAP, 3, 3, G_TX_NOLOD, 15),
    gsDPSetCombineLERP(TEXEL0, 0, SHADE, 0, 0, 0, 0, 1, COMBINED, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2),
    gsSPClearGeometryMode(G_CULL_BACK),
    gsSPSetGeometryMode(G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsDPSetPrimColor(0, 0, 255, 255, 255, 255),
    gsSPVertex(&sGoronBraceletVtx[0], 3, 0),
    gsSP1Triangle(0, 1, 2, 0),
    gsSPVertex(&sGoronBraceletVtx[3], 14, 0),
    gsSP2Triangles(0, 1, 2, 0, 3, 4, 5, 0),
    gsSP2Triangles(6, 0, 2, 0, 6, 2, 7, 0),
    gsSP2Triangles(8, 9, 1, 0, 10, 6, 7, 0),
    gsSP2Triangles(10, 7, 3, 0, 11, 12, 8, 0),
    gsSP2Triangles(5, 12, 11, 0, 11, 10, 3, 0),
    gsSP2Triangles(11, 3, 5, 0, 13, 11, 1, 0),
    gsSP1Triangle(1, 11, 8, 0),
    gsDPPipeSync(),
    gsDPSetTextureLUT(G_TT_NONE),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock(gLinkChildGoronSymbolTex, G_IM_FMT_IA, G_IM_SIZ_16b, 16, 32, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                         G_TX_NOMIRROR | G_TX_CLAMP, 4, 5, G_TX_NOLOD, G_TX_NOLOD),
    gsDPSetCombineLERP(TEXEL0, 0, SHADE, 0, 0, 0, 0, TEXEL0, COMBINED, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_DECAL2),
    gsSPClearGeometryMode(G_CULL_BACK | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsSPSetGeometryMode(G_FOG | G_LIGHTING),
    gsDPSetPrimColor(0, 0, 255, 255, 255, 255),
    gsSPVertex(&sGoronBraceletVtx[17], 8, 0),
    gsSP2Triangles(0, 1, 2, 0, 2, 3, 0, 0),
    gsSP2Triangles(4, 5, 6, 0, 7, 4, 6, 0),
    gsSPEndDisplayList(),
};

int prepareObject(PlayState* play, u16 objectId)
{
    void* obj;

    obj = comboGetObject(objectId);
    if (!obj)
        return 0;

    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 0x0a, obj);
    CLOSE_DISPS();

    return 1;
}

static void DrawStockLeftHandEquipment(PlayState* play, u16 objectId, u32 displayList)
{
    if (!prepareObject(play, objectId))
        return;

    OPEN_DISPS(play->state.gfxCtx);
    gSPMatrix(POLY_OPA_DISP++, 0x0D000300, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPDisplayList(POLY_OPA_DISP++, displayList);
    CLOSE_DISPS();
}

static void DrawBootsIron(PlayState* play, Player* link)
{
    OPEN_DISPS(play->state.gfxCtx);
    if (comboIsLinkAdult() || comboHasEquipmentOverride(CUSTOM_OBJECT_ID_BOOTS_IRON))
    {
        if (!prepareObject(play, CUSTOM_OBJECT_ID_BOOTS_IRON))
            return;
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_BOOTS_IRON_0);
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_BOOTS_IRON_1);
    }
    else
    {
        gSPSegment(POLY_OPA_DISP++, 0x08, g.customKeep);
        gSPDisplayList(POLY_OPA_DISP++, gLinkAdultLeftIronBootDL);
        gSPDisplayList(POLY_OPA_DISP++, gLinkAdultRightIronBootDL);
    }
    CLOSE_DISPS();
}

static void DrawBootsHover(PlayState* play, Player* link)
{
    OPEN_DISPS(play->state.gfxCtx);
    if (comboIsLinkAdult() || comboHasEquipmentOverride(CUSTOM_OBJECT_ID_BOOTS_HOVER))
    {
        if (!prepareObject(play, CUSTOM_OBJECT_ID_BOOTS_HOVER))
            return;
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_BOOTS_HOVER_0);
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_BOOTS_HOVER_1);
    }
    else
    {
        gSPSegment(POLY_OPA_DISP++, 0x08, g.customKeep);
        gSPDisplayList(POLY_OPA_DISP++, gLinkAdultLeftHoverBootDL);
        gSPDisplayList(POLY_OPA_DISP++, gLinkAdultRightHoverBootDL);
    }
    CLOSE_DISPS();
}

void DrawChildGauntlets(PlayState* play);

static void DrawGauntlets(PlayState* play, Player* link)
{
    OPEN_DISPS(play->state.gfxCtx);
    if (comboIsLinkAdult())
    {
        if (!prepareObject(play, CUSTOM_OBJECT_ID_GAUNTLETS))
            return;
        s32 playerLeftHandType = *(s32*)0x801f59f4;
        s32 playerRightHandType = *(s32*)0x801f59f8;
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_GAUNTLETS_0);
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_GAUNTLETS_3);
        gSPDisplayList(POLY_OPA_DISP++, (playerLeftHandType == 0) /* PLAYER_MODELTYPE_LH_OPEN */
                                            ? CUSTOM_OBJECT_GAUNTLETS_1
                                            : CUSTOM_OBJECT_GAUNTLETS_2);
        gSPDisplayList(POLY_OPA_DISP++, (playerRightHandType == 6) /* PLAYER_MODELTYPE_RH_OPEN */
                                            ? CUSTOM_OBJECT_GAUNTLETS_4
                                            : CUSTOM_OBJECT_GAUNTLETS_5);
    }
    else
    {
        DrawChildGauntlets(play);
    }
    CLOSE_DISPS();
}

static Color_RGB8 sGauntletColors[] = {
    { 255, 255, 255 },
    { 254, 207, 15 },
};

static Vec3s sHoverBootsRot = { 0, 0, 0 };
static s32 sHoverBootCircleAlpha = 255;

static Color_RGB8 sTunicColors[4] = {
    { 30, 105, 27 }, /* PLAYER_TUNIC_NONE (default in MM) */
    { 30, 105, 27 }, /* PLAYER_TUNIC_KOKIRI (will not be used) */
    { 100, 20, 0 },  /* PLAYER_TUNIC_GORON */
    { 0, 60, 100 },  /* PLAYER_TUNIC_ZORA */
};

static Color_RGB8 sGerudoMaskTunicColor = { 120, 0, 180 };

EXPORT_SYMBOL(MM_COLOR_TUNIC_KOKIRI, sTunicColors[0]);
EXPORT_SYMBOL(MM_COLOR_TUNIC_GORON, sTunicColors[2]);
EXPORT_SYMBOL(MM_COLOR_TUNIC_ZORA, sTunicColors[3]);

#define DLIST_INDIRECT(x)           (*(u32*)((x)))
#define DLIST_RHAND_OPEN            DLIST_INDIRECT(0x801c01c4)
#define DLIST_RHAND_CLOSED          DLIST_INDIRECT(0x801c01ec)
#define DLIST_LHAND_OPEN            DLIST_INDIRECT(0x801c0134)
#define DLIST_LHAND_CLOSED          DLIST_INDIRECT(0x801c015c)

static void* Player_CustomEquipment(u32 baseDlist, void* object, u32 eqDlist)
{
    Gfx* dlist;
    Gfx* d;
    if (!object)
        return (void*)kDListEmpty;
    d = dlist = GRAPH_ALLOC(gPlay->state.gfxCtx, sizeof(Gfx) * (baseDlist ? 3 : 2));
    if (baseDlist)
        gSPDisplayList(d++, baseDlist);
    gSPSegment(d++, 0x0a, object);
    gSPBranchList(d++, eqDlist);

    return dlist;
}

static Gfx* Player_OffsetHeldShield(PlayState* play, Gfx* original)
{
    Mtx* mtx;
    Gfx* dlist;
    Gfx* d;
    if (!original)
        return NULL;
    mtx = GRAPH_ALLOC(play->state.gfxCtx, sizeof(Mtx));
    dlist = GRAPH_ALLOC(play->state.gfxCtx, sizeof(Gfx) * 4);
    if (!mtx || !dlist)
        return original;
    guTranslate(mtx, 0, 0, -110.0f);
    d = dlist;
    gSPMatrix(d++, mtx, G_MTX_MODELVIEW | G_MTX_MUL | G_MTX_PUSH);
    gSPDisplayList(d++, original);
    gSPPopMatrix(d++, G_MTX_MODELVIEW);
    gSPEndDisplayList(d++);
    return dlist;
}


static MmSwordId Player_GetActiveCustomSword(Player* player)
{
    switch (player->heldItemAction)
    {
        case PLAYER_CUSTOM_IA_SWORD_MASTER:
            return MM_SWORD_MASTER;
        case PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE:
            return MM_SWORD_GIANTS_KNIFE;
        case PLAYER_CUSTOM_IA_SWORD_BIGGORON:
            return MM_SWORD_BIGGORON;
        default:
            return MM_SWORD_NONE;
    }
}

static s32 Player_IsExtendedSword(MmSwordId sword)
{
    return sword == MM_SWORD_MASTER || sword == MM_SWORD_GIANTS_KNIFE || sword == MM_SWORD_BIGGORON;
}

static u16 Player_ExtendedSwordObject(MmSwordId sword)
{
    if (sword == MM_SWORD_MASTER)
        return CUSTOM_OBJECT_ID_EQ_MASTER_SWORD;
    if (sword == MM_SWORD_GIANTS_KNIFE && !MmSword_GetGiantsKnifeHealth())
        return CUSTOM_OBJECT_ID_EQ_BIGGORON_SWORD_BROKEN;
    return CUSTOM_OBJECT_ID_EQ_BIGGORON_SWORD;
}

static Gfx* Player_ExtendedSwordSheath(u16 swordId, s32 drawn)
{
    void* sword = NULL;
    Gfx* sheath = NULL;
    void* stock;
    u32 dlist;

    if (comboHasEquipmentOverride(swordId))
    {
        dlist = comboSwordSheathDlist(swordId, drawn, comboIsLinkAdult());
        if (dlist || !drawn)
            sword = comboGetObject(swordId);
        if (sword && dlist)
            return Player_CustomEquipment(0, sword, dlist);
    }

    if (drawn || sword)
    {
        stock = comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SWORD_OOT_ADULT_EMPTY);
        dlist = CUSTOM_OBJECT_EQ_SHEATH_SWORD_OOT_ADULT_EMPTY_0;
    }
    else
    {
        stock = comboGetObject(CUSTOM_OBJECT_ID_EQ_SHEATH_SWORD_OOT_ADULT_FULL);
        dlist = CUSTOM_OBJECT_EQ_SHEATH_SWORD_OOT_ADULT_FULL_0;
    }
    if (stock)
        sheath = Player_CustomEquipment(0, stock, dlist);
    if (sword)
        return Player_CustomEquipment((u32)sheath, sword, comboBackEquipmentDlist(swordId, TRUE));
    return sheath;
}

static s32 Player_UsesChildHylianShield(Player* player)
{
    return player->transformation == MM_PLAYER_FORM_HUMAN && player->currentShield != 0 && MmShield_GetEquipped() == MM_SHIELD_HYLIAN && !comboCheckItemAgeReqMm(ITEM_MM_SHIELD_HYLIAN);
}

static int (*sPlayerOverrideLimb)(PlayState*, s32, Gfx**, Vec3f*, Vec3s*, void*);

static u8 sCustomPlayerModels[2] __attribute__((section(".data"))) = { 0, 0 };
EXPORT_SYMBOL(MM_CUSTOM_PLAYER_MODELS, sCustomPlayerModels);

extern void* kLinkHumanShieldsDLs[];

void Player_DrawShield(PlayState* play, Player* player)
{
    void* obj;
    MmShieldId shield;

    if (player->currentShield == 0)
        return;

    MmShield_EnsureState();
    shield = MmShield_GetEquipped();

    if (shield == MM_SHIELD_DEKU || shield == MM_SHIELD_HYLIAN)
    {
        u32 dlist;

        if (shield == MM_SHIELD_DEKU)
        {
            obj = comboGetObject(CUSTOM_OBJECT_ID_EQ_SHIELD_DEKU);
            dlist = CUSTOM_OBJECT_EQ_SHIELD_DEKU_1;
        }
        else if (comboHasEquipmentOverride(CUSTOM_OBJECT_ID_EQ_SHIELD_HYLIAN_ADULT))
        {
            obj = comboGetObject(CUSTOM_OBJECT_ID_EQ_SHIELD_HYLIAN_ADULT);
            dlist = comboBackEquipmentDlist(CUSTOM_OBJECT_ID_EQ_SHIELD_HYLIAN_ADULT, comboIsLinkAdult());
        }
        else
        {
            s32 useAdultModel = comboIsLinkAdult();

            obj = comboGetObject(useAdultModel ? CUSTOM_OBJECT_ID_EQ_SHEATH_SHIELD_HYLIAN_ADULT : CUSTOM_OBJECT_ID_EQ_SHEATH_SHIELD_HYLIAN_CHILD);
            dlist = useAdultModel ? CUSTOM_OBJECT_EQ_SHEATH_SHIELD_HYLIAN_ADULT_0 : CUSTOM_OBJECT_EQ_SHEATH_SHIELD_HYLIAN_CHILD_0;
        }

        if (!obj)
            return;
        OPEN_DISPS(play->state.gfxCtx);
        gSPSegment(POLY_OPA_DISP++, 0x0a, obj);
        if (shield == MM_SHIELD_HYLIAN)
            gSPClearGeometryMode(POLY_OPA_DISP++, G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
        gSPDisplayList(POLY_OPA_DISP++, dlist);
        CLOSE_DISPS();
        return;
    }

    OPEN_DISPS(play->state.gfxCtx);
    gSPDisplayList(POLY_OPA_DISP++, kLinkHumanShieldsDLs[(player->currentShield - 1) * 2]);
    CLOSE_DISPS();
}

static Vec3f sZeroVec = { 0.0f, 0.0f, 0.0f };

static void DrawSlingshotString(PlayState* play, Player* player)
{
    void* obj;
    Vec3f stringOrigin;
    f32 distXYZ;
    f32 stringMaxScale;
    f32 stringPullScale;

    obj = comboGetObject(CUSTOM_OBJECT_ID_EQ_SLINGSHOT);
    if (!obj) {
        return;
    }

    OPEN_DISPS(play->state.gfxCtx);

    gSPSegment(POLY_XLU_DISP++, 0x0a, obj);

    Matrix_Push();

    Matrix_Translate(606.0f, 236.0f, 0.0f, MTXMODE_APPLY);

    if ((player->stateFlags3 & PLAYER_STATE3_MM_40) &&
        (player->unk_B28 >= 0) &&
        (player->unk_ACC < 0xB)) {
        Matrix_MultVec3f(&sZeroVec, &stringOrigin);
        distXYZ = Math_Vec3f_DistXYZ(&player->leftHandWorld.pos, &stringOrigin);

        if (comboIsLinkAdult()) {
            stringMaxScale = 1.65f;
            stringPullScale = 1.6f;
        } else {
            stringMaxScale = 1.0f;
            stringPullScale = 1.6f;
        }

        player->unk_B08 = distXYZ - 3.0f;

        if (distXYZ < 3.0f) {
            player->unk_B08 = 0.0f;
        } else {
            player->unk_B08 *= stringPullScale;

            if (player->unk_B08 > stringMaxScale) {
                player->unk_B08 = stringMaxScale;
            }
        }

        player->unk_B0C = -0.5f;
        }

    Matrix_Scale(1.0f, player->unk_B08, 1.0f, MTXMODE_APPLY);

    if (!comboIsLinkAdult()) {
        Matrix_RotateZ(player->unk_B08 * -0.2f, MTXMODE_APPLY);
    }

    gSPMatrix(
        POLY_XLU_DISP++,
        Matrix_Finalize(play->state.gfxCtx),
        G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW
    );

    gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_EQ_SLINGSHOT_1);

    Matrix_Pop();

    CLOSE_DISPS();
}

static Vec3f sChildHylianShieldQuad[4] = {
    { -3000.0f, -3000.0f, -900.0f },
    {  3000.0f, -3000.0f, -900.0f },
    { -3000.0f,  3000.0f, -900.0f },
    {  3000.0f,  3000.0f, -900.0f },
};

void Player_PostLimbDrawGameplayWrapper(PlayState* play, s32 limbIndex, Gfx** dList1, Gfx** dList2, Vec3s* rot, Actor* actor)
{
    Player* player = (Player*)actor;
    Player_PostLimbDrawGameplay(play, limbIndex, dList1, dList2, rot, actor);
    if (sPlayerOverrideLimb != Player_OverrideLimbDrawGameplayFirstPerson)
    {
        if (player->transformation == MM_PLAYER_FORM_HUMAN && limbIndex == PLAYER_LIMB_SHEATH && (player->sheathType == PLAYER_MODELTYPE_SHEATH_14 || player->sheathType == PLAYER_MODELTYPE_SHEATH_15))
        {
            Player_DrawShield(play, player);
        }
    }

    if (Player_UsesChildHylianShield(player) && limbIndex == PLAYER_LIMB_SHEATH && (player->stateFlags1 & (1 << 22)))
    {
        typedef void (*UpdateShieldColliderFunc)(PlayState*, Player*, ColliderQuad*, Vec3f*);
        UpdateShieldColliderFunc updateShieldCollider = (UpdateShieldColliderFunc)0x801265C8;
        updateShieldCollider(play, player, &player->shieldQuad, sChildHylianShieldQuad);
    }
    if (AdultMask_IsPuttingOn())
    {
        s32 timer = AdultMask_GetTimer();
        s32 isSetMaskEndAnim = player->skelAnime.animation == &gPlayerAnim_cl_setmaskend;

        if (timer >= 0 &&
            timer < 11 &&
            !isSetMaskEndAnim)
        {
            if (limbIndex == PLAYER_LIMB_LEFT_HAND)
            {
                AdultMask_DrawMaskInHand(play, player);
            }
        }

        if (limbIndex == PLAYER_LIMB_HEAD)
        {
            if (AdultMask_ShouldDrawTransformFace())
            {
                AdultMask_DrawTransformationMaskOnFace(play, player);
                AdultMask_DrawTransformRing(play, player);
            }
            else if (timer >= 12 &&
                     !isSetMaskEndAnim)
            {
                AdultMask_DrawMaskOnFaceNativeLike(play, player);
            }
        }
    }
    else if (AdultMask_IsTakeOffTransform())
    {
        if (limbIndex == PLAYER_LIMB_HEAD)
            AdultMask_DrawTransformRing(play, player);
    }
    else if (AdultMask_IsTakeOffChild())
    {
        s32 timer = AdultMask_GetTimer();
        s32 isSetMaskEndAnim = player->skelAnime.animation == &gPlayerAnim_cl_setmaskend;

        if (timer >= 0 &&
            timer < 0x7FFF &&
            !isSetMaskEndAnim)
        {
            if (limbIndex == PLAYER_LIMB_LEFT_HAND)
            {
                AdultMask_DrawMaskInHand(play, player);
            }
        }
    }

    if (player->transformation == MM_PLAYER_FORM_HUMAN && player->itemAction == PLAYER_CUSTOM_IA_SLINGSHOT && limbIndex == PLAYER_LIMB_RIGHT_HAND)
    {
        DrawSlingshotString(play, player);
    }
}

static int Player_IsUsingCustomSlingshot(Player* player)
{
    return player->transformation == MM_PLAYER_FORM_HUMAN && (player->itemAction == PLAYER_CUSTOM_IA_SLINGSHOT || player->heldItemAction == PLAYER_CUSTOM_IA_SLINGSHOT);
}

static u32 sFirstPersonForearms[2] __attribute__((section(".data"))) = { 0, 0 };
EXPORT_SYMBOL(MM_CHILD_FPS_FOREARM, sFirstPersonForearms[0]);
EXPORT_SYMBOL(MM_ADULT_FPS_FOREARM, sFirstPersonForearms[1]);

static void* Player_CustomSlingshotFirstPerson(s32 limbIndex)
{
    void* slingshotObj;
    void* armObj;
    Gfx* dlist;
    Gfx* d;

    if (sCustomPlayerModels[!!comboIsLinkAdult()])
    {
        if (limbIndex == PLAYER_LIMB_RIGHT_FOREARM)
            return (void*)0x06005178;
        return Player_CustomEquipment(DLIST_RHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_SLINGSHOT), CUSTOM_OBJECT_EQ_SLINGSHOT_0);
    }

    if (comboIsLinkAdult())
    {
        armObj = comboGetObject(CUSTOM_OBJECT_ID_EQ_ADULT_RIGHT_ARM_OUT);
        if (!armObj)
            return (void*)kDListEmpty;

        /* Adult arm limb: draw only the arm DL here */
        if (limbIndex == PLAYER_LIMB_RIGHT_FOREARM) /* or PLAYER_LIMB_RIGHT_ARM */
        {
            d = dlist = GRAPH_ALLOC(gPlay->state.gfxCtx, sizeof(Gfx) * 4);

            gSPSegment(d++, 0x0a, armObj);
            gSPDisplayList(d++, CUSTOM_OBJECT_EQ_ADULT_RIGHT_ARM_OUT_0); /* gLinkAdultRightArmOutNearDL */

            gSPEndDisplayList(d++);

            return dlist;
        }

        /* Adult hand limb: draw hand + slingshot here */
        if (limbIndex == PLAYER_LIMB_RIGHT_HAND)
        {
            slingshotObj = comboGetObject(CUSTOM_OBJECT_ID_EQ_SLINGSHOT);
            if (!slingshotObj)
                return (void*)kDListEmpty;

            d = dlist = GRAPH_ALLOC(gPlay->state.gfxCtx, sizeof(Gfx) * 6);

            gSPSegment(d++, 0x0a, armObj);
            gSPDisplayList(d++, CUSTOM_OBJECT_EQ_ADULT_RIGHT_ARM_OUT_1); /* gLinkAdultRightHandOutNearDL */

            gSPSegment(d++, 0x0a, slingshotObj);
            gSPDisplayList(d++, CUSTOM_OBJECT_EQ_SLINGSHOT_0);

            gSPEndDisplayList(d++);

            return dlist;
        }

        return NULL;
    }

    /* Child: keep the old combined stretched arm on the hand limb */
    if (limbIndex == PLAYER_LIMB_RIGHT_HAND)
    {
        slingshotObj = comboGetObject(CUSTOM_OBJECT_ID_EQ_SLINGSHOT);
        armObj = comboGetObject(CUSTOM_OBJECT_ID_EQ_SLINGSHOT_RIGHT_ARM_STRETCHED);

        if (!slingshotObj || !armObj)
            return (void*)kDListEmpty;

        d = dlist = GRAPH_ALLOC(gPlay->state.gfxCtx, sizeof(Gfx) * 6);

        gSPSegment(d++, 0x0a, armObj);
        gSPDisplayList(d++, CUSTOM_OBJECT_EQ_SLINGSHOT_RIGHT_ARM_STRETCHED_0);

        gSPSegment(d++, 0x0a, slingshotObj);
        gSPDisplayList(d++, CUSTOM_OBJECT_EQ_SLINGSHOT_0);

        gSPEndDisplayList(d++);

        return dlist;
    }

    return NULL;
}

static int Player_IsCustomBoomerangThrown(Player* player)
{
    return !!(player->stateFlags1 & PLAYER_STATE1_MM_2000000);
}

#define MM_PLAYER_IS_Z_TARGETING                 0x8082FBE8
typedef s32 (*MmPlayerIsZTargetingFunc)(Player* player, PlayState* play);
#define Player_IsZTargeting                 ((MmPlayerIsZTargetingFunc)OverlayAddr(MM_PLAYER_IS_Z_TARGETING))

static int Player_IsCustomSlingshotZTargetAiming(PlayState* play, Player* player)
{
    return player->transformation == MM_PLAYER_FORM_HUMAN &&
           player->itemAction == PLAYER_CUSTOM_IA_SLINGSHOT &&
           (
               Player_IsZTargeting(player, play) ||
               player->lockOnActor != NULL
           );
}

int Player_OverrideLimbWrapper(PlayState* play, s32 limbIndex, Gfx** dList, Vec3f* pos, Vec3s* rot, void* unk)
{
    Player* player = GET_PLAYER(play);

    if (sPlayerOverrideLimb(play, limbIndex, dList, pos, rot, unk))
        return TRUE;

    if (Player_IsUsingCustomSlingshot(player) &&
            sPlayerOverrideLimb == Player_OverrideLimbDrawGameplayFirstPerson)
    {
        if (limbIndex == PLAYER_LIMB_RIGHT_HAND || limbIndex == PLAYER_LIMB_RIGHT_FOREARM)
        {
            *dList = Player_CustomSlingshotFirstPerson(limbIndex);
            return FALSE;
        }
    }
    if (player->transformation == MM_PLAYER_FORM_HUMAN &&
        sPlayerOverrideLimb != Player_OverrideLimbDrawGameplayFirstPerson)
    {
        if (limbIndex == PLAYER_LIMB_LEFT_HAND)
        {
            if (sCustomPlayerModels[!!comboIsLinkAdult()] && gSaveContext.gameMode != GAMEMODE_END_CREDITS &&
                (player->itemAction == PLAYER_CUSTOM_IA_HAMMER ||
                 (player->itemAction == PLAYER_CUSTOM_IA_BOOMERANG && !Player_IsCustomBoomerangThrown(player))))
            {
                s32 hammer = player->itemAction == PLAYER_CUSTOM_IA_HAMMER;
                void* object = comboGetObject(hammer ? CUSTOM_OBJECT_ID_EQ_HAMMER : CUSTOM_OBJECT_ID_EQ_BOOMERANG);
                if (object)
                {
                    *dList = Player_CustomEquipment(DLIST_LHAND_CLOSED, object,
                        hammer ? CUSTOM_OBJECT_EQ_HAMMER_0 : CUSTOM_OBJECT_EQ_BOOMERANG_0);
                    return FALSE;
                }
            }

            if (player->leftHandType == PLAYER_MODELTYPE_LH_ONE_HAND_SWORD || player->leftHandType == PLAYER_MODELTYPE_LH_TWO_HAND_SWORD)
            {
                MmSwordId sword = Player_GetActiveCustomSword(player);
                void* obj = NULL;
                u32 swordDlist;

                switch (sword)
                {
                    case MM_SWORD_MASTER:
                        obj = comboGetObject(CUSTOM_OBJECT_ID_EQ_MASTER_SWORD);
                        swordDlist = CUSTOM_OBJECT_EQ_MASTER_SWORD_0;
                        break;

                    case MM_SWORD_GIANTS_KNIFE:
                    case MM_SWORD_BIGGORON:
                        if (sword == MM_SWORD_GIANTS_KNIFE && MmSword_GetGiantsKnifeHealth() == 0)
                        {
                            obj = comboGetObject(CUSTOM_OBJECT_ID_EQ_BIGGORON_SWORD_BROKEN);
                            swordDlist = CUSTOM_OBJECT_EQ_BIGGORON_SWORD_BROKEN_0;
                        }
                        else
                        {
                            obj = comboGetObject(CUSTOM_OBJECT_ID_EQ_BIGGORON_SWORD);
                            swordDlist = CUSTOM_OBJECT_EQ_BIGGORON_SWORD_0;
                        }
                        break;

                    default:
                        break;
                }

                if (obj)
                {
                    *dList = Player_CustomEquipment(DLIST_LHAND_CLOSED, obj, swordDlist);
                    return FALSE;
                }
            }

            if (player->itemAction == PLAYER_CUSTOM_IA_BOOMERANG)
            {
                if (Player_IsCustomBoomerangThrown(player))
                {
                    *dList = (Gfx*)DLIST_LHAND_OPEN;
                }
                else
                {
                    *dList = (Gfx*)DLIST_LHAND_CLOSED;
                }

                return FALSE;
            }

            if (Player_IsCustomSlingshotZTargetAiming(play, player))
            {
                *dList = (Gfx*)DLIST_LHAND_CLOSED;
                return FALSE;
            }
        }

        if (limbIndex == PLAYER_LIMB_SHEATH)
        {
            MmSwordId sword = MmSword_GetEquipped();

            if (Player_IsExtendedSword(sword))
            {
                s32 isDrawn =
                    (player->leftHandType == PLAYER_MODELTYPE_LH_ONE_HAND_SWORD ||
                     player->leftHandType == PLAYER_MODELTYPE_LH_TWO_HAND_SWORD) &&
                    Player_GetActiveCustomSword(player) == sword;

                Gfx* sheath = Player_ExtendedSwordSheath(Player_ExtendedSwordObject(sword), isDrawn);
                if (sheath)
                {
                    *dList = sheath;
                    return FALSE;
                }
            }

            if (comboIsLinkAdult() && sword >= MM_SWORD_KOKIRI && sword <= MM_SWORD_GILDED)
            {
                static const u32 sSwordSheaths[][4] = {
                    { CUSTOM_OBJECT_MM_ADULT_LINK_7, CUSTOM_OBJECT_MM_ADULT_LINK_10, 0x0601bd40, 0x0601bf28 },
                    { CUSTOM_OBJECT_MM_ADULT_LINK_8, CUSTOM_OBJECT_MM_ADULT_LINK_11, 0x0601bd80, 0x0601bf88 },
                    { CUSTOM_OBJECT_MM_ADULT_LINK_9, CUSTOM_OBJECT_MM_ADULT_LINK_12, 0x0601bd40, 0x0601bee8 },
                };
                static const Vec3f sSheathOffsets[] = {
                    { -155.0f, -71.0f, 36.0f },
                    { -122.0f, -75.0f, -4.0f },
                    { -48.0f, -72.0f, 36.0f },
                };
                s32 swordIndex = sword - MM_SWORD_KOKIRI;
                const u32* sheath = sSwordSheaths[swordIndex];
                const Vec3f* offset = &sSheathOffsets[swordIndex];
                s32 sheathed = (u32)*dList == sheath[0];

                if (sheathed || (u32)*dList == sheath[1])
                {
                    Mtx* mtx = GRAPH_ALLOC(play->state.gfxCtx, sizeof(Mtx));
                    Gfx* d = GRAPH_ALLOC(play->state.gfxCtx, sizeof(Gfx) * (sheathed ? 7 : 4));
                    if (mtx && d)
                    {
                        Vec3s rot = { sword == MM_SWORD_RAZOR ? 0 : 655, 0, 0 };
                        Matrix_Push();
                        Matrix_SetTranslateRotateYXZ(offset->x, offset->y, offset->z, &rot);
                        Matrix_ToMtx(mtx);
                        Matrix_Pop();
                        *dList = d;
                        if (sheathed)
                        {
                            gSPMatrix(d++, sheath[2], G_MTX_PUSH | G_MTX_MUL | G_MTX_MODELVIEW);
                            gSPDisplayList(d++, sheath[3]);
                            gSPPopMatrix(d++, G_MTX_MODELVIEW);
                        }
                        gSPMatrix(d++, mtx, G_MTX_PUSH | G_MTX_MUL | G_MTX_MODELVIEW);
                        gSPDisplayList(d++, sheath[1]);
                        gSPPopMatrix(d++, G_MTX_MODELVIEW);
                        gSPEndDisplayList(d++);
                    }
                }
                return FALSE;
            }
        }

        if (limbIndex == PLAYER_LIMB_RIGHT_HAND)
        {
            if (player->rightHandType == PLAYER_MODELTYPE_RH_SHIELD && player->currentShield)
            {
                MmShieldId shield = MmShield_GetEquipped();

                if (shield == MM_SHIELD_DEKU)
                {
                    *dList = Player_CustomEquipment(DLIST_RHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_SHIELD_DEKU), CUSTOM_OBJECT_EQ_SHIELD_DEKU_2);
                    if (comboIsLinkAdult())
                        *dList = Player_OffsetHeldShield(play, *dList);
                    return FALSE;
                }

                if (shield == MM_SHIELD_HYLIAN)
                {
                    *dList = Player_CustomEquipment(DLIST_RHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_SHIELD_HYLIAN_ADULT), CUSTOM_OBJECT_EQ_SHIELD_HYLIAN_ADULT_1);
                    return FALSE;
                }

                if (shield == MM_SHIELD_MIRROR && comboIsLinkAdult())
                {
                    if (*dList)
                        *dList = Player_OffsetHeldShield(play, *dList);
                    return FALSE;
                }
            }

            if (player->rightHandType == PLAYER_MODELTYPE_RH_INSTRUMENT && gMmSave.info.inventory.items[ITS_MM_OCARINA] == ITEM_MM_OCARINA_FAIRY)
            {
                *dList = Player_CustomEquipment(DLIST_RHAND_OPEN, comboGetObject(CUSTOM_OBJECT_ID_EQ_OCARINA_FAIRY), CUSTOM_OBJECT_EQ_OCARINA_FAIRY_0);
                return FALSE;
            }
            else if (player->itemAction == PLAYER_CUSTOM_IA_SLINGSHOT)
            {
                *dList = Player_CustomEquipment(DLIST_RHAND_CLOSED, comboGetObject(CUSTOM_OBJECT_ID_EQ_SLINGSHOT), CUSTOM_OBJECT_EQ_SLINGSHOT_2);
                return FALSE;
            }
        }
    }

    if (sPlayerOverrideLimb == Player_OverrideLimbDrawGameplayFirstPerson &&
        player->transformation == MM_PLAYER_FORM_HUMAN && player->unk_AA5 == 3 &&
        limbIndex == PLAYER_LIMB_RIGHT_FOREARM)
        *dList = (Gfx*)sFirstPersonForearms[!!comboIsLinkAdult()];
    return FALSE;
}

static void DrawExtendedMask(PlayState* play, s32 customMask)
{
    u16 objectId;
    u32 dlist;
    void* obj;

    switch (customMask)
    {
        case PLAYER_CUSTOM_MASK_GERUDO:
            objectId = CUSTOM_OBJECT_ID_MASK_OOT_GERUDO | MASK_FOREIGN_OBJECT;
            dlist = CUSTOM_OBJECT_MASK_OOT_GERUDO_0;
            break;
        case PLAYER_CUSTOM_MASK_SKULL:
            objectId = CUSTOM_OBJECT_ID_MASK_OOT_SKULL | MASK_FOREIGN_OBJECT;
            dlist = CUSTOM_OBJECT_MASK_OOT_SKULL_0;
            break;
        case PLAYER_CUSTOM_MASK_SPOOKY:
            objectId = CUSTOM_OBJECT_ID_MASK_OOT_SPOOKY | MASK_FOREIGN_OBJECT;
            dlist = CUSTOM_OBJECT_MASK_OOT_SPOOKY_0;
            break;
        default:
            return;
    }

    obj = comboGetObject(objectId);
    if (!obj)
        return;

    OPEN_DISPS(play->state.gfxCtx);
    gSPMatrix(POLY_OPA_DISP++, 0x0d0001c0, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPSegment(POLY_OPA_DISP++, 0x0a, obj);
    gSPDisplayList(POLY_OPA_DISP++, dlist);
    CLOSE_DISPS();
}

u8 gGerudoTunic;
EXPORT_SYMBOL(GERUDO_TUNIC, gGerudoTunic);

static u8 Player_GetEffectiveHumanStrength(void)
{
    u8 strength;

    strength = gSaveContext.save.info.inventory.upgrades.strength;
    if (strength <= 1)
        return strength;

    if (!comboCheckStrengthAgeReqMm())
    {
        return 1;
    }

    return strength;
}

typedef void* (*MmSetupHiliteFunc)(Vec3f* pos, PlayState* play);

void Player_SkelAnime_DrawFlexLod(PlayState* play, void** skeleton, Vec3s* jointTable, s32 dListCount, OverrideLimbDrawOpa overrideLimbDraw, PostLimbDrawFlex postLimbDraw, Player* player, s32 lod)
{
    OPEN_DISPS(play->state.gfxCtx);

    if (player->transformation == MM_PLAYER_FORM_HUMAN)
    {
        Color_RGB8* tunicColor;
        u16 tunic;

        tunic = CLAMP(gSaveContext.save.info.itemEquips.tunic, 0, 3);

        if (tunic == 0 &&
            gCustomSave.customMask == PLAYER_CUSTOM_MASK_GERUDO &&
            gGerudoTunic != 0)
        {
            tunicColor = &sGerudoMaskTunicColor;
        }
        else
        {
            tunicColor = &sTunicColors[tunic];
        }

        gDPSetEnvColor(POLY_OPA_DISP++, tunicColor->r, tunicColor->g, tunicColor->b, 0xFF);
    }

    if (postLimbDraw == (void*)Player_PostLimbDrawGameplay)
        postLimbDraw = Player_PostLimbDrawGameplayWrapper;

    if (overrideLimbDraw != Player_OverrideLimbDrawGameplayFirstPerson && player->transformation == MM_PLAYER_FORM_HUMAN)
    {
        MmSwordId sword;
        MmSword_EnsureState();
        sword = MmSword_GetEquipped();
        if (Player_IsExtendedSword(sword))
            ((MmSetupHiliteFunc)0x800BCBF4)(&player->actor.world.pos, play);
    }

    sPlayerOverrideLimb = overrideLimbDraw;
    SkelAnime_DrawFlexLod(play, skeleton, jointTable, dListCount, Player_OverrideLimbWrapper, postLimbDraw, &player->actor, lod);

    if (overrideLimbDraw != Player_OverrideLimbDrawGameplayFirstPerson && gSaveContext.gameMode != GAMEMODE_END_CREDITS)
    {
        switch (GET_PLAYER_CUSTOM_BOOTS(player))
        {
        case PLAYER_BOOTS_IRON:
            DrawBootsIron(play, player);
            break;
        case PLAYER_BOOTS_HOVER:
            DrawBootsHover(play, player);
            break;
        }

        if (player->transformation == MM_PLAYER_FORM_HUMAN)
        {
            DrawExtendedMask(play, gCustomSave.customMask);
        }

        if (player->transformation == MM_PLAYER_FORM_HUMAN && !sCustomPlayerModels[!!comboIsLinkAdult()])
        {
            if (player->itemAction == PLAYER_CUSTOM_IA_HAMMER)
                DrawStockLeftHandEquipment(play, CUSTOM_OBJECT_ID_EQ_HAMMER, CUSTOM_OBJECT_EQ_HAMMER_0);
            else if (player->itemAction == PLAYER_CUSTOM_IA_BOOMERANG && !Player_IsCustomBoomerangThrown(player))
                DrawStockLeftHandEquipment(play, CUSTOM_OBJECT_ID_EQ_BOOMERANG, CUSTOM_OBJECT_EQ_BOOMERANG_0);
        }

        if (player->transformation == MM_PLAYER_FORM_HUMAN && Config_Flag(CFG_MM_STRENGTH))
        {
            Color_RGB8* gauntletColor;
            s32 strength = Player_GetEffectiveHumanStrength();
            switch (strength)
            {
                case 1:
                    gSPSegment(POLY_OPA_DISP++, 0x08, g.customKeep);
                    gSPDisplayList(POLY_OPA_DISP++, gLinkChildGoronBraceletDL);
                    break;
                case 2:
                case 3:
                    gauntletColor = &sGauntletColors[strength - 2];
                    gDPPipeSync(POLY_OPA_DISP++);
                    gDPSetEnvColor(POLY_OPA_DISP++, gauntletColor->r, gauntletColor->g, gauntletColor->b, 0);

                    DrawGauntlets(play, player);
                    break;
            }
        }
    }

    gSPSegment(POLY_XLU_DISP++, 0x08, g.customKeep);

    if (GET_PLAYER_CUSTOM_BOOTS(player) == PLAYER_BOOTS_HOVER && !(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
        && !(player->stateFlags1 & (1 << 23)) && player->hoverBootsTimer != 0)
    {
        s32 sp5C;
        s32 hoverBootsTimer = player->hoverBootsTimer;

        if (player->hoverBootsTimer < 19) {
            if (hoverBootsTimer >= 15) {
                sHoverBootCircleAlpha = (19 - hoverBootsTimer) * 51.0f;
            } else if (hoverBootsTimer < 19) {
                sp5C = hoverBootsTimer;

                if (sp5C > 9) {
                    sp5C = 9;
                }

                sHoverBootCircleAlpha = (-sp5C * 4) + 36;
                sHoverBootCircleAlpha = SQ(sHoverBootCircleAlpha);
                sHoverBootCircleAlpha = (s32)((Math_CosS(sHoverBootCircleAlpha) * 100.0f) + 100.0f) + 55.0f;
                sHoverBootCircleAlpha *= sp5C * (1.0f / 9.0f);
            }

            Matrix_SetTranslateRotateYXZ(player->actor.world.pos.x, player->actor.world.pos.y + 2.0f,
                                         player->actor.world.pos.z, &sHoverBootsRot);
            Matrix_Scale(4.0f, 4.0f, 4.0f, MTXMODE_APPLY);

            gSPMatrix(POLY_XLU_DISP++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
            gSPSegment(POLY_XLU_DISP++, 0x09,
                       DisplaceTexture(play->state.gfxCtx, G_TX_RENDERTILE, 0, 0, 16, 32, 1, 0,
                                        (play->gameplayFrames * -15) % 128, 16, 32));
            gDPSetPrimColor(POLY_XLU_DISP++, 0x80, 0x80, 255, 255, 255, sHoverBootCircleAlpha);
            gDPSetEnvColor(POLY_XLU_DISP++, 120, 90, 30, 128);
            gSPDisplayList(POLY_XLU_DISP++, gHoverBootsCircleDL);
        }
    }

    CLOSE_DISPS();
}

static s32 Player_ShouldSuppressVanillaMaskDraw(s32 maskIDMinusOne, Player* player)
{
    s32 maskId = maskIDMinusOne + 1;

    return player->transformation == MM_PLAYER_FORM_HUMAN &&
           gCustomSave.customMask == PLAYER_CUSTOM_MASK_SPOOKY &&
           Player_IsNightTime() &&
           maskId == MASK_GIBDO;
}

void Player_ColorAfterMask(GraphicsContext* gfxCtx, s32 maskIDMinusOne, PlayerMaskDList* maskDList, Player* player)
{
    if (!Player_ShouldSuppressVanillaMaskDraw(maskIDMinusOne, player))
    {
        u32 dl = maskDList->maskDListEntry[maskIDMinusOne];
        gSPDisplayList(gfxCtx->polyOpa.append++, dl);
    }

    if (player->transformation == MM_PLAYER_FORM_HUMAN)
    {
        Color_RGB8 tunicColor;
        u16 tunic;

        tunic = CLAMP(gSaveContext.save.info.itemEquips.tunic, 0, 3);

        if (tunic == 0 &&
            gCustomSave.customMask == PLAYER_CUSTOM_MASK_GERUDO &&
            gGerudoTunic)
        {
            tunicColor.r = 120;
            tunicColor.g = 0;
            tunicColor.b = 180;
        }
        else
        {
            tunicColor = sTunicColors[tunic];
        }

        gDPSetEnvColor(gfxCtx->polyOpa.append++, tunicColor.r, tunicColor.g, tunicColor.b, 0xFF);
    }
}

PATCH_CALL(0x80124858, Player_SkelAnime_DrawFlexLod);

static PlayerAnimationHeader* Player_GetRunAnimation(Player* this)
{
    enum { PLAYER_ANIMGROUP_RUN = 2, PLAYER_ANIMGROUP_DAMAGE_RUN = 3, PLAYER_ANIMTYPE_COUNT = 6 };
    PlayerAnimationHeader* (*anims)[PLAYER_ANIMTYPE_COUNT] = OverlayAddr(0x8085be84);

    if (this->unk_B64)
        return anims[PLAYER_ANIMGROUP_DAMAGE_RUN][this->modelAnimType];

    if (GET_PLAYER_CUSTOM_BOOTS(this) == PLAYER_BOOTS_IRON &&
        !(this->stateFlags1 & (PLAYER_ACTOR_STATE_WATER | PLAYER_ACTOR_STATE_CUTSCENE_FROZEN)))
    {
        switch (this->modelAnimType)
        {
        case 1:
            return (PlayerAnimationHeader*)&gPlayerAnim_link_normal_heavy_run;
        case 3:
            return (PlayerAnimationHeader*)&gPlayerAnim_link_fighter_heavy_run_long;
        default:
            return (PlayerAnimationHeader*)&gPlayerAnim_link_normal_heavy_run_free;
        }
    }

    return anims[PLAYER_ANIMGROUP_RUN][this->modelAnimType];
}

PATCH_FUNC(0x8082eee0, Player_GetRunAnimation);

u16 Player_GetFloorSfxByAge(Player* this, u16 sfxId)
{
    if (GET_PLAYER_CUSTOM_BOOTS(this) == PLAYER_BOOTS_IRON)
    {
        switch (sfxId)
        {
        case NA_SE_PL_WALK_GROUND:
            return CUSTOM_MM_SFX_IRON_BOOTS_WALK;
        case NA_SE_PL_JUMP_GROUND:
            return CUSTOM_MM_SFX_IRON_BOOTS_JUMP;
        case NA_SE_PL_LAND_GROUND:
            return CUSTOM_MM_SFX_IRON_BOOTS_LAND;
        }
    }

    return sfxId + this->floorSfxOffset + this->ageProperties->surfaceSfxIdOffset;
}

PATCH_FUNC(0x8082e0cc, Player_GetFloorSfxByAge);

u16 Player_GetCoastingSfx(Player* this, u16 sfxId)
{
    if (GET_PLAYER_CUSTOM_BOOTS(this) == PLAYER_BOOTS_HOVER)
        return sfxId;

    return sfxId + this->floorSfxOffset;
}

s32 Player_ShouldCheckItemUsabilityWhileSwimming(Player* player, u8 itemAction)
{
    switch (itemAction)
    {
    case 0x50: /* PLAYER_IA_MASK_ZORA */
    case PLAYER_CUSTOM_IA_BOOTS_IRON:
    case PLAYER_CUSTOM_IA_BOOTS_HOVER:
    case PLAYER_CUSTOM_IA_TUNIC_ZORA:
    case PLAYER_CUSTOM_IA_TUNIC_GORON:
    case PLAYER_CUSTOM_IA_MASK_GERUDO:
    case PLAYER_CUSTOM_IA_MASK_SKULL:
    case PLAYER_CUSTOM_IA_MASK_SPOOKY:
    case PLAYER_CUSTOM_IA_MASK_ADULT:
        return 0;
    default:
        return 1;
    }
}

f32 Player_GetEnvironmentWindSpeed(PlayState* play)
{
    Player* player = GET_PLAYER(play);
    if (GET_PLAYER_CUSTOM_BOOTS(player) == PLAYER_BOOTS_IRON)
    {
        return 0.0f;
    }

    /* Displaced code: */
    return play->envCtx.windSpeed;
}

s32 Player_IsBeingPushed(Player* this, PlayState* play)
{
    if (GET_PLAYER_CUSTOM_BOOTS(this) == PLAYER_BOOTS_IRON)
    {
        return this->pushedSpeed != 0.0f;
    }

    /* Displaced code: */
    return this->pushedSpeed != 0.0f || this->windSpeed != 0.0f || play->envCtx.windSpeed >= 50.0f;
}

s32 Player_PlayHoverSound(Player* this, f32* arg1Ptr)
{
    /* Displaced code: */
    f32 arg1 = *arg1Ptr;
    f32 updateScale = R_UPDATE_RATE / 2.0f;

    arg1 *= updateScale;
    if (arg1 < -7.25f) {
        arg1 = -7.25f;
    } else if (arg1 > 7.25f) {
        arg1 = 7.25f;
    }
    *arg1Ptr = arg1;
    /* End displaced code */

    if (GET_PLAYER_CUSTOM_BOOTS(this) == PLAYER_BOOTS_HOVER
        && !(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
        && this->hoverBootsTimer != 0)
    {
        Actor_PlaySfx_FlaggedCentered1(&this->actor, 0xC9); /* NA_SE_PL_HOBBERBOOTS_LV - SFX_FLAG */
        return 1;
    }

    return 0;
}

typedef s32 (*Player_func_808340AC)(s32);
typedef s32 (*Player_func_808340D4)(s32);
typedef s32 (*Player_func_8083784C)(Player*);

static void Player_IncrementFloorTypeTimer(Player* this, s32* sPlayerFloorType)
{
    if (this->prevFloorType == *sPlayerFloorType)
    {
        this->floorTypeTimer++;
    }
    else
    {
        this->prevFloorType = *sPlayerFloorType;
        this->floorTypeTimer = 0;
    }
}

s32 Player_UpdateHoverBoots(Player* this)
{
    s32* sPlayerFloorType = OverlayAddr(0x80862B08);
    s16* sPlayerFloorPitchShape = OverlayAddr(0x80862B28);
    Player_func_808340AC Player_func_808340AC = OverlayAddr(0x808340AC);
    Player_func_808340D4 Player_func_808340D4 = OverlayAddr(0x808340D4);
    Player_func_8083784C Player_func_8083784C = OverlayAddr(0x8083784C);
    s32 canHoverOnGround;

    if (this->transformation == MM_PLAYER_FORM_DEKU && this->actor.bgCheckFlags & BGCHECKFLAG_GROUND && Player_func_8083784C(this))
    {
        this->actor.bgCheckFlags &= ~BGCHECKFLAG_GROUND;
    }

    if ((GET_PLAYER_CUSTOM_BOOTS(this) == PLAYER_BOOTS_HOVER) && (this->hoverBootsTimer != 0))
    {
        this->hoverBootsTimer--;
    }
    else
    {
        this->hoverBootsTimer = 0;
    }

    canHoverOnGround =
        (GET_PLAYER_CUSTOM_BOOTS(this) == PLAYER_BOOTS_HOVER) &&
        ((this->actor.depthInWater >= 0.0f) || (Player_func_808340AC(*sPlayerFloorType) >= 0) || Player_func_808340D4(*sPlayerFloorType));

    if (canHoverOnGround && (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && (this->hoverBootsTimer != 0))
    {
        this->actor.bgCheckFlags &= ~BGCHECKFLAG_GROUND;
    }

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        if (!canHoverOnGround) {
            this->hoverBootsTimer = 19;
        }

        Player_IncrementFloorTypeTimer(this, sPlayerFloorType);
        return 0;
    }

    if (!(this->stateFlags1 & 0x8000000)) /* PLAYER_STATE1_8000000 // Swimming */
    {
        *sPlayerFloorType = 0; /* FLOOR_TYPE_0; */
    }
    this->floorPitch = this->floorPitchAlt = *sPlayerFloorPitchShape = 0;

    Player_IncrementFloorTypeTimer(this, sPlayerFloorType);

    return 1;
}

PATCH_FUNC(0x808430E0, Player_UpdateHoverBoots);

s32 Player_CheckHoverBoots(Player* player)
{
    if (player->hoverBootsTimer != 0)
    {
        s32* sPlayerPrevFloorProperty = OverlayAddr(0x80862B1C);
        player->actor.velocity.y = 1.0f;
        *sPlayerPrevFloorProperty = 9; /* FLOOR_PROPERTY_9 */
        return 1;
    }
    return 0;
}

s32 Player_IsFloorSlippery(Player* player, s32 floorType)
{
    if (GET_PLAYER_CUSTOM_BOOTS(player) == PLAYER_BOOTS_HOVER && !(player->stateFlags1 & ((1 < 27) | (1 << 29))))
    {
        return 1;
    }

    /* Displaced code: */
    return (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && floorType == 5 && player->currentBoots < 5; /* PLAYER_BOOTS_ZORA_UNDERWATER */
    /* End displaced code */
}

static int Player_IsWearingGoronTunic(Player* player)
{
    return player->transformation == MM_PLAYER_FORM_HUMAN &&
           gSaveContext.save.info.itemEquips.tunic == PLAYER_TUNIC_GORON;
}

int Player_IsGoronOrGoronTunic(Player* player)
{
    return player->transformation == MM_PLAYER_FORM_GORON || Player_IsWearingGoronTunic(player);
}

static u8 sFloorDamageDelay[] = { 120, 60 };
s32 Player_ShouldTakeFloorDamage(Player* player, s32 isWallDamaging, s32 floorDamageType, s32 isFloorDamaging)
{
    /* (floorDamageType < 0 && !isWallDamaging) never enters this code */

    if (isFloorDamaging || isWallDamaging || player->actor.depthInWater > 0.0f)
    {
        player->floorTypeTimer = 0;
        player->actor.colChkInfo.damage = 4;
        return 1;
    }

    /* probably redundant, but better to be safe */
    if (floorDamageType < 0 || floorDamageType > 1)
    {
        return 0;
    }

    if (!Player_IsWearingGoronTunic(player) || player->floorTypeTimer >= sFloorDamageDelay[floorDamageType])
    {
        player->floorTypeTimer = 0;
        player->actor.colChkInfo.damage = 4;
        return 1;
    }

    return 0;
}

/* This skips the environment hazard text for hot rooms, but there are no hot rooms in MM. */
s32 Player_GetEnvironmentalHazardCustom(PlayState* play) {
    Player* player = GET_PLAYER(play);

    if (play->roomCtx.curRoom.behaviorType2 == ROOM_BEHAVIOR_TYPE2_HOT)
    {
        return PLAYER_ENV_HAZARD_HOTROOM;
    }
    else if (player->transformation != MM_PLAYER_FORM_ZORA && player->underwaterTimer > 80
        && (!Config_Flag(CFG_MM_SCALES) || GET_PLAYER_CUSTOM_BOOTS(player) == PLAYER_BOOTS_IRON || player->underwaterTimer >= 300))
    {
        if (GET_PLAYER_CUSTOM_BOOTS(player) == PLAYER_BOOTS_IRON && (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND))
        {
            return PLAYER_ENV_HAZARD_UNDERWATER_FLOOR;
        }
        return PLAYER_ENV_HAZARD_UNDERWATER_FREE;
    }
    else if (player->stateFlags1 & 0x08000000) /* PLAYER_STATE1_SWIM */
    {
        if ((player->transformation == MM_PLAYER_FORM_ZORA)
            && (player->currentBoots >= 5) /* PLAYER_BOOTS_ZORA_UNDERWATER */
            && (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND))
        {
            return PLAYER_ENV_HAZARD_UNDERWATER_FLOOR;
        }
        else
        {
            return PLAYER_ENV_HAZARD_SWIMMING;
        }
    }
    else
    {
        return PLAYER_ENV_HAZARD_NONE;
    }
}

PATCH_FUNC(0x801242dc, Player_GetEnvironmentalHazardCustom);

s32 Player_CanSurface(Player* player)
{
    return player->stateFlags1 & 0x08000000 /* PLAYER_STATE1_SWIM */
        && player->transformation == MM_PLAYER_FORM_ZORA;
}

s32 Player_GetItemCamMode(Player* this)
{
    if (this->transformation == MM_PLAYER_FORM_HUMAN)
    {
        if ((this->heldItemAction == PLAYER_IA_HOOKSHOT && (this->stateFlags1 & 0x8000000)) || (comboIsLinkAdult())) /* PLAYER_IA_HOOKSHOT // PLAYER_STATE1_8000000 // Swimming */
        {
            return CAM_MODE_BOWARROW;
        }
        else
        {
            return CAM_MODE_SLINGSHOT;
        }
    }
    else if (this->transformation == MM_PLAYER_FORM_DEKU)
    {
        return CAM_MODE_DEKUSHOOT;
    }
    else
    {
        return CAM_MODE_BOWARROW;
    }
}

static f32 sDiveDepths[] = { 120.0f, 240.0f, 360.0f };

static u8 sDiveDoActions[] = { DO_ACTION_1, DO_ACTION_2, DO_ACTION_3, DO_ACTION_4,
                               DO_ACTION_5, DO_ACTION_6, DO_ACTION_7, DO_ACTION_8 };

u8 Player_GetActionAWhileDiving(Player* this)
{
    s32 diveIndex = (sDiveDepths[gSaveContext.save.info.inventory.upgrades.scale] - this->actor.depthInWater) / 40.0f;
    diveIndex = CLAMP(diveIndex, 0, ARRAY_COUNT(sDiveDoActions) - 1);
    return sDiveDoActions[diveIndex];
}

f32 Player_GetMaxDiveDepth()
{
    return sDiveDepths[gSaveContext.save.info.inventory.upgrades.scale];
}

u8 Player_GetStrengthCustom(u8 formStrength)
{
    if (Config_Flag(CFG_MM_STRENGTH) && gSaveContext.save.playerForm == MM_PLAYER_FORM_HUMAN) /* || gSaveContext.save.playerForm == MM_PLAYER_FORM_FIERCE_DEITY) */
    {
        return Player_GetEffectiveHumanStrength();
    }
    return formStrength;
}

s32 Player_HasStrength(u8 requiredStrength)
{
    return Player_GetStrength() >= requiredStrength;
}

void Player_PlaySfx_GiantsMask(u16 sfxId, Vec3f* pos, u8 token, f32* freqScale, f32* volume, s8* reverbAdd)
{
    if (comboIsLinkAdult())
    {
        sfxId -= 0x20;
    }
    AudioSfx_PlaySfx(sfxId, pos, token, freqScale, volume, reverbAdd);
}

PATCH_CALL(0x8019f874, Player_PlaySfx_GiantsMask);

u8 Player_AfterMaskLoaded(Player* player)
{
    s32 isAdult = comboIsLinkAdult();

    player->maskObjectLoadState = 0;

    if (player->actor.id == ACTOR_PLAYER && isAdult)
    {
        u32* maskObjectSegment;
        switch (player->currentMask)
        {
            case MASK_KEATON:
                maskObjectSegment = (u32*)player->maskObjectSegment;
                maskObjectSegment[0x12a] = 0xde000000;
                maskObjectSegment[0x12b] = 0x0405a2e0;
                break;
            case MASK_BUNNY:
                maskObjectSegment = (u32*)player->maskObjectSegment;
                maskObjectSegment[0x188] = 0xde000000;
                maskObjectSegment[0x189] = 0x0405a2e0;
                maskObjectSegment[0x1e0] = 0xde000000;
                maskObjectSegment[0x1e1] = 0x0405a2e8;
                maskObjectSegment[0x1ec] = 0xde000000;
                maskObjectSegment[0x1ed] = 0x0405a2e0;
                maskObjectSegment[0x224] = 0xde000000;
                maskObjectSegment[0x225] = 0x0405a2e8;
                maskObjectSegment[0x230] = 0xde000000;
                maskObjectSegment[0x231] = 0x0405a2e0;
                break;
            case MASK_SCENTS:
                maskObjectSegment = (u32*)player->maskObjectSegment;
                maskObjectSegment[0x1c6] = 0xde000000;
                maskObjectSegment[0x1c7] = 0x0405a2e0;
                break;
        }
    }
    if (player->actor.id == ACTOR_PLAYER)
        sLoadedMaskObjectAdult = isAdult;

    return player->currentMask;
}

s32 Player_OverrideLimbDrawGameplayDefault_Custom(PlayState* play, s32 limbIndex, Gfx** dList, Vec3f* pos, Vec3s* rot, Player* player)
{
    if (!Player_OverrideLimbDrawGameplayDefault(play, limbIndex, dList, pos, rot, player))
    {
        switch (limbIndex)
        {
        case PLAYER_LIMB_ROOT:
            if (player->stateFlags3 & 0x20000000 && comboIsLinkAdult()) /* PLAYER_STATE3_20000000 */
            {
                pos->y += 1280.0f;
            }
            break;
        }
    }

    return 0;
}

static void Player_FormChangeDeleteEffects(void)
{
    EffectSs* eff;

    for (u32 i = 0; i < gEffectSsTable.size; ++i)
    {
        eff = &gEffectSsTable.data[i];
        if (eff->type == 0xf && ((u32)eff->gfx) == 0x06008860)
        {
            EffectSs_Delete(eff);
        }
    }
}

static void Player_ToggleForm(PlayState* play, Player* link, int form)
{
    /* Sanity checks */
    if (link->actor.draw == NULL)
        return;
    if (Player_InCsMode(play))
        return;
    if (link->stateFlags1 & 0x20707080)
        return;
    if (link->stateFlags1 & (PLAYER_ACTOR_STATE_JUMPING | PLAYER_STATE1_MM_80000))
    {
        if (!link->meleeWeaponState || !(link->actor.bgCheckFlags & BGCHECKFLAG_GROUND_TOUCH) ||
            (link->actor.bgCheckFlags & BGCHECKFLAG_WATER))
            return;
    }
    if (link->stateFlags3 & 0x1000)
        return;
    if (link->actionFunc == OverlayAddr(0x808519fc))
        return;

    /* Toggle form */
    if (gSave.playerForm == form)
        gSave.playerForm = MM_PLAYER_FORM_HUMAN;
    else
        gSave.playerForm = (u8)form;

    link->stateFlags1 |= PLAYER_ACTOR_STATE_TRANSFORM | PLAYER_ACTOR_STATE_FROZEN;
    link->av1.actionVar1 = 0;
    link->actor.update = Player_UpdateForm;
    link->actor.draw = NULL;
    link->actor.speed = 0.f;
    link->actor.velocity = (Vec3f){ 0 };
    link->stateFlags3 &= ~PLAYER_STATE3_MM_8000;
    Player_UpdateForm(link, play);
}

void Player_FinishFastForm(PlayState* play, Player* player)
{
    if (!(player->stateFlags1 & PLAYER_ACTOR_STATE_WATER))
        return;

    if (player->actionFunc == OverlayAddr(0x808508c8))
        PlayerAnimation_PlayLoop(play, &player->skelAnime, (PlayerAnimationHeader*)gPlayerAnim_link_swimer_swim_wait);
    else if (player->actionFunc == OverlayAddr(0x808513ec))
        PlayerAnimation_PlayLoop(play, &player->skelAnime, (PlayerAnimationHeader*)gPlayerAnim_link_swimer_swim);
}

void Player_TryUpdateForm(Player* this, PlayState* play)
{
    if (!Config_Flag(CFG_MM_FAST_MASKS))
        return;

    if (this->actor.update == Player_UpdateForm && (this->stateFlags1 & PLAYER_ACTOR_STATE_FROZEN))
    {
        Player_FormChangeDeleteEffects();
        Player_UpdateForm(this, play);
        if (this->actor.update != Player_UpdateForm)
            this->stateFlags1 &= ~(PLAYER_ACTOR_STATE_TRANSFORM | PLAYER_ACTOR_STATE_FROZEN);
    }
}

static void Player_ToggleFormDelayed(int form)
{
    sNextForm = (s8)form;
    Player_FormChangeDeleteEffects();
}

static s32 Player_ShouldNativeMaskClearCustomMask(s16 itemId)
{
    if (itemId < ITEM_MM_MASK_DEKU || itemId > ITEM_MM_MASK_GIANT)
        return 0;
    if (gCustomSave.customMask == PLAYER_CUSTOM_MASK_SPOOKY &&
        Player_IsNightTime() &&
        itemId == ITEM_MM_MASK_GIBDO)
    {
        return 0;
    }

    return 1;
}

s32 Player_IsAdultMaskItem(Player* player, s16 itemId)
{
    return Player_CustomItemToItemAction(
        player,
        itemId,
        PLAYER_IA_NONE
    ) == PLAYER_CUSTOM_IA_MASK_ADULT;
}

void Player_UseItem(PlayState* play, Player* this, s16 itemId)
{
    void (*Player_UseItemImpl)(PlayState* play, Player* this, s16 itemId);
    u8 useDefault;

    useDefault = 1;

    if (Player_ShouldNativeMaskClearCustomMask(itemId))
    {
        gCustomSave.customMask = PLAYER_CUSTOM_MASK_NONE;
        sCustomMaskEffectiveMask = -1;
    }

    if (Config_Flag(CFG_MM_FAST_MASKS))
    {
        switch (itemId)
        {
        case ITEM_MM_MASK_DEKU:
            Player_ToggleFormDelayed(MM_PLAYER_FORM_DEKU);
            useDefault = 0;
            break;
        case ITEM_MM_MASK_GORON:
            Player_ToggleFormDelayed(MM_PLAYER_FORM_GORON);
            useDefault = 0;
            break;
        case ITEM_MM_MASK_ZORA:
            if ((this->stateFlags2 & PLAYER_STATE2_MM_800) ||
                (this->currentBoots == 4 && this->prevBoots == 5))
                break;
            Player_ToggleFormDelayed(MM_PLAYER_FORM_ZORA);
            useDefault = 0;
            break;
        case ITEM_MM_MASK_FIERCE_DEITY:
            Player_ToggleFormDelayed(MM_PLAYER_FORM_FIERCE_DEITY);
            useDefault = 0;
            break;
        }
    }

    if (useDefault)
    {
        Player_UseItemImpl = OverlayAddr(0x80831990);
        Player_UseItemImpl(play, this, itemId);
    }
}
static s32 Player_ExtendedSwordActionToNative(s32 itemAction)
{
    switch (itemAction)
    {
        case PLAYER_CUSTOM_IA_SWORD_MASTER:
            return PLAYER_IA_SWORD_GILDED;

        case PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE:
        case PLAYER_CUSTOM_IA_SWORD_BIGGORON:
            return PLAYER_IA_SWORD_TWO_HANDED;

        default:
            return itemAction;
    }
}

typedef s32 (*MagicConsumeFunc)(PlayState* play, s16 amount, s16 type);

void Player_StartCustomSpinAttack(PlayState* play, Player* this, s32 magicCost, s32 isSwordBeam)
{
    s32 itemAction;
    s32 swordType;

    if (magicCost != 0)
        this->unk_B08 = 0.0f;
    else
        this->unk_B08 = 0.5f;
    this->stateFlags1 |= (1 << 12);
    if ((this->actor.id == ACTOR_PLAYER) &&
        (isSwordBeam || this->transformation == MM_PLAYER_FORM_HUMAN ||
         this->transformation == MM_PLAYER_FORM_FIERCE_DEITY))
    {
        s16 pitch = 0;
        Actor* thunder;
        if (isSwordBeam)
        {
            if (this->lockOnActor != NULL)
                pitch = Math_Vec3f_Pitch(&this->bodyPartsPos[PLAYER_BODYPART_WAIST], &this->lockOnActor->focus.pos);
            if (gSaveContext.save.info.playerData.magic == 0)
                return;
        }
        itemAction = Player_ExtendedSwordActionToNative(this->heldItemAction);
        swordType = itemAction - PLAYER_IA_SWORD_KOKIRI;
        thunder = Actor_Spawn(&play->actorCtx, play, ACTOR_EN_M_THUNDER, this->bodyPartsPos[PLAYER_BODYPART_WAIST].x, this->bodyPartsPos[PLAYER_BODYPART_WAIST].y, this->bodyPartsPos[PLAYER_BODYPART_WAIST].z, pitch, 0, 0, swordType | magicCost);
        if ((thunder != NULL) && isSwordBeam)
        {
            ((MagicConsumeFunc)0x80115DB4)(play, 1, MAGIC_CONSUME_DEITY_BEAM);
            this->unk_D57 = 4;
        }
    }
}
PATCH_FUNC(0x808332A0, Player_StartCustomSpinAttack);

s32 Player_CustomActionToModelGroup(Player* player, s32 itemAction) {
    switch (itemAction)
    {
    case PLAYER_CUSTOM_IA_HAMMER:
        return 10; /* uses deku stick model group but does not draw deku stick because of the way the original draw code for it works */
    case PLAYER_CUSTOM_IA_BOOMERANG:
    case PLAYER_CUSTOM_IA_SLINGSHOT:
    case PLAYER_CUSTOM_IA_MASK_GERUDO:
    case PLAYER_CUSTOM_IA_MASK_SKULL:
    case PLAYER_CUSTOM_IA_MASK_SPOOKY:
    case PLAYER_CUSTOM_IA_MASK_ADULT:
        return 3;  /* PLAYER_MODELGROUP_DEFAULT */
    }

    u8* sActionModelGroups = (u8*)0x801BFF3C; /* using original table also means original glitches, if that matters */
    s32 modelGroup = sActionModelGroups[Player_ExtendedSwordActionToNative(itemAction)];
    if (modelGroup == 2 && Player_UsesChildHylianShield(player))
        return 1;
    /* if ((modelGroup == PLAYER_MODELGROUP_ONE_HAND_SWORD) && Player_IsGoronOrDeku(player)) { */
    if ((modelGroup == 2) && (player->transformation == MM_PLAYER_FORM_GORON || player->transformation == MM_PLAYER_FORM_DEKU)) {
        /* return PLAYER_MODELGROUP_1;  */
        return 1;
    }
    return modelGroup;
}

PATCH_FUNC(0x80123960, Player_CustomActionToModelGroup)

void Player_SetModelsForHoldingShield_Custom(Player* player)
{
    if (Player_UsesChildHylianShield(player))
        return;

    Player_SetModelsForHoldingShield(player);
}

static s32 Player_IsGoronOrDekuOrChildHylian(Player* player)
{
    typedef s32 (*Player_IsGoronOrDekuFunc)(Player*);

    if (Player_UsesChildHylianShield(player))
        return 1;
    return ((Player_IsGoronOrDekuFunc)0x801234b0)(player);
}

static void Player_HylianShieldAnimationChange(PlayState* play, SkelAnime* skelAnime, PlayerAnimationHeader* anim, f32 playbackSpeed, f32 startFrame, f32 endFrame, u8 mode, f32 morphFrames)
{
    typedef void (*Player_AnimReplace_SetupFunc)(PlayState*, Player*, s32);
    Player* player = GET_PLAYER(play);

    if (Player_UsesChildHylianShield(player))
    {
        anim = (PlayerAnimationHeader*)&gPlayerAnim_oot_clink_normal_defense_ALL;
        startFrame = Animation_GetLastFrame(anim);
        PlayerAnimation_Change(play, skelAnime, anim, 1.0f, startFrame, startFrame, ANIMMODE_ONCE, 0.0f);
        ((Player_AnimReplace_SetupFunc)OverlayAddr(0x8082e920))(play, player, 1 << 2);
        return;
    }

    PlayerAnimation_Change(play, skelAnime, anim, playbackSpeed, startFrame, endFrame, mode, morphFrames);
}

static void Player_HylianShieldAnimationReverse(PlayState* play, SkelAnime* skelAnime, PlayerAnimationHeader* anim, f32 playbackSpeed, f32 startFrame, f32 endFrame, u8 mode, f32 morphFrames)
{
    typedef void (*Player_AnimReplace_SetupFunc)(PlayState*, Player*, s32);
    Player* player = GET_PLAYER(play);
    PlayerAnimation_Change(play, skelAnime, anim, playbackSpeed, startFrame, endFrame, mode, morphFrames);
    if (Player_UsesChildHylianShield(player))
        ((Player_AnimReplace_SetupFunc)OverlayAddr(0x8082e920))(play, player, 1 << 2);
}

PATCH_CALL(0x8084ba14, Player_HylianShieldAnimationReverse);
PATCH_CALL(0x8083a474, Player_HylianShieldAnimationChange);
PATCH_CALL(0x80123bbc, Player_SetModelsForHoldingShield_Custom);
PATCH_CALL(0x8083a384, Player_SetModelsForHoldingShield_Custom);
PATCH_CALL(0x8084ba7c, Player_SetModelsForHoldingShield_Custom);
PATCH_CALL(0x8084bb84, Player_SetModelsForHoldingShield_Custom);
PATCH_CALL(0x8083a2c4, Player_IsGoronOrDekuOrChildHylian);
PATCH_CALL(0x8083a374, Player_IsGoronOrDekuOrChildHylian);
PATCH_CALL(0x8084b690, Player_IsGoronOrDekuOrChildHylian);
PATCH_CALL(0x8084b6c8, Player_IsGoronOrDekuOrChildHylian);
PATCH_CALL(0x8084b9c8, Player_IsGoronOrDekuOrChildHylian);
PATCH_CALL(0x80834848, Player_IsGoronOrDekuOrChildHylian);
/*
    first two arguments match Player_SetUpperAction which allows it to replace relevant calls in which the third argument would always be this->heldItemAction
*/
extern s32 Player_InitItemAction_CustomBoomerang_Upper(Player* player, PlayState* play);
extern s32 Player_InitItemAction_CustomBoomerang(Player* player, PlayState* play);

extern s32 Player_InitItemAction_CustomSlingshot(PlayState* play, Player* player);
extern s32 Player_CheckSlingshotReadyOrStart(Player* player, PlayState* play);

void Player_SetCustomItemActionUpperFunc(PlayState* play, Player* player) {
    PlayerUpperActionFunc* sPlayerUpperActionUpdateFuncs = (PlayerUpperActionFunc*)OverlayAddr(0x8085c9f0);
    void (*Player_SetUpperAction)(PlayState* play, Player* this, PlayerUpperActionFunc upperActionFunc) = OverlayAddr(0x8082f43c);
    s8 upperItemAction = player->heldItemAction;

    switch (upperItemAction)
    {
    case PLAYER_CUSTOM_IA_HAMMER:
        upperItemAction = PLAYER_IA_SWORD_TWO_HANDED;
        break;
    case PLAYER_CUSTOM_IA_BOOMERANG:
        Player_SetUpperAction(play, player, Player_InitItemAction_CustomBoomerang);
        return;
    case PLAYER_CUSTOM_IA_SLINGSHOT:
        Player_SetUpperAction(play, player, Player_CheckSlingshotReadyOrStart);
        return;
    case PLAYER_CUSTOM_IA_MASK_GERUDO:
    case PLAYER_CUSTOM_IA_MASK_SKULL:
    case PLAYER_CUSTOM_IA_MASK_SPOOKY:
    case PLAYER_CUSTOM_IA_MASK_ADULT:
        return;
    }
    /* If more custom items were to be added that go to this extent I would suggest a sPlayerCustomUpperActionUpdateFuncs array */
    upperItemAction = Player_ExtendedSwordActionToNative(upperItemAction);
    Player_SetUpperAction(play, player, sPlayerUpperActionUpdateFuncs[upperItemAction]);
}

void Player_RunCustomItemActionInitFunc(PlayState* play, Player* player, s32 itemAction) {
    PlayerInitItemActionFunc* sPlayerItemActionInitFuncs = (PlayerInitItemActionFunc*)OverlayAddr(0x8085cb3c);

    switch (itemAction)
    {
    case PLAYER_CUSTOM_IA_HAMMER:
        itemAction = PLAYER_IA_SWORD_TWO_HANDED;
        break;
    case PLAYER_CUSTOM_IA_BOOMERANG:
        Player_InitItemAction_CustomBoomerang_Upper(player, play);
        return;
    case PLAYER_CUSTOM_IA_SLINGSHOT:
        Player_InitItemAction_CustomSlingshot(play, player);
        return;
    case PLAYER_CUSTOM_IA_MASK_GERUDO:
    case PLAYER_CUSTOM_IA_MASK_SKULL:
    case PLAYER_CUSTOM_IA_MASK_SPOOKY:
    case PLAYER_CUSTOM_IA_MASK_ADULT:
        return;
    }
    /* If more custom items were to be added that go to this extent I would suggest a sPlayerItemActionInitFuncs array */
    itemAction = Player_ExtendedSwordActionToNative(itemAction);
    sPlayerItemActionInitFuncs[itemAction](play, player);
}

PATCH_CALL(0x80830A14, Player_SetCustomItemActionUpperFunc);
PATCH_CALL(0x808488B4, Player_SetCustomItemActionUpperFunc);
PATCH_CALL(0x80848B10, Player_SetCustomItemActionUpperFunc);
PATCH_CALL(0x8082F914, Player_RunCustomItemActionInitFunc); /* this was not a function but it's ok */

PlayerMeleeWeapon
Player_CustomMeleeWeaponFromIA(s32 itemAction)
{
    PlayerMeleeWeapon weapon;

    weapon = GET_MELEE_WEAPON_FROM_IA(Player_ExtendedSwordActionToNative(itemAction));

    if (((weapon > PLAYER_MELEEWEAPON_NONE) && (weapon < PLAYER_MELEEWEAPON_MAX)) || weapon == PLAYER_MELEEWEAPON_HAMMER)
        return weapon;

    return PLAYER_MELEEWEAPON_NONE;
}

PATCH_FUNC(0x80124168, Player_CustomMeleeWeaponFromIA);

void Player_GetCustomSwordLength(PlayState* play, Player* player) {
    Vec3f* D_801C0994 = (Vec3f*)0x801C0994;
    f32* sMeleeWeaponLengths = (f32*)0x801C0D78;
    PlayerMeleeWeapon (*Player_GetMeleeWeaponHeld)(Player* this) = (void*)0x80124190;

    if (player->itemAction == PLAYER_CUSTOM_IA_HAMMER) {
        D_801C0994->x = 2500.0f;
        return;
    }

    if (player->itemAction == PLAYER_IA_DEKU_STICK)
    {
        D_801C0994->x = player->unk_B0C * 5000.0f;
        return;
    }

    if (player->transformation == MM_PLAYER_FORM_HUMAN)
    {
        switch (player->heldItemAction)
        {
            case PLAYER_CUSTOM_IA_SWORD_MASTER:
                D_801C0994->x = 4000.0f;
                return;

            case PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE:
                D_801C0994->x =
                    MmSword_GetGiantsKnifeHealth()
                        ? 5500.0f
                        : 1500.0f;
                return;

            case PLAYER_CUSTOM_IA_SWORD_BIGGORON:
                D_801C0994->x = 5500.0f;
                return;

            default:
                break;
        }
    }

    D_801C0994->x = sMeleeWeaponLengths[Player_GetMeleeWeaponHeld(player)];
}

static MeleeWeaponDamageInfo megatonHammerDmgInfo =
    { DMG_GORON_PUNCH, 2, 4, 2, 4 };
static MeleeWeaponDamageInfo sMasterSwordDmgInfo =
    { DMG_SWORD, 4, 8, 2, 4 };
static MeleeWeaponDamageInfo sBiggoronSwordDmgInfo =
    { DMG_SWORD, 4, 8, 4, 8 };
static MeleeWeaponDamageInfo sBrokenGiantsKnifeDmgInfo =
    { DMG_SWORD, 4, 8, 1, 2 };

void Player_SetMeleeWeaponInfo(Player* this, PlayerMeleeWeaponAnimation meleeWeaponAnim) {
    MeleeWeaponDamageInfo* D_8085D09C = OverlayAddr(0x8085D09C);
    MeleeWeaponDamageInfo* dmgInfo = &D_8085D09C[0];
    PlayerMeleeWeapon (*Player_GetMeleeWeaponHeld)(Player* this) = (void*)0x80124190;
    void (*func_80833728)(Player* this, s32 index, u32 dmgFlags, s32 damage) = OverlayAddr(0x80833728);

    s32 strong;
    s32 human;
    s32 damage;

    if (this->actor.id == ACTOR_EN_TEST3) {
        /* Was Kafei originally intended to be able to punch? */
        meleeWeaponAnim = PLAYER_MWA_GORON_PUNCH_LEFT;
        this->meleeWeaponAnimation = -1;
        dmgInfo = &D_8085D09C[0];
    } else if (this->heldItemAction == PLAYER_CUSTOM_IA_HAMMER) {
        dmgInfo = &megatonHammerDmgInfo;
    } else if (this->transformation == MM_PLAYER_FORM_HUMAN) {
        switch (this->heldItemAction) {
        case PLAYER_CUSTOM_IA_SWORD_MASTER:
            dmgInfo = &sMasterSwordDmgInfo;
            break;

        case PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE:
            dmgInfo = MmSword_GetGiantsKnifeHealth()
                ? &sBiggoronSwordDmgInfo
                : &sBrokenGiantsKnifeDmgInfo;
            break;

        case PLAYER_CUSTOM_IA_SWORD_BIGGORON:
            dmgInfo = &sBiggoronSwordDmgInfo;
            break;

        default:
            dmgInfo = &D_8085D09C[Player_GetMeleeWeaponHeld(this)];
            break;
        }
    } else {
        dmgInfo = &D_8085D09C[
            this->transformation == MM_PLAYER_FORM_GORON
                ? PLAYER_MELEEWEAPON_NONE
                : Player_GetMeleeWeaponHeld(this)
        ];
    }

    human = this->transformation == MM_PLAYER_FORM_HUMAN;
    strong =
        meleeWeaponAnim >= PLAYER_MWA_FLIPSLASH_START &&
        meleeWeaponAnim <= PLAYER_MWA_ZORA_JUMPKICK_FINISH;

    damage = strong
        ? (human ? dmgInfo->dmgHumanStrong : dmgInfo->dmgTransformedStrong)
        : (human ? dmgInfo->dmgHumanNormal : dmgInfo->dmgTransformedNormal);

    func_80833728(this, 0, dmgInfo->dmgFlags, damage);
    func_80833728(this, 1, dmgInfo->dmgFlags, damage);
    if (this->actor.id == ACTOR_PLAYER)
    {
        s32 spin = meleeWeaponAnim >= PLAYER_MWA_SPIN_ATTACK_1H &&
                   meleeWeaponAnim <= PLAYER_MWA_BIG_SPIN_2H;
        u32 sourceFlags = comboEnemyMeleeFlags(this, dmgInfo->dmgFlags, strong, spin);

        comboEnemyAttackRecord(&this->actor, &this->meleeWeaponQuads[0].elem, sourceFlags);
        comboEnemyAttackRecord(&this->actor, &this->meleeWeaponQuads[1].elem, sourceFlags);
    }
}

PATCH_FUNC(0x8083375C, Player_SetMeleeWeaponInfo)

s32 Player_HandleSwordDurability(PlayState* play, Player* player)
{
    u16 health;
    u16 maxDurability;
    s32 shared;

    if (player->heldItemAction == PLAYER_IA_SWORD_RAZOR)
        return 1;
    if (player->transformation != MM_PLAYER_FORM_HUMAN || player->heldItemAction != PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE)
        return 0;
    shared = Config_Flag(CFG_SHARED_GORON_SWORDS);
    maxDurability = shared ? gComboConfig.giantsKnifeDurabilityOot : gComboConfig.giantsKnifeDurabilityMm;
    if (maxDurability == 101)
        return 1;
    health = MmSword_GetGiantsKnifeHealth();
    if (health)
    {
        health--;
        MmSword_SetGiantsKnifeHealth(health);
        if (!health)
        {
            EffectSsStick_Spawn(play, &player->bodyPartsPos[PLAYER_BODYPART_RIGHT_HAND], player->actor.shape.rot.y + 0x8000);
            Player_PlaySfx(player, NA_SE_IT_MAJIN_SWORD_BROKEN);
            Interface_LoadItemIconImpl(play, EQUIP_SLOT_B);
        }
    }

    return 1;
}

PATCH_FUNC(0x8083FFEC, Player_HandleSwordDurability)

static Gfx sEffectSsStickCullBackDL[] = {gsSPSetGeometryMode(G_CULL_BACK),gsSPEndDisplayList()};

void EffectSsStick_Draw_Custom(PlayState* play, u32 index, EffectSs* this)
{
    Player* player = GET_PLAYER(play);
    void* obj = NULL;
    s32 drawSwordShard = player && player->heldItemAction == PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE;
    (void)index;
    if (drawSwordShard && !(obj = comboGetObject(CUSTOM_OBJECT_ID_EQ_BIGGORON_SWORD_BROKEN)))
        drawSwordShard = 0;

    OPEN_DISPS(play->state.gfxCtx);

    Matrix_Translate(this->pos.x, this->pos.y, this->pos.z, MTXMODE_NEW);

    if (drawSwordShard) {
        Matrix_Scale(0.01f, 0.01f, 0.01f, MTXMODE_APPLY);
        Matrix_RotateZYX(0, this->regs[1], play->gameplayFrames * 10000, MTXMODE_APPLY);
    } else {
        Matrix_Scale(0.01f, 0.0025f, 0.01f, MTXMODE_APPLY);
        Matrix_RotateZYX(0, this->regs[1], 0, MTXMODE_APPLY);
    }

    gSPMatrix(POLY_OPA_DISP++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

    Gfx_SetupDL25_Opa(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 0x0c, sEffectSsStickCullBackDL);

    if (drawSwordShard) {
        gSPSegment(POLY_OPA_DISP++, 0x0a, obj);
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_EQ_BIGGORON_SWORD_BROKEN_1);
    } else {
        gSPSegment(POLY_OPA_DISP++, 0x06, play->objectCtx.slots[this->regs[0]].segment);
        gSPDisplayList(POLY_OPA_DISP++, gDekuStickDL);
    }

    CLOSE_DISPS();
}

PATCH_FUNC(0x8097B924, EffectSsStick_Draw_Custom);

static AttackAnimInfo sHammerAttackAnimInfo[] = {
    /* PLAYER_MWA_HAMMER_FORWARD */
    { (PlayerAnimationHeader*)&gPlayerAnim_link_hammer_hit, (PlayerAnimationHeader*)&gPlayerAnim_link_hammer_hit_end, (PlayerAnimationHeader*)&gPlayerAnim_link_hammer_hit_endR, 3, 10 },
    /* PLAYER_MWA_HAMMER_SIDE */
    { (PlayerAnimationHeader*)&gPlayerAnim_link_hammer_side_hit, (PlayerAnimationHeader*)&gPlayerAnim_link_hammer_side_hit_end, (PlayerAnimationHeader*)&gPlayerAnim_link_hammer_side_hit_endR, 2, 11 },
};

AttackAnimInfo* Player_GetMeleeAttackAnimInfo(void* a0, Player* player, PlayerMeleeWeaponAnimation meleeWeaponAnim) {
    AttackAnimInfo* sMeleeAttackAnimInfo = OverlayAddr(0x8085cd30);
    if ((u32)meleeWeaponAnim >= PLAYER_MWA_MAX)
        meleeWeaponAnim = player->heldItemAction == PLAYER_CUSTOM_IA_HAMMER
            ? PLAYER_MWA_FORWARD_SLASH_2H : PLAYER_MWA_FORWARD_SLASH_1H;
    AttackAnimInfo* ret = &sMeleeAttackAnimInfo[meleeWeaponAnim];

    if (player->heldItemAction == PLAYER_CUSTOM_IA_HAMMER && meleeWeaponAnim < PLAYER_MWA_FLIPSLASH_START) {
        if (meleeWeaponAnim == PLAYER_MWA_RIGHT_SLASH_2H) {
            ret = &sHammerAttackAnimInfo[1];
        } else {
            ret = &sHammerAttackAnimInfo[0];
        }
    }

    return ret;
}

s32 Player_IsHoldingTwoHandedWeapon(Player* player)
{
    switch (player->heldItemAction)
    {
        case PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE:
        case PLAYER_CUSTOM_IA_SWORD_BIGGORON:
        case PLAYER_CUSTOM_IA_HAMMER:
            return 1;

        default:
            break;
    }

    return player->heldItemAction >= PLAYER_IA_SWORD_TWO_HANDED && player->heldItemAction <= PLAYER_IA_DEKU_STICK;
}

PATCH_FUNC(0x801241b4, Player_IsHoldingTwoHandedWeapon)

static s8 sHammerAttackAnims[] = {
    PLAYER_MWA_FORWARD_SLASH_1H,
    PLAYER_MWA_RIGHT_SLASH_1H,
    PLAYER_MWA_FORWARD_SLASH_1H,
    PLAYER_MWA_RIGHT_SLASH_1H,
};

void Player_SpecialMeleeWeaponAnim(Player* this, void* a1, PlayerMeleeWeaponAnimation* animation) {
    if (this->heldItemAction == PLAYER_CUSTOM_IA_HAMMER) {
        s32 direction = -1;
        if ((u32)this->unk_ADE < ARRAY_COUNT(this->unk_AE3))
            direction = this->unk_AE3[this->unk_ADE];

        if ((u32)direction < ARRAY_COUNT(sHammerAttackAnims))
            *animation = sHammerAttackAnims[direction];
        else
            *animation = PLAYER_MWA_FORWARD_SLASH_1H;
        /* no combo and no lunge */
        this->unk_ADD = 0;
        this->stateFlags2 &= ~(1 << 30);
    } else if (this->heldItemAction == PLAYER_IA_DEKU_STICK) {
        *animation = PLAYER_MWA_FORWARD_SLASH_1H;
    }
}

s32 Player_CanQuickspin(Player* this) {
    s8 sp3C[4];
    s8* iter;
    s8* iter2;
    s8 temp1;
    s8 temp2;
    s32 i;

    if (this->heldItemAction == PLAYER_IA_DEKU_STICK || this->heldItemAction == PLAYER_CUSTOM_IA_HAMMER ||
    (this->heldItemAction == PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE && MmSword_GetGiantsKnifeHealth() == 0))
    {
        return 0;
    }

    iter = &this->unk_ADF[0];
    iter2 = &sp3C[0];
    for (i = 0; i < 4; i++, iter++, iter2++) {
        if ((*iter2 = *iter) < 0) {
            return 0;
        }
        *iter2 *= 2;
    }

    temp1 = sp3C[0] - sp3C[1];
    if (ABS_ALT(temp1) < 10) {
        return 0;
    }

    iter2 = &sp3C[1];
    for (i = 1; i < 3; i++, iter2++) {
        temp2 = *iter2 - *(iter2 + 1);
        if ((ABS_ALT(temp2) < 10) || (temp2 * temp1 < 0)) {
            return 0;
        }
    }

    return 1;
}

PATCH_FUNC(0x808333CC, Player_CanQuickspin)

PlayerMeleeWeapon Player_GetMeleeWeaponHeldForCharge(Player* player)
{
    PlayerMeleeWeapon (*Player_GetMeleeWeaponHeld)(Player*) = (void*)0x80124190;
    if (player->heldItemAction == PLAYER_CUSTOM_IA_HAMMER || (player->heldItemAction == PLAYER_CUSTOM_IA_SWORD_GIANTS_KNIFE && MmSword_GetGiantsKnifeHealth() == 0))
        return PLAYER_MELEEWEAPON_NONE;
    return Player_GetMeleeWeaponHeld(player);
}

PATCH_CALL(0x8083A5C4, Player_GetMeleeWeaponHeldForCharge);

Actor* Player_FindGrottoNearPos(PlayState* play, Vec3f* refPos, f32 distanceXZ, f32 distanceY) {
    Actor* actor = play->actorCtx.actors[ACTORCAT_ITEMACTION].first;

    while (actor != NULL) {
        if (ACTOR_DOOR_ANA != actor->id) {
            actor = actor->next;
            continue;
        }

        if (VectDist(refPos, &actor->world.pos) <= distanceXZ && fabsf(refPos->y - actor->world.pos.y) <= distanceY) {
            return actor;
        }

        actor = actor->next;
    }

    return NULL;
}

/* This function hits all of the active colliders for all of the HakuginPost actors */
/* This seems bad, but because these actors have a somewhat deranged check to make sure you're in front and facing it, I think this is okay. */
void Player_HammerBonkHakuginPost(BgHakuginPost* hakuginPost) {
    BgHakuginPostUnkStruct* hakuginPostCrazyStruct = actorAddr(ACTOR_BG_HAKUGIN_POST, 0x80a9e028);
    ColliderCylinder* collider;
    s32 i;

    for (i = 0; i < hakuginPostCrazyStruct->count; i++) {
        collider = hakuginPostCrazyStruct->unk_0000[i].collider;

        /* Force hit one of the Hakugin_Post colliders belonging to the one you just smacked with a hammer */
        if (collider != NULL) {
            collider->base.acFlags |= AC_HIT;
        }
    }
}

s32 Player_CollideMeleeWithWall(PlayState* play, Player* this) {
    void (*func_808400CC)(PlayState* play, Player* this) = OverlayAddr(0x808400CC);
    void (*func_80840094)(PlayState* play, Player* this) = OverlayAddr(0x80840094);
    void (*Player_RequestRumble)(PlayState* play, Player* this, s32 sourceIntensity, s32 decayTimer, s32 decayStep, s32 distSq) = OverlayAddr(0x8082df48);
    u8 (*func_8083FF30)(PlayState* play, Player* this) = OverlayAddr(0x8083FF30);
    u8 (*func_8083FFEC)(PlayState* play, Player* this) = OverlayAddr(0x8083FFEC);
    void (*func_80833B18)(PlayState* play, Player* this, s32 arg2, f32 speed, f32 velocityY, s16 arg5, s32 invincibilityTimer) = OverlayAddr(0x80833B18);
    void (*func_8082DF2C)(PlayState* play) = OverlayAddr(0x8082DF2C);
    void (*Player_RequestQuakeAndRumble)(PlayState* play, Player* this, u16 sfxId) = OverlayAddr(0x8083fe90);

    if (this->meleeWeaponState >= 1) {
        s32 temp_v0_3;

        if (this->meleeWeaponAnimation < PLAYER_MWA_SPIN_ATTACK_1H) {
            if (!(this->meleeWeaponQuads[0].base.atFlags & AT_BOUNCED) &&
                !(this->meleeWeaponQuads[1].base.atFlags & AT_BOUNCED)) {
                if (this->skelAnime.curFrame >= 2.0f) {
                    CollisionPoly* poly;
                    s32 bgId;
                    Vec3f spC8;
                    Vec3f pos;
                    Vec3f spB0;
                    Vec3f* var_a1;
                    Vec3f* temp_a0 = &this->meleeWeaponInfo[0].tip;
                    f32 var_fv1;

                    if (this->linearVelocity >= 0.0f) {
                        var_a1 = &this->meleeWeaponInfo[0].base;
                        if ((this->transformation == MM_PLAYER_FORM_GORON) || (this->actor.id == ACTOR_EN_TEST3)) {
                            var_a1 = &this->unk_AF0[1];
                        }

                        var_fv1 = Math_Vec3f_DistXYZAndStoreDiff(temp_a0, var_a1, &spB0);
                        if (var_fv1 != 0.0f) {
                            var_fv1 = (var_fv1 + 10.0f) / var_fv1;
                        }

                        spC8.x = temp_a0->x + (spB0.x * var_fv1);
                        spC8.y = temp_a0->y + (spB0.y * var_fv1);
                        spC8.z = temp_a0->z + (spB0.z * var_fv1);
                        if (BgCheck_EntityLineTest2(&play->colCtx, &spC8, temp_a0, &pos, &poly, 1, 0, 0, 1, &bgId,
                                                    &this->actor)) {
                            if (!SurfaceType_IsIgnoredByEntities(&play->colCtx, poly, bgId) &&
                                (SurfaceType_GetFloorType(&play->colCtx, poly, bgId) != FLOOR_TYPE_6) &&
                                !func_800B90AC(play, &this->actor, poly, bgId, &pos)) {
                                if (this->transformation == MM_PLAYER_FORM_GORON || this->heldItemAction == PLAYER_CUSTOM_IA_HAMMER) { // for hammer
                                    MtxF sp64;
                                    Vec3s actorRot;
                                    DynaPolyActor* temp_v0;

                                    func_8082DF2C(play);
                                    Player_RequestQuakeAndRumble(play, this, NA_SE_IT_HAMMER_HIT);
                                    if (this->transformation == MM_PLAYER_FORM_GORON) {
                                        Actor_SetPlayerImpact(play, PLAYER_IMPACT_GORON_GROUND_POUND, 2, 100.0f,
                                                              &this->actor.world.pos);
                                        func_800C0094(poly, pos.x, pos.y, pos.z, &sp64);
                                        Matrix_MtxFToYXZRot(&sp64, &actorRot, 1);
                                        Actor_Spawn(&play->actorCtx, play, ACTOR_EN_TEST, pos.x, pos.y, pos.z,
                                                    actorRot.x, actorRot.y, actorRot.z, 500);
                                    }

                                    if (this->heldItemAction == PLAYER_CUSTOM_IA_HAMMER) {
                                        Actor_SetPlayerImpact(play, PLAYER_IMPACT_GORON_GROUND_POUND, 2, 100.0f, &this->actor.world.pos);
                                    }

                                    /*
                                        This statement despite normally only being accessible checks for the goron form a couple more times.
                                        Probably intended for before the Hammer was removed. This piece right here does not check the form and
                                        may also have been intended for the Hammer, but this is not in OoT so I blocked it off anyway.
                                        When enabled it just makes the hammer hit dynapoly objects multiple times.
                                    */
                                    if (bgId != BGCHECK_SCENE) {
                                        temp_v0 = DynaPoly_GetActor(&play->colCtx, bgId);

                                        if (this->heldItemAction != PLAYER_CUSTOM_IA_HAMMER) {
                                            if (((this->meleeWeaponQuads[0].base.atFlags & AT_HIT) &&
                                                (&temp_v0->actor == this->meleeWeaponQuads[0].base.at)) ||
                                                ((this->meleeWeaponQuads[1].base.atFlags & AT_HIT) &&
                                                (&temp_v0->actor == this->meleeWeaponQuads[1].base.at))) {
                                                return 0;
                                            }
                                        } else if (temp_v0 != NULL) { /* hammer versus dynapoly object */
                                            if (temp_v0->actor.id == ACTOR_BG_HAKUGIN_POST) { /* inactive snowhead temple ice pillar */
                                                Player_HammerBonkHakuginPost((BgHakuginPost*)temp_v0);
                                            }
                                        }
                                    }

                                    func_808400CC(play, this);
                                    if (this->transformation != MM_PLAYER_FORM_GORON) {
                                        return 1;
                                    }
                                    return 0;
                                }

                                if (this->linearVelocity >= 0.0f) {
                                    SurfaceMaterial surfaceMaterial =
                                        SurfaceType_GetMaterial(&play->colCtx, poly, bgId);

                                    if (surfaceMaterial == SURFACE_MATERIAL_WOOD) {
                                        CollisionCheck_SpawnShieldParticlesWood(play, &pos, &this->actor.projectedPos);
                                    } else {
                                        pos.x += 8.0f * COLPOLY_GET_NORMAL(poly->normal.x);
                                        pos.y += 8.0f * COLPOLY_GET_NORMAL(poly->normal.y);
                                        pos.x += 8.0f * COLPOLY_GET_NORMAL(poly->normal.z);
                                        CollisionCheck_SpawnShieldParticles(play, &pos);

                                        if (surfaceMaterial == SURFACE_MATERIAL_DIRT_SOFT) {
                                            Player_PlaySfx(this, NA_SE_IT_WALL_HIT_SOFT);
                                        } else {
                                            Player_PlaySfx(this, NA_SE_IT_WALL_HIT_HARD);
                                        }
                                    }

                                    func_80840094(play, this);
                                    Player_RequestRumble(play, this, 180, 20, 100, SQ(0));
                                    this->linearVelocity = -14.0f;
                                }
                            }
                        }
                    }
                }
            } else {
                func_808400CC(play, this);
                func_8082DF2C(play);
                return 1;
            }
        }

        temp_v0_3 = (this->meleeWeaponQuads[0].base.atFlags & AT_HIT) != 0;
        if (temp_v0_3 || (this->meleeWeaponQuads[1].base.atFlags & AT_HIT)) {
            if ((this->meleeWeaponAnimation < PLAYER_MWA_SPIN_ATTACK_1H) &&
                (this->transformation != MM_PLAYER_FORM_GORON)) {
                Actor* temp_v1 = this->meleeWeaponQuads[temp_v0_3 ? 0 : 1].base.at;

                if ((temp_v1 != NULL) && (temp_v1->id != ACTOR_EN_KANBAN)) {
                    func_8082DF2C(play);
                }
            }

            if (!func_8083FF30(play, this)) {
                func_8083FFEC(play, this);
                if (this->actor.colChkInfo.atHitEffect == 1) {
                    this->actor.colChkInfo.damage = 8;
                    func_80833B18(play, this, 4, 0.0f, 0.0f, this->actor.shape.rot.y, 20);
                    return 1;
                }
            }
        }
    }

    return 0;
}

void Player_HammerShockwaveCheck(PlayState* play, Player* this) {
    /* Can be moved */
    void (*Player_RequestQuakeAndRumble)(PlayState* play, Player* this, u16 sfxId) = OverlayAddr(0x8083fe90);
    f32 (*func_80835CD8)(PlayState* play, Player* this, Vec3f* arg2, Vec3f* pos, CollisionPoly** outPoly, s32* outBgId) = OverlayAddr(0x80835CD8);
    s32 (*func_80832754)(Player* this, s32 arg1) = OverlayAddr(0x80832754);

    if (!PlayerAnimation_OnFrame(&this->skelAnime, this->skelAnime.endFrame) && this->heldItemAction == PLAYER_CUSTOM_IA_HAMMER) { // OoT floor bonk function, originally somewhere else completely
        if ((this->meleeWeaponAnimation == PLAYER_MWA_FORWARD_SLASH_2H) ||
            (this->meleeWeaponAnimation == PLAYER_MWA_JUMPSLASH_FINISH)) {
            static Vec3f sShockwaveOffset = { 0.0f, 40.0f, 45.0f };
            static Vec3f zeroVec = { 0.0f, 0.0f, 0.0f };
            Actor* nearbyGrotto = NULL;
            Vec3f shockwavePos;
            f32 sp2C;
            CollisionPoly* poly;
            s32 bgId;

            shockwavePos.y = func_80835CD8(play, this, &sShockwaveOffset, &shockwavePos, &poly, &bgId); // OoT uses a wrapper for this function that discards the poly and bgId. MM has this too at 0x80835D2C, but I need those for the goron switch check.
            sp2C = this->actor.world.pos.y - shockwavePos.y;

            Math_ScaledStepToS(&this->actor.focus.rot.x, Math_Atan2S_XY(45.0f, sp2C), 800);
            func_80832754(this, 1);

            if ((((this->meleeWeaponAnimation == PLAYER_MWA_FORWARD_SLASH_2H) &&
                PlayerAnimation_OnFrame(&this->skelAnime, 7.0f)) ||
                ((this->meleeWeaponAnimation == PLAYER_MWA_JUMPSLASH_FINISH) &&
                PlayerAnimation_OnFrame(&this->skelAnime, 2.0f))) &&
                (sp2C > -40.0f) && (sp2C < 40.0f)) {
                //func_80842A28(play, this);
                Player_RequestQuakeAndRumble(play, this, NA_SE_IT_HAMMER_HIT);
                EffectSsBlast_SpawnWhiteShockwave(play, &shockwavePos, &zeroVec, &zeroVec);
                Actor_SetPlayerImpact(play, PLAYER_IMPACT_GORON_GROUND_POUND, 2, 100.0f, &this->actor.world.pos);
                play->actorCtx.unk2 = 4; /* flips some things over like tektites and snappers */

                /* Somewhat unusual solution to flipping the goron switch without the pound damage type. */
                if (bgId != BGCHECK_SCENE) {
                    DynaPolyActor* dynaActor = DynaPoly_GetActor(&play->colCtx, bgId);

                    if (dynaActor != NULL && dynaActor->actor.id == ACTOR_BG_HAKUGIN_SWITCH) {
                        /* the cylinder collider for Bg_Hakugin_Switch is at Actor + 0x15C.
                            the purpose of this is to be able to press it with the hammer without there being a damage type for it. */
                        ColliderCylinder* hakuginSwitchCyl = (ColliderCylinder*)((void*)dynaActor + 0x15C);
                        hakuginSwitchCyl->base.acFlags |= AC_HIT;
                    }
                }

                /* Somewhat unusual solution to opening bomb grottos with the Hammer. Alternative option is to make the grotto bomb collider detect goron punch, but ignore it if you are not a human */
                if ((nearbyGrotto = Player_FindGrottoNearPos(play, &shockwavePos, 50.0f, 10.0f)) != NULL) {
                    u8 isBombGrotto = ((nearbyGrotto->params & 0x300) == 0x200);
                    if (isBombGrotto) {
                        ColliderCylinder* bombCollider = ((void*)nearbyGrotto + 0x144); /* collider is only checked if grotto is closed */
                        bombCollider->base.acFlags |= AC_HIT;
                    }

                }
            }
        }
    }
}

PATCH_FUNC(0x808401F4, Player_CollideMeleeWithWall)

void Player_RumbleAgony(void)
{
    if (Config_Flag(CFG_MM_STONE_OF_AGONY) && !gMmExtraFlags3.stoneAgony)
        return;

    Interface_AgonyIconTick();
    Rumble_Request(0, 120, 20, 10);
}

s32 Player_ShowItem(PlayState* play, Player* this, PlayerAnimationHeader* anim)
{
    if (this->exchangeItemAction == PLAYER_CUSTOM_IA_BOTTLE_RUTO_LETTER)
    {
        this->csId = play->playerCsIds[2]; /* PLAYER_CS_ID_ITEM_BOTTLE */
        PlayerAnimation_PlayOnce(play, &this->skelAnime, (PlayerAnimationHeader*)0x0400d4e0); /* &gPlayerAnim_link_bottle_read */
    }
    else
    {
        PlayerAnimation_PlayOnce(play, &this->skelAnime, anim);
    }
    return 1;
}

PATCH_CALL(0x80838eb0, Player_ShowItem)

static void rutoLetterMessage(PlayState* play)
{
    char* b;

    b = &play->msgCtx.font.textBuffer.schar[0];

    comboTextAppendHeader(&b);

    comboTextAppendStr(&b, "...Huh?" TEXT_BB);
    comboTextAppendStr(&b, "It looks like there is something" TEXT_NL);
    comboTextAppendStr(&b, "already inside this bottle." TEXT_NL "It's a " TEXT_COLOR_RED "letter");
    comboTextAppendClearColor(&b);
    comboTextAppendStr(&b, ":" TEXT_BB);
    comboTextAppendStr(&b, TEXT_SPACE("\x03") "\"" TEXT_COLOR_PINK "Help me." TEXT_NL);
    comboTextAppendStr(&b, TEXT_SPACE("\x03") "I'm waiting for you inside" TEXT_NL);
    comboTextAppendStr(&b, TEXT_SPACE("\x03") TEXT_COLOR_YELLOW "Lord Jabu-Jabu's" TEXT_COLOR_PINK " belly." TEXT_NL);
    comboTextAppendClearColor(&b);
    comboTextAppendStr(&b, TEXT_SPACE("\x06") "--" TEXT_COLOR_YELLOW "Ruto");
    comboTextAppendStr(&b, TEXT_BB);
    comboTextAppendStr(&b, TEXT_SPACE("\x03") TEXT_COLOR_PINK "PS: Don't tell my father!" TEXT_NL);
    comboTextAppendStr(&b, TEXT_SPACE("\x03") TEXT_COLOR_PINK "PPS: Don't flush this letter!");
    comboTextAppendClearColor(&b);
    comboTextAppendStr(&b, "\"" TEXT_FAST_END TEXT_END);
}

void Player_StartExchangeItemTextbox(PlayState* play, u16 textId, Player* player)
{
    PlayerDisplayTextBox(play, textId, player);

    switch (textId)
    {
    case 0xfe:
        if (player->exchangeItemAction == PLAYER_CUSTOM_IA_BOTTLE_RUTO_LETTER)
        {
            rutoLetterMessage(play);
        }
        break;
    }
}

PATCH_CALL(0x80853b80, Player_StartExchangeItemTextbox)

u8 Player_AfterItemExchange(MessageContext* msgCtx)
{
    PlayState* play = gPlay;
    Player* player = GET_PLAYER(play);
    u8 result = Message_GetState(msgCtx);

    if (result == TEXT_STATE_CLOSING && player->exchangeItemAction == PLAYER_CUSTOM_IA_BOTTLE_RUTO_LETTER)
    {
        Player_StopCutscene Player_StopCutscene;
        Player_StopCutscene = OverlayAddr(0x80838760);
        Player_StopCutscene(player);

        player->drawGiId = 0;
        player->actor.flags &= ~ACTOR_FLAG_TALK;
        player->unk_B5E = 10;

        PlayerAnimation_PlayOnce(play, &player->skelAnime, (PlayerAnimationHeader*)0x0400d4e8); /* & gPlayerAnim_link_bottle_read_end */
        player->av2.actionVar2 = -1;

        return 0;
    }

    return result;
}

PATCH_CALL(0x80853b94, Player_AfterItemExchange)

typedef void (*Player_func_80839E74)(Player*, PlayState*);

s32 Player_ItemExchangeAnimate(PlayState* play, SkelAnime* skelAnime)
{
    if (PlayerAnimation_Update(play, skelAnime))
    {
        Player* player = GET_PLAYER(play);
        if (player->av2.actionVar2 < 0)
        {
            Player_func_80839E74 Player_func_80839E74;
            Player_func_80839E74 = OverlayAddr(0x80839E74);
            Player_func_80839E74(player, play);
            return 0;
        }
        return 1;
    }
    return 0;
}

PATCH_CALL(0x80853a9c, Player_ItemExchangeAnimate)

void Player_ExitTelescopeER(void)
{
    gPlay->nextEntrance = gSaveContext.respawn[RESPAWN_MODE_DOWN].entrance;
    gPlay->transitionTrigger = TRANS_TRIGGER_START;
    gIsEntranceOverride = 1;
}

s32 Player_ShouldSetCsAction(PlayState *play, Actor *csActor, u8 csAction)
{
    s32 shouldSetCsAction = true;
    if (!play || !csActor)
        return shouldSetCsAction;

    switch (csActor->id)
    {
    case ACTOR_EN_BIGOKUTA:
        shouldSetCsAction = false;
    default:
        break;
    }

    return shouldSetCsAction;
}

s32 Player_SetCsActionHook(PlayState *play, Actor *csActor, u8 csAction)
{
    if (!Player_ShouldSetCsAction(play, csActor, csAction))
        return false;
    return _Player_SetCsAction(play, csActor, csAction);
}
