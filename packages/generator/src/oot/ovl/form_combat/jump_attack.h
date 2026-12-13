#ifndef OOT_FORM_COMBAT_JUMP_ATTACK_H
#define OOT_FORM_COMBAT_JUMP_ATTACK_H

s32 SurfaceType_GetMaterial(CollisionContext* colCtx, CollisionPoly* poly, s32 bgId);
s32 SurfaceType_IsIgnoredByEntities(CollisionContext* colCtx, CollisionPoly* poly, s32 bgId);

enum
{
    FORM_SURFACE_WOOD = 10, FORM_SURFACE_DIRT_SOFT = 11
};

static int Form_CanQueueJumpAttack(Player* p)
{
    return !p->unk_88e && gSave.info.playerData.health &&
        !(p->stateFlags1 & (PLAYER_STATE1_5 | PLAYER_STATE1_29));
}

static int Form_CanStartAirJumpAttack(Player* p)
{
    return p->actionFunc == OverlayAddr(0x808421c8) &&
        !((p->stateFlags2 & PLAYER_STATE2_19) && (p->av1.actionVar1 == 2 || p->av1.actionVar1 >= 4));
}

static void Form_RecordJumpSpin(Player* p, s8 angles[4])
{
    Input* input = *(Input**)OverlayAddr(0x80856734);
    int magnitudeSq = SQ((int)input->rel.stick_x) + SQ((int)input->rel.stick_y);
    s16 angle = Player_MmAtan2S(input->cur.stick_y, -input->cur.stick_x);
    angles[p->controlStickDataIndex] = magnitudeSq < 55 * 55 ? -1 : (u16)(angle + 0x2000) >> 9;
}

static int Form_CanCancelJumpLanding(Player* p, const s8 angles[4])
{
    s8 saved[4];
    memcpy(saved, p->controlStickSpinAngles, sizeof(saved));
    memcpy(p->controlStickSpinAngles, angles, sizeof(saved));
    int cancel = ((s32 (*)(Player*))OverlayAddr(0x808356bc))(p);
    memcpy(p->controlStickSpinAngles, saved, sizeof(saved));
    return cancel;
}

static int Form_MeleeWall(FormStrike* this, PlayState* play, Player* p, f32* speed, f32 frame)
{
    WeaponInfo* sweep = &this->sweep[0];
    int mm = Config_Flag(CFG_OOT_AIR_PHYSICS_MM);
    if (!mm && (!sweep->active || *speed < 0.f))
        return 0;
    int bounced = (this->blade[0].base.atFlags | this->blade[1].base.atFlags) & AT_BOUNCED;
    if (!bounced)
    {
        if (*speed < 0.f || (mm && frame < 2.f))
            return 0;
        Vec3f from, diff, pos;
        CollisionPoly* poly;
        s32 bgId;
        f32 length = Math_Vec3f_DistXYZAndStoreDiff(&sweep->tip, &sweep->base, &diff);
        if (!mm && length == 0.f)
            return 0;
        f32 scale = length == 0.f ? 0.f : (length + 10.f) / length;
        from.x = sweep->tip.x + diff.x * scale;
        from.y = sweep->tip.y + diff.y * scale;
        from.z = sweep->tip.z + diff.z * scale;
        int hit = mm ? BgCheck_EntityLineTest2(&play->colCtx, &from, &sweep->tip, &pos, &poly,
                                               1, 0, 0, 1, &bgId, &p->actor) :
                       BgCheck_EntityLineTest1(&play->colCtx, &from, &sweep->tip, &pos, &poly,
                                               1, 0, 0, 1, &bgId);
        if (!hit || SurfaceType_IsIgnoredByEntities(&play->colCtx, poly, bgId))
            return 0;
        int floor = SurfaceType_GetFloorType(&play->colCtx, poly, bgId);
        if (floor == 6 || floor == 8)
            return 0;
        s32 material = SurfaceType_GetMaterial(&play->colCtx, poly, bgId);
        if (material == FORM_SURFACE_WOOD)
            CollisionCheck_SpawnShieldParticlesWood(play, &pos, &p->actor.projectedPos);
        else
        {
            pos.x += 8.f * COLPOLY_GET_NORMAL(poly->normal.x);
            pos.y += 8.f * COLPOLY_GET_NORMAL(poly->normal.y);
            pos.z += 8.f * COLPOLY_GET_NORMAL(poly->normal.z);
            CollisionCheck_SpawnShieldParticles(play, &pos);
            Player_PlaySfx(p, material == FORM_SURFACE_DIRT_SOFT ? NA_SE_IT_WALL_HIT_SOFT : NA_SE_IT_WALL_HIT_HARD);
        }
    }
    Rumble_Request(0.f, 180, 20, 100);
    *speed = bounced ? -18.f : -14.f;
    if (mm && bounced)
        ((void (*)(PlayState*))OverlayAddr(0x80830608))(play);
    return bounced != 0;
}

static int Form_MeleeHit(FormStrike* this, PlayState* play, Player* p)
{
    if (!Config_Flag(CFG_OOT_AIR_PHYSICS_MM))
        return 0;
    int first = (this->blade[0].base.atFlags & AT_HIT) != 0;
    if (!first && !(this->blade[1].base.atFlags & AT_HIT))
        return 0;
    Actor* other = this->blade[first ? 0 : 1].base.at;
    if (other && other->id != ACTOR_EN_KANBAN)
        ((void (*)(PlayState*))OverlayAddr(0x80830608))(play);
    if (this->base.actor.colChkInfo.atHitEffect != 1)
        return 0;
    p->actor.colChkInfo.damage = 8;
    ((void (*)(PlayState*, Player*, s32, f32, f32, s16, s32))OverlayAddr(0x80835d08))(
        play, p, 4, 0.f, 0.f, p->actor.shape.rot.y, 20);
    if (p->actionFunc == OverlayAddr(0x8084dcf4))
        p->actor.velocity.y = 0.f;
    return 1;
}

#endif
