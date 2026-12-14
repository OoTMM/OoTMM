#include <combo.h>
#include <combo/audio.h>
#include <combo/common/cosmetics.h>

typedef struct
{
    u8 scene;
    u8 id;
    u8 bank;
    u8 pad;
    u32 vrom;
    u32 size;
}
NightTrack;

static NightTrack sNightTracks[48];
EXPORT_SYMBOL(NIGHT_TRACKS, sNightTracks);

void Audio_InitNightMusic(AudioTableEntry* seq, u8* banks)
{
    for (int i = 0; i < ARRAY_COUNT(sNightTracks); ++i)
    {
        NightTrack* t = &sNightTracks[i];
        if (!t->id)
            break;
        AudioTableEntry* entry = &seq[t->id];
        entry->romAddr = t->vrom;
        entry->size = t->size;
        entry->medium = 2;
        entry->cachePolicy = 2;
        banks[512 + t->id * 2 + 1] = t->bank;
    }
}

static volatile u16 sRoute;
static volatile u16 sPlaying;
static u8 sSceneTrack;
static u8 sSceneBgm;
static u8 sPending;

static u8 sceneBgm(void)
{
    return sSceneBgm == NA_BGM_NO_MUSIC ? 0x1d : sSceneBgm;
}

static u16 nightRoute(void)
{
    if (!sSceneTrack || !gSave.isNight || gSaveContext.gameMode != GAMEMODE_NORMAL)
        return 0;
    return (sceneBgm() << 8) | sSceneTrack;
}

void Audio_NightScene(PlayState* play)
{
    sSceneTrack = 0;
    sSceneBgm = play->sceneSequences.seqId;
    sPending = 0;
    if (gNightBgm && sSceneBgm > 1 && sSceneBgm <= NA_BGM_NO_MUSIC)
    {
        for (int i = 0; i < ARRAY_COUNT(sNightTracks) && sNightTracks[i].id; ++i)
        {
            if (sNightTracks[i].scene == play->sceneId)
            {
                sSceneTrack = sNightTracks[i].id;
                break;
            }
        }
    }
    sRoute = nightRoute();
    if (sRoute)
    {
        play->sceneSequences.seqId = sceneBgm();
#if defined(GAME_OOT)
        play->sceneSequences.natureAmbienceId = 0x13;
#else
        play->sceneSequences.ambienceId = 0x13;
#endif
    }
}

u32 Audio_ResolveSceneSequence(u32 seqId, u32 playerIndex)
{
    if (playerIndex == 0)
    {
        u16 route = sRoute;
        if (route && (route >> 8) == seqId)
            seqId = route & 0xff;
        else
            route = 0;
        sPlaying = route;
    }
    Audio_SetLoadingSequenceId(seqId);
    return seqId;
}

u16 Audio_NightMusicName(u16 active)
{
    u16 playing = sPlaying;
    return playing && (playing >> 8) == (active & 0xff) ? (playing & 0xff) : active;
}

void Audio_UpdateNightMusic(PlayState* play)
{
    u16 desired;
    u16 active;
    u8 bgm;

    if (!sNightTracks[0].id || play->pauseCtx.state || play->transitionTrigger ||
        sSceneBgm <= 1 || sSceneBgm > NA_BGM_NO_MUSIC)
        return;
    desired = nightRoute();
    if (desired != sRoute)
    {
        sRoute = desired;
        sPending = 0;
    }
    if (desired == sPlaying)
    {
        sPending = 0;
        return;
    }

    if (gSaveContext.gameMode != GAMEMODE_NORMAL)
        return;
    if (sPending)
    {
        --sPending;
        return;
    }
    active = Audio_GetActiveSeqId(0);
    bgm = sceneBgm();
    if ((active & 0xff) != bgm)
    {
        if (!desired || sSceneBgm != NA_BGM_NO_MUSIC ||
            (active != 0xffff && (active & 0xff) != 1))
            return;
    }
    if (!desired && sSceneBgm == NA_BGM_NO_MUSIC)
    {
        play->sceneSequences.seqId = NA_BGM_NO_MUSIC;
        SEQCMD_STOP_SEQUENCE(0, 10);
        sPlaying = 0;
        return;
    }
    play->sceneSequences.seqId = bgm;
#if defined(GAME_OOT)
    SEQCMD_PLAY_SEQUENCE(0, 10, 0, bgm);
#else
    SEQCMD_PLAY_SEQUENCE(0, 10, bgm);
#endif
    sPending = 30;
}
