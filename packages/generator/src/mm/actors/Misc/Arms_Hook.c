#include <combo.h>

static volatile u32 sHookshotSpikeDLs[] = { 0x0601d960, 0x06019d60 };
EXPORT_SYMBOL(MM_CHILD_HOOKSHOT_SPIKE_DL, sHookshotSpikeDLs[0]);
EXPORT_SYMBOL(MM_ADULT_HOOKSHOT_SPIKE_DL, sHookshotSpikeDLs[1]);

u32 ArmsHook_GetPlayerDisplayList(void)
{
    return sHookshotSpikeDLs[!!comboIsLinkAdult()];
}
