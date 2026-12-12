#include <combo.h>
#include <combo/custom.h>
#include <combo/effect.h>
#include <combo/oot/regs.h>
#include <combo/oot/effect_ss.h>
#include <combo/oot/form_combat.h>

void EffectSsStone1_Spawn(PlayState*, Vec3f*, s32);
void comboEnemySfxWorld(PlayState*, Vec3f*, s32, u16);

typedef struct
{
    Actor actor;
    ColliderQuad collider;
    WeaponInfo sweep;
    f32 charge;
    s16 wobbleX;
    s16 wobbleY;
    u8 fullFrames;
    u8 released;
    u8 ricochet;
} DekuBubble;

static ColliderQuadInit sAttack = {
    { COL_MATERIAL_NONE, AT_ON | AT_TYPE_PLAYER, AC_NONE, OC1_NONE, OC2_TYPE_PLAYER, COLSHAPE_QUAD },
    { ELEM_MATERIAL_UNK2, { DMG_SLINGSHOT, 0, 1 }, { 0, 0, 0 }, ATELEM_ON | ATELEM_NEAREST, ACELEM_NONE, OCELEM_NONE },
};

static const MtxF sIdentity = { .xx = 1.f, .yy = 1.f, .zz = 1.f, .ww = 1.f };

static void Bubble_Init(DekuBubble* bubble, PlayState* play)
{
    Actor_SetScale(&bubble->actor, bubble->actor.params == 2 ? 0.009f : 1.f);
    Collider_InitQuad(play, &bubble->collider);
    Collider_SetQuad(play, &bubble->collider, &bubble->actor, &sAttack);
}

static void Bubble_Destroy(DekuBubble* bubble, PlayState* play)
{
    if (bubble->actor.parent && bubble->actor.parent->child == &bubble->actor)
    {
        ((FormCombatActor*)bubble->actor.parent)->bubbleCharge = 0.f;
        bubble->actor.parent->child = NULL;
    }
    Collider_DestroyQuad(play, &bubble->collider);
}

static void updateDroppedNut(DekuBubble* nut, PlayState* play)
{
    Actor* actor = &nut->actor;
    Vec3f from = actor->world.pos, hit;
    CollisionPoly* poly;
    s32 bgId;

    if (nut->fullFrames++ == 0)
        return;
    if (nut->fullFrames > 40)
    {
        Actor_Kill(actor);
        return;
    }
    if (nut->released)
    {
        R_TRANS_FADE_FLASH_ALPHA_STEP = -1;
        Actor* flash = Actor_Spawn(&play->actorCtx, play, ACTOR_EN_M_FIRE1, from.x, from.y, from.z,
                                   0, 0, 0, FORM_DROPPED_NUT_IMPACT);
        if (flash)
        {
            ColliderCylinder* cylinder = (ColliderCylinder*)(flash + 1);
            cylinder->dim.radius = cylinder->dim.height = 100;
        }
        EffectSsStone1_Spawn(play, &from, 0);
        SfxSource_PlaySfxAtFixedWorldPos(play, &from, 20, NA_SE_IT_DEKU);
        Actor_Kill(actor);
        return;
    }
    actor->velocity.y = MAX(actor->velocity.y - 1.f, actor->minVelocityY);
    Actor_UpdatePos(actor);
    if (BgCheck_ProjectileLineTest(&play->colCtx, &from, &actor->world.pos, &hit, &poly, 1, 1, 1, 1, &bgId))
    {
        actor->world.pos = hit;
        nut->released = 1;
    }
}

static void Bubble_Update(DekuBubble* bubble, PlayState* play)
{
    Actor* actor = &bubble->actor;
    if (actor->params == 2)
    {
        updateDroppedNut(bubble, play);
        return;
    }
    if (!bubble->released)
    {
        FormCombatActor* combat = (FormCombatActor*)actor->parent;
        if (actor->params == 0)
        {
            if (OotPlayerForm() != ITEM_OOT_FORM_DEKU || !combat ||
                combat->actor.id != ACTOR_OOT_FORM_STRIKE || !combat->actor.update ||
                combat->actor.child != actor || combat->action != FORM_ACTION_BUBBLE)
            {
                Actor_Kill(actor);
                return;
            }
        }
        actor->shape.rot = actor->world.rot;
        if (actor->params == 0)
        {
            if (Math_SmoothStepToF(&bubble->charge, 16.f, 0.07f, 1.8f, 0.f) > 0.5f)
                comboEnemySfxFlagged(actor, 0x09a1 - SFX_FLAG);
            else if (++bubble->fullFrames > 20)
            {
                comboEnemySfxWorld(play, &actor->world.pos, 20, 0x1854);
                Actor_Kill(actor);
            }
            combat->bubbleCharge = bubble->charge;
            return;
        }
        bubble->released = 1;
        if (bubble->charge < 3.5f)
            bubble->charge = 3.5f;
        comboEnemySfxActor(actor, 0x08e0);
    }
    else if (bubble->collider.base.atFlags & AT_HIT)
    {
        if ((bubble->collider.base.atFlags & AT_BOUNCED) && !bubble->ricochet)
        {
            actor->world.pos = actor->prevPos;
            actor->world.rot.y += 0x8000 + (s16)Rand_CenteredFloat(8000.f);
            actor->world.rot.x = -actor->world.rot.x;
            bubble->ricochet = 1;
            bubble->collider.base.atFlags &= ~(AT_BOUNCED | AT_HIT);
        }
        else
        {
            EffectSsStone1_Spawn(play, &actor->world.pos, 0);
            comboEnemySfxWorld(play, &actor->world.pos, 20, 0x1854);
            Actor_Kill(actor);
            return;
        }
    }

    Vec3f from = actor->world.pos, hit;
    CollisionPoly* poly;
    s32 bgId;
    f32 speed = CLAMP(16.f - bubble->charge, 1.f, 80.f);
    actor->speed = Math_CosS(actor->world.rot.x) * speed;
    actor->velocity.y = -Math_SinS(actor->world.rot.x) * speed;
    Actor_MoveWithGravity(actor);
    if (BgCheck_EntityLineTest1(&play->colCtx, &from, &actor->world.pos, &hit, &poly, 1, 1, 1, 1, &bgId) &&
        !SurfaceType_IsIgnoredByProjectiles(&play->colCtx, poly, bgId))
    {
        if (bgId == BG_ACTOR_MAX)
        {
            DekuBubbleSplashParams splash = { hit, poly, bubble->charge };
            EffectSs_Spawn(play, EFFECT_SS_DEKU_BUBBLE_SPLASH, 128, &splash);
        }
        EffectSsStone1_Spawn(play, &hit, 0);
        comboEnemySfxWorld(play, &hit, 20, 0x1854);
        Actor_Kill(actor);
        return;
    }
    if (Math_StepToF(&bubble->charge, 1.f, 0.4f))
    {
        comboEnemySfxWorld(play, &actor->world.pos, 20, 0x1854);
        Actor_Kill(actor);
        return;
    }
    bubble->wobbleX += (s16)(bubble->charge * (500.f + Rand_ZeroFloat(1400.f)));
    bubble->wobbleY += (s16)(bubble->charge * (500.f + Rand_ZeroFloat(1400.f)));
    actor->world.rot.x += (s16)(500.f * Math_SinS(bubble->wobbleX));
    actor->world.rot.y += (s16)(500.f * Math_SinS(bubble->wobbleY));
    actor->shape.rot = actor->world.rot;
    comboEnemySfxFlagged(actor, 0x185a - SFX_FLAG);

    Vec3f a = actor->world.pos, b = a;
    f32 radius = bubble->charge * 0.9f;
    a.x += Math_CosS(actor->world.rot.y) * radius;
    a.z -= Math_SinS(actor->world.rot.y) * radius;
    b.x -= Math_CosS(actor->world.rot.y) * radius;
    b.z += Math_SinS(actor->world.rot.y) * radius;
    Collider_UpdatePlayerWeapon(play, &bubble->collider, &bubble->sweep, &a, &b);
}

static void Bubble_Draw(DekuBubble* bubble, PlayState* play)
{
    void* object = comboGetObject(CUSTOM_OBJECT_ID_FORM_PROJECTILES);
    if (!object)
        return;
    if (bubble->actor.params == 2)
    {
        OPEN_DISPS(play->state.gfxCtx);
        Gfx_SetupDL25_Opa(play->state.gfxCtx);
        gSPSegment(POLY_OPA_DISP++, 6, object);
        Matrix_Mult(&play->billboardMtxF, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_FORM_PROJECTILES_12);
        CLOSE_DISPS();
        return;
    }
    f32 stretch = bubble->actor.speed * 0.1f + 1.f;
    f32 size = bubble->charge * 0.002f;
    Matrix_Scale(size / stretch, size / stretch, size * stretch, MTXMODE_APPLY);
    Matrix_Translate(0.f, 0.f, 460.f, MTXMODE_APPLY);
    OPEN_DISPS(play->state.gfxCtx);
    if (bubble->released)
    {
        Gfx_SetupDL25_Opa(play->state.gfxCtx);
        PreDraw1(&bubble->actor, play, 0);
        gSPSegment(POLY_OPA_DISP++, 6, object);
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_FORM_PROJECTILES_2);
        gDPSetCombineLERP(POLY_OPA_DISP++, TEXEL1, 0, PRIM_LOD_FRAC, TEXEL0, TEXEL1, TEXEL0, PRIM_LOD_FRAC, TEXEL0,
            COMBINED, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED);
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0x7f, 230, 225, 150, 255);
        gSPMatrix(POLY_OPA_DISP++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_FORM_PROJECTILES_4);
    }
    else
    {
        Gfx_SetupDL25_Xlu(play->state.gfxCtx);
        PreDraw2(&bubble->actor, play, 0);
        gSPSegment(POLY_XLU_DISP++, 6, object);
        gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_FORM_PROJECTILES_2);
        gDPSetRenderMode(POLY_XLU_DISP++, G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2);
        gDPSetCombineLERP(POLY_XLU_DISP++, TEXEL1, 0, PRIM_LOD_FRAC, TEXEL0, TEXEL1, TEXEL0, PRIM_LOD_FRAC, TEXEL0,
            COMBINED, 0, ENVIRONMENT, 0, COMBINED, 0, ENVIRONMENT, 0);
        gDPSetEnvColor(POLY_XLU_DISP++, 230, 225, 150, 255 - (s32)(bubble->charge * 4.f));
        Matrix_ReplaceRotation((MtxF*)&sIdentity);
        gSPMatrix(POLY_XLU_DISP++, Matrix_Finalize(play->state.gfxCtx), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
        gSPMatrix(POLY_XLU_DISP++, play->billboardMtx, G_MTX_NOPUSH | G_MTX_MUL | G_MTX_MODELVIEW);
        gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_FORM_PROJECTILES_3);
    }
    CLOSE_DISPS();
}

ActorProfile DekuBubble_Profile = {
    ACTOR_OOT_DEKU_BUBBLE, ACTORCAT_ITEMACTION, ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_DRAW_CULLING_DISABLED,
    OBJECT_GAMEPLAY_KEEP, sizeof(DekuBubble), (ActorFunc)Bubble_Init, (ActorFunc)Bubble_Destroy,
    (ActorFunc)Bubble_Update, (ActorFunc)Bubble_Draw,
};
OVL_INFO_ACTOR(ACTOR_OOT_DEKU_BUBBLE, DekuBubble_Profile);
