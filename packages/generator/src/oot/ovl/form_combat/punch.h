#ifndef OOT_FORM_COMBAT_PUNCH_H
#define OOT_FORM_COMBAT_PUNCH_H

static void beginPunch(FormStrike* this, Player* p, int zora, unsigned stage)
{
#if FORM_MASK == ITEM_OOT_FORM_GORON
    this->base.punchTargetId = 0;
    this->base.punchImpacted = 0;
    if (stage == 2)
        gFormAttackDistortion = goronFinisherDistortion;
#endif
    if (zora)
        this->base.zoraFinArmed = 1;
    this->base.mmAttack = zora ? FORM_MM_ATTACK_ZORA_PUNCH : FORM_MM_ATTACK_GORON_PUNCH;
    for (int i = 0; i < 3; ++i)
        this->sweep[i].active = 0;
    for (int i = 0; i < 2; ++i)
    {
        this->blade[i].elem.atDmgInfo.dmgFlags = zora ? DMG_SLASH_KOKIRI : DMG_HAMMER_SWING;
        this->blade[i].elem.atDmgInfo.damage = zora ? 1 : 2;
        this->blade[i].base.atFlags &= ~(AT_HIT | AT_BOUNCED);
    }
    this->combo = stage;
    this->punchYaw = p->actor.shape.rot.y;
    this->base.action = FORM_ACTION_PUNCH_LEFT + stage;
    this->base.meleePose = kPunches[zora][stage].swing;
    this->base.meleeFrame = this->poseTime = 0;
    this->punchRecoveryFrame = 0.f;
    this->punchHitFrame = this->punchSound = 0;
    this->queuedPunch = this->recovering = 0;
}

static void punch(FormStrike* this, PlayState* play, Player* p, Input* input)
{
    int zora = FORM_MASK == ITEM_OOT_FORM_ZORA;
    int press = !!(input->press.button & B_BUTTON);
    int startedRecovery = 0;
#if FORM_MASK == ITEM_OOT_FORM_GORON
    int recoiling = this->base.action == FORM_ACTION_PUNCH_RECOIL;
    if (recoiling || goronPunchRecoil(this, play, p))
    {
        input->cur.stick_x = input->cur.stick_y = input->rel.stick_x = input->rel.stick_y = 0;
        return;
    }
#endif
    if (!this->base.meleePose || this->base.action == FORM_ACTION_IDLE)
    {
        if (!press || !(p->actor.bgCheckFlags & BGCHECKFLAG_GROUND))
            return;
        beginPunch(this, p, zora, 0);
    }
    else if (this->recovering && press)
    {
        beginPunch(this, p, zora, (this->combo + 1) % 3);
    }
    else if (!this->recovering && press && this->combo < 2)
    {
        this->queuedPunch = 1;
    }

    if (this->poseTime >= this->base.meleePose->frameCount)
    {
        if (this->queuedPunch)
        {
            beginPunch(this, p, zora, this->combo + 1);
        }
        else if (this->recovering)
        {
            finish(this, play, p);
            return;
        }
        else
        {
            const PunchAnimation* sequence = &kPunches[zora][this->combo];
            this->recovering = 1;
            if (!zora)
            {
                startedRecovery = 1;
                Player_SetupActionOoT(play, p, Player_GetIdleActionOoT(), 1);
                LinkAnimation_PlayOnce(play, &p->skelAnime, Player_GetIdleAnimOoT(p));
                p->yaw = p->actor.shape.rot.y;
            }
            this->poseTime = 0;
            this->punchRecoveryFrame = 0.f;
            this->base.meleePose = (p->stateFlags1 & PLAYER_STATE1_HOSTILE_LOCK_ON) ? sequence->endTargeted : sequence->end;
        }
    }
    if (this->recovering && !startedRecovery && (ABS(input->rel.stick_x) > 20 || ABS(input->rel.stick_y) > 20))
    {
        finish(this, play, p);
        return;
    }
    if (!zora && this->recovering)
    {
        f32 last = this->base.meleePose->frameCount - 1.f;
        this->base.meleeFrame = this->punchRecoveryFrame;
        if (this->punchRecoveryFrame >= last)
            this->poseTime = this->base.meleePose->frameCount;
        else
            this->punchRecoveryFrame = MIN(last, this->punchRecoveryFrame + R_UPDATE_RATE * 0.5f);
    }
    else
    {
        this->punchHitFrame = this->base.meleeFrame;
        this->base.meleeFrame = this->poseTime++;
    }
    p->actor.speed = p->speedXZ = 0.f;
    input->cur.stick_x = input->cur.stick_y = 0;
    input->rel.stick_x = input->rel.stick_y = 0;
    if (this->recovering)
        return;
    const PunchAnimation* sequence = &kPunches[zora][this->combo];
    unsigned frame = zora ? this->base.meleeFrame : this->punchHitFrame;
    if ((zora && frame == sequence->firstHit) || (!zora && frame >= 5 && !this->punchSound))
    {
        this->punchSound = 1;
        if (!zora || this->combo == 2)
            comboEnemySfxActor(&p->actor, 0x1857);
        else
            Actor_PlaySfx(&p->actor, NA_SE_IT_SWORD_SWING);
        comboEnemySfxActor(&p->actor, zora ? 0x68a0 : 0x68c0);
    }
    if (!zora && frame >= sequence->firstHit && frame <= sequence->lastHit)
        p->meleeWeaponAnimation = PLAYER_MWA_HAMMER_FORWARD;
}

#endif
