#include <combo.h>
#include <combo/config.h>
#include <combo/multi.h>

#define CHECK(x) do { if (!(x)) return 1; } while (0)

#if defined(GAME_MM)
MmSaveContext gSaveContext;
#else
OotSaveContext gSaveContext;
#endif
ComboGlobal g;
static PlayState play;
static u8 flash[0x20000];
static int enabled, ignoreFairies, gloomOnDeath, gloomIgnoreFairies, sharedHealth, writes, disconnects;

int Config_Flag(int flag)
{
    if (flag == CFG_PERMADEATH)
        return enabled;
    if (flag == CFG_PERMADEATH_IGNORE_FAIRIES)
        return ignoreFairies;
    if (flag == CFG_GLOOM_HEARTS_ON_DEATH)
        return gloomOnDeath;
    if (flag == CFG_GLOOM_HEARTS_ON_DEATH_IGNORE_FAIRIES)
        return gloomIgnoreFairies;
    if (flag == CFG_SHARED_HEALTH)
        return sharedHealth;
    return 0;
}

void Multi_FlushDamage(void) {}
void Multi_Disconnect(void) { disconnects++; }
void comboSyncItems(void) {}

void Flash_ReadWrite(u32 addr, void* buf, u32 size, s32 direction)
{
    if (addr >= sizeof(flash) || size > sizeof(flash) - addr)
        __builtin_trap();
    if (direction == OS_READ)
    {
        memcpy(buf, flash + addr, size);
        return;
    }
    if (direction != OS_WRITE)
        __builtin_trap();
    memcpy(flash + addr, buf, size);
    ++writes;
}

static int checkErase(int slot, int state)
{
    memset(flash, 0xa5, sizeof(flash));
    gSaveContext.fileNum = slot;
    gSharedCustomSave.multi.walIndex = 123;
    play.gameOverCtx.state = state;
    CHECK(Save_TryPermadeath(&play));
    CHECK(gSaveContext.fileNum == 0xff && !gSharedCustomSave.multi.walIndex);
    CHECK(!Save_TryPermadeath(&play));
    int afterErase = writes;
    Save_Write();
    CHECK(writes == afterErase);
    for (u32 i = 0; i < sizeof(flash); ++i)
    {
        int erased;
        if (slot == 0)
            erased = (i >= 0x20 && i < 0x1470) || (i >= 0x3d10 && i < 0x5160) ||
                     (i >= 0x8000 && i < 0x10000) || (i >= 0x18000 && i < 0x1c000);
        else
            erased = (i >= 0x1470 && i < 0x28c0) || (i >= 0x5160 && i < 0x65b0) ||
                     (i >= 0x10000 && i < 0x18000) || i >= 0x1c000;
        CHECK(flash[i] == (erased ? 0 : 0xa5));
    }
    return 0;
}

static int checkFairyGloom(int state, int permadeath)
{
    enabled = permadeath;
    ignoreFairies = 0;
    gloomOnDeath = gloomIgnoreFairies = 1;
    sharedHealth = 0;
    gSaveContext.fileNum = 0;
    play.gameOverCtx.state = GAMEOVER_INACTIVE;
    CHECK(!Save_TryPermadeath(&play));
    gSave.info.playerData.healthCapacity = gSave.info.playerData.health = 0x28;
    Save_Write();
    gSave.info.playerData.health = 0;
    play.gameOverCtx.state = state;
    CHECK(!Save_TryPermadeath(&play));
    CHECK(play.gameOverCtx.state == state && gSaveContext.fileNum == 0);
    CHECK(gSave.info.playerData.healthCapacity == 0x18 && !gSave.info.playerData.health);
    int before = writes;
    for (; state <= GAMEOVER_REVIVE_FADE_OUT; ++state)
    {
        play.gameOverCtx.state = state;
        CHECK(!Save_TryPermadeath(&play));
        CHECK(gSave.info.playerData.healthCapacity == 0x18 && writes == before);
    }
    Save_ReadOwn();
    CHECK(gSave.info.playerData.healthCapacity == 0x18 && gSave.info.playerData.health == 0x18);
    play.gameOverCtx.state = GAMEOVER_INACTIVE;
    CHECK(!Save_TryPermadeath(&play));
    gSave.info.playerData.health = 0;
    play.gameOverCtx.state = GAMEOVER_REVIVE_START;
    CHECK(!Save_TryPermadeath(&play));
    CHECK(gSave.info.playerData.healthCapacity == 8);
    play.gameOverCtx.state = GAMEOVER_INACTIVE;
    CHECK(!Save_TryPermadeath(&play));
    CHECK(!checkErase(0, GAMEOVER_REVIVE_RUMBLE));
    return 0;
}

static int checkDeathHearts(int shared)
{
    static u8 expected[sizeof(flash)];
    enabled = 0;
    ignoreFairies = 0;
    gloomOnDeath = 1;
    sharedHealth = shared;
    play.gameOverCtx.state = GAMEOVER_INACTIVE;
    CHECK(!Save_TryPermadeath(&play));
    gSaveContext.fileNum = shared;
    gSave.info.playerData.healthCapacity = gSave.info.playerData.health = 0xf5;
    gForeignSave.info.playerData.healthCapacity = gForeignSave.info.playerData.health = shared ? 0xf5 : 0x105;
    Save_Write();
    memcpy(expected, flash, sizeof(flash));
    gSave.info.playerData.healthCapacity = gSave.info.playerData.health = 0x105;
    gForeignSave.info.playerData.healthCapacity = gForeignSave.info.playerData.health = 0x105;
    Save_Write();
    gSave.info.playerData.health = 0;
    ++gSave.info.playerData.rupees;
    int before = writes;
    play.gameOverCtx.state = GAMEOVER_REVIVE_START;
    CHECK(!Save_TryPermadeath(&play) && writes == before);
    CHECK(gSave.info.playerData.healthCapacity == 0x105);
    play.gameOverCtx.state = GAMEOVER_DEATH_START;
    CHECK(!Save_TryPermadeath(&play));
    CHECK(gSave.info.playerData.healthCapacity == 0xf5 && !gSave.info.playerData.health);
    CHECK(gForeignSave.info.playerData.healthCapacity == (shared ? 0xf5 : 0x105));
    CHECK(!memcmp(flash, expected, sizeof(flash)));
    before = writes;
    play.gameOverCtx.state = GAMEOVER_DEATH_WAIT_GROUND;
    CHECK(!Save_TryPermadeath(&play) && !Save_TryPermadeath(&play));
    CHECK(writes == before && gSave.info.playerData.healthCapacity == 0xf5);
    Save_ReadOwn();
    CHECK(gSave.info.playerData.healthCapacity == 0xf5 && gSave.info.playerData.health == 0xf5);

    play.gameOverCtx.state = GAMEOVER_INACTIVE;
    CHECK(!Save_TryPermadeath(&play));
    gSave.info.playerData.healthCapacity = shared ? 0x20 : 0x14;
    gSave.info.playerData.health = 0;
    play.gameOverCtx.state = GAMEOVER_DEATH_WAIT_GROUND;
    CHECK(!Save_TryPermadeath(&play));
    CHECK(gSave.info.playerData.healthCapacity == (shared ? 0x10 : 4));
    CHECK(!Save_TryPermadeath(&play));
    play.gameOverCtx.state = GAMEOVER_INACTIVE;
    CHECK(!Save_TryPermadeath(&play));
    CHECK(!checkErase(shared, GAMEOVER_DEATH_START));
    return 0;
}

int main(void)
{
    play.state.running = 1;
    play.gameOverCtx.state = GAMEOVER_DEATH_START;
    CHECK(!Save_TryPermadeath(&play));
    enabled = 1;
    play.gameOverCtx.state = GAMEOVER_REVIVE_START;
    CHECK(!Save_TryPermadeath(&play));
    play.gameOverCtx.state = GAMEOVER_REVIVE_RUMBLE;
    CHECK(!Save_TryPermadeath(&play));
    play.gameOverCtx.state = GAMEOVER_REVIVE_WAIT_GROUND;
    CHECK(!Save_TryPermadeath(&play));
    ignoreFairies = 1;
    play.gameOverCtx.state = GAMEOVER_INACTIVE;
    CHECK(!Save_TryPermadeath(&play));
    play.gameOverCtx.state = GAMEOVER_DEATH_WAIT_GROUND;
    gSaveContext.fileNum = 2;
    CHECK(!Save_TryPermadeath(&play));
    gSaveContext.fileNum = 0xff;
    CHECK(!Save_TryPermadeath(&play));
    gSaveContext.fileNum = 1;
    gSaveContext.gameMode = GAMEMODE_TITLE_SCREEN;
    CHECK(!Save_TryPermadeath(&play));
    gSaveContext.gameMode = GAMEMODE_NORMAL;
    g.isCredits = 1;
    CHECK(!Save_TryPermadeath(&play));
    g.isCredits = 0;
    gSave.info.playerData.health = 1;
    CHECK(!Save_TryPermadeath(&play));
    gSave.info.playerData.health = 0;
    play.state.running = 0;
    CHECK(!Save_TryPermadeath(&play));
    play.state.running = 1;
    CHECK(!writes && !disconnects);

    gSave.info.playerData.healthCapacity = 0x29;
    Save_Write();
    gSave.info.playerData.healthCapacity = 0x30;
    Save_ReadOwn();
    CHECK(gSave.info.playerData.healthCapacity == 0x29);

    ignoreFairies = 0;
    CHECK(!checkErase(0, GAMEOVER_DEATH_START));
    CHECK(!checkErase(1, GAMEOVER_DEATH_WAIT_GROUND));
    ignoreFairies = 1;
    CHECK(!checkErase(0, GAMEOVER_REVIVE_RUMBLE));
    CHECK(!checkErase(1, GAMEOVER_REVIVE_START));
    CHECK(!checkErase(1, GAMEOVER_DEATH_WAIT_GROUND));
    CHECK(disconnects == 5);
    CHECK(!checkDeathHearts(0));
    CHECK(!checkDeathHearts(1));
    CHECK(disconnects == 7);
    CHECK(!checkFairyGloom(GAMEOVER_REVIVE_START, 0));
    CHECK(!checkFairyGloom(GAMEOVER_REVIVE_RUMBLE, 1));
    CHECK(!checkFairyGloom(GAMEOVER_REVIVE_WAIT_GROUND, 0));
    CHECK(disconnects == 10);
    enabled = 1;
    gSave.info.playerData.healthCapacity = 0x30;
    CHECK(!checkErase(0, GAMEOVER_DEATH_START));
    ignoreFairies = 1;
    CHECK(!checkErase(1, GAMEOVER_REVIVE_START));
    return 0;
}
