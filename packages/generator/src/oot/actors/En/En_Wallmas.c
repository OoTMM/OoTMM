#include <combo.h>
#include <combo/entrance.h>
#include <combo/enemy_placement.h>

#define SET_HANDLER(a, h) do { *(void**)(((char*)(a)) + 0x180) = (h); } while (0)

static int EnWallmas_GetDestEr(Actor* this, PlayState* play)
{
    u8 room;

    room = this->room;

    switch (play->sceneId)
    {
    case SCE_OOT_TEMPLE_FOREST:
        return room == 0x14 ? ENTR_OOT_WALLMASTER_FOREST_CORRIDOR_EAST : ENTR_OOT_WALLMASTER_FOREST_CORRIDOR_WEST;
    case SCE_OOT_TEMPLE_SHADOW:
        return ENTR_OOT_WALLMASTER_SHADOW;
    case SCE_OOT_TEMPLE_SPIRIT:
        switch (room)
        {
        case 0x02: return ENTR_OOT_WALLMASTER_SPIRIT_CHILD_RUPEES;
        case 0x05: return ENTR_OOT_WALLMASTER_SPIRIT_STATUE;
        case 0x08: return ENTR_OOT_WALLMASTER_SPIRIT_CHILD_SUN;
        case 0x0f: return ENTR_OOT_WALLMASTER_SPIRIT_ADULT_CLIMB;
        default: return ENTR_INVALID;
        }
    case SCE_OOT_BOTTOM_OF_THE_WELL:
        switch (room)
        {
        case 0x00: return ENTR_OOT_WALLMASTER_BOTW_MAIN;
        case 0x01: return ENTR_OOT_WALLMASTER_BOTW_BASEMENT;
        case 0x03: return ENTR_OOT_WALLMASTER_BOTW_PIT;
        default: return ENTR_INVALID;
        }
    case SCE_OOT_GERUDO_TRAINING_GROUND:
        return ENTR_OOT_WALLMASTER_GTG;
    case SCE_OOT_INSIDE_GANON_CASTLE:
        switch (room)
        {
        case 0x0a: return ENTR_OOT_WALLMASTER_GANON_LIGHT;
        default: return ENTR_OOT_WALLMASTER_GANON_SPIRIT;
        }
    default:
        return ENTR_INVALID;
    }
}

void EnWallmas_TakePlayerEr(PlayState* play, Actor* this)
{
    int destination = comboEnemyNativePlacementIsShuffled(this) ? ENTR_INVALID : EnWallmas_GetDestEr(this, play);
    if (destination == ENTR_INVALID)
    {
        if (Entrance_TryReturnToDungeon(play))
            return;
        gIsEntranceOverride = 0;
        comboTransition(play, gLastEntrance);
        return;
    }
    comboClearCustomRespawn(CUSTOM_RESPAWN_MODE_DUNGEON_ENTRANCE);
    play->nextEntrance = destination;
    play->transitionTrigger = TRANS_TRIGGER_START;
    play->transitionType = TRANS_GFX_BLACK;
    gIsEntranceOverride = 1;
}
