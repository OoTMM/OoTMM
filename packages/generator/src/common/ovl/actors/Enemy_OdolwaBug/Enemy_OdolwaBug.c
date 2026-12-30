#include <combo/enemy_boss_spawn.h>
#include <combo/custom.h>
#include <combo/matrix.h>

enum { BUG_CRAWL, BUG_DAMAGED, BUG_STUNNED, BUG_DYING };

typedef struct
{
    Actor actor;
    SkelAnime skel;
    Vec3s joints[21], morph[21];
    ColliderCylinder body;
    f32 recoil, flameScale, flameAlpha;
    s16 recoilYaw;
    u8 state, timer, invincibility;
} OdolwaBug;

static DamageTable sDamage = {{
#if defined(GAME_MM)
    0x10,1,0,2,0x10,2,0,0, 1,1,1,2,2,2,1,0x10,
    0x10,1,0x10,0x10,0,0,1,1, 2,2,0,0,0,0,0,1,
#else
    0x10,1,1,2,0x10,2,2,0, 1,2,4,2,2,2,2,2,
    2,2,0x10,2,0,0,1,4,2,2,8,4,0,0,2,0,
#endif
}};

static void Bug_Init(Actor* actor, PlayState* play)
{
    OdolwaBug* bug = (OdolwaBug*)actor;
    SkelAnime_InitFlex(play, &bug->skel, (void*)CUSTOM_OBJECT_ODOLWA_BUG_0, (void*)CUSTOM_OBJECT_ODOLWA_BUG_1,
                       bug->joints, bug->morph, ARRAY_COUNT(bug->joints));
    bossSpawnBody(actor, play, &bug->body, 15, 20);
    Actor_SetScale(actor, .025f);
    ActorShape_Init(&actor->shape, 0.f, ActorShadow_DrawCircle, 12.f);
    actor->gravity = -2.f;
    actor->colChkInfo.damageTable = &sDamage;
    actor->colChkInfo.health = 2;
}

static void Bug_Hit(OdolwaBug* bug, PlayState* play)
{
    Actor* actor = &bug->actor;
    bug->invincibility = 15;
    bug->recoilYaw = actor->yawTowardsPlayer;
    bug->recoil = -20.f;
    if (actor->colChkInfo.damageEffect == 1)
    {
        bug->state = BUG_STUNNED;
        bug->timer = 40;
        Actor_SetColorFilter(actor, 0, 120, 0, 40);
        BossMmSfx(actor, MM_SFX_FREEZE);
        return;
    }
    BossMmSfx(actor, MM_SFX_BUG_HIT);
    Actor_SetColorFilter(actor, 0x4000, 255, 0, 15);
    if (Actor_ApplyDamage(actor))
    {
        bug->state = BUG_DAMAGED;
        bug->timer = 30;
        return;
    }
    Enemy_StartFinishingBlow(play, actor);
    bug->state = BUG_DYING;
    bug->recoil = 0.f;
    bug->flameAlpha = 1.f;
    actor->flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
    actor->world.rot.y = actor->yawTowardsPlayer;
    actor->speed = -15.f;
    actor->velocity.y = 12.f;
    actor->bgCheckFlags &= ~BGCHECKFLAG_GROUND;
}

static void Bug_Crawl(OdolwaBug* bug, PlayState* play)
{
    Actor* actor = &bug->actor;
    if (!(actor->bgCheckFlags & BGCHECKFLAG_GROUND))
        return;
    Actor* target = &GET_PLAYER(play)->actor;
    for (Actor* bomb = play->actorCtx.actors[ACTORCAT_EXPLOSIVE].first; bomb; bomb = bomb->next)
        if (bomb->update && bomb->params != 1)
        {
            target = bomb;
            break;
        }
    int lure = target != &GET_PLAYER(play)->actor;
    Math_ApproachS(&actor->world.rot.y, Math_Vec3f_Yaw(&actor->world.pos, &target->world.pos), 5, lure ? 0x7d0 : 0x3e8);
    actor->shape.rot.y = actor->world.rot.y;
    Math_ApproachF(&actor->speed, lure ? 5.f : 3.f, 1.f, 1.f);
    if (!bossSpawnHasFooting(play, actor, actor->world.rot.y, 12.f))
        actor->speed = 0.f;
    bug->skel.playSpeed = lure ? 1.5f : 1.f;
    SkelAnime_Update(&bug->skel);
    BossMmSfx(actor, MM_SFX_BUG_WALK - SFX_FLAG);
}

static void Bug_Die(OdolwaBug* bug, PlayState* play)
{
    Actor* actor = &bug->actor;
    if (!(actor->bgCheckFlags & BGCHECKFLAG_GROUND))
    {
        actor->shape.rot.x -= 0x2000;
        actor->shape.rot.z += 0x1000;
        if (actor->world.pos.y < actor->home.pos.y - 1000.f)
            Actor_Kill(actor);
        return;
    }
    BossMmSfx(actor, MM_SFX_EXTINCT - SFX_FLAG);
    Math_ApproachF(&actor->speed, 0.f, 1.f, 2.f);
    Math_ApproachS(&actor->shape.rot.x, 0, 1, 0x800);
    Math_StepToF(&actor->scale.y, 0.f, .00075f);
    Math_ApproachF(&bug->flameScale, 1.f, .5f, .15f);
    if (actor->scale.y < .001f && Math_StepToF(&bug->flameAlpha, 0.f, .05f))
        bossSpawnDrop(actor, play, 0x60);
}

static void Bug_Update(Actor* actor, PlayState* play)
{
    OdolwaBug* bug = (OdolwaBug*)actor;
    if (bug->invincibility)
        --bug->invincibility;
    if (bossSpawnHit(&bug->body) && !bug->invincibility && bug->state != BUG_DYING)
        Bug_Hit(bug, play);
    if (bug->state == BUG_DYING)
        Bug_Die(bug, play);
    else if (bug->state == BUG_CRAWL)
        Bug_Crawl(bug, play);
    else
    {
        Math_StepToF(&actor->speed, 0.f, 1.f);
        if (!--bug->timer)
            bug->state = BUG_CRAWL;
    }
    if (!actor->update)
        return;
    Actor_MoveWithGravity(actor);
    if (bug->recoil != 0.f)
    {
        actor->world.pos.x += bug->recoil * Math_SinS(bug->recoilYaw);
        actor->world.pos.z += bug->recoil * Math_CosS(bug->recoilYaw);
        Math_StepToF(&bug->recoil, 0.f, 1.f);
    }
    Actor_UpdateBgCheckInfo(play, actor, 15.f, 15.f, 15.f, UPDBGCHECKINFO_FLAG_WALL | UPDBGCHECKINFO_FLAG_FLOOR);
    if (bug->state != BUG_DYING)
        bossSpawnCollide(actor, play, &bug->body, bug->state == BUG_CRAWL);
    Actor_SetFocus(actor, 10.f);
}

static void Bug_DrawFlame(OdolwaBug* bug, PlayState* play)
{
    Actor* actor = &bug->actor;
    GraphicsContext* gfx = play->state.gfxCtx;
    f32 s = bug->flameScale * .005f;
    OPEN_DISPS(gfx);
    Gfx_SetupDL25_Xlu(gfx);
    Matrix_Translate(actor->world.pos.x, actor->world.pos.y, actor->world.pos.z, MTXMODE_NEW);
    Matrix_ReplaceRotation(&play->billboardMtxF);
    Matrix_Scale(s * 1.35f, s, s * 1.35f, MTXMODE_APPLY);
    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, gfx);
    gDPSetPrimColor(POLY_XLU_DISP++, 0x80, 0x80, 255, 255, 255, (u8)(bug->flameAlpha * 255.f));
    gDPSetEnvColor(POLY_XLU_DISP++, 0, 255, 255, 0);
    gSPSegment(POLY_XLU_DISP++, 8, Gfx_TwoTexScroll(gfx, 0, 0, 0, 32, 64, 1, 0, (-20 * play->gameplayFrames) & 511, 32, 128));
#if defined(GAME_OOT)
    gSPDisplayList(POLY_XLU_DISP++, 0x04052a10);
#else
    gSPDisplayList(POLY_XLU_DISP++, 0x0407d590);
#endif
    CLOSE_DISPS();
}

static s32 Bug_Limb(PlayState* play, s32 limb, Gfx** dlist, Vec3f* pos, Vec3s* rot, Actor* actor)
{
    if (limb == 4)
    {
        OPEN_DISPS(play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_ODOLWA_BUG_2);
        CLOSE_DISPS();
    }
    return 0;
}

static void Bug_Draw(Actor* actor, PlayState* play)
{
    OdolwaBug* bug = (OdolwaBug*)actor;
    Gfx_SetupDL25_Opa(play->state.gfxCtx);
    SkelAnime_DrawFlexOpa(play, bug->skel.skeleton, bug->joints, bug->skel.dListCount, Bug_Limb, NULL, actor);
    if (bug->flameScale > 0.f)
        Bug_DrawFlame(bug, play);
}

static void Bug_Destroy(Actor* actor, PlayState* play)
{
    Collider_DestroyCylinder(play, &((OdolwaBug*)actor)->body);
}

static ActorProfile sProfile = {
    ACTOR_ENEMY_ODOLWA_BUG, ACTORCAT_ENEMY, BOSS_SPAWN_FLAGS, CUSTOM_OBJECT_ID_ODOLWA_BUG,
    sizeof(OdolwaBug), Bug_Init, Bug_Destroy, Bug_Update, Bug_Draw,
};
OVL_INFO_ACTOR(ACTOR_ENEMY_ODOLWA_BUG, sProfile);
