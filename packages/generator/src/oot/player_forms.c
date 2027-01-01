#include <combo/oot/form.h>
#include <combo/oot/player_action.h>
#include <combo/oot_gameplay_memory.h>
#include <combo/dma.h>
#include <combo/dpad.h>
#include <combo/oot/form_combat.h>
#include <combo/custom_animations.h>
#include <combo/item.h>
#include <combo/mask.h>
#include <combo/custom.h>
#include <combo/player.h>
#include <combo/magic.h>
#include <combo/enemy.h>

typedef struct
{
    u16 object;
    u32 skeleton;
    u16 eyes;
    u16 mouth;
    u16 config;
} FormModel;

static const FormModel kModels[] = {
    { 0x154, 0xba24, 0, 0, CFG_OOT_TRANSFORM_DEKU },
    { 0x14c, 0x17a84, 0, 0, CFG_OOT_TRANSFORM_GORON },
    { 0x14d, 0x12c34, 0, 0x4000, CFG_OOT_TRANSFORM_ZORA },
    { 0x010, 0xd878, 0x9708, 0xa908, CFG_OOT_TRANSFORM_FIERCE_DEITY },
};

typedef const ComboImportedPlayerAnimationHeader* FormAnim;

typedef struct
{
    ALIGNED(16) ComboImportedPlayerAnimationHeader interactions[15];
    ALIGNED(16) s16 boots[2][18];
    ALIGNED(16) u8 ageProperties[0xd4];
    ALIGNED(16) Vec3s pose[23];
} FormSharedState;

_Static_assert(sizeof(FormSharedState) == OOT_FORM_SHARED_BYTES, "Form shared memory");
#define FORM_STATE ((FormSharedState*)(OOT_GAMEPLAY_CUSTOM_BASE - OOT_FORM_SHARED_BYTES))

static u8 sTarget;
static u8 sTransformFrame;
static u8 sFastHold;
static u8 sFastGroundMove;
static u8 sFlash;
static u8 sRecovery;
static u8 sTransformSkipRequested;
static u8 sRemovedMask;
OotFormWaterReturn gOotFormWaterReturn;
u8 gOotFormRemainingHops;
u8 gOotFormWaterHopActive;
u8 gOotFormZoraSink;
static FormGoronRollState sGoronRoll;
static FormZoraSwimState sZoraSwim;
static ActorShadowFunc sRollShadowDraw;
static f32 sRollShadowScale;
static const ComboImportedPlayerAnimationHeader* sAnimation;
static FormInstrumentState sInstrument;
static FormCombatActor* sDrawCombat;
static u8 sHideModel;
static u16 sDrawAppearance;
static void (*sDrawAppendage)(PlayState*, int, Player*, FormAnim, const FormInstrumentState*);
static void* sNativeAgeProperties;
s32 SurfaceType_GetMaterial(CollisionContext*, CollisionPoly*, s32);
static const Gfx kFormCull[] = {
    gsSPSetGeometryMode(G_CULL_BACK), gsSPEndDisplayList(),
    gsSPEndDisplayList(), gsSPEndDisplayList(),
};

void OotForm_PlaySfx(Player* player, u16 source)
{
    u16 target;
    if (comboEnemySfxId(source, &target))
        Player_PlaySfx(player, target);
}

u8 OotPlayerForm(void)
{
    unsigned form = gCustomSave.playerForm;
    return form > 0 && form <= ARRAY_COUNT(kModels) ? ITEM_OOT_FORM_DEKU + form - 1 : ITEM_NONE;
}

static void formSetPlayerOnTop(DynaPolyActor* floor)
{
    if ((floor->actor.id == ACTOR_OBJ_SWITCH || floor->actor.id == ACTOR_BG_BDAN_SWITCH) &&
        OotPlayerForm() == ITEM_OOT_FORM_DEKU)
        return;
    floor->interactFlags |= DYNA_INTERACT_PLAYER_ON_TOP;
}
PATCH_CALL(0x800352d0, formSetPlayerOnTop);

u32 Player_GetCrawlspaceWallFlags(u32 wallFlags)
{
    u8 form = OotPlayerForm();
    if (form == ITEM_OOT_FORM_DEKU || (form == ITEM_NONE && gSave.age == AGE_CHILD))
        return wallFlags;
    return 0;
}

int OotForm_MaskAllowed(PlayState* play, u8 item)
{
    unsigned index = item - ITEM_OOT_FORM_DEKU;
    if (!gOotFormBank || index >= ARRAY_COUNT(kModels) || !Config_Flag(kModels[index].config))
        return 0;
    return item != ITEM_OOT_FORM_FIERCE_DEITY || comboFierceDeitySceneAllowed(play->sceneId);
}

static int isSwimmingMask(u8 item)
{
    return item == ITEM_OOT_FORM_ZORA || item == ITEM_OOT_FORM_FIERCE_DEITY;
}

int OotForm_CanUseCButtonMaskInWater(PlayState* play, u8 item)
{
    return isSwimmingMask(item) && !play->interfaceCtx.restrictions.all && OotForm_MaskAllowed(play, item);
}

void Actor_Destroy(Actor*, PlayState*);

static void interruptCombat(FormCombatActor* combat, PlayState* play, Player* player)
{
    gOotFormAimCamera = NULL;
    if (combat && combat->input)
        combat->input(&combat->actor, play, player, NULL);
}

static int formMovementBlocked(Player* player)
{
    return player->csAction || player->rideActor || OotForm_IsClimbing(player) ||
        (player->stateFlags1 & (PLAYER_ACTOR_STATE_CUTSCENE_FROZEN | PLAYER_ACTOR_STATE_CLIMB |
         PLAYER_STATE1_TALKING | PLAYER_STATE1_DEAD | PLAYER_STATE1_26 | PLAYER_ACTOR_STATE_GET_ITEM)) ||
        (player->stateFlags2 & (PLAYER_STATE2_GRABBED | PLAYER_STATE2_USING_OCARINA | PLAYER_STATE2_CRAWLING));
}

int OotForm_DeitySwordInHand(Player* player)
{
    return !formMovementBlocked(player) && !sTransformFrame && !sRecovery && !sInstrument.instrumentFrame &&
        !player->actor.parent && !(player->stateFlags1 & (PLAYER_STATE1_ACTOR_CARRY | PLAYER_ACTOR_STATE_TRANSITION |
                                                         PLAYER_ACTOR_STATE_FROZEN)) &&
        player->heldItemAction == PLAYER_IA_NONE;
}

extern u8 gPlayerAnim_link_swimer_swim_wait[];
extern u8 gPlayerAnim_link_normal_fall_wait[];

static int isGroundMovementAction(Player* player)
{
    u32 action = (u32)player->actionFunc - (u32)OverlayAddr(0x8083e4d4);
    return action <= 0x808405c8 - 0x8083e4d4;
}

static int isBombHovering(Player* player)
{
    return player->meleeWeaponState && isGroundMovementAction(player);
}

void OotForm_SetNow(PlayState* play, Player* player, u8 item)
{
    int refreshIdle = !sTransformFrame && !(player->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
        ((player->stateFlags2 & PLAYER_STATE2_IDLE_FIDGET) ||
         player->skelAnime.animation == Player_GetIdleAnimOoT(player));

    if (gOotMovementCamera)
    {
        if (gOotMovementCamera == GET_ACTIVE_CAM(play))
            gOotMovementCamera->animState = 0;
        gOotMovementCamera = NULL;
        gOotMovementCameraUpdate = NULL;
        gOotMovementCameraData = NULL;
        gOotMovementEye = NULL;
        gOotTravelAngle = NULL;
    }
    FormCombatActor* outgoing = OotForm_CombatActor(play);
    interruptCombat(outgoing, play, player);
    if (outgoing && outgoing->actor.params != item)
    {
        Actor_Kill(&outgoing->actor);
        Actor_Destroy(&outgoing->actor, play);
    }
    if (OotPlayerForm() == ITEM_OOT_FORM_FIERCE_DEITY && item != ITEM_OOT_FORM_FIERCE_DEITY)
        player->actor.shape.yOffset = 0.f;
    gCustomSave.playerForm = item == ITEM_NONE ? 0 : item - ITEM_OOT_FORM_DEKU + 1;
    if (item == ITEM_OOT_FORM_DEKU)
        player->actor.flags &= ~ACTOR_FLAG_CAN_PRESS_SWITCHES;
    else
        player->actor.flags |= ACTOR_FLAG_CAN_PRESS_SWITCHES;
    player->mask = 0;
    gOotFormRemainingHops = 5;
    gOotFormWaterHopActive = 0;
    sGoronRoll.speed = sGoronRoll.squashVelocity = 0.f;
    sGoronRoll.rolling = gOotFormZoraSink = sGoronRoll.spikeCharge = sGoronRoll.spikes = 0;
    sInstrument.closing = sInstrument.instrumentFrame = 0;
    memset(&sZoraSwim, 0, sizeof(sZoraSwim));
    sGoronRoll.curlFrame = 0;
    sAnimation = NULL;
    if (sNativeAgeProperties)
        player->ageProperties = sNativeAgeProperties;
    void (*initItemAction)(PlayState*, Player*, s8) = OverlayAddr(0x80831a04);
    player->stateFlags1 &= ~(PLAYER_STATE1_3 | PLAYER_STATE1_USING_BOOMERANG);
    initItemAction(play, player, PLAYER_IA_NONE);
    player->heldItemId = ITEM_NONE;
    void (*resetUpperAction)(PlayState*, Player*) = OverlayAddr(0x808326a0);
    resetUpperAction(play, player);
    UpdateEquipment(play, player);
    if (item == ITEM_OOT_FORM_FIERCE_DEITY && OotForm_DeitySwordInHand(player))
        player->modelAnimType = 3;
    if (sFastHold && item != ITEM_OOT_FORM_DEKU && (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER))
    {
        LinkAnimationHeader* swim = item == ITEM_OOT_FORM_ZORA ?
            (LinkAnimationHeader*)&gPlayerAnim_form_zora_swim_wait : (LinkAnimationHeader*)gPlayerAnim_link_swimer_swim_wait;
        Player_SetupActionOoT(play, player, OverlayAddr(0x8084b6c8), 0);
        LinkAnimation_Change(play, &player->skelAnime, swim, 1.f, 0.f, 0.f, ANIMMODE_LOOP, 0.f);
    }
    else if (sFastHold && !(player->actor.bgCheckFlags & (BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH)) &&
             !isBombHovering(player))
    {
        Player_SetupActionOoT(play, player, OverlayAddr(0x808421c8), 1);
        LinkAnimation_Change(play, &player->skelAnime, (LinkAnimationHeader*)gPlayerAnim_link_normal_fall_wait,
            1.f, 0.f, 0.f, ANIMMODE_LOOP, 0.f);
    }
    else if (sFastHold && sFastGroundMove && player->speedXZ != 0.f)
    {
        if (player->actionFunc == Player_GetIdleActionOoT() || ((u32)player->skelAnime.animation >> 24) != 4)
        {
            void (*setupRun)(Player*, PlayState*) = OverlayAddr(0x8083a908);
            setupRun(player, play);
            LinkAnimation_Change(play, &player->skelAnime, player->skelAnime.animation,
                1.f, 0.f, 0.f, ANIMMODE_LOOP, 0.f);
        }
    }
    else if (sFastHold || refreshIdle)
    {
        if (sFastHold)
            Player_SetupActionOoT(play, player, Player_GetIdleActionOoT(), 1);
        player->stateFlags2 &= ~PLAYER_STATE2_IDLE_FIDGET;
        LinkAnimation_PlayOnce(play, &player->skelAnime, Player_GetIdleAnimOoT(player));
    }
    Actor_SetScale(&player->actor, item == ITEM_OOT_FORM_FIERCE_DEITY ? 0.015f : 0.01f);
    if (item != ITEM_NONE)
    {
        u32 offset = (item - ITEM_OOT_FORM_DEKU) * 0x180;
        memcpy(FORM_STATE->ageProperties, player->ageProperties, sizeof(FORM_STATE->ageProperties));
        comboDmaLoadFilePartial(FORM_STATE->ageProperties, CUSTOM_FORM_INTERACTIONS_VROM, offset, 0x92);
        comboDmaLoadFilePartial(FORM_STATE->interactions, CUSTOM_FORM_INTERACTIONS_VROM, offset + 0x98, sizeof(FORM_STATE->interactions));
        comboDmaLoadFilePartial(FORM_STATE->boots, CUSTOM_FORM_INTERACTIONS_VROM, offset + 0x110, sizeof(FORM_STATE->boots));
        *(FormAnim*)(FORM_STATE->ageProperties + 0x98) = &FORM_STATE->interactions[0];
        for (unsigned i = 0; i < 12; i++)
            ((FormAnim*)(FORM_STATE->ageProperties + 0xa4))[i] = &FORM_STATE->interactions[i + 1];
        player->ageProperties = FORM_STATE->ageProperties;
    }
    if (item == ITEM_OOT_FORM_ZORA || item == ITEM_OOT_FORM_DEKU)
        OotForm_PrepareCombat(play, player);
}

int OotForm_ItemBlocked(u8 item)
{
    u8 form = OotPlayerForm();
    if (form == ITEM_NONE || item == ITEM_NONE ||
        (item >= ITEM_OOT_FORM_DEKU && item <= ITEM_OOT_FORM_FIERCE_DEITY))
        return 0;
    if ((item >= ITEM_OOT_BOTTLE_EMPTY && item <= ITEM_OOT_POE) ||
        (item >= ITEM_OOT_MAGIC_MUSHROOM && item <= ITEM_OOT_ZORA_EGG))
        return 0;
    switch (item)
    {
    case ITEM_OOT_OCARINA_FAIRY:
    case ITEM_OOT_OCARINA_TIME:
    case ITEM_OOT_LENS:
        return 0;
    case ITEM_OOT_NUT:
        return form != ITEM_OOT_FORM_DEKU;
    case ITEM_OOT_POWDER_KEG:
        return form != ITEM_OOT_FORM_GORON;
    default:
        return 1;
    }
}

static FormAnim formIdle(Player* player)
{
    switch (player->actor.id == ACTOR_PLAYER ? OotPlayerForm() : ITEM_NONE)
    {
    case ITEM_OOT_FORM_GORON: return &gPlayerAnim_pg_wait;
    case ITEM_OOT_FORM_ZORA: return &gPlayerAnim_pz_wait;
    }
    return ((FormAnim*)OverlayAddr(0x808517d4))[player->modelAnimType];
}
PATCH_FUNC(0x80831328, formIdle);

int OotForm_IdleChoice(Player* player)
{
    u8 form = OotPlayerForm();
    if (player->focusActor || (player->actor.id == ACTOR_PLAYER &&
        form >= ITEM_OOT_FORM_DEKU && form <= ITEM_OOT_FORM_ZORA))
        return -1;
    return Health_IsCritical();
}

f32 OotForm_MovementSlope(s16 pitch, Player* player, f32* speed, f32* load)
{
    u8 form = player->actor.id == ACTOR_PLAYER ? OotPlayerForm() : ITEM_NONE;
    f32 slope = Math_SinS(pitch);
    *load = *(f32*)((u8*)player + 0x6b4);
    if (form == ITEM_NONE)
        return CLAMP(slope, 0.f, 0.6f);
    if (form == ITEM_OOT_FORM_FIERCE_DEITY)
        *speed *= 1.5f;
    if (player->focusActor)
        *load *= 0.25f;
    return slope;
}

static void formRunStride(Player* player, f32 frames)
{
    if (OotPlayerForm() == ITEM_OOT_FORM_FIERCE_DEITY && player->actor.id == ACTOR_PLAYER)
        frames -= 0.6f;
    void (*advance)(Player*, f32) = OverlayAddr(0x8083e31c);
    advance(player, frames);
}
PATCH_CALL(0x80840198, formRunStride);

static void formOpenDoor(PlayState* play, Player* player, FormAnim native)
{
    u8 form = OotPlayerForm();
    if (form != ITEM_NONE)
        native = &FORM_STATE->interactions[13 + (player->doorDirection >= 0)];
    void (*playOnce)(PlayState*, Player*, FormAnim) = OverlayAddr(0x80831274);
    playOnce(play, player, native);
}
PATCH_CALL(0x80837d0c, formOpenDoor);

void OotForm_Init(PlayState* play, Player* player)
{
    u8 item = OotPlayerForm();
    gOotFormAimCamera = NULL;
    gOotMovementCamera = NULL;
    gOotMovementCameraUpdate = NULL;
    gOotMovementCameraData = NULL;
    gOotMovementEye = NULL;
    gOotTravelAngle = NULL;
    gOotFormWaterReturn.room = -1;
    sNativeAgeProperties = player->ageProperties;
    sFastHold = sTransformFrame = sFlash = sGoronRoll.rolling = gOotFormZoraSink = sRecovery = sTransformSkipRequested = 0;
    sZoraSwim.phase = 0;
    sAnimation = NULL;
    sRollShadowDraw = NULL;
    if (gCustomSave.playerForm)
        OotForm_SetNow(play, player, OotForm_MaskAllowed(play, item) ? item : ITEM_NONE);
    if (OotPlayerForm() == ITEM_OOT_FORM_DEKU && (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER))
        player->stateFlags1 &= ~PLAYER_ACTOR_STATE_CUTSCENE_FROZEN;
}

static void stopMaskMovement(Player* player)
{
    player->actor.velocity = (Vec3f){0};
    player->pushedSpeed = player->speedXZ = player->actor.speed = 0.f;
}

static int inFirstPersonAction(Player* player)
{
    return (player->unk_6ad == 1 || player->unk_6ad == 2) && player->actionFunc == OverlayAddr(0x80849248);
}

void OotForm_LeaveFirstPerson(PlayState* play, Player* player)
{
    if (!inFirstPersonAction(player))
        return;
    Actor* held = player->heldActor;
    if (held && (held->id == ACTOR_EN_ARROW || held->id == ACTOR_ARMS_HOOK))
    {
        Actor_Kill(held);
        player->heldActor = NULL;
        player->actor.child = NULL;
    }
    ((void (*)(Player*, PlayState*))OverlayAddr(0x8083a210))(player, play);
}

static int canKeepGroundMovement(Player* player)
{
    return (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) &&
        !(player->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
        !sGoronRoll.rolling && !sZoraSwim.phase && !player->meleeWeaponState &&
        isGroundMovementAction(player);
}

void OotForm_Use(PlayState* play, Player* player, u8 item)
{
    u8 current = OotPlayerForm();
    int firstPerson = inFirstPersonAction(player);
    const u32 blockedActions = PLAYER_STATE1_DEAD | PLAYER_STATE1_CHARGING_SPIN_ATTACK |
        PLAYER_STATE1_13 | PLAYER_STATE1_14 |
        PLAYER_STATE1_21 | PLAYER_STATE1_SHIELDING | PLAYER_ACTOR_STATE_CUTSCENE_FROZEN;
    if (sTransformFrame || sFastHold || sFlash || sRecovery || !player->actor.draw ||
        player->rideActor || player->csAction || Player_InCsMode(play) || play->transitionTrigger ||
        ((player->stateFlags1 & PLAYER_STATE1_20) && !firstPerson) ||
        (player->stateFlags2 & (PLAYER_STATE2_GRABBED | PLAYER_STATE2_CRAWLING | PLAYER_STATE2_USING_OCARINA)) ||
        (player->stateFlags1 & (blockedActions |
            PLAYER_STATE1_ACTOR_CARRY | PLAYER_ACTOR_STATE_GET_ITEM |
            PLAYER_ACTOR_STATE_TRANSITION | PLAYER_STATE1_TALKING)) ||
        sGoronRoll.curlFrame || OotForm_IsClimbing(player) ||
        OotForm_CombatAction(play) == FORM_ACTION_WATER_FAIL ||
        play->activeCamId != CAM_ID_MAIN || !OotForm_MaskAllowed(play, item))
        return;
    if (!(player->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
        !(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && !isBombHovering(player))
        return;
    u8 target = current == item ? ITEM_NONE : item;
    int fast = Config_Flag(CFG_MM_FAST_MASKS);
    if (!fast)
    {
        if (player->heldItemAction != player->itemAction)
            return;
        if (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER)
        {
            if (!isSwimmingMask(item) &&
                !(gOotFormZoraSink && (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND)))
                return;
        }
        else
        {
            static const u8 heights[] = { 35, 70, 56, 84 };
            f32 height = target == ITEM_NONE ? *(f32*)sNativeAgeProperties : heights[target - ITEM_OOT_FORM_DEKU];
            CollisionPoly* poly;
            s32 bgId;
            f32 y;
            if (BgCheck_EntityCheckCeiling(&play->colCtx, &y, &player->actor.world.pos, height, &poly, &bgId, &player->actor))
            {
                PlaySound(NA_SE_SY_ERROR);
                return;
            }
        }
    }
    if (target != ITEM_NONE && !comboGetObject(kModels[target - ITEM_OOT_FORM_DEKU].object | MASK_FOREIGN_OBJECT))
        return;
    if (!fast && !Actor_Spawn(&play->actorCtx, play, ACTOR_OOT_FORM_TRANSFORM_FX,
        player->actor.world.pos.x, player->actor.world.pos.y, player->actor.world.pos.z,
        0, 0, 0, target))
        return;
    sFastGroundMove = fast && !firstPerson && canKeepGroundMovement(player);
    interruptCombat(OotForm_CombatActor(play), play, player);
    if (!sFastGroundMove)
        stopMaskMovement(player);
    player->actor.shape.rot.x = player->actor.shape.rot.z = 0;
    if (fast)
    {
        OotForm_LeaveFirstPerson(play, player);
        sFastHold = 3;
        OotForm_SetNow(play, player, target);
        return;
    }
    sGoronRoll.rolling = sGoronRoll.curlFrame = sGoronRoll.spikes = sGoronRoll.spikeCharge = sZoraSwim.phase = 0;
    sRemovedMask = current;
    sTarget = target;
    sTransformSkipRequested = 0;
    sTransformFrame = 1;
}

int OotForm_IsTransformingToZora(void)
{
    return sTransformFrame && sTarget == ITEM_OOT_FORM_ZORA;
}

int OotForm_CutsceneFrame(void)
{
    if (sFastHold)
        return sFastGroundMove ? 0 : -(int)sFastHold;
    return sTransformFrame ? sTransformFrame : -(int)sRecovery;
}

int OotForm_ActorMayUpdate(Actor* actor, Player* player, u32 ocarinaExceptionFlag)
{
    if (ocarinaExceptionFlag && !(actor->flags & ocarinaExceptionFlag))
        return 0;
    if (!sFastHold && !OotForm_CutsceneFrame())
        return 1;
    return !actor->update || actor == &player->actor || actor->id == ACTOR_OOT_FORM_TRANSFORM_FX ||
        actor == player->naviActor || actor == player->heldActor || actor->parent == &player->actor;
}

static void maskMove(Actor* actor)
{
    if (actor->id == ACTOR_PLAYER && OotForm_CutsceneFrame())
    {
        actor->velocity = (Vec3f){0};
        actor->speed = 0.f;
        return;
    }
    gFormPlayerMove(actor);
}
PATCH_CALL(0x80847708, maskMove);

static void flash(PlayState* play, u8 alpha)
{
    play->envCtx.fillScreen = alpha != 0;
    play->envCtx.screenFillColor[0] = play->envCtx.screenFillColor[1] = play->envCtx.screenFillColor[2] = 220;
    play->envCtx.screenFillColor[3] = alpha;
}

static void transform(PlayState* play, Player* player, Input* input)
{
    u8 item = OotPlayerForm();
    unsigned frame = sTransformFrame++;
    unsigned end = item == ITEM_NONE ? 84 : 56;
    memset(input, 0, sizeof(*input));
    if (item == ITEM_NONE)
    {
        switch (frame)
        {
        case 2: OotForm_PlaySfx(player, 0x877); break;
        case 4: OotForm_PlaySfx(player, 0x1856); break;
        case 11: OotForm_PlaySfx(player, 0x874); break;
        case 20: OotForm_PlaySfx(player, 0x1858); break;
        case 30: OotForm_PlaySfx(player, 0x9aa); break;
        case 59: OotForm_PlaySfx(player, 0x2912); break;
        }
    }
    else if (frame == 8 || frame == 15)
        OotForm_PlaySfx(player, frame == 8 ? 0x1856 : 0x9a4);
    if (sTransformSkipRequested && frame >= 5 && frame < end)
        sTransformFrame = end;
    if (frame >= end)
    {
        if (frame == end)
            OotForm_PlaySfx(player, 0x484f);
        sFlash = MIN(255, (frame - end + 1) * 45);
        flash(play, sFlash);
        if (sFlash == 255)
        {
            if (sTarget != ITEM_NONE)
                gCustomSave.transformationsSeen |= 1 << (sTarget - ITEM_OOT_FORM_DEKU);
            OotForm_SetNow(play, player, sTarget);
            sRecovery = 1;
            sTransformFrame = 0;
        }
    }
}

int OotForm_ZoraSwimming(void)
{
    return sZoraSwim.phase;
}

static s32 formWaterBoxCameraIndex(Camera* camera, f32* waterY)
{
    s32 (*getWaterBoxCameraIndex)(Camera*, f32*) = (void*)0x80036660;
    Player* player = GET_PLAYER(camera->play);
    if (sZoraSwim.phase != FORM_SWIM_AIR || camera->focalActor != &player->actor ||
        camera != GET_ACTIVE_CAM(camera->play) || player->csAction)
        return getWaterBoxCameraIndex(camera, waterY);
    u32 flags = player->stateFlags1;
    player->stateFlags1 |= PLAYER_ACTOR_STATE_WATER;
    s32 index = getWaterBoxCameraIndex(camera, waterY);
    player->stateFlags1 = flags;
    return index;
}
PATCH_CALL(0x80047f10, formWaterBoxCameraIndex);

int OotForm_IsClimbing(Player* player)
{
    return (player->stateFlags1 & (PLAYER_STATE1_13 | PLAYER_STATE1_14 | PLAYER_STATE1_21)) ||
        player->actionFunc == OverlayAddr(0x80849e84);
}

static int useMovementMask(PlayState* play, Player* player, Input* input, int formAim)
{
    static const u16 buttons[] = { L_CBUTTONS, D_CBUTTONS, R_CBUTTONS };
    const u16 dpad = U_JPAD | D_JPAD | L_JPAD | R_JPAD;
    if (!(input->press.button & (L_CBUTTONS | D_CBUTTONS | R_CBUTTONS | dpad)) ||
        (input->press.button & B_BUTTON) || play->csCtx.state != CS_STATE_IDLE ||
        play->shootingGalleryStatus || play->bombchuBowlingStatus || play->pauseCtx.state ||
        play->msgCtx.msgMode || gSaveContext.timerState == 10 || !gSave.info.playerData.health)
        return 0;

    int inWater = !!(player->stateFlags1 & PLAYER_ACTOR_STATE_WATER);
    int firstPerson = formAim || inFirstPersonAction(player);
    if (!inWater && !firstPerson)
    {
        if (!isGroundMovementAction(player) || player->heldItemAction != player->itemAction ||
            Player_UsingItem(player) ||
            !((int (*)(Player*))OverlayAddr(0x80834688))(player))
            return 0;
    }
    u16 pressed = dpad;
    u8 item = Dpad_GetPressedFormMask(play, input->press.button);
    for (int i = 0; i < ARRAY_COUNT(buttons); ++i)
    {
        if (!(input->press.button & buttons[i]))
            continue;
        item = gSave.info.equips.buttonItems[i + 1];
        if (item < ITEM_OOT_FORM_DEKU || item > ITEM_OOT_FORM_FIERCE_DEITY ||
            (gSaveContext.buttonStatus[i + 1] == BTN_DISABLED && !(inWater && OotForm_CanUseCButtonMaskInWater(play, item))))
            return 0;
        pressed = buttons[i];
        break;
    }
    if (item == ITEM_NONE)
        return 0;
    Player_UseItem(play, player, item);
    if (!firstPerson || sTransformFrame || sFastHold)
        input->press.button &= ~pressed;
    return sTransformFrame || sFastHold;
}

static void maskTransitionInput(Input* input)
{
    if (sFastHold && sFastGroundMove)
    {
        input->cur.button &= Z_TRIG;
        input->prev.button &= Z_TRIG;
        input->press.button = input->rel.button = 0;
    }
    else
        memset(input, 0, sizeof(*input));
}

void OotForm_BeforeUpdate(PlayState* play, Player* player, Input* input)
{
    u8 item = OotPlayerForm();
    int formAim = gOotFormAimCamera && gOotFormAimCamera == GET_ACTIVE_CAM(play);
    player->formBodyCollision = PLAYER_FORM_BODY_NORMAL;
    gOotFormAimCamera = NULL;
    if (player->stateFlags2 & PLAYER_STATE2_GRABBED)
        sFastHold = 0;
    if (item == ITEM_OOT_FORM_ZORA)
    {
        player->underwaterTimer = 0;
        if (Player_IsFrozenInIceOoT(player))
            player->stateFlags1 |= PLAYER_ACTOR_STATE_CUTSCENE_FROZEN;
    }
    if (OotForm_CutsceneFrame())
        stopMaskMovement(player);
    if ((sTransformFrame || sRecovery) && (input->press.button & (A_BUTTON | B_BUTTON |
        U_CBUTTONS | D_CBUTTONS | L_CBUTTONS | R_CBUTTONS | U_JPAD | D_JPAD | L_JPAD | R_JPAD)))
        sTransformSkipRequested = 1;
    if (sFastHold)
    {
        maskTransitionInput(input);
        return;
    }
    if (sTransformFrame)
    {
        transform(play, player, input);
        return;
    }
    if (sFlash)
    {
        sFlash = sFlash > 45 ? sFlash - 45 : 0;
        flash(play, sFlash);
    }
    if (sRecovery)
    {
        memset(input, 0, sizeof(*input));
        ++sRecovery;
        if (sRecovery > (sRemovedMask == ITEM_NONE ? 32 : 13) || (sTransformSkipRequested && !sFlash))
            sRecovery = 0;
        return;
    }
    if (!(player->stateFlags2 & PLAYER_STATE2_GRABBED) && useMovementMask(play, player, input, formAim))
    {
        maskTransitionInput(input);
        return;
    }
    if (item == ITEM_NONE)
        return;
    if (!OotForm_MaskAllowed(play, item))
    {
        OotForm_SetNow(play, player, ITEM_NONE);
        return;
    }
    if (formMovementBlocked(player))
    {
        if (item == ITEM_OOT_FORM_FIERCE_DEITY && player->modelAnimType == 3)
            player->modelAnimType = 0;
        sGoronRoll.rolling = sGoronRoll.curlFrame = sGoronRoll.spikes = sGoronRoll.spikeCharge = sZoraSwim.phase = 0;
        interruptCombat(OotForm_CombatActor(play), play, player);
        return;
    }

    player->currentShield = 2;
    if (!Player_HasItemActionOoT(player) && player->activeItemAction == PLAYER_IA_NONE &&
        !(player->stateFlags1 & PLAYER_STATE1_SHIELDING))
        player->modelAnimType = item == ITEM_OOT_FORM_FIERCE_DEITY ? 3 : 0;
    FormCombatActor* combat = OotForm_PrepareCombat(play, player);
    if (player->textboxBtnCooldownTimer)
    {
        input->cur.button &= ~(A_BUTTON | B_BUTTON | U_CBUTTONS);
        input->press.button &= ~(A_BUTTON | B_BUTTON | U_CBUTTONS);
    }

    u16 exitButtons = 0;
    if (player->unk_6ad == 1 && inFirstPersonAction(player))
    {
        exitButtons = input->press.button & (A_BUTTON | B_BUTTON);
        input->press.button &= ~exitButtons;
        input->cur.button &= ~exitButtons;
    }

    if (item == ITEM_OOT_FORM_ZORA)
    {
        player->currentTunic = 2;
        if (combat && combat->updateZoraSwim)
            combat->updateZoraSwim(combat, play, player, input, &sZoraSwim);
        else
            memset(&sZoraSwim, 0, sizeof(sZoraSwim));
    }
    else if (item == ITEM_OOT_FORM_GORON)
    {
        player->currentTunic = 1;
        if (combat && combat->action != FORM_ACTION_WATER_FAIL && combat->updateGoronRoll)
            combat->updateGoronRoll(combat, play, player, input, &sGoronRoll);
        else
        {
            memset(&sGoronRoll, 0, sizeof(sGoronRoll));
            player->actor.shape.rot.z = 0;
        }
    }
    if (combat && combat->input)
        combat->input(&combat->actor, play, player, input);
    input->press.button |= exitButtons;
    input->cur.button |= exitButtons;
    if (combat && combat->actor.update && combat->applyBoots)
        combat->applyBoots(play, player, FORM_STATE->boots);
}

static void updateFormTranslation(SkelAnime* skel, Vec3f* delta, s16 angle)
{
    f32 x = 0.f;
    f32 z = 0.f;
    int mm = 0;
    if ((skel->jointTable == FORM_STATE->pose || skel == &GET_PLAYER(gPlay)->skelAnime) &&
        !(skel->moveFlags & 0x10))
    {
        FormCombatActor* combat = OotForm_CombatActor(gPlay);
        mm = combat && combat->meleeRootMotion == FORM_ROOT_MOTION_MM &&
            (skel == &combat->rootMotion || skel == &GET_PLAYER(gPlay)->skelAnime);
        if (mm)
        {
            x = skel->jointTable[0].x - skel->prevTransl.x;
            z = skel->jointTable[0].z - skel->prevTransl.z;
        }
    }
    ((void (*)(SkelAnime*, Vec3f*, s16))0x8008d4dc)(skel, delta, angle);
    if (mm)
    {
        f32 sin = Math_SinS(angle);
        f32 cos = Math_CosS(angle);
        delta->x = x * cos + z * sin;
        delta->z = z * cos - x * sin;
    }
    if (OotForm_CutsceneFrame() && skel == &GET_PLAYER(gPlay)->skelAnime)
    {
        *delta = (Vec3f){0};
        return;
    }
    if (skel->jointTable == FORM_STATE->pose && OotPlayerForm() == ITEM_OOT_FORM_GORON)
    {
        delta->x *= 0.74f;
        delta->z *= 0.74f;
    }
}
PATCH_CALL(0x8008b9f8, updateFormTranslation);

static void formLedgeTranslation(SkelAnime* skel, Vec3f* delta, s16 angle)
{
    ((void (*)(SkelAnime*, Vec3f*, s16))0x8008d4dc)(skel, delta, angle);
    Player* player = GET_PLAYER(gPlay);
    if (skel == &player->skelAnime && OotPlayerForm() != ITEM_NONE)
    {
        f32 scale = ((f32*)player->ageProperties)[2];
        if (gSave.age != AGE_ADULT)
            scale /= 0.64f;
        delta->x *= scale;
        delta->z *= scale;
    }
}
PATCH_CALL(0x80830e5c, formLedgeTranslation);

static void recordWaterReturn(PlayState* play, Player* player)
{
    Actor* a = &player->actor;
    f32 swimDepth = ((f32*)sNativeAgeProperties)[0x24 / sizeof(f32)];
    if ((a->bgCheckFlags & (BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH)) != BGCHECKFLAG_GROUND ||
        a->floorBgId != BGCHECK_SCENE || !a->floorPoly || a->floorPoly->normal.y < 0x4000 ||
        a->depthInWater > 24.f || a->depthInWater >= swimDepth || fabsf(a->world.pos.y - a->floorHeight) > 1.f ||
        player->csAction || play->transitionTrigger || play->roomCtx.curRoom.num < 0 ||
        play->roomCtx.prevRoom.num >= 0 || play->roomCtx.status)
        return;
    if (((u32 (*)(CollisionContext*, CollisionPoly*, s32))0x80034624)(&play->colCtx, a->floorPoly, BGCHECK_SCENE) == 1 ||
        SurfaceType_GetConveyorSpeed(&play->colCtx, a->floorPoly, BGCHECK_SCENE))
        return;
    gOotFormWaterReturn.pos = a->world.pos;
    gOotFormWaterReturn.yaw = a->shape.rot.y;
    gOotFormWaterReturn.room = play->roomCtx.curRoom.num;
}

void OotForm_AfterUpdate(PlayState* play, Player* player)
{
    u8 item = OotPlayerForm();
    if (sFastHold)
        --sFastHold;
    FormCombatActor* activeCombat = OotForm_CombatActor(play);
    if (!activeCombat || activeCombat->action != FORM_ACTION_WATER_FAIL)
        recordWaterReturn(play, player);
    if (activeCombat && activeCombat->actor.update && activeCombat->afterPlayerUpdate)
        activeCombat->afterPlayerUpdate(activeCombat, play, player);
    if (item == ITEM_OOT_FORM_GORON &&
        ((player->stateFlags1 & PLAYER_STATE1_26) || (activeCombat && activeCombat->interrupted)))
    {
        memset(&sGoronRoll, 0, sizeof(sGoronRoll));
        if (!(player->stateFlags2 & PLAYER_STATE2_GRABBED))
            player->actor.shape.rot.z = 0;
        interruptCombat(activeCombat, play, player);
    }
    if (player->stateFlags2 & PLAYER_STATE2_GRABBED)
    {
        sInstrument.closing = sInstrument.instrumentFrame = 0;
        sAnimation = NULL;
        return;
    }
    int instrument = player->stateFlags2 & PLAYER_STATE2_USING_OCARINA;
    if (player->csAction && (player->skelAnime.animation == OOT_ANIM_OCARINA_START ||
                             player->skelAnime.animation == OOT_ANIM_OCARINA_SWING))
        instrument = 1;
    if (!instrument && sInstrument.instrumentFrame)
    {
        instrument = (!activeCombat || activeCombat->action == FORM_ACTION_IDLE) &&
            (player->skelAnime.animation == OOT_ANIM_OCARINA_END ||
             (sInstrument.closing && player->skelAnime.animation == (void*)sAnimation));
        if (!instrument)
            sInstrument.closing = sInstrument.instrumentFrame = 0;
    }
    if (gOotFormCutscenePose && (sTransformFrame || sRecovery))
    {
        sAnimation = gOotFormCutscenePose(play, FORM_STATE->pose, sAnimation ? FORM_STATE->pose : player->skelAnime.jointTable);
        return;
    }
    if (item >= ITEM_OOT_FORM_DEKU && item <= ITEM_OOT_FORM_FIERCE_DEITY && instrument)
    {
        FormCombatActor* combat = OotForm_PrepareCombat(play, player);
        if (combat && combat->instrumentPose)
        {
            sAnimation = combat->instrumentPose(play, item, &sInstrument, FORM_STATE->pose);
            return;
        }
    }
    else if (item != ITEM_NONE)
    {
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (combat && combat->actor.update && combat->selectPose)
        {
            FormPoseState state = { sAnimation, &sGoronRoll, &sZoraSwim, &sInstrument.animationFrame, FORM_STATE->pose };
            sAnimation = combat->selectPose(combat, play, player, &state);
            return;
        }
    }
    sAnimation = NULL;
}

static int deitySwordVisible(Player* player)
{
    return !sTransformFrame && !sRecovery && !sInstrument.instrumentFrame &&
        !(sDrawAppearance & 0xf000) &&
        !(player->stateFlags2 & PLAYER_STATE2_USING_OCARINA) &&
        !(player->stateFlags1 & (PLAYER_STATE1_ACTOR_CARRY | PLAYER_ACTOR_STATE_GET_ITEM)) &&
        !OotForm_IsClimbing(player) && player->heldItemAction == PLAYER_IA_NONE;
}

static int formLimb(PlayState* play, int limb, Gfx** dl, Vec3f* pos, Vec3s* rot, Actor* actor)
{
    u8 item = OotPlayerForm();
    if (limb == PLAYER_LIMB_ROOT && item != ITEM_OOT_FORM_FIERCE_DEITY)
    {
        f32 scale = ((f32*)FORM_STATE->ageProperties)[2];
        if (!(((Player*)actor)->skelAnime.moveFlags & 4) || (((Player*)actor)->skelAnime.moveFlags & 1))
        {
            pos->x *= scale;
            pos->z *= scale;
        }
        if (!(((Player*)actor)->skelAnime.moveFlags & 4) || (((Player*)actor)->skelAnime.moveFlags & 2))
            pos->y *= scale;
    }
    if (sDrawCombat && sDrawCombat->aimLimb)
        sDrawCombat->aimLimb(sDrawCombat, (Player*)actor, limb, dl, pos, rot);
    if (sHideModel)
    {
        *dl = NULL;
        return 0;
    }
    if (item == ITEM_OOT_FORM_ZORA && sInstrument.instrumentFrame)
    {
        if (limb == PLAYER_LIMB_R_HAND)
            *dl = (Gfx*)0x0600fbb8;
        if (limb == PLAYER_LIMB_L_HAND)
            *dl = (sAnimation == &gPlayerAnim_pz_gakkistart && sInstrument.displayFrame < 6.f)
                ? (Gfx*)0x0600fdf0 : NULL;
    }
    if (item == ITEM_OOT_FORM_ZORA && (sTransformFrame || sRecovery))
    {
        if (limb == PLAYER_LIMB_L_HAND)
            *dl = (Gfx*)0x0600fdf0;
        if (limb == PLAYER_LIMB_R_HAND)
            *dl = (Gfx*)0x0600fbb8;
    }
    if (item == ITEM_OOT_FORM_FIERCE_DEITY && limb == PLAYER_LIMB_L_HAND)
        *dl = deitySwordVisible((Player*)actor) ? (Gfx*)0x060080f0 : (Gfx*)0x06006eb8;
    if (limb == PLAYER_LIMB_L_HAND && !sTransformFrame && !sRecovery &&
        ((Player*)actor)->leftHandType == PLAYER_MODELTYPE_LH_BOTTLE)
    {
        static const u32 hands[] = { 0x06003bc0, 0x06011468, 0x06010d08, 0x06007820 };
        *dl = (Gfx*)hands[item - ITEM_OOT_FORM_DEKU];
    }
    return 0;
}

extern Vec3f sGetItemRefPos;
Color_RGB8* Player_ActionToBottleColor(Player* player, s32 itemAction, Color_RGB8* vanillaColors);

static void formDrawBottle(PlayState* play, Player* player)
{
    static const Vec3f offsets[] = {
        { 0.f, 20.f, -60.f },
        { 300.f, 300.f, -230.f },
        { 0.f, 90.f, -50.f },
        { 0.f, 0.f, 0.f },
    };
    if (sHideModel || sTransformFrame || sRecovery ||
        player->leftHandType != PLAYER_MODELTYPE_LH_BOTTLE)
        return;

    s32 action = player->equippedItemAction;
    if (action < PLAYER_IA_NONE)
        action = player->activeItemAction;
    if (Player_ActionToBottle(player, action) < 0 &&
        (action < PLAYER_CUSTOM_IA_MAGIC_MUSHROOM || action > PLAYER_CUSTOM_IA_ZORA_EGG))
        return;

    void* obj = comboGetObject(CUSTOM_OBJECT_ID_FORM_PROJECTILES);
    if (!obj)
        return;
    const Vec3f* offset = &offsets[OotPlayerForm() - ITEM_OOT_FORM_DEKU];

    OPEN_DISPS(play->state.gfxCtx);
    Matrix_Push();
    Matrix_Translate(offset->x, offset->y, offset->z, MTXMODE_APPLY);
    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
    gSPSegment(POLY_XLU_DISP++, 6, obj);
    if (action != PLAYER_IA_BOTTLE)
    {
        Color_RGB8* color = Player_ActionToBottleColor(player, action, (Color_RGB8*)0x800f7bd0);
        gDPSetEnvColor(POLY_XLU_DISP++, color->r, color->g, color->b, 0);
        gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_FORM_PROJECTILES_13);
    }
    gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_FORM_PROJECTILES_14);
    gSPSegment(POLY_XLU_DISP++, 6, gSegments[6]);
    Matrix_Pop();
    CLOSE_DISPS();
}

static void formPostLimb(PlayState* play, int limb, Gfx** dl, Vec3s* rot, Actor* actor)
{
    static Vec3f origin;
    static Vec3f focusOffset = { 1100.f, -700.f, 0.f };
    static const f32 footHeights[] = { 150.f, 200.f, 300.f, 300.f };
    Player* player = (Player*)actor;
    static const s8 bodyPart[] = { -1,-1,0,-1,1,2,3,4,5,6,-1,7,8,9,10,11,12,13,14,15,16,17 };
    if (limb == PLAYER_LIMB_L_FOOT || limb == PLAYER_LIMB_R_FOOT)
    {
        Vec3f foot = { 200.f, footHeights[OotPlayerForm() - ITEM_OOT_FORM_DEKU], 0.f };
        Matrix_MultVec3f(&foot, &actor->shape.feetPos[limb == PLAYER_LIMB_L_FOOT ? 0 : 1]);
    }
    if (!sHideModel)
    {
        OotForm_DrawMask(play, limb);
        if (sDrawAppendage)
            sDrawAppendage(play, limb, player, sAnimation, &sInstrument);
    }
    if ((unsigned)limb < ARRAY_COUNT(bodyPart) && bodyPart[limb] >= 0)
        Matrix_MultVec3f(&origin, &player->bodyPartsPos[bodyPart[limb]]);
    if (limb == PLAYER_LIMB_HEAD)
        Matrix_MultVec3f(&focusOffset, &actor->focus.pos);
    if (limb == PLAYER_LIMB_L_HAND)
    {
        Actor* held = player->heldActor;
        Matrix_MultVec3f(&origin, &player->leftHandPos);
        if (OotPlayerForm() == ITEM_OOT_FORM_FIERCE_DEITY)
            Matrix_Get(&player->mf_9d0);
        if (*dl)
            formDrawBottle(play, player);
        if (held && held->parent == actor && (player->stateFlags1 & PLAYER_STATE1_ACTOR_CARRY))
        {
            if (held->flags & ACTOR_FLAG_CARRY_X_ROT_INFLUENCE)
            {
                Vec3s handRot;
                Matrix_MtxFToYXZRotS(Matrix_GetCurrent(), &handRot, 0);
                held->world.rot.x = held->shape.rot.x = handRot.x - player->unk_3BC.x;
            }
            else
                held->world.rot.y = held->shape.rot.y = actor->shape.rot.y + player->unk_3BC.y;
        }
        else if (!held)
            Matrix_MtxFToYXZRotS(Matrix_GetCurrent(), &player->unk_3BC, 0);
    }
    if (limb == PLAYER_LIMB_R_HAND &&
        (player->drawGiId || (player->heldActor && player->heldActor->parent == actor)))
    {
        Vec3f* ref = player->drawGiId ? &sGetItemRefPos : &player->heldActor->world.pos;
        Vec3f* left = &player->leftHandPos;
        Vec3f* right = &player->bodyPartsPos[PLAYER_BODYPART_R_HAND];
        if (player->drawGiId && (player->stateFlags1 & PLAYER_ACTOR_STATE_GET_ITEM) &&
            OotPlayerForm() == ITEM_OOT_FORM_DEKU)
        {
            *ref = actor->world.pos;
            ref->y += 28.f;
        }
        else if (player->drawGiId && !(player->stateFlags1 & PLAYER_ACTOR_STATE_GET_ITEM) &&
                 player->exchangeItemId != EXCH_ITEM_NONE)
            *ref = *left;
        else
        {
            ref->x = (left->x + right->x) * 0.5f;
            ref->y = (left->y + right->y) * 0.5f;
            ref->z = (left->z + right->z) * 0.5f;
        }
    }
    if (sDrawCombat && sDrawCombat->drawAttack)
        sDrawCombat->drawAttack(&sDrawCombat->actor, play, player, limb);
    else if ((limb == PLAYER_LIMB_L_FOREARM || limb == PLAYER_LIMB_R_FOREARM) &&
        OotPlayerForm() == ITEM_OOT_FORM_ZORA && !sInstrument.instrumentFrame &&
        !(player->stateFlags2 & PLAYER_STATE2_USING_OCARINA))
    {
        OPEN_DISPS(play->state.gfxCtx);
        Matrix_Push();
        Matrix_Scale(0.4f, 0.6f, 0.7f, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, limb == PLAYER_LIMB_L_FOREARM ? 0x0600cc38 : 0x0600cda0);
        Matrix_Pop();
        CLOSE_DISPS();
    }
}

extern typeof(Player_OverrideLimbDrawGameplayFirstPerson) _Player_OverrideLimbDrawGameplayFirstPerson;

int OotForm_Draw(PlayState* play, Player* player, Vec3s* joints, s32 lod, void* overrideLimbDraw)
{
    u8 item = OotPlayerForm();
    if (!sGoronRoll.rolling && sRollShadowDraw)
    {
        if (player->actor.shape.shadowDraw == ActorShadow_DrawCircle)
        {
            player->actor.shape.shadowDraw = sRollShadowDraw;
            player->actor.shape.shadowScale = sRollShadowScale;
        }
        sRollShadowDraw = NULL;
    }
    if (item == ITEM_NONE)
        return 0;

    int hideCrawlingModel = overrideLimbDraw == Player_OverrideLimbDrawGameplayCrawling;
    sHideModel = hideCrawlingModel ||
        (player->unk_6ad == 1 && overrideLimbDraw == _Player_OverrideLimbDrawGameplayFirstPerson);
    const FormModel* model = &kModels[item - ITEM_OOT_FORM_DEKU];
    u8* obj = comboGetObject(model->object | MASK_FOREIGN_OBJECT);
    if (!obj)
        return sHideModel;
    FlexSkeletonHeader* skel = (FlexSkeletonHeader*)(obj + model->skeleton);
    int grabbed = player->stateFlags2 & PLAYER_STATE2_GRABBED;
    Vec3s* pose = sAnimation && !grabbed ? FORM_STATE->pose : joints;
    FormCombatActor* combat = hideCrawlingModel || grabbed ? NULL : OotForm_CombatActor(play);
    if (combat && !combat->actor.update)
        combat = NULL;
    if (combat)
    {
        if (sAnimation && combat->poseUpperBody && !sTransformFrame && !sRecovery &&
            !(player->stateFlags2 & PLAYER_STATE2_USING_OCARINA))
            memcpy(FORM_STATE->pose, joints, PLAYER_LIMB_UPPER * sizeof(Vec3s));
        combat->drawPose = pose;
    }
    sDrawAppendage = combat ? combat->drawAppendage : NULL;
    sDrawCombat = (sTransformFrame || sRecovery) ? NULL : combat;
    u32 old = gSegments[6];
    gSegments[6] = (u32)obj & 0x1fffffff;
    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 6, obj);
    gSPSegment(POLY_XLU_DISP++, 6, obj);
    sDrawAppearance = sAnimation && !grabbed ? (u16)pose[22].x : 0;
    unsigned face = pose[22].x & 0xff;
    unsigned eye = face & 15;
    unsigned mouth = face >> 4;
    if (sAnimation == &gPlayerAnim_pz_gakkiplay)
    {
        if (!eye)
            eye = sInstrument.guitarFace & 15;
        if (!mouth)
            mouth = sInstrument.guitarFace >> 4;
    }
    if (!eye)
    {
        unsigned blink = play->gameplayFrames % 71;
        eye = blink > 68 ? blink - 67 : 1;
    }
    unsigned eyeOff = model->eyes;
    unsigned mouthOff = model->mouth;
    if (item == ITEM_OOT_FORM_GORON || item == ITEM_OOT_FORM_ZORA)
        eyeOff += (MIN(eye, item == ITEM_OOT_FORM_GORON ? 4 : 8) - 1) * 0x800;
    if (item == ITEM_OOT_FORM_ZORA && mouth)
        mouthOff += (MIN(mouth, 4) - 1) * 0x400;
    gSPSegment(POLY_OPA_DISP++, 8, obj + eyeOff);
    gSPSegment(POLY_OPA_DISP++, 9, obj + mouthOff);
    gSPSegment(POLY_OPA_DISP++, 12, kFormCull);
    CLOSE_DISPS();
    if (item == ITEM_OOT_FORM_ZORA && sDrawCombat && sDrawCombat->drawBarrier)
        sDrawCombat->drawBarrier(sDrawCombat, play, obj, old, 0);
    if (sGoronRoll.rolling && sDrawCombat && sDrawCombat->drawGoronRoll)
    {
        if (!sRollShadowDraw && player->actor.shape.shadowDraw)
        {
            sRollShadowDraw = player->actor.shape.shadowDraw;
            sRollShadowScale = player->actor.shape.shadowScale;
            player->actor.shape.shadowDraw = ActorShadow_DrawCircle;
            player->actor.shape.shadowScale = 30.f;
        }
        sDrawCombat->drawGoronRoll(sDrawCombat, play, player, &sGoronRoll);
    }
    else if (!(sDrawCombat && sDrawCombat->drawGuard && sDrawCombat->drawGuard(sDrawCombat, play, player)))
        SkelAnime_DrawFlexLod(play, SEGMENTED_TO_VIRTUAL(skel->sh.segment), pose,
                          skel->dListCount, formLimb, formPostLimb, &player->actor, lod);
    gSegments[6] = old;
    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 6, old);
    gSPSegment(POLY_XLU_DISP++, 6, old);
    CLOSE_DISPS();
    return 1;
}

Vec3s* OotForm_HumanPose(Vec3s* original)
{
    return (sTransformFrame || sRecovery) && sAnimation && OotPlayerForm() == ITEM_NONE ? FORM_STATE->pose : original;
}

int OotForm_ControlsInput(void)
{
    return OotPlayerForm() != ITEM_NONE || sTransformFrame || sFastHold || sFlash || sRecovery;
}

OotFormPoseFunc gOotFormCutscenePose;
void (*gOotFormDrawMaskLimb)(PlayState*, int);

void OotForm_DrawMask(PlayState* play, int limb)
{
    if (gOotFormDrawMaskLimb)
        gOotFormDrawMaskLimb(play, limb);
}

static f32 OotForm_PlayerHeight(Player* player)
{
    f32 extra = player->stateFlags1 & PLAYER_ACTOR_STATE_EPONA ? 32.f : 0.f;
    switch (player->actor.id == ACTOR_PLAYER ? OotPlayerForm() : ITEM_NONE)
    {
    case ITEM_OOT_FORM_DEKU: return extra + 36.f;
    case ITEM_OOT_FORM_GORON: return extra + (sGoronRoll.rolling ? 34.f : 80.f);
    case ITEM_OOT_FORM_ZORA: return extra + 68.f;
    case ITEM_OOT_FORM_FIERCE_DEITY: return extra + 124.f;
    default: return extra + (gSave.age == AGE_ADULT ? 68.f : 44.f);
    }
}
PATCH_FUNC(0x80021600, OotForm_PlayerHeight);

int OotForm_GoronSpikes(void)
{
    return OotPlayerForm() == ITEM_OOT_FORM_GORON && sGoronRoll.spikes;
}

int OotForm_GoronRolling(void)
{
    return OotPlayerForm() == ITEM_OOT_FORM_GORON && sGoronRoll.rolling;
}

static u16 formVoiceId(u16 sfx)
{
    static const u8 offsets[] = { 0x80, 0xc0, 0xa0, 0x00 };
    if ((sfx & 0xf3c0) != 0x6000)
        return sfx;
    unsigned i = OotPlayerForm() - ITEM_OOT_FORM_DEKU;
    u16 translated;
    if (i < ARRAY_COUNT(offsets) && comboEnemySfxId((sfx & ~0x20) + offsets[i], &translated))
        return translated;
    return sfx;
}

static void formPlayerSfx(Actor* source, u16 sfx)
{
    if (source->id == ACTOR_PLAYER || source->id == ACTOR_EN_WALLMAS)
        sfx = formVoiceId(sfx);
    Sfx_PlaySfxAtPos(&source->projectedPos, sfx);
}
PATCH_FUNC(0x80022f84, formPlayerSfx);

void OotForm_PlayVoice(Player* player, u16 sfx)
{
    Player_PlaySfx(player, sfx + *(u16*)((u8*)player->ageProperties + 0x92));
}

static void formDirectVoice(u16 sfx, Vec3f* pos, u8 token, f32* freq, f32* volume, s8* reverb)
{
    Audio_PlaySfxGeneral(formVoiceId(sfx), pos, token, freq, volume, reverb);
}
PATCH_CALL(0x809a7da0, formDirectVoice);
PATCH_CALL(0x80970940, formDirectVoice);
PATCH_CALL(0x809709c0, formDirectVoice);
PATCH_CALL(0x80970a18, formDirectVoice);

static void formVoiceAtPos(Vec3f* pos, u16 sfx)
{
    Sfx_PlaySfxAtPos(pos, formVoiceId(sfx));
}
PATCH_CALL(0x809d9b28, formVoiceAtPos);

static void formCenteredVoice(u16 sfx)
{
    Sfx_PlaySfxCentered(formVoiceId(sfx));
}
PATCH_CALL(0x80b0a058, formCenteredVoice);

static void formStopIdleVoices(Player* player)
{
    static const u16 voices[] = { 0x680f, 0x680e, 0x6811, 0x6808 };
    for (unsigned i = 0; i < ARRAY_COUNT(voices); ++i)
    {
        u16 sfx = voices[i] + *(u16*)((u8*)player->ageProperties + 0x92);
        Audio_StopSfxById(player->actor.id == ACTOR_PLAYER ? formVoiceId(sfx) : sfx);
    }
}
PATCH_FUNC(0x808306d0, formStopIdleVoices);

static void formCarriedVoice(Actor* actor, u16 sfx)
{
    Actor_PlaySfx_Flagged2(actor, actor->id == ACTOR_PLAYER ? formVoiceId(sfx) : sfx);
}
PATCH_CALL(0x8084dd90, formCarriedVoice);

static void formGuardSound(Player* player, u16 sfx)
{
    if (player->actor.id == ACTOR_PLAYER && OotPlayerForm() == ITEM_OOT_FORM_GORON)
        OotForm_PlaySfx(player, sfx == 0x181f ? 0x08ef : 0x08e7);
    else if (player->actor.id == ACTOR_PLAYER && OotPlayerForm() == ITEM_OOT_FORM_DEKU && sfx == 0x181f)
        OotForm_PlaySfx(player, 0x0835);
    else
        Player_PlaySfx(player, sfx);
}
PATCH_CALL(0x80832894, formGuardSound);
PATCH_CALL(0x80832934, formGuardSound);
PATCH_CALL(0x8083a534, formGuardSound);
PATCH_CALL(0x8084164c, formGuardSound);

static u16 formFloorSound(Player* player, u16 sfx)
{
    static const u16 offsets[] = { 0xf0, 0x150, 0x120, 0x80 };
    unsigned i = OotPlayerForm() - ITEM_OOT_FORM_DEKU;
    u16 sound = sfx + player->floorSfxOffset;
    u16 translated;
    if (player->actor.id == ACTOR_PLAYER && i < ARRAY_COUNT(offsets) &&
        comboEnemySfxId(sound + offsets[i], &translated))
        return translated;
    return sound + *(u16*)((u8*)player->ageProperties + 0x94);
}
PATCH_FUNC(0x80830790, formFloorSound);
