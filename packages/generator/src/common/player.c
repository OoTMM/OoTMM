#include <combo.h>
#include <combo/player.h>
#include <combo/config.h>
#include <combo/multi.h>
#include <combo/sfx_id.h>
#if defined(GAME_OOT)
# include <combo/oot/form_combat.h>
#endif

void Player_Freeze(PlayState* play)
{
    Player* link;
    link = GET_PLAYER(play);
    link->actor.freezeTimer = 100;
    link->stateFlags1 |= PLAYER_ACTOR_STATE_FROZEN;
}

void Player_Unfreeze(PlayState* play)
{
    Player* link;
    link = GET_PLAYER(play);
    link->actor.freezeTimer = 0;
    link->stateFlags1 &= ~PLAYER_ACTOR_STATE_FROZEN;
}

#if defined(GAME_OOT)
s32 Player_InflictEnvironmentalDamage(PlayState* play, s32 damage, Player* actor)
{
    const s16 darkLinkId = ACTOR_EN_TORCH2;
    const u32 inflictDamage = 0x80850fa0;
    if (actor != GET_PLAYER(play) && actor->actor.id == darkLinkId)
        return 0;
    return ((s32(*)(PlayState*, s32))OverlayAddr(inflictDamage))(play, damage);
}
#else
s32 Player_InflictEnvironmentalDamage(PlayState* play, s32 damage, Player* actor);
#endif

static int sLocalDamage;

s32 Player_InflictStatusDamage(PlayState* play, s32 damage, Player* actor)
{
    sLocalDamage = 1;
    s32 result = Player_InflictEnvironmentalDamage(play, damage, actor);
    sLocalDamage = 0;
    return result;
}

int Player_GloomWholeHearts(int damage)
{
    if (damage <= 0)
        return 0;
    if (Config_Flag(CFG_GLOOM_HEARTS_ONE))
        return 1;
    if (Config_Flag(CFG_GLOOM_HEARTS_DAMAGE))
        return (damage + 0xf) / 0x10;
    return 0;
}

void Player_ClampHealth(void)
{
    if (gSave.info.playerData.health > gSave.info.playerData.healthCapacity &&
        (Config_Flag(CFG_GLOOM_HEARTS_ONE) || Config_Flag(CFG_GLOOM_HEARTS_DAMAGE) ||
         Config_Flag(CFG_GLOOM_HEARTS_EXACT) || Config_Flag(CFG_GLOOM_HEARTS_ON_DEATH)))
        gSave.info.playerData.health = gSave.info.playerData.healthCapacity;
}

void Player_ApplyGloom(int damage, int wholeHearts)
{
    int loss = Config_Flag(CFG_GLOOM_HEARTS_EXACT) ? damage : wholeHearts * 0x10;
    if (loss <= 0 || gSave.info.playerData.healthCapacity <= 0x10)
        return;
    gSave.info.playerData.healthCapacity = MAX(0x10, gSave.info.playerData.healthCapacity - loss);
    Player_ClampHealth();
}

static s32 changeHealth(s16 amount, const PlayerHitParams* hit, int effect)
{
    int before = gSave.info.playerData.health;

    if (amount > 0)
        PlaySound(NA_SE_SY_HP_RECOVER);
    else if (amount < 0 && gSave.info.playerData.doubleDefense)
        amount >>= 1;

    gSave.info.playerData.health = MAX(0, MIN(before + amount, gSave.info.playerData.healthCapacity));
    if (amount < 0 && before > gSave.info.playerData.health)
    {
        int lost = before - gSave.info.playerData.health;
        int gloom = Player_GloomWholeHearts(lost);
        if (!g.sharedTrapActive && !sLocalDamage && (gSave.info.playerData.health || !Config_Flag(CFG_DEATH_LINK)))
            Multi_QueueDamage(lost, gloom, hit, effect);
        Player_ApplyGloom(lost, gloom);
    }
    return gSave.info.playerData.health > 0;
}

static s32 Player_ChangeHealth(PlayState* play, s16 amount)
{
    return changeHealth(amount, NULL, HIT_SPECIAL_EFFECT_NONE);
}

PATCH_FUNC(Health_ChangeBy, Player_ChangeHealth);

static s32 applyPlayerDamage(PlayState* play, Player* this, s32 damage, const PlayerHitParams* hit, int effect)
{
    u8 multiplier = 1;
#if defined(GAME_OOT)
    if ((this->invincibilityTimer != 0) || (this->actor.category != ACTORCAT_PLAYER))
    {
        return true;
    }
    if (this == GET_PLAYER(play) && this->isBurning &&
        (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) &&
        !(this->stateFlags1 & PLAYER_ACTOR_STATE_WATER) &&
        !this->knockbackType && (this->cylinder.base.acFlags & AC_HIT) &&
        this->actor.colChkInfo.acHitEffect == HIT_SPECIAL_EFFECT_FIRE &&
        damage == -(s32)this->actor.colChkInfo.damage)
    {
        u8 form = OotPlayerForm();
        if (form == ITEM_OOT_FORM_DEKU || form == ITEM_OOT_FORM_ZORA)
            return true;
    }

    if (Config_Flag(CFG_OOT_DMG_MULT_2))
    {
        multiplier = 2;
    }
    else if (Config_Flag(CFG_OOT_DMG_MULT_4))
    {
        multiplier = 4;
    }
    else if (Config_Flag(CFG_OOT_DMG_MULT_8))
    {
        multiplier = 8;
    }
    else if (Config_Flag(CFG_OOT_DMG_MULT_OHKO))
    {
        damage = -gSaveContext.save.info.playerData.health;
    }

#endif

#if defined(GAME_MM)
    if ((this->invincibilityTimer != 0) || (this->stateFlags1 & PLAYER_ACTOR_STATE_EPONA) ||
        (this->stateFlags3 & PLAYER_STATE3_MM_400000) ||
        (this->actor.id != ACTOR_PLAYER))
    {
        return true;
    }

    if (this->actor.category != ACTORCAT_PLAYER)
    {
        this->actor.colChkInfo.damage = -damage;
        return Actor_ApplyDamage(&this->actor);
    }

    if (this->currentMask == PLAYER_MASK_GIANT)
    {
        damage >>= 2;
    }

    if (Config_Flag(CFG_MM_DMG_MULT_2))
    {
        multiplier = 2;
    }
    else if (Config_Flag(CFG_MM_DMG_MULT_4))
    {
        multiplier = 4;
    }
    else if (Config_Flag(CFG_MM_DMG_MULT_8))
    {
        multiplier = 8;
    }
    else if (Config_Flag(CFG_MM_DMG_MULT_OHKO))
    {
        damage = -gSaveContext.save.info.playerData.health;
    }
#endif

    return changeHealth(damage * multiplier, hit, effect);
}

s32 Play_ApplyPlayerDamage(PlayState* play, Player* this, s32 damage)
{
    return applyPlayerDamage(play, this, damage, NULL, HIT_SPECIAL_EFFECT_NONE);
}

static int hitEffect(Player* player, int type)
{
    if (type == PLAYER_HIT_RESPONSE_FROZEN)
        return HIT_SPECIAL_EFFECT_ICE;
    if (type == PLAYER_HIT_RESPONSE_ELECTRIFIED)
        return HIT_SPECIAL_EFFECT_ELECTRIC;

#if defined(GAME_OOT)
    if (player->knockbackType == 3 || (player->bodyShockTimer == 40 &&
        player->actor.colChkInfo.acHitEffect == HIT_SPECIAL_EFFECT_7))
#else
    if (player->unk_B75 == 4 || (player->shockTimer == 40 &&
        player->actor.colChkInfo.acHitEffect == HIT_SPECIAL_EFFECT_7))
#endif
        return HIT_SPECIAL_EFFECT_ELECTRIC;

    if (player->isBurning && (!g.damageLinkBurning ||
        player->actor.colChkInfo.acHitEffect == HIT_SPECIAL_EFFECT_FIRE ||
        player->actor.colChkInfo.acHitEffect == HIT_SPECIAL_EFFECT_9))
    {
        g.damageLinkBurning = 1;
        return HIT_SPECIAL_EFFECT_FIRE;
    }
    return HIT_SPECIAL_EFFECT_NONE;
}

static f32 throwLift(Player* player, f32 lift)
{
    if (!(player->stateFlags2 & PLAYER_ACTOR_STATE2_GRABBED) || lift <= 0.f || !player->actor.floorPoly)
        return lift;

    f32 height = player->actor.world.pos.y - player->actor.floorHeight;
    if (height <= 0.f)
        return lift;
    height = MIN(height, 180.f);
    return (lift + 0.5f + sqrtf(SQ(lift - 0.5f) + height * (4.f / 3.f))) * 0.5f;
}

s32 Player_ApplyHitDamage(PlayState* play, Player* player, s32 damage, const PlayerHitParams* hit)
{
    PlayerHitParams launch;

    if (sLocalDamage)
        return true;

    if (hit->type == PLAYER_HIT_RESPONSE_KNOCKBACK_LARGE && Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK))
    {
        launch = *hit;
        launch.velocityY = throwLift(player, hit->velocityY);
        hit = &launch;
    }
    else if (hit->type == PLAYER_HIT_RESPONSE_NONE && Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK) &&
        !(player->stateFlags1 & PLAYER_ACTOR_STATE_WATER))
    {
#if defined(GAME_OOT)
        const u32 launchStates = PLAYER_STATE1_13 | PLAYER_STATE1_14 | PLAYER_STATE1_21;
#else
        const u32 launchStates = PLAYER_STATE1_MM_4 | PLAYER_STATE1_MM_2000 | PLAYER_STATE1_MM_4000 | PLAYER_STATE1_MM_200000;
#endif
        if (!(player->actor.bgCheckFlags & BGCHECKFLAG_GROUND) || (player->stateFlags1 & launchStates))
        {
            launch = *hit;
            launch.type = PLAYER_HIT_RESPONSE_KNOCKBACK_LARGE;
            hit = &launch;
        }
    }

    int effect = player == GET_PLAYER(play) && !g.sharedTrapActive ?
        hitEffect(player, hit->type) : HIT_SPECIAL_EFFECT_NONE;
    int before = gSave.info.playerData.health;
    s32 alive = applyPlayerDamage(play, player, -damage, hit, effect);
    if (before > 0 && before == gSave.info.playerData.health && !g.sharedTrapActive &&
        player == GET_PLAYER(play) && (effect || Player_IsKnockbackResponse(hit->type)))
        Multi_QueueDamage(0, 0, hit, effect);
    return alive;
}

int Player_CanApplyEffect(PlayState* play, Player* player, int effect)
{
#if defined(GAME_OOT)
    u8 form = OotPlayerForm();
    if ((effect == HIT_SPECIAL_EFFECT_FIRE && (form == ITEM_OOT_FORM_DEKU || form == ITEM_OOT_FORM_ZORA)) ||
        (effect == HIT_SPECIAL_EFFECT_ICE && form == ITEM_OOT_FORM_ZORA))
    {
        if (OotForm_CutsceneFrame() || OotForm_CombatAction(play) == FORM_ACTION_WATER_FAIL)
            return 0;
        FormCombatActor* combat = OotForm_PrepareCombat(play, player);
        if (!combat || !combat->playerAction || (effect == HIT_SPECIAL_EFFECT_FIRE && !gFormUpdateBodyBurn))
            return 0;
    }
#endif
    return 1;
}

int Player_IsFireproof(Player* player)
{
#if defined(GAME_OOT)
    u8 form = OotPlayerForm();
    return form == ITEM_OOT_FORM_GORON || (form == ITEM_NONE && player->currentTunic == 2);
#else
    return Player_IsGoronOrGoronTunic(player);
#endif
}

void Player_StartBurning(Player* player)
{
    player->isBurning = 1;
    g.damageLinkBurning = 1;
    for (int i = 0; i < PLAYER_BODYPART_MAX; ++i)
        player->flameTimers[i] = Rand_S16Offset(0, 200);
}

void Player_ApplyDamage(PlayState* play, Player* player, s32 type, f32 speed, f32 velocityY, s16 yaw, s32 invincibility)
{
#if defined(GAME_OOT)
    const u32 addr = 0x80835d08;
#else
    const u32 addr = 0x80833b18;
#endif
    void (*apply)(PlayState*, Player*, s32, f32, f32, s16, s32) = OverlayAddr(addr);
    apply(play, player, type, speed, velocityY, yaw, invincibility);
}

void Player_ApplyLinkedHit(PlayState* play, Player* player, int type, f32 speed, f32 velocityY, int invincibility)
{
    u8 damage = player->actor.colChkInfo.damage;
    sLocalDamage = 1;
    player->actor.colChkInfo.damage = 1;
    Player_ApplyDamage(play, player, type, speed, velocityY, Rand_Next() >> 16, invincibility);
    player->actor.colChkInfo.damage = damage;
    sLocalDamage = 0;
}

#if defined(GAME_OOT)
PATCH_FUNC(0x80835C14, Play_ApplyPlayerDamage);
#endif

#if defined(GAME_MM)
PATCH_FUNC(0x808339D4, Play_ApplyPlayerDamage);
#endif
