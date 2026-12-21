#ifndef COMBO_OOT_FORM_COMBAT_H
#define COMBO_OOT_FORM_COMBAT_H
#include <combo/oot/form.h>
#include <combo/custom_animations.h>

#define FORM_DROPPED_NUT_IMPACT 1
#define FORM_DEITY_SPIN_CHARGE 0x4003
#define FORM_DEITY_SPIN_QUICK  0x4103
#define FORM_ROOT_MOTION_MM 2
#define OOT_ANIM_OCARINA_END   ((void*)0x04003098)
#define OOT_ANIM_OCARINA_START ((void*)0x040030a0)
#define OOT_ANIM_OCARINA_SWING ((void*)0x040030a8)
enum
{
    FORM_MM_ATTACK_GORON_PUNCH = 8,
    FORM_MM_ATTACK_GORON_POUND = 10,
    FORM_MM_ATTACK_GORON_SPIKES = 14,
    FORM_MM_ATTACK_DEKU_SPIN = 15,
    FORM_MM_ATTACK_ZORA_PUNCH = 23,
    FORM_MM_ATTACK_NORMAL_ROLL = 26
};
enum
{
    FORM_ACTION_IDLE, FORM_ACTION_DEKU_SPIN, FORM_ACTION_BUBBLE,
    FORM_ACTION_PUNCH_LEFT, FORM_ACTION_PUNCH_RIGHT, FORM_ACTION_FINISHER,
    FORM_ACTION_FIN_AIM, FORM_ACTION_FIN_THROW, FORM_ACTION_BURROW,
    FORM_ACTION_LAUNCH, FORM_ACTION_GLIDE, FORM_ACTION_DEITY_SLASH,
    FORM_ACTION_GORON_POUND, FORM_ACTION_ZORA_BARRIER, FORM_ACTION_FIN_CATCH,
    FORM_ACTION_GLIDE_STRUGGLE, FORM_ACTION_GLIDE_CANCEL, FORM_ACTION_GLIDE_EXPIRE,
    FORM_ACTION_ZORA_JUMPKICK, FORM_ACTION_ZORA_JUMPKICK_LAND, FORM_ACTION_DEKU_HOP_SPIN,
    FORM_ACTION_WATER_FAIL, FORM_ACTION_PUNCH_RECOIL, FORM_ACTION_FIN_CHANGE
};
enum { GORON_POUND_START, GORON_POUND_AIR, GORON_POUND_IMPACT };

typedef struct
{
    u8 rolling;
    u8 spikeCharge;
    u8 spikes;
    u8 magicTimer;
    s16 angle;
    s16 velocity;
    s16 yaw;
    s16 shapeYaw;
    s16 bank;
    u8 bounce;
    u8 curlFrame;
    f32 speed;
    f32 squash;
    f32 squashVelocity;
    f32 slip;
    s16 steeringYaw;
    s16 driftAngle;
    s16 driftYaw;
    u8 inputLock;
    u8 poundPhase;
    u8 poundHold;
    u8 poundEcho;
    f32 poundTint;
} FormGoronRollState;

enum
{
    FORM_SWIM_NONE, FORM_SWIM_START, FORM_SWIM_FAST, FORM_SWIM_EXIT,
    FORM_SWIM_AIR, FORM_SWIM_BONK, FORM_SWIM_ENTER, FORM_SWIM_WAIT,
    FORM_SWIM_SLOW, FORM_SWIM_SURFACE, FORM_SWIM_TARGET,
};
typedef struct
{
    f32 speed;
    f32 frame;
    f32 finScale;
    s16 pitch;
    s16 bank;
    s16 bankVelocity;
    s16 bankDraw;
    u8 phase;
    u8 released;
    u8 bounce;
    u8 timer;
} FormZoraSwimState;
typedef struct
{
    u16 animationFrame;
    u8 instrumentFrame;
    u8 noteTimers[5];
    f32 poseFrame;
    f32 displayFrame;
    s16 handPhase[2];
    u8 strumTimer;
    u8 guitarFace;
    u8 closing;
    s8 armNotes[2];
    u8 staffPosition;
    u8 playback;
} FormInstrumentState;
typedef struct
{
    const ComboImportedPlayerAnimationHeader* previous;
    FormGoronRollState* goronRoll;
    FormZoraSwimState* zoraSwim;
    u16* animationFrame;
    Vec3s* joints;
} FormPoseState;
typedef struct FormCombatActor
{
    Actor actor;
    void (*input)(Actor*, PlayState*, Player*, Input*);
    s16 flowerPetalAngle;
    u8 action;
    u8 mmAttack;
    s16 barrierAlpha;
    const ComboImportedPlayerAnimationHeader* meleePose;
    u8 meleeFrame;
    u8 poseUpperBody;
    s16 punchTargetId;
    Vec3s punchContact;
    u8 punchImpacted;
    const Vec3s* drawPose;
    f32 zoraFinFrame;
    SkelAnime rootMotion;
    int (*skipBodyCollision)(struct FormCombatActor*, PlayState*, Player*, int overlap);
    void (*drawAttack)(Actor*, PlayState*, Player*, int);
    void (*drawBarrier)(struct FormCombatActor*, PlayState*, u8*, u32, int);
    void (*waterHop)(Actor*, PlayState*, Player*, u8*);
    u8 spinEffects;
    u8 aiming;
    s16 aimPitch;
    s16 aimYaw;
    u8 bubbleAimMode;
    u8 bubbleAimDelay;
    s16 (*cameraMode)(struct FormCombatActor*, Camera*, s16);
    void (*aimLimb)(struct FormCombatActor*, Player*, int, Gfx**, Vec3f*, Vec3s*);
    const ComboImportedPlayerAnimationHeader* waterPose;
    u8 waterFrame;
    FormGoronRollState* roll;
    void (*drawGoronRoll)(struct FormCombatActor*, PlayState*, Player*, const FormGoronRollState*);
    u8 meleeRootMotion;
    void (*updateGoronRoll)(struct FormCombatActor*, PlayState*, Player*, Input*, FormGoronRollState*);
    u8 goronMagicFlash;
    f32 bubbleCharge;
    void (*updateZoraSwim)(struct FormCombatActor*, PlayState*, Player*, Input*, FormZoraSwimState*);
    void (*afterZoraSwim)(struct FormCombatActor*, PlayState*, Player*, FormZoraSwimState*);
    const ComboImportedPlayerAnimationHeader* swimPose;
    u8 swimFrame;
    FormZoraSwimState* swimState;
    u8 zoraFinArmed;
    u8 guardBlocked;
    u8 interrupted;
    void (*afterPlayerUpdate)(struct FormCombatActor*, PlayState*, Player*);
    void (*afterDeityUpdate)(struct FormCombatActor*, PlayState*, Player*);
    int (*drawGuard)(struct FormCombatActor*, PlayState*, Player*);
    int (*waterOwnsAction)(struct FormCombatActor*, PlayState*, Player*);
    int (*playerAction)(struct FormCombatActor*, PlayState*, Player*);
    int (*waterEffects)(struct FormCombatActor*, PlayState*, Player*);
    const ComboImportedPlayerAnimationHeader* (*instrumentPose)(PlayState*, u8, FormInstrumentState*, Vec3s*);
    void (*drawAppendage)(PlayState*, int, Player*, const ComboImportedPlayerAnimationHeader*, const FormInstrumentState*);
    void (*applyBoots)(PlayState*, Player*, const s16 [2][18]);
    const ComboImportedPlayerAnimationHeader* (*selectPose)(struct FormCombatActor*, PlayState*, Player*, FormPoseState*);
    Actor* deitySpinActor;
    f32 deitySpinCharge;
    u8 deitySpinReleased;
    int (*tryZoraJumpKick)(struct FormCombatActor*, PlayState*, Player*);
} FormCombatActor;

static inline int OotForm_IsPunchBreakable(const Actor* actor)
{
    return actor && (actor->id == ACTOR_BG_BOMBWALL || actor->id == ACTOR_BG_HIDAN_DALM ||
        (actor->id == ACTOR_BG_BREAKWALL && (((u16)actor->params >> 13) & 3) != 3));
}

static inline int OotForm_IsAttack(const Actor* attacker, u8 mmAttack)
{
    return attacker && attacker->id == ACTOR_OOT_FORM_STRIKE &&
        ((const FormCombatActor*)attacker)->mmAttack == mmAttack;
}

static inline void OotForm_UpdateRockHit(Collider* collider, u8* spikeHitTimer)
{
    if ((collider->acFlags & AC_HIT) && OotForm_IsAttack(collider->ac, FORM_MM_ATTACK_GORON_SPIKES))
        *spikeHitTimer = 5;
    if (*spikeHitTimer)
        collider->colMaterial = --*spikeHitTimer ? COL_MATERIAL_NONE : COL_MATERIAL_HARD;
}

extern Camera* gOotFormAimCamera;
extern Camera* gOotMovementCamera;
extern s32 (*gOotMovementCameraUpdate)(Camera*, s16, s32 (*)(Camera*));
extern s16 gOotMovementView;
extern s16 (*gOotTravelAngle)(Camera*, s16, s16, s16);
extern const s16* gOotMovementCameraData;
extern s16 gOotMovementCameraMode;
extern s16 gOotMovementCameraSetting;
extern Vec3f (*gOotMovementEye)(Vec3f*, VecSphGeo*, VecSphGeo*);
extern void (*gFormAttackDistortion)(Camera*);
extern s32 (*gFormGoronBodyHit)(Player*, s32* invincibilityTimer);
extern void (*gFormAimCameraPrepare)(Camera*);
extern int (*gFormDrawHud)(PlayState*);
extern void (*gFormUpdateHud)(PlayState*, int);
extern void* gFormHudALabel;
FormCombatActor* OotForm_CombatActor(PlayState* play);
FormCombatActor* OotForm_PrepareCombat(PlayState* play, Player* player);
u8 OotForm_CombatAction(PlayState* play);
extern void (*gFormPlayerBgCheck)(PlayState*, Actor*, f32, f32, f32, u32);
extern void (*gFormPlayerMove)(Actor*);
void comboEnemySfxActor(Actor* actor, u16 sfx);
void comboEnemySfxFlagged(Actor* actor, u16 sfx);
enum
{
    FORM_BUBBLE_AIM_NONE, FORM_BUBBLE_AIM_FREE, FORM_BUBBLE_AIM_PARALLEL, FORM_BUBBLE_AIM_ACTOR
};
void Form_UpdateGoronRoll(FormCombatActor* combat, PlayState* play, Player* player, Input* input, FormGoronRollState* state);
void Form_ResetGoronMagic(FormCombatActor* combat, PlayState* play);
s16 Form_AdjustZoraStick(const Input* input, Input* adjusted);
void Form_UpdateZoraSwim(FormCombatActor* combat, PlayState* play, Player* player, Input* input, FormZoraSwimState* state);
void Form_AfterZoraSwim(FormCombatActor* combat, PlayState* play, Player* player, FormZoraSwimState* state);
int Form_RunZoraAction(FormCombatActor* combat, PlayState* play, Player* player);
int Form_ZoraWaterEffects(FormCombatActor* combat, PlayState* play, Player* player);
extern void (*gFormUpdateBodyBurn)(PlayState*, Player*);
extern void (*gFormGetItemCamera)(Camera*, f32*);
void Form_DrawZoraFins(FormCombatActor* combat, PlayState* play, Player* player, int limb);
void Form_ZoraLimb(FormCombatActor* combat, Player* player, int limb, Gfx** dList, Vec3f* pos, Vec3s* rot);
#endif
