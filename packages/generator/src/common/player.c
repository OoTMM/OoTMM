#include <combo.h>
#include <combo/player.h>
#include <combo/config.h>
#include <combo/multi.h>
#include <combo/sfx_id.h>
#if defined(GAME_OOT)
# include <combo/oot/form.h>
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
#endif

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

static int sLinkedKnockback;

static s32 changeHealth(s16 amount, const PlayerHitParams* hit, int share)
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
        if (share && !g.sharedTrapActive && !sLinkedKnockback)
            Multi_QueueDamage(lost, gloom, hit);
        Player_ApplyGloom(lost, gloom);
    }
    return gSave.info.playerData.health > 0;
}

static s32 Player_ChangeHealth(PlayState* play, s16 amount)
{
    return changeHealth(amount, NULL, 1);
}

PATCH_FUNC(Health_ChangeBy, Player_ChangeHealth);

static s32 applyPlayerDamage(PlayState* play, Player* this, s32 damage, const PlayerHitParams* hit)
{
    u8 multiplier = 1;
    int sharedTrapTick = !hit && damage == -1 &&
        ((g.sharedTrapBurning && this->isBurning) ||
         (g.sharedTrapAction && this->actionFunc == g.sharedTrapAction));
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

    return changeHealth(damage * multiplier, hit, !sharedTrapTick);
}

s32 Play_ApplyPlayerDamage(PlayState* play, Player* this, s32 damage)
{
    return applyPlayerDamage(play, this, damage, NULL);
}

s32 Player_ApplyHitDamage(PlayState* play, Player* player, s32 damage, const PlayerHitParams* hit)
{
    PlayerHitParams launch;

    if (sLinkedKnockback)
        return true;

    if (hit->type == 0 && Config_Flag(CFG_DAMAGE_LINK_KNOCKBACK) &&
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
            launch.type = 1;
            hit = &launch;
        }
    }

    int before = gSave.info.playerData.health;
    s32 alive = applyPlayerDamage(play, player, -damage, hit);
    if (before > 0 && before == gSave.info.playerData.health && !g.sharedTrapActive &&
        player == GET_PLAYER(play) && Player_IsKnockbackResponse(hit->type))
        Multi_QueueDamage(0, 0, hit);
    return alive;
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

void Player_ApplyLinkedKnockback(PlayState* play, Player* player, int type, f32 speed, f32 velocityY, int invincibility)
{
    u8 damage = player->actor.colChkInfo.damage;
    sLinkedKnockback = 1;
    player->actor.colChkInfo.damage = 1;
    Player_ApplyDamage(play, player, type, speed, velocityY, Rand_Next() >> 16, invincibility);
    player->actor.colChkInfo.damage = damage;
    sLinkedKnockback = 0;
}

#if defined(GAME_OOT)
PATCH_FUNC(0x80835C14, Play_ApplyPlayerDamage);
#endif

#if defined(GAME_MM)
PATCH_FUNC(0x808339D4, Play_ApplyPlayerDamage);
#endif
