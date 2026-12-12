#ifndef COMBO_ENEMY_GOLD_SKULLTULA_H
#define COMBO_ENEMY_GOLD_SKULLTULA_H

#include <combo.h>

void comboEnemyGoldSkulltulaWrap(Actor*, PlayState*, u16);
int comboEnemyGoldSkulltulaSpawning(void);
int comboEnemyGoldSkulltulaIsTarget(Actor*);
#if defined(GAME_MM)
u16 comboEnemyLilyPrepare(PlayState*, u16);
void comboEnemyLilyWrap(Actor*, PlayState*, u16);
int comboEnemyLilySpawning(void);
#endif

#endif
