#ifndef COMBO_ACTORS_H
#define COMBO_ACTORS_H

#include <combo/common/actor_init.h>

void Actor_Hyper(Actor *actor, PlayState *play, ActorFunc update);

#define REVIVING_STALFOS 0x4003
void comboRevivingStalfosUpdate(Actor*, PlayState*, ActorFunc, void (*jumpBack)(Actor*));

void PlayerAge_ApplyOverlayData(s32 adult);

#endif // COMBO_ACTORS_H
