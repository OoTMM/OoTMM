#ifndef OOT_FORM_COMBAT_PUNCH_DRAW_H
#define OOT_FORM_COMBAT_PUNCH_DRAW_H

static void drawPunch(FormStrike* this, PlayState* play, Player* p, int limb)
{
    if ((this->base.action >= FORM_ACTION_PUNCH_LEFT && this->base.action <= FORM_ACTION_FINISHER && !this->recovering) ||
               this->base.action == FORM_ACTION_ZORA_JUMPKICK || this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND)
    {
        int zora = FORM_MASK == ITEM_OOT_FORM_ZORA;
        int mmKick = 0;
#if FORM_MASK == ITEM_OOT_FORM_ZORA
        mmKick = Config_Flag(CFG_OOT_AIR_PHYSICS_MM) &&
            (this->base.action == FORM_ACTION_ZORA_JUMPKICK ||
             this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND);
        if (mmKick && !p->meleeWeaponState)
        {
            for (int i = 0; i < 3; ++i)
                this->sweep[i].active = 0;
            return;
        }
#endif
        unsigned frame = this->base.meleeFrame;
        if (!zora && this->combo < 2 && limb == (this->combo ? PLAYER_LIMB_R_HAND : PLAYER_LIMB_L_HAND))
        {
            static const u8 alpha[] = { 100, 200, 255, 255, 255, 200, 100 };
            unsigned age = frame - (this->combo ? 12 : 5);
            if (age < ARRAY_COUNT(alpha))
            {
                OPEN_DISPS(play->state.gfxCtx);
                MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
                gDPSetEnvColor(POLY_XLU_DISP++, 255, 0, 0, alpha[age]);
                gSPDisplayList(POLY_XLU_DISP++, 0x06011ab8);
                CLOSE_DISPS();
            }
        }
        const PunchAnimation* seq = &kPunches[zora][this->combo];
        frame = this->punchHitFrame;
        if (this->base.action == FORM_ACTION_ZORA_JUMPKICK)
        {
            frame = this->zoraKickHitFrame;
            if (!mmKick && frame < 6)
                return;
        }
        else if (this->base.action == FORM_ACTION_ZORA_JUMPKICK_LAND)
        {
            frame = this->zoraKickHitFrame;
            if (!mmKick && (frame > 2 || this->zoraKickSpeed < 0.f))
            {
                for (int i = 0; i < 3; ++i)
                    this->sweep[i].active = 0;
                return;
            }
        }
        else if ((!zora && frame < seq->firstHit) || frame > seq->lastHit)
            return;
        static Vec3f ends[][6] = {
            { {0,750,750}, {1500,1500,1500}, {-2500,-2000,-3000}, {0,400,0}, {0,1400,-1000}, {0,-400,1000} },
            { {2000,0,0}, {2800,-800,-800}, {2800,800,800}, {0,0,0}, {-800,800,800}, {-800,-800,-800} },
            { {-400,1800,0}, {5000,8000,4000}, {5000,-500, -4000}, {-400,800,0}, {-5000,-500,-4000}, {-5000,8000,4000} },
        };
        unsigned geometry;
        if (this->combo == 2)
        {
            if (limb != (zora ? PLAYER_LIMB_R_SHIN : PLAYER_LIMB_WAIST))
                return;
            geometry = zora ? 1 : 2;
        }
        else if (zora)
        {
            return;
        }
        else
        {
            if (limb != (this->combo ? PLAYER_LIMB_R_HAND : PLAYER_LIMB_L_HAND))
                return;
            geometry = 0;
        }
        sweepMelee(this, play, p, ends[geometry], ends[geometry] + 3);
        return;
    }
}

#endif
