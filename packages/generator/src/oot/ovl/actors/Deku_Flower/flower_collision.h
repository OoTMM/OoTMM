#ifndef OOT_ACTORS_DEKU_FLOWER_FLOWER_COLLISION_H
#define OOT_ACTORS_DEKU_FLOWER_FLOWER_COLLISION_H

/* MM gameplay_keep pink and gold flower collision, with native OoT walkable surfaces. */
static SurfaceType sSurface[] = { {{0, 0}}, {{0, 0}} };
/* OoT's floor camera always reads the surface's camera entry, even when
 * index zero selects no special camera. Both flowers use that entry. */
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

#endif
