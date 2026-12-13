#define COMPOSER_POE_ACTOR 0xc0d
#define COMPOSER_POE_OBJECT 0x106e
#include "../../../common/composer_poe.inc"

OVL_INFO_NATIVE_ENEMY(0x0d, En_Poh_Profile);
static const u32 ComposerPoeOrigin[] = { 0x4e505431, 0, 0x0d, 1, 150566340 };
EXPORT_SYMBOL(FOREIGN_ENEMY_PORT_OOT_EN_POH_ORIGIN, ComposerPoeOrigin);
EXPORT_ENEMY_PROFILE(FOREIGN_ENEMY_PORT_OOT_EN_POH, En_Poh_Profile, EnPoh_Init,
                     EnPoh_Destroy, EnPoh_Update, EnPoh_DrawComposer);
