#include <combo.h>
#include <combo/config.h>
#include <combo/dungeon.h>

typedef struct {
    Vec3f pos;
    s16 params;
    s16 solvedRotY;
    s16 initRotY;
} BigMirrorDataEntry;

typedef struct {
    Actor* cobra;
    s16 rotY;
} BigmirrorCobra;

#define BIGMIR_PUZZLE_COBRA1_SOLVED (1 << 0)
#define BIGMIR_PUZZLE_COBRA2_SOLVED (1 << 1)
#define BIGMIR_PUZZLE_BOMBIWA_DESTROYED (1 << 2)
#define BIGMIR_PUZZLE_IN_STATUE_ROOM (1 << 3)
#define BIGMIR_PUZZLE_IN_1ST_TOP_ROOM (1 << 4)
#define BIGMIR_PUZZLE_IN_2ND_TOP_ROOM (1 << 5)

void BgJyaBigmirror_AfterInit(Actor* this, PlayState* play)
{
    BigMirrorDataEntry* sCobraSpawnData = (BigMirrorDataEntry*) actorAddr(ACTOR_BG_JYA_BIGMIRROR, 0x80ac5d24);
    BigmirrorCobra* cobraInfo = ((BigmirrorCobra*)((u8*)this + 0x13c));
    u8* puzzleFlags = ((u8*)this + 0x14c);
    if (Config_Flag(CFG_PRESET_SPIRIT_MIRRORS))
    {
        gSharedCustomSave.spiritMirrorPuzzleFlags |= BIGMIR_PUZZLE_COBRA1_SOLVED | BIGMIR_PUZZLE_COBRA2_SOLVED;
        if (!Config_IsMq(MQ_TEMPLE_SPIRIT))
        {
            Flags_SetSwitch(play, 0x29);
            gSharedCustomSave.spiritMirrorPuzzleFlags |= BIGMIR_PUZZLE_BOMBIWA_DESTROYED;
        }
    }
    *puzzleFlags |= gSharedCustomSave.spiritMirrorPuzzleFlags &
        (BIGMIR_PUZZLE_COBRA1_SOLVED | BIGMIR_PUZZLE_COBRA2_SOLVED | BIGMIR_PUZZLE_BOMBIWA_DESTROYED);
    if (gSharedCustomSave.spiritMirrorPuzzleFlags & BIGMIR_PUZZLE_COBRA1_SOLVED)
    {
        cobraInfo[0].rotY = sCobraSpawnData[0].solvedRotY;
    }
    if (gSharedCustomSave.spiritMirrorPuzzleFlags & BIGMIR_PUZZLE_COBRA2_SOLVED)
    {
        cobraInfo[1].rotY = sCobraSpawnData[1].solvedRotY;
    }
    if (gSharedCustomSave.spiritMirrorPuzzleFlags & BIGMIR_PUZZLE_BOMBIWA_DESTROYED)
    {
        Actor* bombiwa = ActorFind(&play->actorCtx, ACTOR_BG_JYA_BOMBIWA, ACTORCAT_BG);
        Flags_SetSwitch(play, 0x29);
        if (bombiwa != NULL && (bombiwa->params & 0x3f) == 0x29)
        {
            Actor_Kill(bombiwa);
        }
    }
}

void BgJyaBigmirror_AfterUpdate(Actor* this, PlayState* play)
{
    u8* puzzleFlags = ((u8*)this) + 0x14c;
    if (*puzzleFlags & BIGMIR_PUZZLE_COBRA1_SOLVED)
    {
        gSharedCustomSave.spiritMirrorPuzzleFlags |= BIGMIR_PUZZLE_COBRA1_SOLVED;
    }
    else
    {
        gSharedCustomSave.spiritMirrorPuzzleFlags &= ~BIGMIR_PUZZLE_COBRA1_SOLVED;
    }

    if (*puzzleFlags & BIGMIR_PUZZLE_COBRA2_SOLVED)
    {
        gSharedCustomSave.spiritMirrorPuzzleFlags |= BIGMIR_PUZZLE_COBRA2_SOLVED;
    }
    else
    {
        gSharedCustomSave.spiritMirrorPuzzleFlags &= ~BIGMIR_PUZZLE_COBRA2_SOLVED;
    }

    if (*puzzleFlags & BIGMIR_PUZZLE_BOMBIWA_DESTROYED)
    {
        gSharedCustomSave.spiritMirrorPuzzleFlags |= BIGMIR_PUZZLE_BOMBIWA_DESTROYED;
    }
    else
    {
        gSharedCustomSave.spiritMirrorPuzzleFlags &= ~BIGMIR_PUZZLE_BOMBIWA_DESTROYED;
    }
}
