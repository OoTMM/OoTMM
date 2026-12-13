#ifndef COMBO_DEBUG_H
#define COMBO_DEBUG_H

#include <combo/types.h>

#if defined(DEBUG_ALLOC)
void malloc_check(void);
#else
# define malloc_check() do {} while (0)
#endif

#define CHEAT_ALL_ITEMS     0
#define CHEAT_HEALTH        1
#define CHEAT_MAGIC         2
#define CHEAT_AMMO          3

#if defined(DEBUG)
typedef struct
{
    const char* name;
    u32         data;
}
DebugMenuEntry;

_Static_assert(sizeof(DebugMenuEntry) == 8, "Debug ROM menu entry size");

void Debug_Init(void);
void Debug_Input(void);
void Debug_Update(void);

extern const DebugMenuEntry kDebugMenuWarp[];
extern DebugMenuEntry gDebugWarpEntries[];

# define CHEAT_ON(x) (BITMAP8_GET(gSharedCustomSave.cheats, x))
# define CHEAT_CLEAR(x) (BITMAP8_CLEAR(gSharedCustomSave.cheats, x))

#else
# define Debug_Init() do {} while (0)
# define Debug_Input() do {} while (0)
# define Debug_Update() do {} while (0)
# define CHEAT_ON(x) (0)
#endif

#endif
