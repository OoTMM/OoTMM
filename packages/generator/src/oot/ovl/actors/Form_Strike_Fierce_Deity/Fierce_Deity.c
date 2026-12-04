#define FORM_MASK ITEM_OOT_FORM_FIERCE_DEITY

#include "form_combat/combat.h"
#include "form_combat/combat_actions.h"
#include "form_combat/hud.h"
#include "form_combat/flower_placer.h"
#include "form_combat/melee.h"
#include "form_combat/instruments.h"

typedef struct
{
    const ComboImportedPlayerAnimationHeader* attack;
    const ComboImportedPlayerAnimationHeader* recovery;
    const ComboImportedPlayerAnimationHeader* targetedRecovery;
    u8 firstHit;
    u8 lastHit;
} SwordAnimation;

extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_anchor_LLside_kiru_endL;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_anchor_LLside_kiru_finsh_endR;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_anchor_LRside_kiru_endR;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_anchor_LRside_kiru_finsh_endL;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_anchor_Lnormal_kiru_endR;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_anchor_Lnormal_kiru_finsh_endR;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_anchor_Lpierce_kiru_endL;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_anchor_Lpierce_kiru_finsh_endR;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_anchor_Lrolling_kiru_endR;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_LLside_kiru;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_LLside_kiru_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_LLside_kiru_finsh;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_LLside_kiru_finsh_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_LRside_kiru;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_LRside_kiru_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_LRside_kiru_finsh;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_LRside_kiru_finsh_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lnormal_kiru;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lnormal_kiru_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lnormal_kiru_finsh;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lnormal_kiru_finsh_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lpierce_kiru;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lpierce_kiru_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lpierce_kiru_finsh;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lpierce_kiru_finsh_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lpower_jump_kiru;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lpower_jump_kiru_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lpower_jump_kiru_hit;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lpower_kiru_start;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lpower_kiru_wait;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lpower_kiru_wait_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lrolling_kiru;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Lrolling_kiru_end;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Wrolling_kiru;
extern const ComboImportedPlayerAnimationHeader gPlayerAnim_link_fighter_Wrolling_kiru_end;

static const SwordAnimation sDeitySwordAnimations[PLAYER_MWA_MAX] = {
    [PLAYER_MWA_FORWARD_SLASH_2H] = { &gPlayerAnim_link_fighter_Lnormal_kiru,
        &gPlayerAnim_link_fighter_Lnormal_kiru_end, &gPlayerAnim_link_anchor_Lnormal_kiru_endR, 1, 4 },
    [PLAYER_MWA_FORWARD_COMBO_2H] = { &gPlayerAnim_link_fighter_Lnormal_kiru_finsh,
        &gPlayerAnim_link_fighter_Lnormal_kiru_finsh_end, &gPlayerAnim_link_anchor_Lnormal_kiru_finsh_endR, 1, 7 },
    [PLAYER_MWA_RIGHT_SLASH_2H] = { &gPlayerAnim_link_fighter_LLside_kiru,
        &gPlayerAnim_link_fighter_LLside_kiru_end, &gPlayerAnim_link_anchor_LLside_kiru_endL, 0, 5 },
    [PLAYER_MWA_RIGHT_COMBO_2H] = { &gPlayerAnim_link_fighter_LLside_kiru_finsh,
        &gPlayerAnim_link_fighter_LLside_kiru_finsh_end, &gPlayerAnim_link_anchor_LLside_kiru_finsh_endR, 3, 8 },
    [PLAYER_MWA_LEFT_SLASH_2H] = { &gPlayerAnim_link_fighter_LRside_kiru,
        &gPlayerAnim_link_fighter_LRside_kiru_end, &gPlayerAnim_link_anchor_LRside_kiru_endR, 0, 5 },
    [PLAYER_MWA_LEFT_COMBO_2H] = { &gPlayerAnim_link_fighter_LRside_kiru_finsh,
        &gPlayerAnim_link_fighter_LRside_kiru_finsh_end, &gPlayerAnim_link_anchor_LRside_kiru_finsh_endL, 1, 5 },
    [PLAYER_MWA_STAB_2H] = { &gPlayerAnim_link_fighter_Lpierce_kiru,
        &gPlayerAnim_link_fighter_Lpierce_kiru_end, &gPlayerAnim_link_anchor_Lpierce_kiru_endL, 0, 3 },
    [PLAYER_MWA_STAB_COMBO_2H] = { &gPlayerAnim_link_fighter_Lpierce_kiru_finsh,
        &gPlayerAnim_link_fighter_Lpierce_kiru_finsh_end, &gPlayerAnim_link_anchor_Lpierce_kiru_finsh_endR, 1, 8 },
    [PLAYER_MWA_JUMPSLASH_START] = { &gPlayerAnim_link_fighter_Lpower_jump_kiru,
        &gPlayerAnim_link_fighter_Lpower_jump_kiru_hit, &gPlayerAnim_link_fighter_Lpower_jump_kiru_hit, 7, 99 },
    [PLAYER_MWA_JUMPSLASH_FINISH] = { &gPlayerAnim_link_fighter_Lpower_jump_kiru_hit,
        &gPlayerAnim_link_fighter_Lpower_jump_kiru_end, &gPlayerAnim_link_fighter_Lpower_jump_kiru_end, 1, 2 },
    [PLAYER_MWA_SPIN_ATTACK_2H] = { &gPlayerAnim_link_fighter_Lrolling_kiru,
        &gPlayerAnim_link_fighter_Lrolling_kiru_end, &gPlayerAnim_link_anchor_Lrolling_kiru_endR, 0, 15 },
    [PLAYER_MWA_BIG_SPIN_2H] = { &gPlayerAnim_link_fighter_Wrolling_kiru,
        &gPlayerAnim_link_fighter_Wrolling_kiru_end, &gPlayerAnim_link_anchor_Lrolling_kiru_endR, 0, 16 },
};

static void drawSword(Actor* actor, PlayState* play, Player* p)
{
    FormStrike* this = (FormStrike*)actor;
    static Vec3f tips[] = { {5500,400,0}, {6700,-400,1000}, {6700,1400,-1000} };
    static Vec3f bases[] = { {0,400,0}, {0,1400,-1000}, {0,-400,1000} };
    if (!this->swordActive)
    {
        if (this->sweep[0].active)
        {
            EffectBlure* effect = Effect_GetByIndex(p->meleeWeaponEffectIndex);
            if (effect)
                EffectBlure_AddSpace(effect);
        }
        for (int i = 0; i < 3; ++i)
            this->sweep[i].active = 0;
        return;
    }
    sweepMelee(this, play, p, tips, bases);
}

static unsigned deityPoseLength(const ComboImportedPlayerAnimationHeader* pose)
{
    if ((u32)pose < 0x80000000)
        pose = SEGMENTED_TO_VIRTUAL(pose);
    return pose->frameCount;
}

static void deityReadStick(FormStrike* this, PlayState* play, Input* input)
{
    if (this->swordInputFrame + 1 != play->gameplayFrames)
        memset(this->swordSpinAngles, -1, sizeof(this->swordSpinAngles));
    this->swordInputFrame = play->gameplayFrames;
    this->swordSpinIndex = (this->swordSpinIndex + 1) % ARRAY_COUNT(this->swordSpinAngles);
    s8 angle = -1;
    if (SQ((int)input->rel.stick_x) + SQ((int)input->rel.stick_y) >= 55 * 55)
        angle = (u16)(Math_Atan2S(input->rel.stick_y, -input->rel.stick_x) + 0x2000) >> 9;
    this->swordSpinAngles[this->swordSpinIndex] = angle;
}

static int deityCanSpin(FormStrike* this)
{
    s8 angles[4];
    for (int i = 0; i < ARRAY_COUNT(angles); ++i)
    {
        if (this->swordSpinAngles[i] < 0)
            return 0;
        angles[i] = this->swordSpinAngles[i] * 2;
    }
    s8 first = angles[0] - angles[1];
    if (ABS(first) < 10)
        return 0;
    for (int i = 1; i < ARRAY_COUNT(angles) - 1; ++i)
    {
        s8 next = angles[i] - angles[i + 1];
        if (ABS(next) < 10 || next * first < 0)
            return 0;
    }
    return 1;
}

static void deitySetPose(FormStrike* this, const ComboImportedPlayerAnimationHeader* pose, f32 frame)
{
    this->base.meleePose = pose;
    this->swordFrame = frame;
    this->base.meleeFrame = frame;
}

static int deityAdvancePose(FormStrike* this, f32 step, int loop)
{
    f32 length = deityPoseLength(this->base.meleePose);
    if (!loop && this->swordFrame >= length - 1.f)
        return 1;
    this->swordFrame += step;
    if (loop)
    {
        if (this->swordFrame >= length)
            this->swordFrame -= length;
    }
    else if (this->swordFrame > length - 1.f)
        this->swordFrame = length - 1.f;
    this->base.meleeFrame = this->swordFrame;
    return 0;
}

static void endDeityPose(FormStrike* this, PlayState* play, Player* p)
{
    s8 timer = this->swordComboTimer;
    u8 combo = this->slashCount;
    finish(this, play, p);
    this->swordComboTimer = timer;
    this->slashCount = combo;
}

static void deityBeam(PlayState* play, Player* p)
{
    if (!gSave.info.playerData.isMagicAcquired || !gSave.info.playerData.magic ||
        gSaveContext.magicState != MAGIC_STATE_IDLE)
        return;
    Vec3f pos = p->bodyPartsPos[PLAYER_BODYPART_WAIST];
    s16 pitch = p->focusActor ? Math_Vec3f_Pitch(&pos, &p->focusActor->focus.pos) : 0;
    Actor* beam = Actor_Spawn(&play->actorCtx, play, ACTOR_OOT_SWORD_BEAM,
        pos.x, pos.y, pos.z, pitch, p->actor.shape.rot.y, 0, 0);
    if (beam && beam->update)
        Magic_Decrement();
}

static void beginDeitySlash(FormStrike* this, PlayState* play, Player* p, int move, int targeted)
{
    int strong = move == PLAYER_MWA_JUMPSLASH_START || move == PLAYER_MWA_JUMPSLASH_FINISH;
    int spin = move >= PLAYER_MWA_SPIN_ATTACK_1H;
    this->swordMove = move;
    this->swordYaw = p->actor.shape.rot.y;
    this->swordActive = this->swordCharging = this->swordChargeTime = this->swordSound = this->swordLunge = 0;
    this->swordSpeed = 0.f;
    this->base.action = FORM_ACTION_DEITY_SLASH;
    deitySetPose(this, sDeitySwordAnimations[move].attack, 0.f);
    this->recovering = 0;
    this->swordComboTimer = deityPoseLength(this->base.meleePose) + 4;
    this->base.mmAttack = spin ? 24 : 9;
    for (int i = 0; i < 3; ++i)
        this->sweep[i].active = 0;
    for (int i = 0; i < 2; ++i)
    {
        this->blade[i].elem.atDmgInfo.dmgFlags = strong ? DMG_JUMP_GIANT : spin ? DMG_SPIN_GIANT : DMG_SLASH_GIANT;
        this->blade[i].elem.atDmgInfo.damage = strong ? 8 : 4;
        this->blade[i].base.atFlags &= ~(AT_HIT | AT_BOUNCED);
    }
    if (targeted && !strong && !spin)
        deityBeam(play, p);
}

static void deitySwingSound(FormStrike* this, Player* p)
{
    if (this->swordSound)
        return;
    this->swordSound = 1;
    int move = this->swordMove;
    int strong = move == PLAYER_MWA_JUMPSLASH_START || move == PLAYER_MWA_JUMPSLASH_FINISH;
    int spin = move >= PLAYER_MWA_SPIN_ATTACK_1H;
    int finisher = move < PLAYER_MWA_FLIPSLASH_START && (move & 2);
    if (!strong)
        comboEnemySfxActor(&p->actor, (spin || finisher) ? 0x6801 : 0x6800);
    if (!spin)
        Actor_PlaySfx(&p->actor, finisher ? NA_SE_IT_SWORD_SWING_HARD : NA_SE_IT_HAMMER_SWING);
}

static void updateFormInput(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    deityReadStick(this, play, input);
    int targeted = (input->cur.button & Z_TRIG) ||
        (p->stateFlags1 & (PLAYER_STATE1_HOSTILE_LOCK_ON | PLAYER_STATE1_FRIENDLY_ACTOR_FOCUS | PLAYER_STATE1_PARALLEL));
    int airborne = !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND);
    int press = !!(input->press.button & B_BUTTON);
    int held = !!(input->cur.button & B_BUTTON);
    int dir = stickDirection(play, p, input);
    int jump = !airborne && targeted && (input->press.button & A_BUTTON) &&
        dir <= 0 && !p->doorType && !p->interactRangeActor && !(p->stateFlags2 & PLAYER_STATE2_CAN_ACCEPT_TALK_OFFER);
    f32 motionSpeed = this->base.action == FORM_ACTION_DEITY_SLASH ? this->swordSpeed : p->speedXZ;
    f32 normalStep = R_UPDATE_RATE * 0.5f;
    f32 attackStep = R_UPDATE_RATE * (1.f / 3.f);
    if (this->swordComboTimer > 0)
        --this->swordComboTimer;
    else if (this->swordComboTimer < 0)
        ++this->swordComboTimer;
    else
        this->slashCount = 0;
    if (!held && this->swordComboTimer > 0)
        this->swordComboTimer = -this->swordComboTimer;
    this->swordActive = this->base.meleeRootMotion = 0;

    if (this->swordCharging)
    {
        if (this->swordCharging == 1)
        {
            if (deityAdvancePose(this, normalStep, 0))
            {
                deitySetPose(this, &gPlayerAnim_link_fighter_Lpower_kiru_wait, 0.f);
                this->swordCharging = 2;
            }
        }
        else
        {
            deityAdvancePose(this, normalStep, 1);
        }
        if (this->swordCharging >= 2)
        {
            unsigned limit = gOotExtraFlags.spinUpgrade ? 50 : 25;
            if (this->swordChargeTime < limit)
                ++this->swordChargeTime;
            if (this->swordCharging == 2)
            {
                if (this->swordChargeTime >= 5)
                {
                    this->swordCharging = 3;
                    this->slashCount = 0;
                }
                else if (!held)
                {
                    this->swordCharging = 0;
                    this->recovering = 1;
                    deitySetPose(this, &gPlayerAnim_link_fighter_Lpower_kiru_wait_end, 0.f);
                }
            }
            else if (!held)
            {
                int move = this->swordChargeTime >= 43 || deityCanSpin(this) ?
                    PLAYER_MWA_BIG_SPIN_2H : PLAYER_MWA_SPIN_ATTACK_2H;
                this->slashCount = 1;
                beginDeitySlash(this, play, p, move, targeted);
                this->swordLunge = dir == 0;
                if (p->invincibilityTimer > -8)
                    p->invincibilityTimer = -8;
            }
        }
        goto pose;
    }

    if (this->base.action == FORM_ACTION_DEITY_SLASH && this->base.meleePose && !this->recovering)
    {
        const SwordAnimation* sequence = &sDeitySwordAnimations[this->swordMove];
        if (this->swordMove == PLAYER_MWA_JUMPSLASH_START)
        {
            deityAdvancePose(this, attackStep, 0);
            if (!airborne)
            {
                this->slashCount = 3;
                beginDeitySlash(this, play, p, PLAYER_MWA_JUMPSLASH_FINISH, targeted);
            }
            else
            {
                if (this->swordFrame >= 6.f)
                    deitySwingSound(this, p);
                if (this->swordFrame >= 6.f && this->swordFrame <= sequence->lastHit)
                    this->swordActive = this->swordFrame >= sequence->firstHit ? 1 : -1;
            }
        }
        else
        {
            deitySwingSound(this, p);
            if (this->swordLunge && this->swordFrame == 0.f)
            {
                this->swordLunge = 0;
                this->swordSpeed = 15.f;
            }
            Math_StepToF(&this->swordSpeed, 0.f, 5.f);
            if (this->swordFrame <= sequence->lastHit)
                this->swordActive = this->swordFrame >= sequence->firstHit ? 1 : -1;
            if (deityAdvancePose(this, attackStep, 0))
            {
                this->swordActive = 0;
                this->recovering = 1;
                deitySetPose(this, (p->stateFlags1 & PLAYER_STATE1_HOSTILE_LOCK_ON) ?
                    sequence->targetedRecovery : sequence->recovery, 0.f);
            }
        }
        goto pose;
    }

    if (this->base.action == FORM_ACTION_DEITY_SLASH && this->base.meleePose && this->recovering &&
        deityAdvancePose(this, normalStep * ((p->stateFlags1 & PLAYER_ACTOR_STATE_WATER) ? 0.5f : 1.f), 0))
        endDeityPose(this, play, p);
    if (held && !airborne && this->swordComboTimer == 1)
    {
        this->swordCharging = 1;
        this->swordChargeTime = this->recovering = 0;
        this->swordSpeed = 0.f;
        this->swordYaw = p->actor.shape.rot.y;
        this->base.action = FORM_ACTION_DEITY_SLASH;
        deitySetPose(this, &gPlayerAnim_link_fighter_Lpower_kiru_start, 8.f);
        goto pose;
    }
    if (press || jump)
    {
        int move;
        if (jump || airborne)
        {
            move = PLAYER_MWA_JUMPSLASH_START;
            this->slashCount = 1;
        }
        else
        {
            if (deityCanSpin(this))
                move = PLAYER_MWA_SPIN_ATTACK_2H;
            else if (dir < 0)
                move = targeted ? PLAYER_MWA_FORWARD_SLASH_2H : PLAYER_MWA_RIGHT_SLASH_2H;
            else if (dir == 0)
                move = targeted ? PLAYER_MWA_STAB_2H : PLAYER_MWA_FORWARD_SLASH_2H;
            else
                move = dir == 3 ? PLAYER_MWA_LEFT_SLASH_2H : PLAYER_MWA_RIGHT_SLASH_2H;
            if (this->swordMove != move || this->slashCount >= 3)
                this->slashCount = 0;
            if (++this->slashCount == 3)
                move += 2;
        }
        if (jump || (airborne && move == PLAYER_MWA_JUMPSLASH_START))
        {
            void (*startJump)(Player*, const ComboImportedPlayerAnimationHeader*, f32, PlayState*, u16) = OverlayAddr(0x80836a40);
            input->press.button &= ~A_BUTTON;
            startJump(p, sDeitySwordAnimations[PLAYER_MWA_JUMPSLASH_START].attack, jump ? 5.f : 4.5f, play, 0x6801);
            p->actor.bgCheckFlags &= ~(BGCHECKFLAG_GROUND | BGCHECKFLAG_GROUND_TOUCH);
            p->actor.velocity.y = jump ? 5.f : 4.5f;
            p->speedXZ = p->actor.speed = jump ? 5.f : 3.f;
            p->yaw = p->actor.world.rot.y = p->actor.shape.rot.y;
            airborne = 1;
        }
        beginDeitySlash(this, play, p, move, targeted);
        this->swordLunge = !airborne && dir == 0 && move < PLAYER_MWA_FLIPSLASH_START;
    }
    else if (this->recovering &&
               (airborne || SQ((int)input->rel.stick_x) + SQ((int)input->rel.stick_y) > 8 * 8))
    {
        endDeityPose(this, play, p);
        return;
    }

pose:
    if (this->base.action == FORM_ACTION_DEITY_SLASH && this->base.meleePose && !airborne)
    {
        this->base.meleeRootMotion = !this->swordCharging &&
            this->base.meleePose != &gPlayerAnim_link_fighter_Lpower_kiru_wait_end;
        p->actor.speed = p->speedXZ = motionSpeed;
        p->yaw = p->actor.world.rot.y = p->actor.shape.rot.y = this->swordYaw;
        input->cur.stick_x = input->cur.stick_y = input->rel.stick_x = input->rel.stick_y = 0;
        if (!p->doorType && !p->interactRangeActor && !(p->stateFlags2 & PLAYER_STATE2_CAN_ACCEPT_TALK_OFFER))
        {
            input->cur.button &= ~A_BUTTON;
            input->press.button &= ~A_BUTTON;
            input->rel.button &= ~A_BUTTON;
        }
    }
}

static void afterDeityUpdate(FormCombatActor* combat, PlayState* play, Player* p)
{
    FormStrike* this = (FormStrike*)combat;
    if (FORM_MASK != ITEM_OOT_FORM_FIERCE_DEITY || combat->action != FORM_ACTION_DEITY_SLASH || !combat->meleePose)
        return;
    if (!this->recovering && !this->swordCharging && this->swordMove == PLAYER_MWA_JUMPSLASH_START &&
        (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND))
    {
        u8 pendingMovement = p->skelAnime.moveFlags & 8;
        s16 yaw = p->actor.shape.rot.y;
        Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 0);
        ((void (*)(PlayState*, SkelAnime*, LinkAnimationHeader*))0x8008c178)(
            play, &p->skelAnime, Player_GetIdleAnimOoT(p));
        p->skelAnime.moveFlags = pendingMovement ? 0x10 : 0;
        p->actor.shape.rot.y = yaw;
        this->slashCount = 3;
        beginDeitySlash(this, play, p, PLAYER_MWA_JUMPSLASH_FINISH, 0);
        combat->meleeRootMotion = 1;
    }
    if (p->actor.bgCheckFlags & BGCHECKFLAG_GROUND)
    {
        p->yaw = p->actor.world.rot.y = p->actor.shape.rot.y = this->swordYaw;
        p->speedXZ = p->actor.speed = this->swordSpeed;
    }
}

#include "form_combat/player_actions.h"

static void drawFormAttack(FormStrike* this, PlayState* play, Player* p, int limb)
{
    if (limb == PLAYER_LIMB_L_HAND)
        drawSword(&this->base.actor, play, p);
}

static void initForm(FormStrike* this)
{
    this->base.afterDeityUpdate = afterDeityUpdate;
    this->base.cameraMode = Form_AimCameraMode;
    this->base.aimLimb = Form_AimLimb;
}

#include "form_combat/controller.h"
