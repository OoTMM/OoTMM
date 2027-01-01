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

f32 OotForm_DekuJumpVelocity(f32 speedXZ, u8 remainingHops, int waterHop);
s16 Player_MmAtan2S(f32 x, f32 y);
s32 OotForm_GetAirMovement(Player* player, f32* speedTarget, s16* yawTarget, PlayState* play);
s8 OotForm_GetAirStickDirection(Player* player, PlayState* play);
u8 OotPlayerForm(void);
int OotForm_MaskAllowed(PlayState* play, u8 item);
int OotForm_CanUseCButtonMaskInWater(PlayState* play, u8 item);
int OotForm_ItemBlocked(u8 item);
void OotForm_PlaySfx(Player* player, u16 source);
void OotForm_PlayVoice(Player* player, u16 sfx);
int OotForm_DeitySwordInHand(Player* player);
#define FORM_DEITY_SPIN_CHARGE 0x4003
#define FORM_DEITY_SPIN_QUICK  0x4103
enum
{
    FORM_DEITY_SPIN_NONE,
    FORM_DEITY_SPIN_CHARGING,
    FORM_DEITY_SPIN_RELEASED,
};
int OotForm_DeitySpinState(PlayState* play, Actor* effect, f32* charge);
void OotForm_DeitySpinDetach(PlayState* play, Actor* effect);

int OotForm_IsClimbing(Player* player);
Vec3s* OotForm_HumanPose(Vec3s* original);
int OotForm_ControlsInput(void);
int OotForm_GoronSpikes(void);
int OotForm_GoronRolling(void);
int OotForm_ZoraSwimming(void);
int OotForm_NativeRolling(Player* player);
int OotForm_IsTransformingToZora(void);
int OotForm_CutsceneFrame(void);
struct ComboImportedPlayerAnimationHeader;
typedef const struct ComboImportedPlayerAnimationHeader* (*OotFormPoseFunc)(PlayState*, Vec3s*, const Vec3s*);
extern OotFormPoseFunc gOotFormCutscenePose;
extern void (*gOotFormDrawMaskLimb)(PlayState*, int);
void OotForm_DrawMask(PlayState* play, int limb);
void OotForm_LeaveFirstPerson(PlayState* play, Player* player);
void OotForm_Use(PlayState* play, Player* player, u8 item);
void OotForm_SetNow(PlayState* play, Player* player, u8 item);
void OotForm_Init(PlayState* play, Player* player);
void OotForm_BeforeUpdate(PlayState* play, Player* player, Input* input);
void OotForm_AfterUpdate(PlayState* play, Player* player);
int OotForm_Draw(PlayState* play, Player* player, Vec3s* joints, s32 lod, void* overrideLimbDraw);

#endif
