#include <combo.h>
#include <combo/config.h>

static void MadScrub_Drop(PlayState* play, Actor* scrub, const Vec3f* pos, s16 params)
{
    Item_DropCollectibleRandom(play, scrub, pos, params);
    if (Config_Flag(CFG_OOT_DEKU_FLOWERS))
    {
        const Vec3f* home = &scrub->home.pos;
        Actor* flower = Actor_Spawn(&play->actorCtx, play, ACTOR_OOT_DEKU_FLOWER,
            home->x, home->y, home->z, 0, scrub->home.rot.y, 0, 0x80);
        if (flower && scrub->child && scrub->child->id == ACTOR_EN_DEKUNUTS && scrub->child->params == 10)
        {
            Actor_Kill(scrub->child);
            scrub->child->parent = NULL;
            scrub->child = NULL;
        }
    }
}
PATCH_CALL(0x8090a978, MadScrub_Drop);
