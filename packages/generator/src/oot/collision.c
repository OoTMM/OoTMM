#include <combo.h>
#include <combo/enemy.h>
#include <combo/oot/form_combat.h>
#include "combo/inventory.h"

static s32 CollisionCheck_CylNoSharedFlags(ColliderElement* at, ColliderElement* ac)
{
    ColliderCylinder* atCyl = (ColliderCylinder*)((u8*)at - offsetof(ColliderCylinder, elem));
    ColliderCylinder* acCyl = (ColliderCylinder*)((u8*)ac - offsetof(ColliderCylinder, elem));
    Actor* attacker = atCyl->base.actor;
    Actor* target = acCyl->base.actor;
    if (target && target->id == ACTOR_DOOR_ANA && attacker && attacker->id == ACTOR_OOT_FORM_STRIKE &&
        ((FormCombatActor*)attacker)->mmAttack == FORM_MM_ATTACK_GORON_POUND)
        return 1;
    if (at->atDmgInfo.dmgFlags & ac->acDmgInfo.dmgFlags)
        return 0;
    if (at->atDmgInfo.dmgFlags != DMG_DEKU_STICK)
        return 1;
    return !(target && target->id == ACTOR_EN_KUSA &&
             attacker && attacker->id == ACTOR_OOT_FORM_STRIKE &&
             ((FormCombatActor*)attacker)->mmAttack == 15);
}

PATCH_CALL(0x8004df10, CollisionCheck_CylNoSharedFlags);

static u8 CollisionCheck_GetSwordBeamDamage(const ColliderElement* elem, int isBoss)
{
    if (!elem->acHit || !elem->acHit->actor || elem->acHit->actor->id != ACTOR_OOT_SWORD_BEAM)
        return 0;
    return elem->acHitElem->atDmgInfo.damage * (isBoss ? 2 : 1);
}

static u8 CollisionCheck_GetDamageTableEntry(const DamageTable* tbl, s32 type)
{
    u8 entry;
    u8 variant;
    s32 damage;

    entry = tbl->attack[type];
    if (type != 8 && type != 22 && type != 25)
        return entry;
    if ((tbl->attack[10] & 0xf) != 4)
        return entry;

    variant = OotChildSword_GetDamageVariant();
    if (!variant)
        return entry;

    damage = 1 + variant;
    if (type == 25)
        damage *= 2;
    if ((tbl->attack[8] & 0xf0) != (tbl->attack[10] & 0xf0))
        entry = tbl->attack[10];

    return (entry & 0xf0) | damage;
}

void CollisionCheck_ApplyDamageCustom(PlayState* play, CollisionCheckContext* colChkCtx, Collider* col, ColliderElement* elem)
{
    DamageTable* tbl;
    f32 damage;
    u8 beamDamage;

    if (comboEnemyApplySourceDamage(col, elem))
        return;

    (void)play;
    (void)colChkCtx;

    if (col->actor == NULL || !(col->acFlags & AC_HIT))
        return;
    if (!(elem->acElemFlags & ACELEM_HIT) || (elem->acElemFlags & ACELEM_NO_DAMAGE))
        return;

    beamDamage = CollisionCheck_GetSwordBeamDamage(elem, col->actor->category == ACTORCAT_BOSS);
    tbl = col->actor->colChkInfo.damageTable;
    if (tbl == NULL)
    {
        damage = beamDamage ? beamDamage : elem->acHitElem->atDmgInfo.damage;
        damage -= elem->acDmgInfo.defense;
        if (damage < 0)
            damage = 0;
    }
    else
    {
        s32 i;
        u32 flags;
        u8 entry;

        flags = elem->acHitElem->atDmgInfo.dmgFlags;
        for (i = 0; i < 32; i++, flags >>= 1)
        {
            if (flags == 1)
                break;
        }

        if (i == 8 && elem->acHit && elem->acHit->actor &&
            elem->acHit->actor->id == ACTOR_OOT_FORM_STRIKE &&
            ((FormCombatActor*)elem->acHit->actor)->mmAttack == 14)
            entry = tbl->attack[i];
        else
            entry = CollisionCheck_GetDamageTableEntry(tbl, i);
        damage = entry & 0xf;
        if (damage == 4 && beamDamage)
            damage = beamDamage;
        col->actor->colChkInfo.damageEffect = (entry >> 4) & 0xf;
    }

    if (!(col->acFlags & AC_HARD))
        col->actor->colChkInfo.damage += damage;
}

PATCH_FUNC(0x800503dc, CollisionCheck_ApplyDamageCustom);

u8 CollisionCheck_GetSwordDamageWrapper(u32 flags)
{
    u8 dmg;
    u8 kokiriLevel;

    dmg = CollisionCheck_GetSwordDamage(flags);
    kokiriLevel = 1 + OotChildSword_GetDamageVariant();
    if (flags & (DMG_SLASH_KOKIRI | DMG_SPIN_KOKIRI))
        dmg = kokiriLevel;
    else if (flags & DMG_JUMP_KOKIRI)
        dmg = kokiriLevel * 2;
    return dmg;
}

u8 CollisionCheck_GetSwordHitDamage(const ColliderElement* elem, int isBoss)
{
    /* The pound also carries the swing flag for OoT hammer triggers. */
    if (elem->acHit && elem->acHit->actor && elem->acHit->actor->id == ACTOR_OOT_FORM_STRIKE &&
        elem->acHitElem->atDmgInfo.dmgFlags == DMG_HAMMER)
        return elem->acHitElem->atDmgInfo.damage;
    u8 beamDamage = CollisionCheck_GetSwordBeamDamage(elem, isBoss);
    if (beamDamage)
        return beamDamage;
    return CollisionCheck_GetSwordDamageWrapper(elem->acHitElem->atDmgInfo.dmgFlags);
}
