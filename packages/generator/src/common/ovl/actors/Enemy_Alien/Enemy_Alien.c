#include <combo/enemy_boss_spawn.h>
#include <combo/enemy_flight.h>
#include <combo/custom.h>
#include <combo/dungeon.h>
#include <combo/entrance.h>
#include <combo/matrix.h>
#include <combo/player.h>

#define ALIEN_ID 0x76
#define ALIEN_SCALE .007f
#define WINDUP_FRAMES 9
#define WINDUP_RANGE 65.f
#define REACH_FRAMES 6
#define LINGER_FRAMES 5
#define REACH_AND_LINGER (REACH_FRAMES + LINGER_FRAMES)
#define RECOVERY_FRAMES 40
#define VANISH_FRAMES 6
#define HOLD_FRAMES 12
#define FADE_DELAY_FRAMES 20
#define FADE_FRAMES 24
#define LIFT_FRAMES (FADE_DELAY_FRAMES + FADE_FRAMES)
#define MM_SFX_INVADER_DEAD 0x3a09
#define MM_SFX_ALIEN_FLOAT 0x3a0a
#if defined(GAME_OOT)
# define LEFT_SHOULDER PLAYER_BODYPART_L_SHOULDER
# define RIGHT_SHOULDER PLAYER_BODYPART_R_SHOULDER
# define WALLMASTER_ACTION 37
# define ALIEN_DAMAGE (DMG_ARROW_NORMAL | DMG_ARROW_FIRE | DMG_ARROW_ICE | DMG_ARROW_LIGHT | DMG_MAGIC_FIRE)
# define PLAYER_ACTION(p) ((p)->csAction)
# define UFO_FLASH 0x040105d0
#else
# define LEFT_SHOULDER PLAYER_BODYPART_LEFT_SHOULDER
# define RIGHT_SHOULDER PLAYER_BODYPART_RIGHT_SHOULDER
# define WALLMASTER_ACTION 18
# define ALIEN_DAMAGE (DMG_NORMAL_ARROW | DMG_FIRE_ARROW | DMG_ICE_ARROW | DMG_LIGHT_ARROW)
# define PLAYER_ACTION(p) ((p)->csMode)
# define UFO_FLASH 0x04023210
#endif

enum { FLOATING, ABDUCTING, DYING, LEAVING };
enum { WINDUP, REACH, CLASP, PULL };

static const Vec3s sGrabPoses[][11] = {
    {
        { 0, 270, -978 }, { 16384, -6546, 16384 }, { -566, -720, 31072 },
        { 5877, 8020, 3710 }, { 13169, 15688, 15484 }, { -2901, -12508, 5325 }, { -11913, 9793, 5414 },
        { 26741, -8022, 3616 }, { -13539, 15569, -16073 }, { 3427, -12608, -6151 }, { 12590, 9784, -5234 },
    },
    {
        { 0, -399, -978 }, { 16384, -5835, 16384 }, { -174, -214, 32297 },
        { 5913, 8414, 1405 }, { 7303, 9014, 11381 }, { -5261, -5390, 8506 }, { -1350, 1946, -2119 },
        { 26715, -8409, 1359 }, { -7047, 9178, -11332 }, { 5152, -5507, -8443 }, { 1330, 1950, 2115 },
    },
    {
        { 0, -814, -978 }, { 16384, -5394, 16384 }, { 116, 161, 32231 },
        { 5837, 8430, -46 }, { 9744, 9498, 14236 }, { -5091, -4756, 7727 }, { -172, 1807, -1927 },
        { 26793, -8429, -61 }, { -9511, 9645, -14212 }, { 4964, -4886, -7655 }, { 139, 1813, 1922 },
    },
    {
        { 0, -845, -978 }, { 16384, -5361, 16384 }, { 496, 653, 31001 },
        { 5831, 8424, -154 }, { 9637, 12100, 13919 }, { -10415, -5817, 14754 }, { 797, 5095, -3899 },
        { 26799, -8424, -167 }, { -9348, 12244, -13856 }, { 10176, -6026, -14733 }, { -587, 5021, 3996 },
    },
};

typedef struct
{
    Actor actor;
    SkelAnime skel;
    Vec3s joints[14], morph[14];
    ColliderCylinder body;
    u8 state, timer;
    u16 lastLiftFrame;
    Vec3f anchor;
    s16 detourYaw;
    u8 detourTimer;
    u8 attack;
    u8 recovery;
} Alien;

static ColliderCylinderInit sBody = {
    { COL_MATERIAL_HIT3, AT_ON | AT_TYPE_ENEMY, AC_ON | AC_TYPE_PLAYER, OC1_NONE, OC2_NONE, COLSHAPE_CYLINDER },
    { ELEM_MATERIAL_UNK0, { 0xf7cfffff, 0, 4 }, { ALIEN_DAMAGE, 0, 0 }, ATELEM_ON | ATELEM_SFX_NONE, ACELEM_ON, OCELEM_NONE },
    { 28, 67, 7, { 0, 0, 0 } },
};

static void Alien_Init(Actor* actor, PlayState* play)
{
    Alien* alien = (Alien*)actor;
    SkelAnime_InitFlex(play, &alien->skel, (void*)0x06004e50, (void*)0x06001d80,
        alien->joints, alien->morph, ARRAY_COUNT(alien->joints));
    Collider_InitCylinder(play, &alien->body);
    Collider_SetCylinder(play, &alien->body, actor, &sBody);
    Actor_SetScale(actor, ALIEN_SCALE);
    actor->shape.yOffset = 6800.f;
    actor->shape.rot.x = actor->shape.rot.z = 0;
    actor->colChkInfo.health = 1;
    actor->attentionRangeType = 5;
    alien->timer = 40;
}

static void Alien_Destroy(Actor* actor, PlayState* play)
{
    Collider_DestroyCylinder(play, &((Alien*)actor)->body);
}

static int Alien_Clear(PlayState* play, Actor* actor, Player* player)
{
    Vec3f from = actor->world.pos;
    Vec3f to = player->actor.world.pos;
    from.y += 35.f;
    to.y += 35.f;
    return enemyFlightClear(play, &from, &to);
}

static int Alien_CanGrab(Actor* actor, PlayState* play, Player* player, f32 range)
{
    if (play->transitionTrigger || player->rideActor || PLAYER_ACTION(player) || Player_InBlockingCsMode(play, player) ||
        player->invincibilityTimer > 0 || actor->yDistanceFromLink < -64.f || actor->yDistanceFromLink > 50.f)
        return 0;
    f32 dx = player->actor.world.pos.x - actor->world.pos.x;
    f32 dz = player->actor.world.pos.z - actor->world.pos.z;
    f32 sinYaw = Math_SinS(actor->shape.rot.y);
    f32 cosYaw = Math_CosS(actor->shape.rot.y);
    f32 forward = dx * sinYaw + dz * cosYaw;
    f32 side = dx * cosYaw - dz * sinYaw;
    return forward >= 0.f && forward <= range && fabsf(side) < 20.f && Alien_Clear(play, actor, player);
}

static s16 Alien_Steer(Alien* alien, PlayState* play, Player* player)
{
    Actor* actor = &alien->actor;
    int wall = actor->bgCheckFlags & BGCHECKFLAG_WALL;
    if (alien->detourTimer && --alien->detourTimer)
        return alien->detourYaw;
    if (!wall || Math_CosS(actor->yawTowardsPlayer - actor->wallYaw) >= 0.f)
        return actor->yawTowardsPlayer;

    Vec3f from = actor->world.pos;
    Vec3f goal = player->actor.world.pos;
    from.y += 35.f;
    goal.y += 35.f;
    s16 side = (s16)(actor->yawTowardsPlayer - actor->wallYaw) < 0 ? -0x4000 : 0x4000;
    if (Math_CosS(actor->shape.rot.y - actor->wallYaw - side) < -.7f)
        side = -side;
    for (int i = 0; i < 2; ++i, side = -side)
    {
        s16 yaw = actor->wallYaw + side;
        Vec3f next = from;
        next.x += 84.f * Math_SinS(yaw);
        next.z += 84.f * Math_CosS(yaw);
        if (!enemyFlightClear(play, &from, &next))
            continue;
        int clear = enemyFlightClear(play, &next, &goal);
        if (clear || !alien->detourTimer)
        {
            alien->detourTimer = 32;
            alien->detourYaw = yaw;
        }
        if (clear)
            break;
    }
    return alien->detourTimer ? alien->detourYaw : actor->yawTowardsPlayer;
}

static void Alien_Move(Alien* alien, PlayState* play, Player* player)
{
    Actor* actor = &alien->actor;
    f32 step = 0.f;
    if (alien->attack)
    {
        if (alien->attack > LINGER_FRAMES && alien->attack <= REACH_AND_LINGER && actor->xzDistToPlayer > 33.f)
            step = 2.7f;
    }
    else
    {
        s16 yaw = Alien_Steer(alien, play, player);
        Math_ApproachS(&actor->shape.rot.y, yaw, 5, 0x500);
        if ((alien->detourTimer || actor->xzDistToPlayer > WINDUP_RANGE - 3.f || alien->recovery || !Alien_Clear(play, actor, player)) &&
            Math_CosS(yaw - actor->shape.rot.y) > .5f)
            step = 1.6f;
    }
    actor->world.pos.x += Math_SinS(actor->shape.rot.y) * step;
    actor->world.pos.z += Math_CosS(actor->shape.rot.y) * step;
    f32 height = player->actor.world.pos.y + 8.f + 5.f * Math_SinS(play->gameplayFrames * 0x500);
    if (alien->attack)
    {
        height = (player->bodyPartsPos[LEFT_SHOULDER].y + player->bodyPartsPos[RIGHT_SHOULDER].y) * .5f - 34.f;
        Math_ApproachF(&actor->world.pos.y, height, .3f, 4.f);
    }
    else
        Math_ApproachF(&actor->world.pos.y, height, .15f, 2.f);
    Actor_UpdateBgCheckInfo(play, actor, 40.f, 28.f, 74.f,
        UPDBGCHECKINFO_FLAG_WALL | UPDBGCHECKINFO_FLAG_FLOOR | UPDBGCHECKINFO_FLAG_CEILING);
}

static void Alien_Update(Actor* actor, PlayState* play)
{
    Alien* alien = (Alien*)actor;
    Player* player = GET_PLAYER(play);
    if (alien->state == ABDUCTING || alien->state == LEAVING)
    {
        if (alien->lastLiftFrame == (u16)play->gameplayFrames)
            return;
        alien->lastLiftFrame = play->gameplayFrames;
        if (player->csActor != actor || PLAYER_ACTION(player) != WALLMASTER_ACTION)
        {
            if (alien->state == LEAVING)
                return;
            alien->state = FLOATING;
            alien->timer = 40;
            actor->flags &= ~ACTOR_FLAG_DRAW_CULLING_DISABLED;
            actor->flags |= ACTOR_FLAG_ATTENTION_ENABLED;
            return;
        }
        if (alien->timer)
            --alien->timer;
        if (alien->timer == LIFT_FRAMES)
        {
#if defined(GAME_OOT)
            Player_PlaySfx(player, NA_SE_VO_LI_FALL_L + (comboIsLinkAdult() ? 0 : 0x20));
#else
            Player_PlaySfx(player, NA_SE_VO_LI_FALL_L + player->ageProperties->voiceSfxIdOffset);
#endif
        }
        if (alien->timer == FADE_FRAMES)
        {
            alien->state = LEAVING;
            if (!play->transitionTrigger && (Dungeon_Current(play) < 0 || !Entrance_TryReturnToDungeon(play)))
            {
                gIsEntranceOverride = 0;
                comboTransition(play, gLastEntrance);
            }
        }
        player->actor.velocity = (Vec3f){ 0.f, 0.f, 0.f };
        player->actor.speed = 0.f;
        player->actor.world.pos = alien->anchor;
        if (alien->timer < LIFT_FRAMES)
        {
            f32 frame = LIFT_FRAMES - alien->timer;
            player->actor.world.pos.y += frame * (2.f + .08f * frame);
        }
        return;
    }
    SkelAnime_Update(&alien->skel);
    if (alien->state == DYING)
    {
        if (--alien->timer == 10)
            Animation_PlayLoop(&alien->skel, (void*)0x06000608);
        if (alien->timer == 7)
        {
            Vec3f zero = { 0.f, 0.f, 0.f };
            Vec3f pos = actor->world.pos;
            pos.y += 42.f;
#if defined(GAME_MM)
            func_800B3030(play, &pos, &zero, &zero, 100, 0, 0);
#else
            EffectSsDeadDb_Spawn(play, &pos, &zero, &zero, 100, 0, 255, 255, 255, 255, 255, 0, 0, 0, 9, 0);
#endif
            Enemy_StartFinishingBlow(play, actor);
        }
        if (alien->timer <= 10)
        {
            actor->scale.x = ALIEN_SCALE * (alien->timer == 8 ? 2.f : alien->timer == 5 ? .5f : 1.f);
            actor->scale.z = ALIEN_SCALE * (alien->timer == 8 ? .5f : alien->timer == 5 ? 2.f : 1.f);
        }
        if (!alien->timer)
            Actor_Kill(actor);
        return;
    }
    if (alien->body.base.acFlags & AC_HIT)
    {
        actor->colChkInfo.health = 0;
        actor->flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
        alien->state = DYING;
        alien->timer = 17;
        Actor_SetColorFilter(actor, COLORFILTER_COLORFLAG_RED, 255, COLORFILTER_BUFFLAG_OPA, 16);
        Animation_PlayLoop(&alien->skel, (void*)0x060006c8);
        BossMmWorldSfx(play, &actor->world.pos, 50, MM_SFX_INVADER_DEAD);
        return;
    }
    if (alien->timer)
        --alien->timer;
    if (alien->recovery)
        --alien->recovery;
    if (actor->xzDistToPlayer < 750.f)
        Alien_Move(alien, play, player);
    Actor_SetFocus(actor, 45.f);
    if (alien->attack)
    {
        if (--alien->attack <= LINGER_FRAMES)
        {
            if (Alien_CanGrab(actor, play, player, 67.f) && Player_SetCsAction(play, actor, WALLMASTER_ACTION))
            {
                alien->attack = 0;
                alien->state = ABDUCTING;
                alien->timer = HOLD_FRAMES + LIFT_FRAMES;
                alien->anchor = player->actor.world.pos;
                alien->lastLiftFrame = play->gameplayFrames;
                actor->flags &= ~ACTOR_FLAG_ATTENTION_ENABLED;
                actor->flags |= ACTOR_FLAG_DRAW_CULLING_DISABLED;
                BossMmSfx(actor, MM_SFX_REMAINS_BEAM);
                return;
            }
            if (!alien->attack)
                alien->recovery = RECOVERY_FRAMES;
        }
    }
    else if (!alien->timer && !alien->recovery && actor->xzDistToPlayer < WINDUP_RANGE &&
        Alien_CanGrab(actor, play, player, WINDUP_RANGE))
    {
        alien->attack = WINDUP_FRAMES + REACH_AND_LINGER;
        alien->detourTimer = 0;
    }
    if (actor->xzDistToPlayer < 750.f)
        BossMmSfx(actor, MM_SFX_ALIEN_FLOAT - SFX_FLAG);
    Collider_UpdateCylinder(actor, &alien->body);
    if ((!alien->attack || alien->attack > REACH_AND_LINGER) && actor->xzDistToPlayer < 80.f && Alien_Clear(play, actor, player))
        CollisionCheck_SetAT(play, &play->colChkCtx, &alien->body.base);
    CollisionCheck_SetAC(play, &play->colChkCtx, &alien->body.base);
}

static void Alien_Eyes(PlayState* play, s32 limb, Gfx** dl, Vec3s* rot, Actor* actor)
{
    if (limb != 12 && limb != 13)
        return;
    GraphicsContext* gfx = play->state.gfxCtx;
    OPEN_DISPS(gfx);
    Matrix_Push();
    Matrix_RotateZS(-0x53ed, MTXMODE_APPLY);
    Matrix_RotateYS(limb == 12 ? -0x3830 : -0x47d0, MTXMODE_APPLY);
    Matrix_Scale(1.f, 1.f, 1.5f, MTXMODE_APPLY);
    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, gfx);
    gSPDisplayList(POLY_XLU_DISP++, 0x06000080);
    Matrix_Pop();
    CLOSE_DISPS();
}

static void Alien_Pose(Alien* alien, Player* player, Vec3s* joints)
{
    Actor* actor = &alien->actor;
    const Vec3s* from = alien->joints;
    const Vec3s* to;
    f32 blend;
    s16 spread = 0;
    if (alien->state == ABDUCTING)
    {
        int frame = HOLD_FRAMES + LIFT_FRAMES - alien->timer;
        f32 close = frame < 4 ? frame * .25f : 1.f;
        f32 pull = frame < 4 ? 0.f : frame < HOLD_FRAMES ? (frame - 4) * .125f : 1.f;
        from = sGrabPoses[frame < 4 ? REACH : CLASP];
        to = sGrabPoses[frame < 4 ? CLASP : PULL];
        blend = frame < 4 ? close : pull;
        Vec3f* left = &player->bodyPartsPos[LEFT_SHOULDER];
        Vec3f* right = &player->bodyPartsPos[RIGHT_SHOULDER];
        f32 width = Math_Vec3f_DistXYZ(left, right);
        spread = close * CLAMP((width - 16.f) * 145.f, -950.f, 2250.f);
        f32 reach = 33.f - 5.f * pull;
        Vec3f pos = actor->world.pos;
        pos.x += close * ((left->x + right->x) * .5f - reach * Math_SinS(actor->shape.rot.y) - pos.x);
        pos.z += close * ((left->z + right->z) * .5f - reach * Math_CosS(actor->shape.rot.y) - pos.z);
        pos.y += 6800.f * ALIEN_SCALE;
        pos.y += close * ((left->y + right->y) * .5f + 15.f - 2.f * pull - pos.y);
        Matrix_SetTranslateRotateYXZ(pos.x, pos.y, pos.z, &actor->shape.rot);
        Matrix_Scale(ALIEN_SCALE, ALIEN_SCALE, ALIEN_SCALE, MTXMODE_APPLY);
    }
    else if (alien->attack > REACH_AND_LINGER)
    {
        to = sGrabPoses[WINDUP];
        blend = 1.f - (alien->attack - REACH_AND_LINGER) / (f32)WINDUP_FRAMES;
    }
    else if (alien->attack)
    {
        from = sGrabPoses[WINDUP];
        to = sGrabPoses[REACH];
        blend = alien->attack <= LINGER_FRAMES ? 1.f : 1.f - (alien->attack - LINGER_FRAMES) / (f32)REACH_FRAMES;
    }
    else
    {
        from = sGrabPoses[REACH];
        to = alien->joints;
        blend = (RECOVERY_FRAMES - alien->recovery) / 10.f;
    }
    blend *= blend * (3.f - 2.f * blend);
    for (int i = 0; i < ARRAY_COUNT(sGrabPoses[0]); ++i)
    {
        joints[i].x = from[i].x + (s16)(to[i].x - from[i].x) * blend;
        joints[i].y = from[i].y + (s16)(to[i].y - from[i].y) * blend;
        joints[i].z = from[i].z + (s16)(to[i].z - from[i].z) * blend;
    }
    joints[4].z -= spread;
    joints[8].z += spread;
    for (int i = ARRAY_COUNT(sGrabPoses[0]); i < ARRAY_COUNT(alien->joints); ++i)
        joints[i] = alien->joints[i];
}

static void Alien_Draw(Actor* actor, PlayState* play)
{
    Alien* alien = (Alien*)actor;
    GraphicsContext* gfx = play->state.gfxCtx;
    OPEN_DISPS(gfx);
    Gfx_SetupDL25_Xlu(gfx);
    int lifting = alien->state == ABDUCTING || alien->state == LEAVING;
    int fade = lifting ? LIFT_FRAMES - alien->timer : -1;
    if (alien->state == FLOATING || (lifting && fade < VANISH_FRAMES) ||
        (alien->state == DYING && alien->timer >= 5 && alien->timer != 7))
    {
        Vec3s pose[14];
        Vec3s* joints = alien->joints;
        Matrix_Push();
        if (lifting || (alien->state == FLOATING && (alien->attack || alien->recovery > RECOVERY_FRAMES - 10)))
        {
            Alien_Pose(alien, GET_PLAYER(play), pose);
            joints = pose;
        }
        Gfx* mode = GRAPH_ALLOC(gfx, 4 * sizeof(Gfx));
        gSPEndDisplayList(mode + 1);
        gSPEndDisplayList(mode + 3);
        if (fade > 0)
        {
            int alpha = 255 * (VANISH_FRAMES - fade) / VANISH_FRAMES;
            gDPSetRenderMode(mode, G_RM_PASS, G_RM_AA_ZB_XLU_SURF2);
            gDPSetRenderMode(mode + 2, G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2);
            gSPSegment(POLY_XLU_DISP++, 0x0c, mode);
            gDPSetEnvColor(POLY_XLU_DISP++, 0, 0, 0, alpha);
            POLY_XLU_DISP = SkelAnime_DrawFlex(play, alien->skel.skeleton, joints, alien->skel.dListCount,
                NULL, NULL, actor, POLY_XLU_DISP);
            Gfx_SetupDL25_Xlu(gfx);
        }
        else
        {
            Gfx_SetupDL25_Opa(gfx);
            gSPEndDisplayList(mode);
            gSPEndDisplayList(mode + 2);
            gSPSegment(POLY_OPA_DISP++, 0x0c, mode);
            gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 255);
            int beams = !lifting && (alien->state == FLOATING || alien->timer <= 10);
            if (beams)
            {
                gSPSegment(POLY_XLU_DISP++, 8, SEGMENTED_TO_VIRTUAL(0x06000130));
                gSPSegment(POLY_XLU_DISP++, 9, Gfx_TexScroll(gfx, 0, (play->gameplayFrames * 2) & 127, 32, 32));
                gDPPipeSync(POLY_XLU_DISP++);
                gDPSetPrimColor(POLY_XLU_DISP++, 0, 255, 240, 180, 100, 60);
                gDPSetEnvColor(POLY_XLU_DISP++, 255, 255, 255, 150);
            }
            SkelAnime_DrawFlexOpa(play, alien->skel.skeleton, joints, alien->skel.dListCount, NULL, beams ? Alien_Eyes : NULL, actor);
        }
        Matrix_Pop();
    }
    if (lifting && fade >= 0)
    {
        Player* player = GET_PLAYER(play);
        Vec3f pos = player->actor.world.pos;
        f32 height = player->bodyPartsPos[PLAYER_BODYPART_WAIST].y - pos.y;
        Matrix_Push();
        Matrix_Translate(pos.x, pos.y + CLAMP(height, 16.f, 70.f), pos.z, MTXMODE_NEW);
        Matrix_ReplaceRotation(&play->billboardMtxF);
        Matrix_RotateZS(play->gameplayFrames * 0x900, MTXMODE_APPLY);
        f32 scale = fade < VANISH_FRAMES ? .035f + fade * .009f : .071f + fade * .003f;
        Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, gfx);
        gDPSetPrimColor(POLY_XLU_DISP++, 255, 128, 255, 255, 0, 180);
        gDPSetEnvColor(POLY_XLU_DISP++, 255, 50, 0, 0);
        gSPDisplayList(POLY_XLU_DISP++, UFO_FLASH);
        Matrix_Pop();
    }
    else if (alien->state == DYING && (alien->timer == 7 || alien->timer == 4 || alien->timer == 2 || alien->timer == 1))
    {
        Vec3f pos = actor->world.pos;
        Matrix_Push();
        Matrix_SetTranslateRotateYXZ(pos.x, pos.y + 6800.f * ALIEN_SCALE, pos.z, &actor->shape.rot);
        if (alien->timer == 7)
            Matrix_Scale(.05f * ALIEN_SCALE, 2.8f * ALIEN_SCALE, ALIEN_SCALE, MTXMODE_APPLY);
        else if (alien->timer == 4)
            Matrix_Scale(1.6f * ALIEN_SCALE, .04f * ALIEN_SCALE, ALIEN_SCALE, MTXMODE_APPLY);
        else
        {
            f32 scale = (alien->timer == 2 ? .05f : .02f) * ALIEN_SCALE;
            Matrix_Scale(scale, scale, scale, MTXMODE_APPLY);
        }
        MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, gfx);
        gSPDisplayList(POLY_XLU_DISP++, 0x06000720);
        Matrix_Pop();
    }
    CLOSE_DISPS();
}

static ActorProfile sProfile = {
    ALIEN_ID, ACTORCAT_ENEMY, ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_HOSTILE | ACTOR_FLAG_UPDATE_CULLING_DISABLED,
    CUSTOM_OBJECT_ID_ALIEN, sizeof(Alien), Alien_Init, Alien_Destroy, Alien_Update, Alien_Draw,
};
OVL_INFO_ACTOR(ALIEN_ID, sProfile);
