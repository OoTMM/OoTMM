#ifndef COMBO_OOT_FORM_H
#define COMBO_OOT_FORM_H

#include <combo.h>

typedef struct
{
    Vec3f pos;
    s16 yaw;
    s8 room;
} OotFormWaterReturn;
extern OotFormWaterReturn gOotFormWaterReturn;
extern u8 gOotFormRemainingHops;
extern u8 gOotFormWaterHopActive;
extern u8 gOotFormZoraSink;

f32 OotForm_DekuJumpVelocity(f32 speedXZ, u8 remainingHops);
u8 OotPlayerForm(void);
int OotForm_CanUseMaskInWater(PlayState* play, u8 item);
int OotForm_ItemBlocked(u8 item);
void OotForm_PlaySfx(Player* player, u16 source);
void OotForm_PlayVoice(Player* player, u16 sfx);
int OotForm_DeitySwordInHand(Player* player);
int OotForm_IsClimbing(Player* player);
Vec3s* OotForm_HumanPose(Vec3s* original);
int OotForm_ControlsInput(void);
int OotForm_GoronSpikes(void);
int OotForm_GoronRolling(void);
int OotForm_ZoraSwimming(void);
int OotForm_NativeRolling(Player* player);
int OotForm_CutsceneFrame(void);
struct ComboImportedPlayerAnimationHeader;
typedef const struct ComboImportedPlayerAnimationHeader* (*OotFormPoseFunc)(PlayState*, Vec3s*, const Vec3s*);
extern OotFormPoseFunc gOotFormCutscenePose;
extern void (*gOotFormDrawMaskLimb)(PlayState*, int);
void OotForm_DrawMask(PlayState* play, int limb);
void OotForm_Use(PlayState* play, Player* player, u8 item);
void OotForm_SetNow(PlayState* play, Player* player, u8 item);
void OotForm_Init(PlayState* play, Player* player);
void OotForm_BeforeUpdate(PlayState* play, Player* player, Input* input);
void OotForm_AfterUpdate(PlayState* play, Player* player);
int OotForm_Draw(PlayState* play, Player* player, Vec3s* joints, s32 lod, int hideCrawlingModel);

#endif
