#include <combo/oot/form.h>
#include <combo/player.h>
#include <combo/custom.h>
#include <combo/custom_animations.h>
#include <combo/common/animation.h>
#include <combo/oot/player_action.h>

typedef struct
{
    s16 ambient[3];
    s16 directional[3];
    s16 fog[3];
    s16 fogNear;
} EnvAdjustments;

typedef struct
{
    Actor actor;
    LightInfo light;
    LightNode* node;
    EnvAdjustments original;
    u8 maskAlpha;
    f32 maskStretchY;
    f32 maskStretchZ;
    f32 colorPhase;
    f32 lightPhase;
    u8 distorted;
    u8 target;
    u8 originalForm;
    s16 cameraId;
    s16 cameraYaw;
    s16 originalPlayerYaw;
    u16 cameraUid;
    u16 hudMode;
    s16 letterbox;
    s16 frame;
    s16 previousFormFrame;
    s16 skippedFrames;
    f32 rollSign;
    f32 radius;
    f32 originalFov;
    Vec3f originalOffset;
    Vec3s* displayedPose;
    u16* previousFramebuffer;
    u8 captured;
    u8 finished;
    ALIGNED(16) Vec3s beforePose[23];
} FormTransformFx;

typedef struct
{
    s16 fogNear;
    u8 fog[3];
    u8 ambient[3];
} FormPalette;

static const FormPalette kPalette[] = {
    { 650, { 0, 0, 0 }, { 10, 0, 30 } },
    { 300, { 200, 200, 255 }, { 0, 0, 0 } },
    { 600, { 0, 0, 0 }, { 0, 0, 200 } },
};

static s16 interpolate(s16 start, s16 end, f32 t)
{
    return start + (s16)((end - start) * t);
}

static void lighting(FormTransformFx* this, PlayState* play, Player* player)
{
    EnvironmentContext* env = &play->envCtx;
    const CurrentEnvLightSettings* base = &env->lightSettings;
    int index = this->colorPhase > 2.f ? 2 : this->colorPhase > 1.f ? 1 : 0;
    const FormPalette* to = &kPalette[index];
    const FormPalette* from = index ? to - 1 : NULL;
    f32 t = this->colorPhase - index;
    env->adjFogNear = interpolate(from ? from->fogNear : base->fogNear + this->original.fogNear,
                                  to->fogNear, t) - base->fogNear;
    for (int i = 0; i < 3; ++i)
    {
        env->adjFogColor[i] = interpolate(from ? from->fog[i] : base->fogColor[i] + this->original.fog[i],
                                         to->fog[i], t) - base->fogColor[i];
        env->adjAmbientColor[i] = interpolate(from ? from->ambient[i] : base->ambientColor[i] + this->original.ambient[i],
                                             to->ambient[i], t) - base->ambientColor[i];
        env->adjLight1Color[i] = interpolate(from ? 0 : base->light1Color[i] + this->original.directional[i], 0, t)
                                 - base->light1Color[i];
    }

    static const Vec3s offsets[] = { { -40, 20, -10 }, { 0, -10, 0 }, { -10, 4, 3 }, { 0, 0, 5 } };
    static const u8 colors[][3] = { { 120, 200, 255 }, { 255, 255, 255 }, { 200, 200, 255 }, { 155, 255, 255 } };
    static const s16 radii[] = { 1000, 5000, 5000, 100 };
    int stage = this->lightPhase > 2.f ? 2 : this->lightPhase > 1.f ? 1 : 0;
    int point = this->actor.params ? stage : 3;
    f32 sn = Math_SinS(player->actor.shape.rot.y), cs = Math_CosS(player->actor.shape.rot.y);
    Vec3f pos = player->actor.world.pos;
    Lights_PointNoGlowSetInfo(&this->light,
        pos.x + offsets[point].x * cs + offsets[point].z * sn, pos.y + offsets[point].y,
        pos.z - offsets[point].x * sn + offsets[point].z * cs,
        colors[point][0], colors[point][1], colors[point][2], radii[point] * (this->lightPhase - stage));
}

static void clearDistortion(FormTransformFx* this, View* view)
{
    if (this->distorted)
    {
        view->distortionOrientation = (Vec3f){ 0.f, 0.f, 0.f };
        view->distortionScale = (Vec3f){ 1.f, 1.f, 1.f };
        view->distortionSpeed = 1.f;
        this->distorted = 0;
    }
}

static void distortion(FormTransformFx* this, View* view, int frame)
{
    int wearing = this->actor.params;
    int start = wearing ? 12 : 18;
    int duration = wearing ? 26 : 46;
    f32 x, y, z, speed;
    if (frame >= start && frame < start + duration)
    {
        int elapsed = frame - start;
        s16 phase = 0x156 + (elapsed + 1) * 910;
        f32 amount = (f32)elapsed / duration;
        x = Math_SinS(phase) * 0.3f * amount;
        y = Math_CosS(phase) * 0.3f * amount;
        z = Math_SinS(phase) * 0.034906585f * amount;
        speed = 0.1f;
    }
    else if (wearing && frame >= 38 && frame < 97)
    {
        s16 phase = 0x156 + 30947;
        x = Math_SinS(phase) * (-0.01f / 30.f);
        y = Math_CosS(phase) * (0.01f / 30.f);
        z = 0.f;
        speed = 0.6f;
    }
    else
    {
        clearDistortion(this, view);
        return;
    }
    view->distortionOrientation = (Vec3f){ 0.f, 0.f, z };
    view->distortionScale = (Vec3f){ 1.f + x, 1.f + y, 1.f };
    view->distortionSpeed = speed;
    this->distorted = 1;
}

extern void Camera_LERPCeilVec3f(Vec3f* target, Vec3f* current, f32 yStep, f32 xzStep, f32 minDiff);
extern s16 Camera_LERPCeilS(s16 target, s16 current, f32 step, s16 minDiff);
extern void Play_CopyCamera(PlayState* play, s16 destination, s16 source);
extern void Play_ClearCamera(PlayState* play, s16 id);
extern void comboEnemySfxStopId(u16 source);
extern void Actor_DisableLens(PlayState* play);
extern void Player_ReleaseLockOn(Player* player);

static s16 cameraAngle(f32 degrees)
{
    return (s16)(degrees * (65535.f / 360.f) + 0.5f);
}

static void updateCamera(FormTransformFx* this, PlayState* play, Player* player, int frame)
{
    if (this->cameraId == CAM_ID_NONE)
        return;

    Camera* camera = play->cameraPtrs[this->cameraId];
    if (!camera || camera->uid != this->cameraUid)
    {
        this->cameraId = CAM_ID_NONE;
        return;
    }
    int wearing = this->actor.params;
    Vec3f focus = player->actor.focus.pos;
    const Vec3f pos = player->actor.world.pos;
    Vec3f eye;
    f32 horizontal = this->radius;
    f32 vertical = 0.f;
    f32 step = 0.1f;
    s16 facing = this->cameraYaw;
    f32 sn = Math_SinS(facing), cs = Math_CosS(facing);
    focus.y -= (focus.y - pos.y) * 0.1f;
    int restoring = wearing ? frame >= 97 : frame >= 64;
    if (restoring)
    {
        camera->roll = 0;
        camera->fov = this->originalFov;
    }
    else if (wearing && frame < 38)
    {
        f32 sway = frame < 12 ? 0.f : this->rollSign * Math_SinS(cameraAngle((frame - 12) * (135.f / 13.f)));
        f32 offset = frame * (6.f / 19.f) * sway;
        focus.x = pos.x + cs * offset;
        focus.z = pos.z - sn * offset;
        camera->roll = cameraAngle(frame * (30.f / 19.f) * sway);
        this->radius += (30.f - this->radius) / (38 - frame);
        horizontal = this->radius;
        step = 0.2f;
    }
    else if (wearing)
    {
        if (frame < 62)
        {
            focus.x = pos.x - sn * 7.f;
            focus.z = pos.z - cs * 7.f;
            camera->fov -= 2.f;
        }
        else
        {
            focus.x = pos.x;
            focus.z = pos.z;
            camera->fov += (60.f - 32.f) / 630.f * (frame - 61);
        }
        step = frame == 38 ? 1.f : 0.25f;
        horizontal = vertical = 35.f * 0.70710678f;
        camera->roll = Camera_LERPCeilS(0, camera->roll, 0.1f, 5);
    }
    else if (frame < 18)
    {
        if (!frame)
        {
            camera->at = player->actor.focus.pos;
            camera->at.x = pos.x;
            camera->at.z = pos.z;
        }
        focus = camera->at;
    }
    else
    {
        int remaining = 64 - frame;
        f32 sway = this->rollSign * Math_SinS(cameraAngle(remaining * (180.f / 23.f)));
        f32 offset = (46 - remaining) * (5.f / 46.f) * sway;
        focus.x = pos.x + cs * offset;
        focus.z = pos.z - sn * offset;
        focus.y = player->actor.focus.pos.y * 0.8f + pos.y * 0.2f;
        camera->roll = cameraAngle(remaining * (10.f / 23.f) * sway);
        this->radius += (80.f - this->radius) / remaining;
        horizontal = this->radius;
    }
    Camera_LERPCeilVec3f(&focus, &camera->at, step, step, 0.1f);
    eye = camera->at;
    eye.x += restoring ? this->originalOffset.x : sn * horizontal;
    eye.y += restoring ? this->originalOffset.y : vertical;
    eye.z += restoring ? this->originalOffset.z : cs * horizontal;
    Play_SetCameraAtEye(play, this->cameraId, &camera->at, &eye);
}

static FormTransformFx* sCurrent;

static const ComboImportedPlayerAnimationHeader* cutscenePose(PlayState* play, Vec3s* pose, const Vec3s* prior)
{
    static const ComboImportedPlayerAnimationHeader* const starting[] = {
        &gPlayerAnim_pn_maskoffstart, &gPlayerAnim_pg_maskoffstart,
        &gPlayerAnim_pz_maskoffstart, &gPlayerAnim_pz_maskoffstart,
    };
    FormTransformFx* this = sCurrent;
    this->displayedPose = pose;
    int time = OotForm_CutsceneFrame();
    int frame = 0;
    f32 priorWeight = 0.f;
    const ComboImportedPlayerAnimationHeader* anim;
    if (time > 0)
    {
        if (this->previousFormFrame > 0 && time > this->previousFormFrame + 2)
            this->skippedFrames = time - this->previousFormFrame - 1;
        frame = time - 1 - this->skippedFrames;
        if (!this->captured)
        {
            memcpy(this->beforePose, prior, 22 * sizeof(*pose));
            this->captured = 1;
        }
        priorWeight = MAX(0.f, 1.f - frame * 0.25f);
        if (this->originalForm != ITEM_NONE)
        {
            anim = starting[this->originalForm - ITEM_OOT_FORM_DEKU];
            frame = MIN(frame, 14);
        }
        else if (frame < COMBO_IMPORTED_ANIM_GPLAYERANIM_CL_SETMASK_FRAMECOUNT)
            anim = &gPlayerAnim_cl_setmask;
        else
        {
            anim = &gPlayerAnim_cl_setmaskend;
            frame = (frame - COMBO_IMPORTED_ANIM_GPLAYERANIM_CL_SETMASK_FRAMECOUNT) %
                COMBO_IMPORTED_ANIM_GPLAYERANIM_CL_SETMASKEND_FRAMECOUNT;
        }
    }
    else if (this->originalForm != ITEM_NONE)
    {
        anim = &gPlayerAnim_cl_maskoff;
        frame = MIN(9, MAX(0, -time - 4));
    }
    else if (time >= -4)
    {
        anim = &gPlayerAnim_cl_setmaskend;
        this->captured = 0;
    }
    else
    {
        if (!this->captured)
        {
            memcpy(this->beforePose, pose, 22 * sizeof(*pose));
            this->captured = 1;
        }
        if (this->target == ITEM_OOT_FORM_GORON)
            anim = &gPlayerAnim_pg_wait;
        else if (this->target == ITEM_OOT_FORM_ZORA)
            anim = &gPlayerAnim_pz_wait;
        else if (this->target == ITEM_OOT_FORM_FIERCE_DEITY)
            anim = (const ComboImportedPlayerAnimationHeader*)0x04002be0;
        else
            anim = (const ComboImportedPlayerAnimationHeader*)0x04003240;
        priorWeight = MAX(0.f, 1.f - (-time - 4) * (1.5f / 20.f));
        frame = MIN(20, MAX(0, -time - 18) * 3 / 2);
    }
    AnimTaskQueue_AddLoadPlayerFrame(play, (PlayerAnimationHeader*)anim, frame, 22, pose);
    if (priorWeight > 0.f)
        AnimTaskQueue_AddInterp(play, 22, pose, this->beforePose, priorWeight);
    return anim;
}

static int lightingFrame(FormTransformFx* this, int time)
{
    int end = this->originalForm == ITEM_NONE ? 84 : 56;
    return MIN(time - 1, end - this->skippedFrames);
}

static void drawMaskLimb(PlayState* play, int limb)
{
    FormTransformFx* this = sCurrent;
    const u8 form = this->originalForm;
    int frame = OotForm_CutsceneFrame();
    if (!frame)
        return;
    int recovery = frame < 0;
    if (!recovery)
        frame -= this->skippedFrames + 1;

    if (!recovery && limb == PLAYER_LIMB_HEAD)
    {
        int alpha = this->maskAlpha;
        if (alpha > 0)
        {
            static const Vec3f offsets[] = {
                { -570, -812, 0 }, { -578.3f, -1100.9f, 0 }, { -189.5f, -594.87f, 0 }, { 0, 0, 0 }, { -230, -520, 0 },
            };
            unsigned index = form == ITEM_NONE ? 4 : form - ITEM_OOT_FORM_DEKU;
            void* object = comboGetObject(CUSTOM_OBJECT_ID_TRANSFORMATION_MASKS);
            if (object)
            {
                OPEN_DISPS(play->state.gfxCtx);
                Matrix_Push();
                Matrix_Translate(offsets[index].x, offsets[index].y, 0.f, MTXMODE_APPLY);
                if (form == ITEM_OOT_FORM_ZORA)
                    Matrix_Scale(0.7f, 0.7f, 0.7f, MTXMODE_APPLY);
                u32 t = play->gameplayFrames;
                gSPSegment(POLY_XLU_DISP++, 0x0a, object);
                gSPSegment(POLY_XLU_DISP++, 0x0b, Gfx_TwoTexScroll(play->state.gfxCtx,
                    0, -t, 0, 16, 16, 1, t, 2 * t, 16, 16));
                MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
                gDPSetEnvColor(POLY_XLU_DISP++, 0, 0, 255, MIN(255, alpha));
                gSPDisplayList(POLY_XLU_DISP++, CUSTOM_OBJECT_TRANSFORMATION_MASKS_4);
                Matrix_Pop();
                CLOSE_DISPS();
            }
        }
    }

    u8 mask = recovery ? form : this->target;
    if (mask == ITEM_NONE)
        return;
    int hand = recovery || (form == ITEM_NONE && frame >= 8 && frame < 12);
    if (limb != (hand ? PLAYER_LIMB_L_HAND : PLAYER_LIMB_HEAD))
        return;
    if (!hand && frame < (form == ITEM_NONE ? 12 : 10))
        return;
    static const u16 objects[] = { 0x1e3, 0x1e1, 0x1e2, 0x1e4 };
    static const u32 stretched[] = { 0x0a001d90, 0x0a0014a0, 0x0a000db0, 0x0a000900 };
    static const u32 normal[] = { CUSTOM_OBJECT_TRANSFORMATION_MASKS_0, CUSTOM_OBJECT_TRANSFORMATION_MASKS_1,
                                  CUSTOM_OBJECT_TRANSFORMATION_MASKS_2, CUSTOM_OBJECT_TRANSFORMATION_MASKS_3 };
    unsigned index = mask - ITEM_OOT_FORM_DEKU;
    int stretch = !recovery && form == ITEM_NONE && frame >= 51;
    void* object = comboGetObject(stretch ? objects[index] | MASK_FOREIGN_OBJECT : CUSTOM_OBJECT_ID_TRANSFORMATION_MASKS);
    if (!object)
        return;
    OPEN_DISPS(play->state.gfxCtx);
    gSPSegment(POLY_OPA_DISP++, 0x0a, object);
    Matrix_Push();
    if (hand)
    {
        Matrix_Translate(-323.67f, 412.15f, -969.96f, MTXMODE_APPLY);
        Matrix_RotateZYX(-0x32be, -0x50de, -0x7717, MTXMODE_APPLY);
    }
    else if (form == ITEM_NONE)
    {
        Matrix_Scale(1.f, 1.f - this->maskStretchY, 1.f - this->maskStretchZ, MTXMODE_APPLY);
    }
    else
    {
        static const Vec3s offsets[] = { { 220, -200, 0 }, { 0, -200, 0 }, { -160, 0, 0 }, { 140, -130, 0 } };
        const Vec3s* pos = &offsets[form - ITEM_OOT_FORM_DEKU];
        Matrix_Translate(pos->x, pos->y, 0.f, MTXMODE_APPLY);
    }
    MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx);
    gSPDisplayList(POLY_OPA_DISP++, stretch ? stretched[index] : normal[index]);
    Matrix_Pop();
    CLOSE_DISPS();
}

static void Fx_Init(FormTransformFx* this, PlayState* play)
{
    Camera* main = play->cameraPtrs[CAM_ID_MAIN];
    int useCamera = Play_CanUseMaskCamera(play);
    EnvironmentContext* env = &play->envCtx;
    Player* player = GET_PLAYER(play);
    this->originalForm = OotPlayerForm();
    this->originalPlayerYaw = player->actor.shape.rot.y;
    OotForm_LeaveFirstPerson(play, player);
    void (*detachHeld)(PlayState*, Player*) = OverlayAddr(0x80830380);
    detachHeld(play, player);
    void (*endMelee)(Player*) = OverlayAddr(0x808302e4);
    endMelee(player);
    Actor_DisableLens(play);
    Player_ReleaseLockOn(player);
    Player_SetupActionOoT(play, player, Player_GetIdleActionOoT(), 0);
    player->mask = 0;
    player->stateFlags1 &= ~PLAYER_STATE1_SHIELDING;
    Player_SetModels(player, 3);
    this->target = this->actor.params;
    this->actor.params = this->originalForm == ITEM_NONE;
    sCurrent = this;
    gOotFormDrawMaskLimb = drawMaskLimb;
    gOotFormCutscenePose = cutscenePose;
    this->hudMode = gSaveContext.hudVisibilityMode;
    this->letterbox = -1;
    Interface_ChangeHudVisibilityMode(1);
    this->cameraId = useCamera ? Play_CreateSubCamera(play) : CAM_ID_NONE;
    if (this->cameraId != CAM_ID_NONE)
    {
        Camera* camera = play->cameraPtrs[this->cameraId];
        this->letterbox = Letterbox_GetSizeTarget();
        Letterbox_SetSizeTarget(32);
        this->cameraUid = camera->uid;
        this->cameraYaw = Math_Vec3f_Yaw(&main->at, &main->eye);
        this->originalOffset.x = main->eye.x - main->at.x;
        this->originalOffset.y = main->eye.y - main->at.y;
        this->originalOffset.z = main->eye.z - main->at.z;
        this->originalFov = main->fov;
        this->radius = this->actor.params ? MIN(40.f, Math_Vec3f_DistXYZ(&main->at, &main->eye)) : 30.f;
        this->rollSign = Rand_ZeroOne() < 0.5f ? -1.f : 1.f;
        camera->at = main->at;
        camera->fov = 80.f;
        Play_ChangeCameraStatus(play, CAM_ID_MAIN, CAM_STATUS_WAIT);
        Play_ChangeCameraStatus(play, this->cameraId, CAM_STATUS_ACTIVE);
    }
    memcpy(this->original.ambient, env->adjAmbientColor, sizeof(this->original.ambient));
    memcpy(this->original.directional, env->adjLight1Color, sizeof(this->original.directional));
    memcpy(this->original.fog, env->adjFogColor, sizeof(this->original.fog));
    this->original.fogNear = env->adjFogNear;
    Lights_PointNoGlowSetInfo(&this->light, 0, 0, 0, 0, 0, 0, 0);
    this->node = LightContext_InsertLight(play, &play->lightCtx, &this->light);
    this->actor.room = -1;
}

static void stopTransformSfx(FormTransformFx* this)
{
    if (this->actor.params)
    {
        comboEnemySfxStopId(0x9aa);
        comboEnemySfxStopId(0x1858);
    }
    else
        comboEnemySfxStopId(0x9a4);
}

static void Fx_Destroy(FormTransformFx* this, PlayState* play);

static void Fx_Update(FormTransformFx* this, PlayState* play)
{
    int frame = OotForm_CutsceneFrame();
    if (frame == 0)
    {
        Fx_Destroy(this, play);
        Actor_Kill(&this->actor);
        return;
    }
    if (frame > this->previousFormFrame + 2)
    {
        this->frame = this->actor.params ? 97 : 64;
        stopTransformSfx(this);
    }
    Player* player = GET_PLAYER(play);
    updateCamera(this, play, player, this->frame);
    if (frame > 0 && this->cameraId != CAM_ID_NONE)
        player->actor.shape.rot.y = this->cameraYaw;
    else if (frame < 0 && this->previousFormFrame > 0)
    {
        player->actor.shape.rot.y = player->yaw = player->actor.world.rot.y = this->originalPlayerYaw;
    }
    this->previousFormFrame = frame;
    if (this->cameraId != CAM_ID_NONE)
        distortion(this, &play->view, this->frame);
    ++this->frame;
    if (frame > 0)
        frame = lightingFrame(this, frame);
    if (frame < 0)
    {
        this->colorPhase = 0.f;
        this->lightPhase = 3.f + MIN(5, MAX(0, -frame - 4)) * 0.2f;
    }
    else
    {
        if (this->actor.params)
        {
            if (frame >= 58)
                this->maskAlpha = MIN(255, this->maskAlpha + 50);
            if (frame >= 64)
                Math_StepToF(&this->maskStretchZ, 0.f, 0.015f);
            else if (frame >= 14)
                this->maskStretchZ = 0.3f;
            if (frame > 65)
                Math_StepToF(&this->maskStretchY, 0.f, 0.02f);
            else if (frame >= 16)
                this->maskStretchY = -0.1f;
        }
        else if (frame >= 20)
            this->maskAlpha = MIN(255, this->maskAlpha + 20);
        if (frame >= 63)
            Math_StepToF(&this->colorPhase, 3.f, 0.2f);
        else if (frame >= 59)
            Math_StepToF(&this->colorPhase, 2.f, 0.5f);
        else if (frame >= 16)
            Math_StepToF(&this->colorPhase, 1.f, 0.1f);

        if (frame >= 64)
            Math_StepToF(&this->lightPhase, 3.f, 0.55f);
        else if (frame >= 16)
            Math_StepToF(&this->lightPhase, 1.f, 0.2f);
    }
    lighting(this, play, player);
}

static void Fx_Draw(FormTransformFx* this, PlayState* play)
{
    GraphicsContext* ctx = play->state.gfxCtx;
    u16* current = ctx->curFrameBuffer;
    int frame = OotForm_CutsceneFrame();
    if (frame <= 20 || !current)
    {
        this->previousFramebuffer = NULL;
        return;
    }
    if (this->previousFramebuffer && this->previousFramebuffer != current)
    {
        OPEN_DISPS(ctx);
        Gfx* head = POLY_OPA_DISP;
        Gfx* gfx = Gfx_Open(head);
        gSPDisplayList(OVERLAY_DISP++, gfx);
        gDPPipeSync(gfx++);
        gDPSetOtherMode(gfx++,
            G_AD_NOISE | G_CD_NOISE | G_CK_NONE | G_TC_FILT | G_TF_POINT | G_TT_NONE | G_TL_TILE |
            G_TD_CLAMP | G_TP_NONE | G_CYC_1CYCLE | G_PM_NPRIMITIVE,
            G_AC_NONE | G_ZS_PRIM | G_RM_CLD_SURF | G_RM_CLD_SURF2);
        gDPSetEnvColor(gfx++, 255, 255, 255, 100);
        gDPSetCombineLERP(gfx++, TEXEL0, 0, ENVIRONMENT, 0, 0, 0, 0, ENVIRONMENT,
                                 TEXEL0, 0, ENVIRONMENT, 0, 0, 0, 0, ENVIRONMENT);
        gDPSetColorImage(gfx++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 320, current);
        gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, 320, 240);
        for (int y = 0; y < 240; y += 6)
        {
            gDPLoadTextureTile(gfx++, this->previousFramebuffer, G_IM_FMT_RGBA, G_IM_SIZ_16b,
                               320, 240, 0, y, 319, y + 5, 0, G_TX_CLAMP, G_TX_CLAMP, 0, 0, 0, 0);
            gSPTextureRectangle(gfx++, 0, y << 2, 320 << 2, (y + 6) << 2,
                                G_TX_RENDERTILE, 0, y << 5, 1 << 10, 1 << 10);
        }
        gDPPipeSync(gfx++);
        gSPEndDisplayList(gfx++);
        Gfx_Close(head, gfx);
        POLY_OPA_DISP = gfx;
        CLOSE_DISPS();
    }
    this->previousFramebuffer = current;
}

static void Fx_Destroy(FormTransformFx* this, PlayState* play)
{
    if (this->finished)
        return;
    this->finished = 1;
    stopTransformSfx(this);
    EnvironmentContext* env = &play->envCtx;
    if (sCurrent == this)
    {
        gOotFormDrawMaskLimb = NULL;
        gOotFormCutscenePose = NULL;
        sCurrent = NULL;
    }
    Player* player = GET_PLAYER(play);
    if (player)
    {
        Player_SetModels(player, player->modelGroup);
        if (!OotForm_CutsceneFrame() && !play->transitionTrigger && !player->csAction &&
            !(player->stateFlags2 & PLAYER_STATE2_GRABBED) &&
            !(player->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_26)))
        {
            Player_SetupActionOoT(play, player, Player_GetIdleActionOoT(), 1);
            if (OotPlayerForm() == ITEM_OOT_FORM_FIERCE_DEITY && OotForm_DeitySwordInHand(player))
                player->modelAnimType = 3;
            SkelAnime* skel = &player->skelAnime;
            LinkAnimationHeader* idle = Player_GetIdleAnimOoT(player);
            if (this->displayedPose)
            {
                memcpy(skel->jointTable, this->displayedPose, 22 * sizeof(Vec3s));
                skel->animation = NULL;
            }
            LinkAnimation_Change(play, skel, idle, 1.f, 0.f, Animation_GetLastFrame(idle), ANIMMODE_ONCE, -6.f);
            if (this->displayedPose)
                AnimTaskQueue_AddCopy(play, 22, skel->jointTable, skel->morphTable);
        }
    }
    if (this->letterbox >= 0)
        Letterbox_SetSizeTarget(this->letterbox);
    Interface_ChangeHudVisibilityMode(this->hudMode ? this->hudMode : 50);
    if (this->cameraId != CAM_ID_NONE && play->cameraPtrs[this->cameraId] &&
        play->cameraPtrs[this->cameraId]->uid == this->cameraUid)
    {
        if (play->activeCamId == this->cameraId)
        {
            Play_CopyCamera(play, CAM_ID_MAIN, this->cameraId);
            Play_ChangeCameraStatus(play, CAM_ID_MAIN, CAM_STATUS_ACTIVE);
        }
        Play_ClearCamera(play, this->cameraId);
    }
    clearDistortion(this, &play->view);
    memcpy(env->adjAmbientColor, this->original.ambient, sizeof(this->original.ambient));
    memcpy(env->adjLight1Color, this->original.directional, sizeof(this->original.directional));
    memcpy(env->adjFogColor, this->original.fog, sizeof(this->original.fog));
    env->adjFogNear = this->original.fogNear;
    if (this->node)
        LightContext_RemoveLight(play, &play->lightCtx, this->node);
}

ActorProfile FormTransformFx_Profile = {
    ACTOR_OOT_FORM_TRANSFORM_FX, ACTORCAT_ITEMACTION, ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_DRAW_CULLING_DISABLED, OBJECT_GAMEPLAY_KEEP,
    sizeof(FormTransformFx), (ActorFunc)Fx_Init, (ActorFunc)Fx_Destroy, (ActorFunc)Fx_Update, (ActorFunc)Fx_Draw
};
OVL_INFO_ACTOR(ACTOR_OOT_FORM_TRANSFORM_FX, FormTransformFx_Profile);
