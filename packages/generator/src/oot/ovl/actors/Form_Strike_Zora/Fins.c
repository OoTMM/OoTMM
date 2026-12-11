#include <combo/oot/form_combat.h>
#include <combo/effect.h>

static s32 sSwimFinEffect[2] = { -1, -1 };
static WeaponInfo sSwimFin[2];
static u32 sSwimFinFrame[2];
static EffectBlureInit2 sSwimFinInit = {
    0, 8, 0,
    { 165, 185, 255, 185 }, { 205, 225, 255, 50 },
    { 255, 255, 255, 0 }, { 255, 255, 255, 0 },
    8, 0, 2, 0,
    { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
};

static EffectBlureInit2 sMeleeFinInit = {
    0, 8, 0,
    { 255, 255, 255, 255 }, { 255, 255, 255, 64 },
    { 255, 255, 255, 0 }, { 255, 255, 255, 0 },
    4, 0, 2, 0,
    { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
};

static EffectBlure* finEffect(PlayState* play, int index, EffectBlureInit2* init)
{
    s32* slot = &sSwimFinEffect[index];
    EffectBlure* effect = *slot < 0 ? NULL : Effect_GetByIndex(*slot);
    if (!effect)
    {
        Effect_Add(play, slot, EFFECT_BLURE2, 0, 0, init);
        effect = Effect_GetByIndex(*slot);
    }
    if (effect && effect->elemDuration != init->elemDuration)
    {
        memcpy(effect->p1StartColor, init->p1StartColor, 4);
        memcpy(effect->p2StartColor, init->p2StartColor, 4);
        effect->elemDuration = init->elemDuration;
    }
    return effect;
}

void Form_ZoraMeleeTrail(PlayState* play, Vec3f* tip, Vec3f* base)
{
    EffectBlure* effect = finEffect(play, 0, &sMeleeFinInit);
    if (effect)
        EffectBlure_AddVertex(effect, tip, base);
}

void Form_SweepArmFin(FormCombatActor* combat, PlayState* play, Player* player, int right);

static struct
{
    LightInfo light;
    LightNode* node;
    s16 original[11];
    s16 applied[11];
    int active;
} sBarrierLight;

static void barrierChannel(s16* value, int i, s16 base, s16 target, f32 amount)
{
    if (!sBarrierLight.active || *value != sBarrierLight.applied[i])
        sBarrierLight.original[i] = *value;
    s16 original = sBarrierLight.original[i];
    *value = original + (s16)((target - base - original) * amount);
    sBarrierLight.applied[i] = *value;
}

static void barrierLighting(PlayState* play, Player* player, int alpha)
{
    if (!alpha && !sBarrierLight.active)
        return;
    EnvironmentContext* env = &play->envCtx;
    CurrentEnvLightSettings* base = &env->lightSettings;
    f32 amount = alpha / 255.f;
    for (int i = 0; i < 3; ++i)
    {
        barrierChannel(&env->adjAmbientColor[i], i, base->ambientColor[i], 0, amount);
        barrierChannel(&env->adjLight1Color[i], i + 3, base->light1Color[i], i == 2 ? 155 : 255, amount);
        barrierChannel(&env->adjFogColor[i], i + 6, base->fogColor[i], i == 2 ? 50 : 20, amount);
    }
    barrierChannel(&env->adjFogNear, 9, base->fogNear, 940, amount);
    barrierChannel(&env->adjZFar, 10, base->zFar, 5000, amount);
    sBarrierLight.active = alpha != 0;
    if (alpha)
    {
        s16 angle = play->gameplayFrames * 7000;
        Vec3f pos = player->actor.world.pos;
        f32 radius = Math_SinS(angle * 2) * 40.f;
        Lights_PointNoGlowSetInfo(&sBarrierLight.light, pos.x + Math_CosS(angle * 2) * 40.f,
            pos.y + Math_SinS(angle) * radius, pos.z + Math_CosS(angle) * radius, 100, 200, 255, 600);
        if (!sBarrierLight.node)
            sBarrierLight.node = LightContext_InsertLight(play, &play->lightCtx, &sBarrierLight.light);
    }
    else if (sBarrierLight.node)
    {
        LightContext_RemoveLight(play, &play->lightCtx, sBarrierLight.node);
        sBarrierLight.node = NULL;
    }
}

static ColliderCylinder sBarrierCylinder;
static u8 sBarrierCylinderReady;
static ColliderCylinderInit sBarrierInit = {
    { COL_MATERIAL_METAL, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_TYPE_PLAYER, COLSHAPE_CYLINDER },
    { ELEM_MATERIAL_UNK2, { DMG_MAGIC_LIGHT, 0, 2 }, { 0, 0, 0 }, ATELEM_ON, ACELEM_NONE, OCELEM_NONE },
    { 50, 80, 0, { 0, 0, 0 } },
};

static void barrierCollider(PlayState* play, Player* player, FormCombatActor* combat)
{
    if (!sBarrierCylinderReady)
    {
        Collider_InitCylinder(play, &sBarrierCylinder);
        Collider_SetCylinder(play, &sBarrierCylinder, &combat->actor, &sBarrierInit);
        sBarrierCylinderReady = 1;
    }
    f32 feet = (player->bodyPartsPos[PLAYER_BODYPART_L_FOOT].y + player->bodyPartsPos[PLAYER_BODYPART_R_FOOT].y) * 0.5f;
    f32 head = player->bodyPartsPos[PLAYER_BODYPART_HEAD].y + 10.f;
    sBarrierCylinder.dim.yShift = (head + feet) * 0.5f - player->actor.prevPos.y - 40.f;
    Collider_UpdateCylinder(&player->actor, &sBarrierCylinder);
    CollisionCheck_SetAT(play, &play->colChkCtx, &sBarrierCylinder.base);
}

void Form_ZoraEffectsDestroy(PlayState* play)
{
    barrierLighting(play, NULL, 0);
    if (sBarrierCylinderReady)
    {
        Collider_DestroyCylinder(play, &sBarrierCylinder);
        sBarrierCylinderReady = 0;
    }
    for (int i = 0; i < 2; ++i)
    {
        if (sSwimFinEffect[i] >= 0)
            Effect_Delete(play, sSwimFinEffect[i]);
        sSwimFinEffect[i] = -1;
        sSwimFin[i].active = 0;
    }
}

void Form_ZoraEffectsUpdate(PlayState* play, Player* player, FormCombatActor* combat)
{
    barrierLighting(play, player, combat->barrierAlpha);
    if (combat->barrierAlpha)
        barrierCollider(play, player, combat);
    int drawing = (player->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
        (combat->swimPose == &gPlayerAnim_pz_waterroll || combat->swimPose == &gPlayerAnim_pz_fishswim ||
         combat->swimPose == &gPlayerAnim_pz_swimtowait);
    for (int i = 0; i < 2; ++i)
    {
        if (drawing)
            finEffect(play, i, &sSwimFinInit);
        if (sSwimFin[i].active && (!drawing || play->gameplayFrames - sSwimFinFrame[i] > 1))
        {
            EffectBlure* blur = sSwimFinEffect[i] >= 0 ? Effect_GetByIndex(sSwimFinEffect[i]) : NULL;
            if (blur)
                EffectBlure_AddSpace(blur);
            sSwimFin[i].active = 0;
        }
    }
}

static void swimTrailVertex(PlayState* play, Player* player, int right)
{
    static Vec3f tips[2] = { { 5400.f, 1700.f, 1800.f }, { 5400.f, 1700.f, -1800.f } };
    static Vec3f bases[2] = { { 5250.f, 570.f, 2400.f }, { 5250.f, 570.f, -2400.f } };
    if (!(player->stateFlags1 & PLAYER_ACTOR_STATE_WATER) || sSwimFinEffect[right] < 0 ||
        (sSwimFin[right].active && sSwimFinFrame[right] == play->gameplayFrames))
        return;
    EffectBlure* blur = Effect_GetByIndex(sSwimFinEffect[right]);
    if (!blur)
        return;
    Vec3f tip, base;
    Matrix_MultVec3f(&tips[right], &tip);
    Matrix_MultVec3f(&bases[right], &base);
    WeaponInfo* fin = &sSwimFin[right];
    sSwimFinFrame[right] = play->gameplayFrames;
    if (fin->active && tip.x == fin->tip.x && tip.y == fin->tip.y && tip.z == fin->tip.z &&
        base.x == fin->base.x && base.y == fin->base.y && base.z == fin->base.z)
        return;
    fin->tip = tip;
    fin->base = base;
    fin->active = 1;
    EffectBlure_AddVertex(blur, &tip, &base);
}

typedef struct
{
    u8 frame;
    u8 x, y, z;
} FinScale;

static Vec3f finScale(const FinScale* frames, unsigned count, f32 frame)
{
    unsigned i = 0;
    while (i + 1 < count && frame > frames[i + 1].frame)
        ++i;
    const FinScale* a = &frames[i];
    const FinScale* b = &frames[MIN(i + 1, count - 1)];
    f32 weight = b->frame != a->frame ? CLAMP((frame - a->frame) / (b->frame - a->frame), 0.f, 1.f) : 0.f;
    return (Vec3f){ (a->x + (b->x - a->x) * weight) * 0.01f,
                   (a->y + (b->y - a->y) * weight) * 0.01f,
                   (a->z + (b->z - a->z) * weight) * 0.01f };
}

static int fastSwim(const FormZoraSwimState* state)
{
    return state && (state->phase == FORM_SWIM_FAST || state->phase == FORM_SWIM_AIR ||
        (state->phase == FORM_SWIM_START && state->frame >= 13.f));
}

void Form_ZoraLimb(FormCombatActor* combat, Player* player, int limb, Gfx** dList, Vec3f* pos, Vec3s* rot)
{
    FormZoraSwimState* state = combat->swimState;
    if (limb == PLAYER_LIMB_ROOT && state && state->phase && (state->pitch || fastSwim(state)))
    {
        Matrix_Translate(pos->x, pos->y + (Math_CosS(state->pitch) - 1.f) * 200.f, pos->z, MTXMODE_APPLY);
        Matrix_RotateXS(state->pitch, MTXMODE_APPLY);
        if (fastSwim(state))
        {
            if (combat->barrierAlpha && combat->drawBarrier)
            {
                Matrix_Push();
                Matrix_RotateZS(state->bankDraw, MTXMODE_APPLY);
                Matrix_RotateZYX(rot->x, rot->y, rot->z, MTXMODE_APPLY);
                combat->drawBarrier(combat, gPlay, SEGMENTED_TO_VIRTUAL(0x06000000), gSegments[6], 1);
                Matrix_Pop();
            }
            Matrix_RotateZS(state->bank, MTXMODE_APPLY);
        }
        Matrix_RotateZYX(rot->x, rot->y, rot->z, MTXMODE_APPLY);
        pos->x = pos->y = pos->z = 0.f;
        rot->x = rot->y = rot->z = 0;
    }
    else if (limb == PLAYER_LIMB_L_HAND || limb == PLAYER_LIMB_R_HAND)
    {
        if (!(player->stateFlags2 & PLAYER_STATE2_USING_OCARINA))
        {
            int open = (state && state->phase) || (!combat->zoraFinArmed && player->actor.speed <= 2.f);
            if (player->stateFlags1 & (PLAYER_ACTOR_STATE_GET_ITEM | PLAYER_ACTOR_STATE_HOLD_ITEM))
                open = 1;
            else if (!(state && state->phase))
            {
                int right = limb == PLAYER_LIMB_R_HAND;
                int hand = combat->drawPose ? ((u16)combat->drawPose[22].x >> (right ? 8 : 12)) & 15 : 0;
                if (right && (player->stateFlags1 & PLAYER_STATE1_SHIELDING))
                    open = 0;
                else if (hand && (combat->zoraFinArmed || player->actor.speed <= 2.f))
                    open = hand == 2;
            }
            *dList = (Gfx*)(limb == PLAYER_LIMB_L_HAND ?
                (open ? 0x0600fdf0 : 0x0600c270) : (open ? 0x0600fbb8 : 0x0600bbe0));
        }
    }
}

void Form_DrawZoraFins(FormCombatActor* combat, PlayState* play, Player* player, int limb)
{
    static const FinScale draw[] = { {0,40,60,70}, {3,40,60,70}, {4,75,90,85}, {5,110,120,100}, {7,100,100,100}, {8,100,100,100} };
    static const FinScale jump[] = { {0,100,100,100}, {7,100,100,100}, {12,40,60,70} };
    static const FinScale land[] = { {0,40,60,70}, {7,40,60,70}, {12,100,100,100} };
    static const FinScale start[] = { {0,100,100,100}, {6,100,100,100}, {7,0,0,0}, {17,0,0,0} };
    static const FinScale stop[] = { {0,0,0,0}, {5,0,0,0}, {9,100,100,100} };
    if ((limb != PLAYER_LIMB_L_FOREARM && limb != PLAYER_LIMB_R_FOREARM) ||
        (player->stateFlags2 & PLAYER_STATE2_USING_OCARINA))
        return;
    int right = limb == PLAYER_LIMB_R_FOREARM;
    if (right && (player->stateFlags1 & PLAYER_STATE1_SHIELDING) && !combat->guardBlocked)
    {
        OPEN_DISPS(play->state.gfxCtx);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, 0x060110a8);
        CLOSE_DISPS();
        return;
    }
    for (Actor* fin = play->actorCtx.actors[ACTORCAT_ITEMACTION].first; fin; fin = fin->next)
        if (fin->id == ACTOR_OOT_ZORA_FIN && fin->params == right && fin->update)
            return;
    OPEN_DISPS(play->state.gfxCtx);
    const ComboImportedPlayerAnimationHeader* pose = combat->meleePose ? combat->meleePose : combat->swimPose;
    f32 frame = combat->meleePose ? combat->meleeFrame :
        (combat->swimState ? combat->swimState->frame : combat->swimFrame);
    Vec3f scale = combat->zoraFinArmed ? (Vec3f){1.f,1.f,1.f} : (Vec3f){0.4f,0.6f,0.7f};
    if (pose == &gPlayerAnim_pz_bladeon || pose == &gPlayerAnim_pz_jumpAT || pose == &gPlayerAnim_pz_jumpATend)
        frame = combat->zoraFinFrame;
    if (pose != &gPlayerAnim_pz_fishswim)
    {
        if (pose == &gPlayerAnim_pz_bladeon)
            scale = finScale(draw, ARRAY_COUNT(draw), frame);
        else if (pose == &gPlayerAnim_pz_jumpAT)
            scale = finScale(jump, ARRAY_COUNT(jump), frame);
        else if (pose == &gPlayerAnim_pz_jumpATend)
            scale = finScale(land, ARRAY_COUNT(land), frame);
        else if (pose == &gPlayerAnim_pz_waterroll)
            scale = finScale(start, ARRAY_COUNT(start), frame);
        else if (pose == &gPlayerAnim_pz_swimtowait)
            scale = finScale(stop, ARRAY_COUNT(stop), frame);
        Matrix_Push();
        Matrix_Scale(scale.x, scale.y, scale.z, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, right ? 0x0600cda0 : 0x0600cc38);
        Form_SweepArmFin(combat, play, player, right);
        Matrix_Pop();
    }
    f32 large;
    if (pose == &gPlayerAnim_pz_waterroll)
        large = CLAMP(frame / 34.f, 0.f, 0.5f);
    else if (pose == &gPlayerAnim_pz_swimtowait)
    {
        f32 lastScale = combat->swimState ? combat->swimState->finScale : 0.5f;
        large = (s16)(lastScale * 100.f) * 0.01f * CLAMP((9.f - frame) * 0.25f, 0.f, 1.f);
    }
    else if (pose == &gPlayerAnim_pz_fishswim)
        large = combat->swimState ? combat->swimState->finScale : 0.5f;
    else
        return;
    Matrix_Push();
    Matrix_Scale(large, large, large, MTXMODE_APPLY);
    MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
    gSPDisplayList(POLY_OPA_DISP++, right ? 0x06010978 : 0x06010868);
    swimTrailVertex(play, player, right);
    Matrix_Pop();
    CLOSE_DISPS();
}
