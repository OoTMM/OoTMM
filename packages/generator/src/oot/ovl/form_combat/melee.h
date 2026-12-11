#ifndef OOT_FORM_COMBAT_MELEE_H
#define OOT_FORM_COMBAT_MELEE_H

static void sweepMelee(FormStrike* this, PlayState* play, Player* p, Vec3f tips[3], Vec3f bases[3])
{
    for (int i = 0; i < 3; ++i)
    {
        if (i && FORM_MASK == ITEM_OOT_FORM_FIERCE_DEITY && this->swordActive < 0)
            continue;
        if (i && this->base.action == FORM_ACTION_ZORA_JUMPKICK && this->zoraKickHitFrame < 8)
            continue;
        if (i && this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND && this->zoraKickHitFrame < 1)
            continue;
#if FORM_MASK == ITEM_OOT_FORM_ZORA
        if (i && FORM_MASK == ITEM_OOT_FORM_ZORA && this->base.action >= FORM_ACTION_PUNCH_LEFT &&
            this->base.action <= FORM_ACTION_FINISHER && this->punchHitFrame < kPunches[1][this->combo].firstHit)
            continue;
#endif
        Vec3f tip, base;
        Matrix_MultVec3f(&tips[i], &tip);
        Matrix_MultVec3f(&bases[i], &base);
        if (!i && FORM_MASK == ITEM_OOT_FORM_GORON)
            this->punchBase = this->sweep[0].active ? this->sweep[0].base : base;
        int moved = Collider_UpdatePlayerWeapon(play, i ? &this->blade[i-1] : NULL, &this->sweep[i], &tip, &base);
#if FORM_MASK == ITEM_OOT_FORM_ZORA
        if (!i && moved)
        {
            if (!(p->stateFlags1 & PLAYER_STATE1_SHIELDING))
                Form_ZoraMeleeTrail(play, &tip, &base);
        }
#elif FORM_MASK == ITEM_OOT_FORM_FIERCE_DEITY
        if (!i && moved)
        {
            EffectBlure* effect = Effect_GetByIndex(p->meleeWeaponEffectIndex);
            if (effect)
                EffectBlure_AddVertex(effect, &tip, &base);
        }
#else
        (void)moved;
#endif
    }
}

#endif
