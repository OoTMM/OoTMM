#define FORM_MASK ITEM_OOT_FORM_ZORA

#include "form_combat/combat.h"

void Form_ZoraEffectsUpdate(PlayState* play, Player* player, FormCombatActor* combat);
void Form_ZoraEffectsDestroy(PlayState* play);
int Form_ZoraWaterOwnsAction(FormCombatActor* combat, PlayState* play, Player* player);
void Form_ZoraMeleeTrail(PlayState* play, Vec3f* tip, Vec3f* base);

#include "form_combat/combat_actions.h"
#include "form_combat/guard.h"
#include "form_combat/aim.h"
#include "form_combat/hud.h"
#include "form_combat/flower_placer.h"
#include "form_combat/punch_poses.h"
#include "form_combat/melee.h"
#include "form_combat/camera_swing_update.h"
#include "form_combat/travel_camera.h"
#include "form_combat/parallel_camera.h"
#include "SwimCamera.h"
#include "Guitar.h"
#include "form_combat/instruments.h"

static ColliderCylinderInit sBarrierHitbox = {
    { COL_MATERIAL_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_TYPE_PLAYER, COLSHAPE_CYLINDER },
    { ELEM_MATERIAL_UNK2, { DMG_MAGIC_LIGHT, 0, 2 }, { 0, 0, 0 }, ATELEM_ON, ACELEM_NONE, OCELEM_NONE },
    { 50, 80, 0, { 0, 0, 0 } },
};

static void registerZoraBarrier(FormStrike* this, PlayState* play, Player* p)
{
    f32 feet = (p->bodyPartsPos[PLAYER_BODYPART_L_FOOT].y + p->bodyPartsPos[PLAYER_BODYPART_R_FOOT].y) * 0.5f;
    f32 head = p->bodyPartsPos[PLAYER_BODYPART_HEAD].y + 10.f;
    f32 deltaY = p->actor.world.pos.y - p->actor.prevPos.y;
    this->barrier.dim.yShift = (feet + head) * 0.5f + deltaY - 40.f - p->actor.world.pos.y;
    Collider_UpdateCylinder(&p->actor, &this->barrier);
    CollisionCheck_SetAT(play, &play->colChkCtx, &this->barrier.base);
}

static void throwFins(PlayState* play, Player* p)
{
    if (findItemAction(play, ACTOR_OOT_ZORA_FIN, -1)) return;
    s16 offset = p->focusActor ? 0x36b0 : -0x190;
    Actor* fins[2];
    for (int i = 0; i < 2; ++i) {
        Vec3f pos = p->bodyPartsPos[i ? PLAYER_BODYPART_R_HAND : PLAYER_BODYPART_L_HAND];
        if (i == 0) pos.y = p->actor.world.pos.y + 50.f;
        fins[i] = spawnAtPlayer(play, p, ACTOR_OOT_ZORA_FIN, pos, p->actor.shape.rot.y + offset, i);
        offset = -offset;
    }
    if (fins[0] && fins[1]) {
        fins[0]->child = fins[1];
        fins[1]->parent = fins[0];
    }
}

void Form_CancelZoraAction(FormCombatActor* combat, PlayState* play, Player* player)
{
    FormStrike* this = (FormStrike*)combat;
    if (combat->action != FORM_ACTION_ZORA_BARRIER)
        finish(this, play, player);
    combat->aiming = this->holdB = 0;
    player->upperLimbRot = player->headLimbRot = (Vec3s){0};
    player->upperLimbYawSecondary = 0;
}

#include "form_combat/punch.h"

static int zoraContextAction(PlayState* play, Player* p)
{
    return p->heldActor || p->doorType ||
        (p->interactRangeActor && (p->gi < 0 || play->interfaceCtx.unk_1f0 == DO_ACTION_GRAB)) ||
        (p->stateFlags2 & PLAYER_STATE2_CAN_ACCEPT_TALK_OFFER);
}

static int zoraTargeting(Player* p, Input* input)
{
    return (input->cur.button & Z_TRIG) || p->focusActor ||
        (p->stateFlags1 & (PLAYER_STATE1_Z_TARGETING | PLAYER_STATE1_PARALLEL | PLAYER_STATE1_HOSTILE_LOCK_ON));
}

s32 SurfaceType_GetMaterial(CollisionContext* colCtx, CollisionPoly* poly, s32 bgId);
s32 SurfaceType_IsIgnoredByEntities(CollisionContext* colCtx, CollisionPoly* poly, s32 bgId);

enum { SURFACE_MATERIAL_WOOD = 10, SURFACE_MATERIAL_DIRT_SOFT = 11 };

static void zoraKickWall(FormStrike* this, PlayState* play, Player* p)
{
    WeaponInfo* sweep = &this->sweep[0];
    if (!sweep->active || this->zoraKickSpeed < 0.f)
        return;
    int bounced = (this->blade[0].base.atFlags | this->blade[1].base.atFlags) & AT_BOUNCED;
    if (!bounced) {
        Vec3f from, diff, pos;
        CollisionPoly* poly;
        s32 bgId;
        f32 length = Math_Vec3f_DistXYZAndStoreDiff(&sweep->tip, &sweep->base, &diff);
        if (length == 0.f)
            return;
        f32 scale = (length + 10.f) / length;
        from.x = sweep->tip.x + diff.x * scale;
        from.y = sweep->tip.y + diff.y * scale;
        from.z = sweep->tip.z + diff.z * scale;
        if (!BgCheck_EntityLineTest1(&play->colCtx, &from, &sweep->tip, &pos, &poly, 1, 0, 0, 1, &bgId) ||
            SurfaceType_IsIgnoredByEntities(&play->colCtx, poly, bgId))
            return;
        int floor = SurfaceType_GetFloorType(&play->colCtx, poly, bgId);
        if (floor == 6 || floor == 8)
            return;
        s32 material = SurfaceType_GetMaterial(&play->colCtx, poly, bgId);
        if (material == SURFACE_MATERIAL_WOOD)
            CollisionCheck_SpawnShieldParticlesWood(play, &pos, &p->actor.projectedPos);
        else {
            pos.x += 8.f * COLPOLY_GET_NORMAL(poly->normal.x);
            pos.y += 8.f * COLPOLY_GET_NORMAL(poly->normal.y);
            pos.z += 8.f * COLPOLY_GET_NORMAL(poly->normal.z);
            CollisionCheck_SpawnShieldParticles(play, &pos);
            Player_PlaySfx(p, material == SURFACE_MATERIAL_DIRT_SOFT ? NA_SE_IT_WALL_HIT_SOFT : NA_SE_IT_WALL_HIT_HARD);
        }
    }
    Rumble_Request(0.f, 180, 20, 100);
    this->zoraKickSpeed = bounced ? -18.f : -14.f;
}

static int zoraJumpKick(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    Actor* actor = &p->actor;
    int grounded = (actor->bgCheckFlags & BGCHECKFLAG_GROUND) != 0;
    if (this->base.action != FORM_ACTION_ZORA_JUMPKICK && this->base.action != FORM_ACTION_ZORA_JUMPKICK_LAND) {
        if (this->base.action != FORM_ACTION_IDLE || this->finsInFlight || zoraContextAction(play, p))
            return 0;
        if (grounded) {
            if ((p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) ||
                !(input->press.button & A_BUTTON) ||
                !zoraTargeting(p, input) || stickDirection(play, p, input) > 0)
                return 0;
            input->press.button &= ~A_BUTTON;
        } else if (!(input->press.button & B_BUTTON))
            return 0;
        beginPunch(this, p, 1, 2);
        for (int i = 0; i < 2; ++i) {
            this->blade[i].elem.atDmgInfo.dmgFlags = DMG_JUMP_KOKIRI;
            this->blade[i].elem.atDmgInfo.damage = 2;
        }
        this->base.action = FORM_ACTION_ZORA_JUMPKICK;
        this->base.meleePose = &gPlayerAnim_pz_jumpAT;
        this->base.meleeRootMotion = 0;
        this->base.zoraFinArmed = 1;
        this->zoraKickFrame = this->zoraKickHitFrame = 0;
        actor->bgCheckFlags &= ~(BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH);
        ((void (*)(Player*, const ComboImportedPlayerAnimationHeader*, f32, PlayState*, u16))OverlayAddr(0x80836a40))(
            p, &gPlayerAnim_pz_jumpAT, grounded ? 4.5f : 4.05f, play, 0x6801);
        actor->velocity.y = grounded ? 4.5f : 4.05f;
        this->zoraKickSpeed = grounded ? 5.5f : 3.3f;
        this->zoraKickYaw = actor->shape.rot.y;
        p->speedXZ = actor->speed = this->zoraKickSpeed;
        p->yaw = actor->world.rot.y = this->zoraKickYaw;
    }
    if (this->base.action == FORM_ACTION_ZORA_JUMPKICK && this->zoraKickHitFrame >= 8)
        zoraKickWall(this, play, p);
    else if (this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND && this->zoraKickHitFrame == 2)
        zoraKickWall(this, play, p);
    if (this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND)
        Math_StepToF(&this->zoraKickSpeed, 0.f, 5.f);
    else if (this->zoraKickSpeed < 0.f)
        Math_StepToF(&this->zoraKickSpeed, 0.f, 0.05f);
    p->yaw = actor->world.rot.y = actor->shape.rot.y = this->zoraKickYaw;
    p->speedXZ = actor->speed = this->zoraKickSpeed;
    input->cur.stick_x = input->cur.stick_y = input->rel.stick_x = input->rel.stick_y = 0;
    input->cur.button &= ~A_BUTTON;
    input->press.button &= ~A_BUTTON;
    input->rel.button &= ~A_BUTTON;
    if (this->base.action == FORM_ACTION_ZORA_JUMPKICK)
        actor->gravity = -0.8f;
    return 1;
}

static int zoraFinChange(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    if (this->base.action != FORM_ACTION_FIN_CHANGE) {
        if (this->base.action != FORM_ACTION_IDLE || this->finsInFlight || OotForm_NativeRolling(p) ||
            !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) || zoraContextAction(play, p) || (input->cur.button & R_TRIG))
            return 0;
        int away = this->base.zoraFinArmed && (input->press.button & A_BUTTON) &&
            !(input->cur.button & Z_TRIG) && !p->focusActor &&
            ABS(input->rel.stick_x) < 20 && ABS(input->rel.stick_y) < 20;
        if (!away) {
            if (input->press.button & B_BUTTON)
                this->base.zoraFinArmed = 1;
            return 0;
        }
        finish(this, play, p);
        this->base.action = FORM_ACTION_FIN_CHANGE;
        this->base.meleePose = &gPlayerAnim_pz_bladeon;
        this->finChangeFrame = gPlayerAnim_pz_bladeon.frameCount - 1.f;
    }
    f32 previous = this->finChangeFrame;
    this->finChangeFrame = MAX(previous - 1.2f * R_UPDATE_RATE * 0.5f, 0.f);
    this->base.meleeFrame = this->finChangeFrame;
    this->base.zoraFinFrame = this->finChangeFrame;
    if (previous > 3.f && this->finChangeFrame <= 3.f) {
        this->base.zoraFinArmed = 0;
        Actor_PlaySfx(&p->actor, NA_SE_PL_CHANGE_ARMS);
    }
    input->cur.button &= ~A_BUTTON;
    input->press.button &= ~A_BUTTON;
    input->rel.button &= ~A_BUTTON;
    if (this->finChangeFrame == 0.f)
        finish(this, play, p);
    return 1;
}

static int zoraFins(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    int held = (input->cur.button & B_BUTTON) != 0;
    if (this->finsInFlight && !findItemAction(play, ACTOR_OOT_ZORA_FIN, -1))
    {
        this->finsInFlight = 0;
        finish(this, play, p);
        this->base.action = FORM_ACTION_FIN_CATCH;
        this->base.meleePose = &gPlayerAnim_pz_cuttercatch;
        this->base.meleeFrame = this->poseTime = 0;
        this->finChangeFrame = 0.f;
        Actor_PlaySfx(&p->actor, NA_SE_PL_CATCH_BOOMERANG);
        comboEnemySfxActor(&p->actor, 0x68a0);
        return 1;
    }
    if (this->base.action == FORM_ACTION_FIN_AIM)
    {
        if (this->base.meleePose != &gPlayerAnim_pz_cutterwaitanim)
        {
            if (this->finChangeFrame < this->base.meleePose->frameCount - 1.f) {
                this->finChangeFrame = MIN(this->finChangeFrame + R_UPDATE_RATE * 0.5f, this->base.meleePose->frameCount - 1.f);
                this->base.meleeFrame = this->finChangeFrame;
            }
            else
            {
                this->base.meleePose = &gPlayerAnim_pz_cutterwaitanim;
                this->finChangeFrame = this->base.meleeFrame = 0;
                Form_UpdateAim(&this->base, p, input);
            }
        }
        else
        {
            this->finChangeFrame += R_UPDATE_RATE * 0.5f;
            if (this->finChangeFrame >= gPlayerAnim_pz_cutterwaitanim.frameCount)
                this->finChangeFrame -= gPlayerAnim_pz_cutterwaitanim.frameCount;
            this->base.meleeFrame = this->finChangeFrame;
            if (!held) {
                this->base.action = FORM_ACTION_FIN_THROW;
                this->base.meleePose = &gPlayerAnim_pz_cutterattack;
                this->base.meleeFrame = this->poseTime = 0;
                this->finChangeFrame = 0.f;
            }
        }
        this->base.zoraFinFrame = this->finChangeFrame;
        return 1;
    }
    if (this->base.action == FORM_ACTION_FIN_THROW || this->base.action == FORM_ACTION_FIN_CATCH)
    {
        f32 previous = this->finChangeFrame;
        this->finChangeFrame = MIN(previous + R_UPDATE_RATE * 0.5f, this->base.meleePose->frameCount - 1.f);
        this->base.zoraFinFrame = this->finChangeFrame;
        if (this->base.action == FORM_ACTION_FIN_THROW && previous < 6.f && this->finChangeFrame >= 6.f)
        {
            p->actor.focus.rot.x = this->base.aimPitch;
            if (!p->focusActor) p->actor.shape.rot.y = this->base.aimYaw;
            throwFins(play, p);
            this->finsInFlight = findItemAction(play, ACTOR_OOT_ZORA_FIN, -1) != NULL;
            if (this->finsInFlight)
            {
                Actor_PlaySfx(&p->actor, NA_SE_IT_BOOMERANG_THROW);
                comboEnemySfxActor(&p->actor, 0x68a0);
            }
        }
        if (previous < this->base.meleePose->frameCount - 1.f)
            this->base.meleeFrame = this->finChangeFrame;
        else
            finish(this, play, p);
        return 1;
    }
    if (OotForm_NativeRolling(p))
        return 1;
    if (!held || this->holdB < 7 || this->finsInFlight ||
        (input->cur.button & R_TRIG) || !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND) || p->heldActor)
        return 0;
    int punching = this->base.action >= FORM_ACTION_PUNCH_LEFT && this->base.action <= FORM_ACTION_FINISHER;
    if (punching && (this->queuedPunch || (input->press.button & B_BUTTON)))
        return 0;
    if (this->base.action != FORM_ACTION_IDLE &&
        !(punching && (this->recovering || this->poseTime >= kPunches[1][this->combo].swing->frameCount)))
        return 0;
    static const ComboImportedPlayerAnimationHeader* const ready[] = {
        &gPlayerAnim_pz_cutterwaitA, &gPlayerAnim_pz_cutterwaitB, &gPlayerAnim_pz_cutterwaitC,
    };
    const ComboImportedPlayerAnimationHeader* pose = punching ? ready[this->combo] : &gPlayerAnim_pz_cutterwaitanim;
    finish(this, play, p);
    this->base.action = FORM_ACTION_FIN_AIM;
    p->upperLimbRot = p->headLimbRot = (Vec3s){0};
    p->upperLimbYawSecondary = 0;
    p->actor.focus.rot.x = 0;
    p->actor.focus.rot.y = p->actor.shape.rot.y;
    this->base.aiming = 0;
    this->base.aimYaw = p->actor.shape.rot.y;
    this->base.aimPitch = 0;
    this->base.meleePose = pose;
    this->base.meleeFrame = this->poseTime = 0;
    this->finChangeFrame = 0.f;
    this->base.zoraFinFrame = 0.f;
    this->base.zoraFinArmed = 1;
    return 1;
}

static int zoraBarrier(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    int swimming = OotForm_ZoraSwimming() || ((p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
        !(gOotFormZoraSink && (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND)));
    int active = (input->cur.button & R_TRIG) && (swimming || (input->cur.button & B_BUTTON));
    s16 available = comboIsChateauActive() ? 16 : gSave.info.playerData.magic;
    s16 target = active && gSave.info.playerData.isMagicAcquired && gSaveContext.magicState == MAGIC_STATE_IDLE ?
        MIN(available, 16) * 255 / 16 : 0;
    int previousAlpha = this->base.barrierAlpha;
    Math_StepToS(&this->base.barrierAlpha, target, 50);
    u16 barrierSfx;
    if ((previousAlpha || this->base.barrierAlpha) && comboEnemySfxId(0x09af - SFX_FLAG, &barrierSfx))
        Player_PlaySfx(p, barrierSfx);
    if (target && this->base.action != FORM_ACTION_ZORA_BARRIER) {
        finish(this, play, p);
        this->base.action = FORM_ACTION_ZORA_BARRIER;
        this->holdB = 0;
    } else if (!target && this->base.action == FORM_ACTION_ZORA_BARRIER) {
        finish(this, play, p);
    }
    if (this->base.barrierAlpha) {
        if (!previousAlpha) {
            for (unsigned i = 0; i < 2 && gSave.info.playerData.magic > 0; ++i)
                Magic_Decrement();
            this->barrierMagicTimer = 10;
        }
        if (--this->barrierMagicTimer == 0) {
            if (gSave.info.playerData.magic > 0)
                Magic_Decrement();
            this->barrierMagicTimer = 10;
        }
        flashFormMagic(this);
    } else if (previousAlpha)
        resetFormMagic(this, play);
    return target != 0;
}

void Form_SweepArmFin(FormCombatActor* combat, PlayState* play, Player* p, int right)
{
    static Vec3f tips[3] = { {-2500,1400,1100}, {-2900,1000,1500}, {-2100,1800,700} };
    static Vec3f bases[3] = { {900,300,100}, {1300,700,-300}, {500,-100,500} };
    FormStrike* this = (FormStrike*)combat;
    if (combat->action == FORM_ACTION_PUNCH_LEFT + right && !this->recovering &&
        this->punchHitFrame <= kPunches[1][right].lastHit)
        sweepMelee(this, play, p, tips, bases);
}

static void drawZoraBarrier(FormCombatActor* combat, PlayState* play, u8* object, u32 oldSegment, int swimming)
{
    if (!combat->barrierAlpha)
        return;
    FormZoraSwimState* state = combat->swimState;
    if (!swimming && state && (state->phase == FORM_SWIM_FAST || state->phase == FORM_SWIM_AIR ||
        (state->phase == FORM_SWIM_START && state->frame >= 13.f)))
        return;
    int alpha = combat->barrierAlpha;
    Vtx* vertices = (Vtx*)(object + 0x11210);
    const u8* vertexAlpha = object + 0x11710;
    for (int i = 0; i < 80; ++i)
        vertices[i].v.cn[3] = (vertexAlpha[i] * alpha) >> 8;

    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_XLU_DISP++, 6, object);
    AnimatedMat_DrawXlu(play, (AnimatedMaterial*)(object + 0x12a80));
    Matrix_Push();
    Matrix_RotateXS(swimming ? -0x8000 : -0x4000, MTXMODE_APPLY);
    Matrix_Translate(0.f, 0.f, swimming ? -4000.f : -1800.f, MTXMODE_APPLY);
    f32 scale = alpha * (10.f / 51.f);
    Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
    gSPDisplayList(POLY_XLU_DISP++, 0x06011760);
    gSPSegment(POLY_XLU_DISP++, 6, oldSegment);
    Matrix_Pop();
    CLOSE_DISPS();
}

#include "form_combat/punch_draw.h"
#include "form_combat/player_actions.h"

static void updateFormInput(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    if (input->cur.button & B_BUTTON) {
        if (this->holdB < 30) ++this->holdB;
    } else this->holdB = 0;
    int onFloor = !OotForm_ZoraSwimming() &&
        (!(p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) ||
         (gOotFormZoraSink && (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND)));
    int kick = this->base.action == FORM_ACTION_ZORA_JUMPKICK ||
        this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND ||
        (!OotForm_ZoraSwimming() && gOotFormZoraSink &&
         p->actionFunc == OverlayAddr(0x808421c8));
    if (!zoraBarrier(this, play, p, input)) {
        if ((input->cur.button & R_TRIG) && onFloor) {
            finish(this, play, p);
            this->base.aiming = 0;
        } else {
            int finAction = this->finsInFlight || this->base.action == FORM_ACTION_FIN_AIM ||
                this->base.action == FORM_ACTION_FIN_THROW || this->base.action == FORM_ACTION_FIN_CATCH;
            int fins = (onFloor || finAction) && zoraFins(this, play, p, input);
            if (!fins && (onFloor || kick) && !zoraJumpKick(this, play, p, input) && !zoraFinChange(this, play, p, input))
                punch(this, play, p, input);
        }
    }
}

static void afterFormMovement(FormStrike* this, PlayState* play, Player* p)
{
    FormCombatActor* combat = &this->base;
    if (combat->barrierAlpha)
        registerZoraBarrier(this, play, p);
    if (p->equippedItemAction != PLAYER_IA_NONE)
        combat->zoraFinArmed = 0;
    if (combat->action == FORM_ACTION_ZORA_JUMPKICK || combat->action == FORM_ACTION_ZORA_JUMPKICK_LAND) {
        if (combat->action == FORM_ACTION_ZORA_JUMPKICK && (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
            u8 pendingMovement = p->skelAnime.moveFlags & 8;
            Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 0);
            LinkAnimation_PlayOnce(play, &p->skelAnime, Player_GetIdleAnimOoT(p));
            p->skelAnime.moveFlags = pendingMovement ? 0x10 : 0;
            combat->action = FORM_ACTION_ZORA_JUMPKICK_LAND;
            combat->meleePose = &gPlayerAnim_pz_jumpATend;
            combat->meleeFrame = this->zoraKickHitFrame = 0;
            this->zoraKickFrame = 0.f;
            combat->meleeRootMotion = 1;
        } else {
            f32 previous = this->zoraKickFrame;
            f32 last = combat->meleePose->frameCount - 1.f;
            this->zoraKickFrame = MIN(previous + R_UPDATE_RATE / 3.f, last);
            if (combat->action == FORM_ACTION_ZORA_JUMPKICK && previous < 6.f && this->zoraKickFrame >= 6.f)
                Player_PlaySfx(p, NA_SE_IT_SWORD_SWING);
            if (combat->action == FORM_ACTION_ZORA_JUMPKICK_LAND && previous == 0.f && this->zoraKickSpeed >= 0.f)
                Player_PlaySfx(p, NA_SE_IT_SWORD_SWING_HARD);
            this->zoraKickHitFrame = combat->action == FORM_ACTION_ZORA_JUMPKICK ? this->zoraKickFrame : previous;
            combat->meleeFrame = this->zoraKickFrame;
            if (combat->action == FORM_ACTION_ZORA_JUMPKICK_LAND && previous >= last)
                finish(this, play, p);
        }
        combat->zoraFinFrame = this->zoraKickFrame;
        p->yaw = p->actor.world.rot.y = p->actor.shape.rot.y = this->zoraKickYaw;
        p->speedXZ = p->actor.speed = this->zoraKickSpeed;
        if (combat->action == FORM_ACTION_ZORA_JUMPKICK)
            p->actor.gravity = -0.8f;
    }
}
static s32 zoraParallelCamera(Camera* camera, s16 view)
{
    sHeight = 68.f;
    return updateParallel(camera, view);
}

static s16 formMovementCameraMode(FormCombatActor* combat, Camera* camera, s16 mode)
{
    Player* p = GET_PLAYER(camera->play);
    FormTravelCamera travel = { .mode = mode };
    int field = fieldCamera(camera);
    int water = camera->setting == CAM_SET_NORMAL3;
    int active = followCamera(camera, p);
    int moving = movementCameraMode(mode);
    if (active && (field || water) && (moving || travel.mode == 2 || travel.mode == 4)) {
        if (combat->swimState) {
            const FormZoraSwimState* swim = combat->swimState;
            travel.swimAir = swim->phase == FORM_SWIM_AIR;
            int dash = swim->phase == FORM_SWIM_FAST || (swim->phase == FORM_SWIM_START && swim->frame >= 13.f);
            /* MM uses NORMAL3/GORONDASH underwater. OoT water boxes can
             * keep a field or dungeon follow setting while Zora swims. */
            if (dash || (water && travel.swimAir)) {
                travel.update = Form_UpdateSwimCamera;
                travel.view = dash ? SWIM_CAM_DASH : SWIM_CAM_BREACH;
                sSwim.bank = swim->bank;
            } else if (water && !p->focusActor && moving && !combat->aiming) {
                s16 aimMode = Form_AimCameraMode(combat, camera, travel.mode);
                travel.aimResolved = 1;
                if (aimMode == travel.mode) {
                    travel.engineMode = !!(p->stateFlags1 & (PLAYER_STATE1_PARALLEL | PLAYER_STATE1_LOCK_ON_FORCED_TO_RELEASE));
                    travel.update = travel.engineMode ? zoraParallelCamera : Form_UpdateSwimCamera;
                    travel.view = travel.engineMode ? 4 : SWIM_CAM_SURFACE;
                } else {
                    travel.mode = aimMode;
                }
            }
        }
    }
    return applyTravelCamera(combat, camera, travel);
}

static void combatLimb(FormCombatActor* combat, Player* p, int limb, Gfx** dl, Vec3f* pos, Vec3s* rot)
{
    Form_AimLimb(combat, p, limb, dl, pos, rot);
    Form_ZoraLimb(combat, p, limb, dl, pos, rot);
}

static void drawFormAttack(FormStrike* this, PlayState* play, Player* p, int limb)
{
    Form_DrawZoraFins(&this->base, play, p, limb);
    drawPunch(this, play, p, limb);
}

static void initForm(FormStrike* this)
{
    this->base.waterOwnsAction = Form_ZoraWaterOwnsAction;
    this->base.waterEffects = Form_ZoraWaterEffects;
    this->base.drawBarrier = drawZoraBarrier;
    this->base.updateZoraSwim = Form_UpdateZoraSwim;
    this->base.afterZoraSwim = Form_AfterZoraSwim;
    this->base.cameraMode = formMovementCameraMode;
    this->base.aimLimb = combatLimb;
}

static void updateFormEffects(FormStrike* this, PlayState* play)
{
    Form_ZoraEffectsUpdate(play, GET_PLAYER(play), &this->base);
}

#include "form_combat/controller.h"
