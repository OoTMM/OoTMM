#include <combo.h>
#include <combo/config.h>
#include <assets/oot/objects/object_hidan_objects.h>

#define LANDING_Y (-4200)

static Vtx sWallVtx[] = {
    VTX( 1000,      -1000, -800,    0,    0, 0x66, 0x5c, 0x4c, 0xff),
    VTX( 1000, LANDING_Y - 20, -800,    0, 4946, 0x66, 0x5c, 0x4c, 0xff),
    VTX(-1000, LANDING_Y - 20, -800, 3072, 4946, 0x3b, 0x35, 0x2a, 0xff),
    VTX(-1000,      -1000, -800, 3072,    0, 0x66, 0x5c, 0x4c, 0xff),
};

static Gfx sLastStepDL[] = {
    gsSPDisplayList(gFireTempleStoneStep2DL),
    gsDPPipeSync(),
    gsDPLoadTextureBlock_4b(0x06006a40, G_IM_FMT_CI, 32, 32, 0,
        G_TX_WRAP, G_TX_WRAP, 5, 5, G_TX_NOLOD, G_TX_NOLOD),
    gsSPVertex(sWallVtx, 4, 0),
    gsSP2Triangles(0, 1, 2, 0, 0, 2, 3, 0),
    gsSPEndDisplayList(),
};

static void BgHidanHamstep_DrawLast(Actor* this, PlayState* play)
{
    Gfx_DrawDListOpa(play, sLastStepDL);
}

static s32 BgHidanHamstep_SetBgActor(PlayState* play, DynaCollisionContext* dyna, Actor* this, CollisionHeader* col)
{
    static CollisionHeader lastStep;
    static Vec3s vertices[6];

    if (Config_Flag(CFG_ER_DOORS) && (this->params & 0xff) == 5 && !Flags_GetSwitch(play, (u16)this->params >> 8))
    {
        lastStep = *col;
        memcpy(vertices, col->vtxList, sizeof(vertices));
        vertices[1].y = vertices[2].y = lastStep.minBounds.y = LANDING_Y;
        lastStep.vtxList = vertices;
        col = &lastStep;
        this->flags |= ACTOR_FLAG_DRAW_CULLING_DISABLED;
        this->draw = BgHidanHamstep_DrawLast;
    }
    return DynaPoly_SetBgActor(play, dyna, this, col);
}

PATCH_CALL(0x8091d934, BgHidanHamstep_SetBgActor);
