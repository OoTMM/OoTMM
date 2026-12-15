#include <combo.h>
#include <combo/custom.h>
#include <combo/enemy_room_models.h>

#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)

extern int Object_GetSlotWrapper(ObjectContext*, u16);
extern int Object_IsLoadedWrapper(ObjectContext*, int);

static PlayState play;
PlayState* gPlay = &play;
ComboGlobal g;
EffectSsTable gEffectSsTable;
const ObjectData kObjectsTable[0x283] = {0};
static u8 model[0x100];
static int loads;

int _Object_GetSlot(ObjectContext* ctx, s16 id) { return -1; }
int _Object_IsLoaded(ObjectContext* ctx, int slot) { return 0; }
void comboEnemySoulPreviewReset(void) {}
void comboEnemyKeepReset(void) {}
void comboEnemyRoomModelsReset(void) {}
int comboEnemyRoomModelsLive(s32 room) { return 0; }
void* comboEnemyArenaAlloc(u32 size) { return size == sizeof(model) ? model : NULL; }
void* mallocGameplay(size_t size) { __builtin_trap(); }
int LoadFile(void* dst, u32 vrom, u32 size) { ++loads; return size; }

#if defined(GAME_MM)
u16 comboEnemyRoomModelHalfDays(PlayState* play, s32 room, u16 id) { return 0x3ff; }
int comboEnemyRoomHasRetiringActors(s32 room, u16 halfDays) { return 0; }
#endif

int comboEnemyRoomHasNativeModel(PlayState* play, u16 id)
{
    return play->roomCtx.curRoom.num == 5 && id == CUSTOM_OBJECT_ID_ODOLWA_BUG;
}

int main(void)
{
    const u16 bug = CUSTOM_OBJECT_ID_ODOLWA_BUG;
    ObjectContext* ctx = &play.objectCtx;
    kCustomObjectsTable[bug & 0xfff] = (ObjectData){ 0x1000, 0x1000 + sizeof(model) };
    comboExObjectsReset();
    CHECK(Object_GetSlotWrapper(ctx, bug) == -1 && loads == 0);
    play.roomCtx.curRoom.num = 5;
    int slot = Object_GetSlotWrapper(ctx, bug);
    CHECK(slot >= OBJECT_EXCHANGE_BANK_MAX && Object_IsLoadedWrapper(ctx, slot));
    CHECK(comboEnemyObjectPreload(bug, 5));
    CHECK(Object_GetSlotWrapper(ctx, bug) == slot);
    CHECK(loads == 1 && !g.roomEnemyLackSoul);
    return 0;
}
