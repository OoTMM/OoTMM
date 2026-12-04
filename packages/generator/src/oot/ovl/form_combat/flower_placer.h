#ifndef OOT_FORM_COMBAT_FLOWER_PLACER_H
#define OOT_FORM_COMBAT_FLOWER_PLACER_H

#if defined(DEBUG)
extern void (*gFlowerPlacerDebugDraw)(PlayState*);

static u8 sFlowerPlacerLastType;
static Vec3f sFlowerPlacerLastPos;
static s16 sFlowerPlacerLastScene;
static s8 sFlowerPlacerLastRoom;

static void FlowerPlacer_Track(PlayState* play)
{
    for (Actor* actor = play->actorCtx.actors[ACTORCAT_BG].first; actor; actor = actor->next) {
        if (actor->id == ACTOR_OOT_DEKU_FLOWER && actor->update && (actor->params & 0x800)) {
            sFlowerPlacerLastType = (actor->params & 0x100) ? 2 : 1;
            sFlowerPlacerLastPos = actor->world.pos;
            sFlowerPlacerLastScene = play->sceneId;
            sFlowerPlacerLastRoom = actor->room;
            break;
        }
    }
}

static const Gfx kFlowerPlacerFontLoad[] = {
    gsDPLoadTextureTile_4b(0x09000000, G_IM_FMT_IA, 8, 12,
        0, 0, 7, 11, 0, G_TX_WRAP, G_TX_WRAP, G_TX_NOMASK,
        G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD),
    gsDPTileSync(),
    gsSPEndDisplayList(),
};

static void FlowerPlacer_Char(Gfx** gfx, int x, int y, char c)
{
    if (c < ' ' || c > '~')
        return;
    gSPSegment((*gfx)++, 9, (u8*)g.customKeep + CUSTOM_KEEP_FONT + (c - ' ') * 0x30);
    gSPDisplayList((*gfx)++, kFlowerPlacerFontLoad);
    gSPTextureRectangle((*gfx)++, x * 4, y * 4, (x + 8) * 4, (y + 12) * 4,
        G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);
}

static int FlowerPlacer_Text(Gfx** gfx, int x, int y, const char* str)
{
    while (*str)
    {
        FlowerPlacer_Char(gfx, x, y, *str++);
        x += 7;
    }
    return x;
}

static int FlowerPlacer_Number(Gfx** gfx, int x, int y, s32 value)
{
    char digits[12];
    int count = 0;
    u32 magnitude = value < 0 ? -(u32)value : (u32)value;
    do {
        digits[count++] = '0' + magnitude % 10;
        magnitude /= 10;
    } while (magnitude);
    if (value < 0)
        digits[count++] = '-';
    while (count)
    {
        FlowerPlacer_Char(gfx, x, y, digits[--count]);
        x += 7;
    }
    return x;
}

static void FlowerPlacer_Draw(PlayState* play)
{
    if (!g.customKeep || play->pauseCtx.state ||
        play->transitionTrigger || play->roomCtx.curRoom.num < 0)
        return;
    Player* player = GET_PLAYER(play);
    if (!player)
        return;
    /* Called by Debug_Update after normal gameplay HUD rendering. */
    GraphicsContext* ctx = play->state.gfxCtx;
    if ((u8*)ctx->polyOpa.end - (u8*)ctx->polyOpa.append < 0x3800)
        return;

    OPEN_DISPS(play->state.gfxCtx);
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCycleType(POLY_OPA_DISP++, G_CYC_1CYCLE);
    gDPSetRenderMode(POLY_OPA_DISP++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 0, 175);
    gDPFillRectangle(POLY_OPA_DISP++, 3, 178, 316, 238);
    gDPPipeSync(POLY_OPA_DISP++);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
    gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

    Gfx* gfx = POLY_OPA_DISP;
    int x = FlowerPlacer_Text(&gfx, 8, 184, "FLOWER SCENE ");
    x = FlowerPlacer_Number(&gfx, x, 184, play->sceneId);
    x = FlowerPlacer_Text(&gfx, x, 184, " ROOM ");
    FlowerPlacer_Number(&gfx, x, 184, play->roomCtx.curRoom.num);

    x = FlowerPlacer_Text(&gfx, 8, 196, "HERE X ");
    x = FlowerPlacer_Number(&gfx, x, 196, player->actor.world.pos.x);
    x = FlowerPlacer_Text(&gfx, x, 196, " Y ");
    x = FlowerPlacer_Number(&gfx, x, 196, player->actor.world.pos.y);
    x = FlowerPlacer_Text(&gfx, x, 196, " Z ");
    FlowerPlacer_Number(&gfx, x, 196, player->actor.world.pos.z);

    if (sFlowerPlacerLastType) {
        x = FlowerPlacer_Text(&gfx, 8, 208, sFlowerPlacerLastType == 2 ? "GOLD X " : "PINK X ");
        x = FlowerPlacer_Number(&gfx, x, 208, sFlowerPlacerLastPos.x);
        x = FlowerPlacer_Text(&gfx, x, 208, " Y ");
        x = FlowerPlacer_Number(&gfx, x, 208, sFlowerPlacerLastPos.y);
        x = FlowerPlacer_Text(&gfx, x, 208, " Z ");
        FlowerPlacer_Number(&gfx, x, 208, sFlowerPlacerLastPos.z);
        x = FlowerPlacer_Text(&gfx, 8, 220, "LAST SCENE ");
        x = FlowerPlacer_Number(&gfx, x, 220, sFlowerPlacerLastScene);
        x = FlowerPlacer_Text(&gfx, x, 220, " ROOM ");
        FlowerPlacer_Number(&gfx, x, 220, sFlowerPlacerLastRoom);
    } else {
        FlowerPlacer_Text(&gfx, 8, 208, "NO FLOWER PLACED YET");
        FlowerPlacer_Text(&gfx, 8, 220, "CHEATS > SPAWN ENEMY: PINK/GOLD");
    }
    POLY_OPA_DISP = gfx;
    CLOSE_DISPS();
}
#endif

#endif
