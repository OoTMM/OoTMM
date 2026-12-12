#include <combo.h>
#include <combo/config.h>
#include <combo/custom.h>
#include <combo/oot/form_combat.h>

static SurfaceType sSurface[] = { {{0, 0}}, {{0, 0}} };
static BgCamInfo sFlowerCamera[] = { { CAM_SET_NONE, 0, NULL } };
static Vec3s sPinkVertices[] = {
    { -2125, 600, 2125 },
    { 2125, 600, 2125 },
    { 2125, 600, -2125 },
    { -2125, 600, -2125 },
    { 2125, 0, 2125 },
    { -2125, 0, 2125 },
    { 2125, 0, -2125 },
    { -2125, 0, -2125 },
    { -1530, 700, 1530 },
    { 1530, 700, -1530 },
    { -1530, 700, -1530 },
    { 1530, 700, 1530 },
};
static CollisionPoly sPinkPolys[] = {
    { 0, { .vtxData = { 0, 1, 2 } }, { 0, 32767, 0 }, -600 },
    { 0, { .vtxData = { 0, 2, 3 } }, { 0, 32767, 0 }, -600 },
    { 0, { .vtxData = { 4, 1, 0 } }, { 0, 0, 32767 }, -2125 },
    { 0, { .vtxData = { 4, 0, 5 } }, { 0, 0, 32767 }, -2125 },
    { 0, { .vtxData = { 6, 2, 1 } }, { 32767, 0, 0 }, -2125 },
    { 0, { .vtxData = { 6, 1, 4 } }, { 32767, 0, 0 }, -2125 },
    { 0, { .vtxData = { 7, 3, 2 } }, { 0, 0, -32767 }, -2125 },
    { 0, { .vtxData = { 7, 2, 6 } }, { 0, 0, -32767 }, -2125 },
    { 0, { .vtxData = { 5, 0, 3 } }, { -32767, 0, 0 }, -2125 },
    { 0, { .vtxData = { 5, 3, 7 } }, { -32767, 0, 0 }, -2125 },
    { 1, { .vtxData = { 8, 16393, 10 } }, { 0, 32767, 0 }, -700 },
    { 1, { .vtxData = { 8, 16395, 9 } }, { 0, 32767, 0 }, -700 },
};
static CollisionHeader sPinkHeader = {
    { -2125, 0, -2125 }, { 2125, 700, 2125 }, ARRAY_COUNT(sPinkVertices), sPinkVertices,
    ARRAY_COUNT(sPinkPolys), sPinkPolys, sSurface, sFlowerCamera, 0, NULL,
};
static Vec3s sGoldVertices[] = {
    { -2225, 1000, 2225 },
    { 2225, 1000, 2225 },
    { 2225, 1000, -2225 },
    { -2225, 1000, -2225 },
    { 3625, 0, 3625 },
    { -3625, 0, 3625 },
    { 3625, 0, -3625 },
    { -3625, 0, -3625 },
    { -1530, 1100, 1530 },
    { 1530, 1100, -1530 },
    { -1530, 1100, -1530 },
    { 1530, 1100, 1530 },
};
static CollisionPoly sGoldPolys[] = {
    { 0, { .vtxData = { 0, 1, 2 } }, { 0, 32767, 0 }, -1000 },
    { 0, { .vtxData = { 0, 2, 3 } }, { 0, 32767, 0 }, -1000 },
    { 0, { .vtxData = { 4, 1, 0 } }, { 0, 26664, 19045 }, -2107 },
    { 0, { .vtxData = { 4, 0, 5 } }, { 0, 26664, 19045 }, -2107 },
    { 0, { .vtxData = { 6, 2, 1 } }, { 19045, 26664, 0 }, -2107 },
    { 0, { .vtxData = { 6, 1, 4 } }, { 19045, 26664, 0 }, -2107 },
    { 0, { .vtxData = { 7, 3, 2 } }, { 0, 26664, -19045 }, -2107 },
    { 0, { .vtxData = { 7, 2, 6 } }, { 0, 26664, -19045 }, -2107 },
    { 0, { .vtxData = { 5, 0, 3 } }, { -19045, 26664, 0 }, -2107 },
    { 0, { .vtxData = { 5, 3, 7 } }, { -19045, 26664, 0 }, -2107 },
    { 0, { .vtxData = { 8, 16393, 10 } }, { 0, 32767, 0 }, -1100 },
    { 0, { .vtxData = { 8, 16395, 9 } }, { 0, 32767, 0 }, -1100 },
};
static CollisionHeader sGoldHeader = {
    { -3625, 0, -3625 }, { 3625, 1100, 3625 }, ARRAY_COUNT(sGoldVertices), sGoldVertices,
    ARRAY_COUNT(sGoldPolys), sGoldPolys, sSurface, sFlowerCamera, 0, NULL,
};

u32 SurfaceType_GetLightSetting(CollisionContext*, CollisionPoly*, s32);
void Gfx_SetupDL_37Opa(GraphicsContext*);
void SkelAnime_GetFrameData(AnimationHeader*, s32, s32, Vec3s*);

typedef struct
{
    DynaPolyActor dyna;
    ColliderCylinder collider;
    f32 bounce;
    s16 timer;
    u8 onTop;
    u8 animation;
    u32 animationStart;
    Vec3s joints[11];
} DekuFlower;

static ColliderCylinderInit sFlowerCollider = {
    { COL_MATERIAL_NONE, AT_NONE, AC_ON | AC_TYPE_PLAYER, OC1_NONE, OC2_TYPE_1, COLSHAPE_CYLINDER },
    { ELEM_MATERIAL_UNK0, { 0, 0, 0 }, { DMG_DEKU_STICK | DMG_SWORD, 0, 0 },
      ATELEM_NONE, ACELEM_ON, OCELEM_NONE },
    { 20, 14, 0, { 0, 0, 0 } },
};

static void Flower_Init(DekuFlower* flower, PlayState* play)
{
    Actor* actor = &flower->dyna.actor;
    flower->dyna.bgId = BG_ACTOR_MAX;
    Collider_InitCylinder(play, &flower->collider);
    Collider_SetCylinder(play, &flower->collider, actor, &sFlowerCollider);
    if (!Config_Flag(CFG_OOT_DEKU_FLOWERS) && !(actor->params & 0x200))
    {
        Actor_Kill(actor);
        return;
    }
#if defined(DEBUG)
    if (actor->params & 0x200)
    {
        if (actor->params & 0x400)
        {
            for (Actor* other = play->actorCtx.actors[ACTORCAT_BG].first; other; other = other->next)
            {
                if (other != actor && other->id == ACTOR_OOT_DEKU_FLOWER && other->update &&
                    (other->params & 0x200) && other->room == play->roomCtx.curRoom.num)
                    Actor_Kill(other);
            }
            actor->draw = NULL;
            return;
        }
        Player* player = GET_PLAYER(play);
        if (!player || !(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) || !player->actor.floorPoly)
        {
            Actor_Kill(actor);
            return;
        }
        Vec3f pos = player->actor.world.pos;
        pos.y += 30.f;
        CollisionPoly* poly = NULL;
        s32 bgId;
        f32 y = BgCheck_EntityRaycastDown4(&play->colCtx, &poly, &bgId, &player->actor, &pos);
        if (!poly || fabsf(y - player->actor.world.pos.y) > 60.f)
        {
            Actor_Kill(actor);
            return;
        }
        pos.y = y;
        actor->world.pos = actor->home.pos = pos;
        for (Actor* other = play->actorCtx.actors[ACTORCAT_BG].first; other; other = other->next)
            if (other->id == ACTOR_OOT_DEKU_FLOWER && (other->params & 0x200))
                other->params &= ~0x800;
        actor->params |= 0x800;
    }
#endif
    Vec3f floorProbe = actor->world.pos;
    floorProbe.y += 10.f;
    s32 floorBgId;
    BgCheck_EntityRaycastDown4(&play->colCtx, &actor->floorPoly, &floorBgId, actor, &floorProbe);
    actor->floorBgId = floorBgId;
    actor->focus.pos.y = actor->home.pos.y + 10.f;
    DynaPolyActor_Init(&flower->dyna, 1);
    if (actor->params & 0x100)
        flower->collider.dim.height = 20;
    Collider_UpdateCylinder(actor, &flower->collider);
    Actor_SetScale(actor, 0.01f);
    actor->scale.y = 0.02f;
    flower->dyna.bgId = DynaPoly_SetBgActor(play, &play->colCtx.dyna, actor,
        actor->params & 0x100 ? &sGoldHeader : &sPinkHeader);
    if (actor->params & 0x80)
    {
        Actor_SetScale(actor, 0.f);
        flower->timer = 30;
        flower->animation = 2;
        flower->animationStart = play->gameplayFrames;
    }
}

static void Flower_Destroy(DekuFlower* flower, PlayState* play)
{
    Collider_DestroyCylinder(play, &flower->collider);
    if (flower->dyna.bgId != BG_ACTOR_MAX)
        DynaPoly_DeleteBgActor(play, &play->colCtx.dyna, flower->dyna.bgId);
}

static void Flower_Update(DekuFlower* flower, PlayState* play)
{
    Actor* actor = &flower->dyna.actor;
#if defined(DEBUG)
    if ((actor->params & 0x600) == 0x600)
    {
        Actor_Kill(actor);
        return;
    }
#endif
    if (flower->onTop && actor->floorBgId == BGCHECK_SCENE && actor->floorPoly)
        Environment_ChangeLightSetting(play, SurfaceType_GetLightSetting(&play->colCtx, actor->floorPoly, actor->floorBgId));
    int onTop = GET_PLAYER(play)->actor.floorBgId == flower->dyna.bgId &&
        (GET_PLAYER(play)->actor.bgCheckFlags & BGCHECKFLAG_GROUND);
    u8 action = OotForm_CombatAction(play);
    int struck = flower->collider.base.acFlags & AC_HIT;
    flower->collider.base.acFlags &= ~AC_HIT;
    if (flower->animation == 2)
    {
        flower->onTop = onTop;
        if (flower->timer > 0)
        {
            --flower->timer;
            flower->bounce *= .8f;
            flower->bounce -= (actor->scale.x - .01f) * .4f;
            Actor_SetScale(actor, actor->scale.x + flower->bounce);
            actor->scale.y = actor->scale.x * 2.f;
        }
        else
        {
            flower->animation = 0;
            flower->bounce = 0.f;
            Actor_SetScale(actor, .01f);
            actor->scale.y = .02f;
        }
    }
    else
    {
        if (flower->animation == 1)
        {
            flower->onTop = onTop;
            if (play->gameplayFrames - flower->animationStart >= 13)
                flower->animation = 0;
        }
        else
        {
            int rustle = 0;
            if (action == FORM_ACTION_LAUNCH && actor->xzDistToPlayer < 20.f)
            {
                flower->animation = 2;
                flower->animationStart = play->gameplayFrames;
                flower->bounce = .003f;
                flower->timer = 30;
                flower->onTop = 0;
            }
            else if ((action == FORM_ACTION_GLIDE || action == FORM_ACTION_GLIDE_STRUGGLE) &&
                       actor->xzDistToPlayer < 30.f && actor->yDistanceFromLink > 0.f)
            {
                s16 timer = 10 - (s16)(actor->yDistanceFromLink * .05f);
                if (timer > flower->timer)
                    flower->timer = timer;
            }
            else
            {
                rustle = onTop != flower->onTop;
                if (onTop && (GET_PLAYER(play)->actor.speed > .1f || (action == FORM_ACTION_BURROW &&
                    GET_PLAYER(play)->actor.shape.yOffset < 0.f && GET_PLAYER(play)->actor.shape.yOffset >= -1500.f)))
                    flower->timer = 10;
                flower->onTop = onTop;
            }
            if (rustle || struck)
            {
                flower->animation = 1;
                flower->animationStart = play->gameplayFrames;
                flower->timer = 10;
            }
        }
        static const s8 wave[] = { -10,-10,-10,-7,0,7,10,7,0,-7,-10,-7,0,7,10,7,0,-7 };
        f32 scale = .01f;
        if (flower->timer > 0)
        {
            scale += wave[play->gameplayFrames % ARRAY_COUNT(wave)] * .00001f * flower->timer;
            --flower->timer;
        }
        Actor_SetScale(actor, scale);
        actor->scale.y = .02f;
    }
    CollisionCheck_SetAC(play, &play->colChkCtx, &flower->collider.base);
}

static void Flower_Draw(DekuFlower* flower, PlayState* play)
{
    void* object = comboGetObject(CUSTOM_OBJECT_ID_FORM_PROJECTILES);
    if (!object)
        return;
    OPEN_DISPS(play->state.gfxCtx);
    if (flower->animation)
        Gfx_SetupDL_37Opa(play->state.gfxCtx);
    else
        Gfx_SetupDL25_Opa(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 6, object);
    if (flower->animation)
    {
        u32 old = gSegments[6];
        gSegments[6] = (u32)object & 0x1fffffff;
        u32 anim = flower->animation == 2 ? CUSTOM_OBJECT_FORM_PROJECTILES_10 : CUSTOM_OBJECT_FORM_PROJECTILES_11;
        u32 frame = play->gameplayFrames - flower->animationStart;
        frame = MIN(frame, *(u16*)SEGMENTED_TO_VIRTUAL(anim) - 1);
        u32 limbs = flower->dyna.actor.params & 0x100 ? CUSTOM_OBJECT_FORM_PROJECTILES_9 : CUSTOM_OBJECT_FORM_PROJECTILES_8;
        SkelAnime_GetFrameData((AnimationHeader*)anim, frame, ARRAY_COUNT(flower->joints), flower->joints);
        SkelAnime_DrawOpa(play, SEGMENTED_TO_VIRTUAL(limbs), flower->joints, NULL, NULL, &flower->dyna.actor);
        gSegments[6] = old;
        return;
    }
    gSPMatrix(POLY_OPA_DISP++, Matrix_Finalize(play->state.gfxCtx), G_MTX_LOAD | G_MTX_MODELVIEW | G_MTX_NOPUSH);
    gSPDisplayList(POLY_OPA_DISP++, (flower->dyna.actor.params & 0x100) ?
        CUSTOM_OBJECT_FORM_PROJECTILES_6 : CUSTOM_OBJECT_FORM_PROJECTILES_5);
    CLOSE_DISPS();
}

ActorProfile DekuFlower_Profile = {
    ACTOR_OOT_DEKU_FLOWER, ACTORCAT_BG, ACTOR_FLAG_UPDATE_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP,
    sizeof(DekuFlower), (ActorFunc)Flower_Init, (ActorFunc)Flower_Destroy,
    (ActorFunc)Flower_Update, (ActorFunc)Flower_Draw
};
OVL_INFO_ACTOR(ACTOR_OOT_DEKU_FLOWER, DekuFlower_Profile);
