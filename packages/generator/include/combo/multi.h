#ifndef COMBO_MULTI_H
#define COMBO_MULTI_H

#include <combo/types.h>

#define MULTI_EVENT_TYPE_BOSS   0x01
#define MULTI_EVENT_BOSS(id)    ((MULTI_EVENT_TYPE_BOSS << 24) | (id))

typedef struct PlayState PlayState;
struct PlayerHitParams;

void    Multi_DrawWisps(PlayState* play);
void    Multi_OnSceneInit(void);
void    Multi_ResetDamage(void);
void    Multi_ImportLinks(void);
void    Multi_ExportLinks(void);
void    Multi_Update(PlayState* play);
void    Multi_Disconnect(void);

u8      Multi_WorldID(void);
void    Multi_SendItem(u8 to, s16 gi, s16 flags, u32 key);
void    Multi_SendSelfItem(s16 gi, s16 flags, u32 key);
void    Multi_SendEvent(u32 eventId);
void    Multi_QueueDamage(int amount, int gloom, const struct PlayerHitParams* hit, int effect);
void    Multi_CheckDeath(PlayState* play);
void    Multi_InfoItem(PlayState* play, u32 ovKey, s16 gi, u8 flags);
void    Multi_InfoEntrance(u32 original, u32 entrance, u8 age);

#endif
