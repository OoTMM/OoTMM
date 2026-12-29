#include <combo/oot/form_combat.h>
#include <combo/oot_gameplay_memory.h>
#include <combo/actor_ovl.h>
#include <combo/dma.h>

s32 SurfaceType_GetMaterial(CollisionContext*, CollisionPoly*, s32);
static u32 sFormBanksVrom __attribute__((section(".data")));
EXPORT_SYMBOL(OOT_FORM_BANK_TABLE, sFormBanksVrom);

u32 Overlay_Load(u32, u32, u32, u32, void*);

void (*gFormAttackDistortion)(Camera*);
s32 (*gFormGoronBodyHit)(Player*, s32* invincibilityTimer);
void (*gFormGetItemCamera)(Camera*, f32*);
void (*gFormUpdateBodyBurn)(PlayState*, Player*);

s32 OotForm_FloorDamageType(s32 floorType, Player* player, PlayState* play)
{
    s32 type = floorType - FLOOR_TYPE_2;
    u32 (*isWallDamage)(CollisionContext*, CollisionPoly*, s32) = (void*)0x800347c8;

    if (type < 0 || type > FLOOR_TYPE_3 - FLOOR_TYPE_2)
        return -1;
    if (player == GET_PLAYER(play))
    {
        u8 form = OotPlayerForm();
        if (form == ITEM_OOT_FORM_GORON && player->actor.depthInWater <= 0.f &&
            !isWallDamage(&play->colCtx, player->actor.floorPoly, player->actor.floorBgId))
            return -1;
        if ((form == ITEM_OOT_FORM_DEKU || form == ITEM_OOT_FORM_ZORA) &&
            gFormUpdateBodyBurn && (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) &&
            player->actor.floorPoly &&
            SurfaceType_GetMaterial(&play->colCtx, player->actor.floorPoly, player->actor.floorBgId) == 7 &&
            !isWallDamage(&play->colCtx, player->actor.floorPoly, player->actor.floorBgId))
            return -1;
    }
    return type;
}

static void formBodyBurn(PlayState* play, Player* player)
{
    u8 form = player->actor.id == ACTOR_PLAYER ? OotPlayerForm() : ITEM_NONE;
    if (player->actor.id == ACTOR_PLAYER &&
        (form == ITEM_OOT_FORM_DEKU || form == ITEM_OOT_FORM_ZORA))
    {
        if (gFormUpdateBodyBurn && !OotForm_CutsceneFrame())
            gFormUpdateBodyBurn(play, player);
        return;
    }
    ((void (*)(PlayState*, Player*))OverlayAddr(0x80846d90))(play, player);
}
PATCH_CALL(0x80847200, formBodyBurn);
int (*gFormDrawHud)(PlayState*);
void (*gFormUpdateHud)(PlayState*, int);
void* gFormHudALabel;
Camera* gOotFormAimCamera;
void (*gFormAimCameraPrepare)(Camera*);
Camera* gOotMovementCamera;
s32 (*gOotMovementCameraUpdate)(Camera*, s16, s32 (*)(Camera*));
s16 gOotMovementView;
s16 (*gOotTravelAngle)(Camera*, s16, s16, s16);
const s16* gOotMovementCameraData;
s16 gOotMovementCameraMode;
s16 gOotMovementCameraSetting;

f32 OotForm_MovementCameraSpeed(Camera* camera, Vec3f* position, f32 limit)
{
    f32 speed = Math_Vec3f_DistXYZ(position, &camera->focalActorPosRot.pos);
    camera->xzSpeed = MIN(speed, limit);
    return limit > 0.f ? MIN(speed / limit, 1.8f) : 0.f;
}
Vec3f (*gOotMovementEye)(Vec3f*, VecSphGeo*, VecSphGeo*);

FormCombatActor* OotForm_CombatActor(PlayState* play)
{
    Actor* actor = play->actorCtx.actors[ACTORCAT_ITEMACTION].first;
    while (actor && actor->id != ACTOR_OOT_FORM_STRIKE)
        actor = actor->next;
    return actor && actor->update && actor->params == OotPlayerForm() ? (FormCombatActor*)actor : NULL;
}

static void formBreakableCsAction(PlayState* play, Actor* actor, u8 action)
{
    if (action == PLAYER_CSACTION_END)
    {
        if (GET_PLAYER(play)->csActor != actor)
            return;
    }
    else
    {
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (combat && combat->mmAttack == FORM_MM_ATTACK_GORON_PUNCH &&
            combat->action >= FORM_ACTION_PUNCH_LEFT && combat->action <= FORM_ACTION_FINISHER &&
            combat->punchTargetId == (actor ? actor->id : ACTOR_BG_BREAKWALL))
            return;
    }
    Player_SetCsActionWithHaltedActors(play, actor, action);
}

PATCH_CALL(0x808d797c, formBreakableCsAction);
PATCH_CALL(0x808d7a74, formBreakableCsAction);
PATCH_CALL(0x8090163c, formBreakableCsAction);

int OotForm_DeitySpinState(PlayState* play, Actor* effect, f32* charge)
{
    if (OotPlayerForm() != ITEM_OOT_FORM_FIERCE_DEITY)
        return FORM_DEITY_SPIN_NONE;
    FormCombatActor* combat = OotForm_CombatActor(play);
    if (!combat || combat->deitySpinActor != effect)
        return FORM_DEITY_SPIN_NONE;
    *charge = combat->deitySpinCharge;
    return combat->deitySpinReleased ? FORM_DEITY_SPIN_RELEASED : FORM_DEITY_SPIN_CHARGING;
}

void OotForm_DeitySpinDetach(PlayState* play, Actor* effect)
{
    if (OotPlayerForm() != ITEM_OOT_FORM_FIERCE_DEITY)
        return;
    FormCombatActor* combat = OotForm_CombatActor(play);
    if (combat && combat->deitySpinActor == effect)
        combat->deitySpinActor = NULL;
}

u8 OotForm_CombatAction(PlayState* play)
{
    FormCombatActor* combat = OotForm_CombatActor(play);
    return combat && combat->actor.update ? combat->action : FORM_ACTION_IDLE;
}

void (*gFormPlayerBgCheck)(PlayState*, Actor*, f32, f32, f32, u32) = Actor_UpdateBgCheckInfo;
void (*gFormPlayerMove)(Actor*) = Actor_UpdatePos;

FormCombatActor* OotForm_PrepareCombat(PlayState* play, Player* player)
{
    FormCombatActor* combat = OotForm_CombatActor(play);
    u8 form = OotPlayerForm();
    ActorOvl* slot = &gActorOvl[ACTOR_OOT_FORM_STRIKE];
    unsigned index = form - ITEM_OOT_FORM_DEKU;
    if (combat || slot->count || index > ITEM_OOT_FORM_FIERCE_DEITY - ITEM_OOT_FORM_DEKU || !gOotFormBank)
        return combat;
    if (comboDmaLoadFilePartial(slot, sFormBanksVrom, index * sizeof(*slot), sizeof(*slot)) != sizeof(*slot) ||
        !slot->vramStart || slot->vramEnd - slot->vramStart > gOotFormBankBytes)
        return NULL;
    slot->data = gOotFormBank;
    slot->type = 1;
    Overlay_Load(slot->vromStart, slot->vromEnd, slot->vramStart, slot->vramEnd, slot->data);
    return (FormCombatActor*)Actor_Spawn(&play->actorCtx, play, ACTOR_OOT_FORM_STRIKE,
        player->actor.world.pos.x, player->actor.world.pos.y, player->actor.world.pos.z, 0, 0, 0, form);
}

static int formRangedStrafe(Player* player)
{
    if (OotPlayerForm() == ITEM_OOT_FORM_DEKU && OotForm_CombatAction(gPlay) == FORM_ACTION_BUBBLE)
        return 1;
    return ((s32 (*)(Player*))0x800216f8)(player);
}
PATCH_CALL(0x80831580, formRangedStrafe);

static Vec3s formUpdateActiveCamera(Camera* camera)
{
    if (gOotFormAimCamera == camera && gFormAimCameraPrepare)
        gFormAimCameraPrepare(camera);
    Vec3s direction = ((Vec3s (*)(Camera*))0x8004860c)(camera);
    if (gFormAttackDistortion)
        gFormAttackDistortion(camera);
    return direction;
}
PATCH_CALL(0x8009bfb0, formUpdateActiveCamera);

static s32 formCameraMode(Camera* camera, s16 mode)
{
    if (OotPlayerForm() != ITEM_NONE)
    {
        FormCombatActor* combat = OotForm_CombatActor(gPlay);
        if (combat && combat->actor.update && combat->cameraMode)
            mode = combat->cameraMode(combat, camera, mode);
    }
    return ((s32 (*)(Camera*, s16))0x80049330)(camera, mode);
}
PATCH_CALL(0x80846ab4, formCameraMode);

static void formSetDoAction(PlayState* play, u16 action)
{
    if ((action == DO_ACTION_NONE || action == DO_ACTION_ATTACK) &&
        OotPlayerForm() == ITEM_OOT_FORM_ZORA)
    {
        Player* p = GET_PLAYER(play);
        FormCombatActor* combat = OotForm_CombatActor(play);
        if (combat && combat->zoraFinArmed && combat->action == FORM_ACTION_IDLE &&
            (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && p->speedXZ == 0.f && !p->focusActor &&
            !(p->stateFlags1 & (PLAYER_ACTOR_STATE_WATER | PLAYER_STATE1_Z_TARGETING |
                                PLAYER_STATE1_PARALLEL | PLAYER_STATE1_HOSTILE_LOCK_ON)) &&
            !(play->state.input[0].cur.button & (Z_TRIG | R_TRIG)))
            action = DO_ACTION_PUTAWAY;
    }
    Interface_SetDoAction(play, action);
}
PATCH_CALL(0x80845b10, formSetDoAction);
