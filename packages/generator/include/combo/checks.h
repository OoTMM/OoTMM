#ifndef INCLUDED_COMBO_CHECKS_H
#define INCLUDED_COMBO_CHECKS_H

#include <combo/types.h>

typedef struct ComboItemQuery ComboItemQuery;

void Checks_Collect(u16 index, u8 region, u8 dungeon);
void Checks_CollectKey(u32 key);
u32 Checks_MakeOverrideKey(const ComboItemQuery* q);
u32 Checks_MakeNpcOverrideKey(int npc);

#endif
