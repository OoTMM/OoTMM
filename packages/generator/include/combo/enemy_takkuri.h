#ifndef COMBO_ENEMY_TAKKURI_H
#define COMBO_ENEMY_TAKKURI_H

#include <combo.h>
#include <combo/config.h>
#include <combo/common/actors/En_Item00.h>

static int takkuriWallBetween(PlayState* play, Vec3f* from, Vec3f* to)
{
    Vec3f hit;
    CollisionPoly* wall;
    s32 bgId;

    return BgCheck_EntityLineTest1(&play->colCtx, from, to, &hit, &wall, 1, 0, 0, 0, &bgId);
}

static void takkuriCheckDrop(PlayState* play, Actor* drop)
{
    Vec3f origin = GET_PLAYER(play)->actor.world.pos;
    s16 yaw = drop->world.rot.y;
    int i;

    origin.y += 20.f;
    for (i = 0; i < 8; ++i, yaw += 0x6000)
    {
        f32 dx = Math_SinS(yaw);
        f32 dz = Math_CosS(yaw);
        Vec3f probe = { origin.x + dx * 61.f, origin.y, origin.z + dz * 61.f };

        if (takkuriWallBetween(play, &origin, &probe))
            continue;
        if (i == 0)
            return;
        origin.x += dx * 40.f;
        origin.z += dz * 40.f;
        drop->world.rot.y = yaw;
        break;
    }
    if (i == 8)
        drop->speed = 0.f;
    drop->home.pos = drop->prevPos = drop->world.pos = origin;
}

static void takkuriSetInfo(CollisionCheckInfo* info, DamageTable* damage, CollisionCheckInfoInit* init)
{
    CollisionCheck_SetInfo(info, damage, init);
    if (Config_Flag(CFG_ENEMY_EASY_TAKKURI))
        info->health = 12;
}

static int takkuriEasyTheft(PlayState* play)
{
    Vec3f origin = GET_PLAYER(play)->actor.world.pos;
    int count = gSave.info.playerData.rupees;
#if defined(GAME_OOT)
    int pending = gSaveContext.rupeesDelta;
#else
    int pending = gSave.rupeesDelta;
#endif
    int blues = 0;
    int stolen = 0;
    if (pending < 0)
        count += pending;
    if (count <= 0)
        return 0;
    if (count > 20)
        count = 20;
    while (count > 8)
    {
        ++blues;
        count -= 4;
    }

    origin.y += 20.f;
    for (int i = 0; i < count; ++i)
    {
        s16 yaw = i * 0x10000 / count;
        Vec3f pos = { origin.x + Math_SinS(yaw) * 40.f, origin.y, origin.z + Math_CosS(yaw) * 40.f };
        Actor* drop = Item_DropCollectible(play, &pos, i < blues ? ITEM00_RUPEE_BLUE : ITEM00_RUPEE_GREEN);
        if (!drop)
            break;
        drop->velocity.y = Rand_ZeroFloat(3.f) + 6.f;
        drop->speed = Rand_ZeroFloat(3.f) + 3.f;
        drop->world.rot.y = yaw;
        takkuriCheckDrop(play, drop);
        stolen += i < blues ? 5 : 1;
    }
    if (stolen)
        Rupees_ChangeBy(-stolen);
    return stolen != 0;
}

#endif
