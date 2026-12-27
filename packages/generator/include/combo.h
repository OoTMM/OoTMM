#ifndef COMBO_COMBO_H
#define COMBO_COMBO_H

#if !defined(__ASSEMBLER__)
# include <stddef.h>
# include <string.h>
# include <stdlib.h>

/* "Length" is how long the fish is, which affects how much it weighs, but I call it weight sometimes anyway. */
# define FISH_WEIGHT_TO_LENGTH(weight) (sqrtf((weight - 0.5f) / 0.0036f) + 1.0f) /* Add 1.0 to prevent errors due to truncating */

# include <ultra64.h>
# include <combo/special_conds.h>
# include <combo/subs.h>
# include <combo/seqcmd.h>
# include <combo/config.h>
# include <combo/audio.h>
# include <combo/main.h>
# include <combo/misc.h>
# include <combo/time.h>
# include <combo/tha.h>
# include <combo/sfx.h>
# include <combo/controller.h>
# include <combo/matrix.h>
# include <combo/macros.h>
# include <combo/environment.h>
# include <combo/view.h>
# include <combo/actor_ovl.h>
# include <combo/collision.h>
# include <combo/csmc.h>
# include <combo/defs.h>
# include <combo/effect.h>
# include <combo/equipment.h>
# include <combo/math.h>
# include <combo/camera.h>
# include <combo/item.h>
# include <combo/npc.h>
# include <combo/object.h>
# include <combo/patch.h>
# include <combo/player.h>
# include <combo/rand.h>
# include <combo/xflags.h>
# include <combo/global.h>
# include <combo/csmc.h>
# include <combo/text.h>
# include <combo/collision_check.h>
# include <combo/interface.h>
# include <combo/common/ocarina.h>
# include <combo/common/color.h>
# include <combo/common/cosmetics.h>
# include <combo/message.h>

# if defined(GAME_OOT)
#  include <combo/oot/sequence.h>
#  include <combo/oot/play.h>
#  include <combo/oot/pause_state.h>
#  include <combo/oot/actors/Item_Etcetera.h>
#  include <combo/oot/actors/Obj_Timeblock_Warp2Block.h>
#  include <combo/oot/actors/En_Ossan.h>
#  include <combo/oot/actors/En_Ex_Ruppy.h>
#  include <combo/oot/actors/En_Diving_Game.h>
#  include <combo/oot/actors/En_Elf.h>
#  include <combo/oot/actors/Custom_Torch2.h>
#  include <combo/oot/actors/Demo_Effect.h>
# endif

# if defined(GAME_MM)
#  include <combo/mm/cutscene.h>
#  include <combo/mm/play.h>
#  include <combo/mm/actor_ensob1.h>
#  include <combo/mm/actor_enfsn.h>
#  include <combo/mm/actor_entrt.h>
#  include <combo/mm/actor_enossan.h>
#  include <combo/mm/actor_ensuttari.h>
#  include <combo/mm/actor_arms_hook.h>
#  include <combo/mm/actor_bgingate.h>
#  include <combo/mm/actor_objboat.h>
#  include <combo/mm/sequence.h>
#  include <combo/mm/z_msgevent.h>
#  include <combo/mm/actors/En_Elf.h>
#  include <combo/mm/actors/Bg_Hakugin_Post.h>
# endif

# include <combo/sfx_source.h>
# include <combo/common/actors/En_Item00.h>
# include <combo/common/actors/En_GirlA.h>
# include <combo/common/actor_init.h>
# include <combo/common/api.h>
#endif

/* Shared with assembler */
#include <combo/sfx_id.h>
#include <combo/object_id.h>
#include <combo/save.h>
#include <combo/gi.h>
#include <combo/instances.h>
#include <combo/data/items.h>
#include <combo/entrances.h>
#include <combo/common/events.h>
#include <combo/scenes.h>
#include <combo/drawgi.h>
#if defined (GAME_OOT)
# include <combo/oot/pause_state_defs.h>
# include <combo/oot/asm_defs.h>
#else
# include <combo/mm/asm_defs.h>
#endif

#if !defined(__ASSEMBLER__)

#define PLAYER_SELF 0x00
#define PLAYER_ALL  0xff

/* Init */
void comboInit(void);
void comboInitOverride(void);
void comboInitData(void);

void comboItemIcon(void* dst, int itemId);
void comboLoadMmIcon(void* dst, u32 iconBank, int iconId);

void LoadIconItem24Oot(void* dst, int id);
void LoadIconItem24Mm(void* dst, int id);

#if defined(GAME_OOT)
extern u16 gBlastMaskDelayAcc;
void Play_RestoreFaroresWind(const OotFaroreWind* fw);
#else
OotFaroreWind* Play_GetCrossFarore(u8 fwAge);
#endif

/* Switch */
NORETURN void comboGameSwitch(PlayState* play, u32 entrance);

u8 comboMmFwAge(void);
OotFaroreWind* Age_GetFaroreOot(int age);

extern const u8 kMaxSongNotes[];

void    comboWalletRefresh(void);

/* Cache */
void    comboCacheClear(void);
void    comboCacheGarbageCollect(void);
void*   comboCacheGetFile(u32 vrom);
void*   comboCacheGetFilePartial(u32 vrom, u32 offset, s32 size);

/* Objects */
void                comboObjectsReset(void);
void                comboObjectsGC(void);
void*               comboGetObject(u16 objectId);
u32                 comboBackEquipmentDlist(u16 id, int adult);
u32                 comboSwordSheathDlist(u16 id, int drawn, int adult);
int                 comboHasEquipmentOverride(u16 objectId);
int                 comboEnemyObjectSlot(u16 objectId);
void*               comboEnemySceneObject(u16 objectId);
const ObjectData*   comboGetObjectData(u16 objectId);
u32                 comboLoadObject(void* buffer, u16 objectId);
void                comboLoadCustomKeep(void);
void                comboExObjectsReset(void);

/* Custom_Warp */
void comboSpawnCustomWarps(PlayState*);

/* Util */
int comboStrayFairyIndex(void);
int comboOotDungeonScene(PlayState* play, int isBossKey);
int comboMmDungeonIndex(void);
int comboIsChateauActive(void);
int comboIsLinkAdult(void);

void comboSpawnItemGiver(PlayState* play, u16 npcId);

/* libc */
int toupper(int c);

int Door_BossRequirement(u32 entrance);
int Door_SceneBossRequirement(void);
int Door_FreezePassage(PlayState* play);
int Door_UpdatePassage(PlayState* play, Actor* actor);
void Door_UpdateLaunch(Player* player);
int Door_FromHole(u32 source);
int Door_IsSubmergedPassage(PlayState* play, u32 index, int arriving);
#if defined(GAME_MM)
int Door_TryStairTransition(PlayState* play);
#endif
u16 Door_ApplyLock(PlayState* play, s16 actorId, u16 params);
int Door_HomeUnlocked(PlayState* play, Actor* actor);
int Door_KeyCount(Actor* actor);
void Door_SpendKey(Actor* actor);
int comboDoorIsUnlocked(PlayState* play, Actor* actor);

/* Entrance */
void comboInitEntrances(void);
u32 comboEntranceOverride(u32 entranceId);
int comboBossLairIndex();

extern s8 gIsEntranceOverride;
extern s32 gLastEntrance;
extern s32 gLastScene;

/* Warp */
void comboTriggerWarp(PlayState* play, int index);

/* MQ */
void comboMqKaleidoHook(PlayState* play);

extern PlayState* gPlay;

#if defined(GAME_MM)
void Ocarina_HandleWarp(Player* player, PlayState* ctxt);
#endif

/* Ocarina */
void comboCheckSong(const OcarinaSongButtons* songButtons, int songIndex);

void comboCreditWarp(PlayState* play);

#if defined (GAME_OOT)
extern u16 gPrevPageIndex;
extern s16 gPrevCursorPoint;
extern s8 gSoaringIndexSelected;
#endif

void comboHandleAutoInvertClockSpeed(void);
void comboClearCustomRespawn(CustomRespawnMode customRespawnMode);

void LoadMmItemIcon(void* dst, int iconId);

void Triggers_Update(PlayState* play);
void Triggers_Reset(void);

void FontCustom_DrawChar(Gfx** gfxP, int x, int y, char c);
void FontCustom_DrawStr(Gfx** gfxP, int x, int y, const char* str);
void FontCustom_Setup(Gfx** gfxP);

#else
# include <combo/asm.h>
#endif

#endif /* COMBO_COMBO_H */
