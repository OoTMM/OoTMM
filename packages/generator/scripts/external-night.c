#include <assert.h>
#include <stdint.h>

#define COMBO_COMBO_H
#define COMBO_TYPES_H
#define COMBO_AUDIO_H
#define COMBO_COSMETICS_H
#define EXPORT_SYMBOL(x, y)
#define ARRAY_COUNT(x) ((int)(sizeof(x) / sizeof(*(x))))
#define GAMEMODE_NORMAL 0
#define NA_BGM_NO_MUSIC 0x7f
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
typedef struct { u32 romAddr, size; u8 medium, cachePolicy; } AudioTableEntry;
typedef struct {
    int sceneId, transitionTrigger;
    struct { int state; } pauseCtx;
    struct { u8 seqId, natureAmbienceId, ambienceId; } sceneSequences;
} PlayState;
static struct { int isNight; } gSave;
static struct { int gameMode; } gSaveContext;
static int gNightBgm = 1;
static u16 active, loading;
static int commands, stops;
static void Audio_SetLoadingSequenceId(u32 seq) { loading = seq; }
static u16 Audio_GetActiveSeqId(int player) { assert(!player); return active; }
static void queue(u8 seq) { ++commands; active = seq; }
#ifdef GAME_OOT
# define SEQCMD_PLAY_SEQUENCE(p, f, a, s) queue(s)
#else
# define SEQCMD_PLAY_SEQUENCE(p, f, s) queue(s)
#endif
#define SEQCMD_STOP_SEQUENCE(p, f) (++stops)
#include "../src/common/night_music.c"

int main(void)
{
    PlayState play = {0};
    AudioTableEntry entries[256] = {0};
    u8 banks[1024] = {0};
    sNightTracks[0] = (NightTrack){ 0, 0x82, 0x60, 0, 0xabc0000, 0x180 };
    sNightTracks[1] = (NightTrack){ 27, 0x83, 0x61, 0, 0xdef0000, 0x300 };
    Audio_InitNightMusic(entries, banks);
    assert(sizeof(NightTrack) == 12 && entries[0x82].romAddr == 0xabc0000 && entries[0x83].size == 0x300);
    assert(entries[0x82].medium == 2 && entries[0x82].cachePolicy == 2 && banks[512 + 0x83 * 2 + 1] == 0x61);
    assert(!entries[2].size);
    play.sceneSequences.seqId = active = 2;
    Audio_NightScene(&play);
    assert(Audio_ResolveSceneSequence(active, 0) == 2);
    gSave.isNight = 1;
    Audio_UpdateNightMusic(&play);
    Audio_UpdateNightMusic(&play);
    assert(commands == 1 && active == 2);
    for (int i = 0; i < 30; ++i)
        Audio_UpdateNightMusic(&play);
    assert(commands == 2);
    commands = 1;
    assert(Audio_ResolveSceneSequence(active, 0) == 0x82 && loading == 0x82);
    assert(Audio_ResolveSceneSequence(active, 1) == 2 && Audio_NightMusicName(2) == 0x82);
    play.sceneId = 27;
    Audio_NightScene(&play);
    Audio_UpdateNightMusic(&play);
    assert(commands == 2 && Audio_ResolveSceneSequence(active, 0) == 0x83);
    active = 0x57;
    assert(Audio_ResolveSceneSequence(active, 0) == active);
    Audio_UpdateNightMusic(&play);
    assert(commands == 2 && Audio_NightMusicName(active) == 0x57);
    active = 2;
    assert(Audio_ResolveSceneSequence(active, 0) == 0x83);
    gSave.isNight = 0;
    Audio_UpdateNightMusic(&play);
    assert(commands == 3 && Audio_ResolveSceneSequence(active, 0) == 2);
    gSave.isNight = 1;
    play.sceneSequences.seqId = NA_BGM_NO_MUSIC;
    Audio_NightScene(&play);
    assert(play.sceneSequences.seqId == 0x1d);
    active = 0x1d;
    assert(Audio_ResolveSceneSequence(active, 0) == 0x83);
    gSave.isNight = 0;
    Audio_UpdateNightMusic(&play);
    assert(stops == 1 && play.sceneSequences.seqId == NA_BGM_NO_MUSIC);
    play.sceneSequences.seqId = active = 2;
    gSave.isNight = 1;
    play.sceneId = 42;
    Audio_NightScene(&play);
    assert(Audio_ResolveSceneSequence(active, 0) == active);
    play.sceneId = 27;
    gNightBgm = 0;
    Audio_NightScene(&play);
    assert(Audio_ResolveSceneSequence(active, 0) == active);
    return 0;
}
