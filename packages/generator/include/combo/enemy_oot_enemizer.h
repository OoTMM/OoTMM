#ifndef COMBO_ENEMY_OOT_ENEMIZER_H
#define COMBO_ENEMY_OOT_ENEMIZER_H

#include <combo.h>

#define OOT_SHOPNUTS_COMBAT_PARAMS 0x4000

int comboOotEnemizerCanSpawn(PlayState*, const ActorEntry*);
int comboEnemyActorPlacementKey(Actor*, PlayState*, u32*);
int comboOotMeadowWolfosCleared(PlayState*, u32 placementKey);
void comboOotEnemizerResetLizalfos(void);
void comboOotEnemizerDefeated(PlayState*, u32 placementKey);
void comboOotEnemizerCreditActor(PlayState*, Actor*);
int comboEnemyOotCombatRoomTimer(PlayState*, s32 room);

#endif
