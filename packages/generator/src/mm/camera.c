#include <combo.h>

#include <combo/mm/actors/En_Bal.h>

void MaskCamera_Request(Player* player, s16 csId)
{
    if (!Play_CanUseMaskCamera(gPlay))
    {
        player->csId = CS_ID_NONE;
        return;
    }
    s32 (*request)(Player*, s16) = OverlayAddr(0x808323c0);
    request(player, csId);
}

void MaskCamera_ChangeMode(Camera* camera, s16 mode)
{
    if (camera && Play_CanUseMaskCamera(camera->play))
        Camera_ChangeMode(camera, mode);
}

static void MaskCamera_Skip(Camera* camera)
{
    if (camera && camera->camId != CAM_ID_MAIN && camera->setting == CAM_SET_MASK_TRANSFORMATION)
        func_800E0348(camera);
}

static void MaskCamera_Stop(Player* player)
{
    if (player->csId > CS_ID_NONE && player->csId == CutsceneManager_GetCurrentCsId())
        CutsceneManager_Stop(player->csId);
    player->csId = CS_ID_NONE;
}

PATCH_CALL(0x80855428, MaskCamera_Request);
PATCH_CALL(0x80855470, MaskCamera_ChangeMode);
PATCH_CALL(0x8085566c, MaskCamera_Skip);
PATCH_CALL(0x8085585c, MaskCamera_ChangeMode);
PATCH_CALL(0x808559a4, MaskCamera_Stop);

s32 Camera_ShouldSetFocalActor(Camera *camera, Actor *actor)
{
    if (actor == NULL)
        return false;

    s32 shouldSetFocalActor = true;
    switch(actor->id)
    {
    case ACTOR_EN_BAL: // Tingle with Balloon
    {
        shouldSetFocalActor = false;
        EnBal* tingle = (EnBal*)actor;
        tingle->timer = 29;
        tingle->eyeTimer = 6;
        break;
    }
    }
    return shouldSetFocalActor;
}

void Camera_SetFocalActorHook(Camera *camera, Actor *actor)
{
    if (!Camera_ShouldSetFocalActor(camera, actor))
        return;

    _Camera_SetFocalActor(camera, actor);
}
