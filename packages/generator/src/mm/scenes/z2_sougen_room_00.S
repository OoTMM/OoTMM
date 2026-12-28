#include <combo.h>

PATCH_GROUP PG_ER_DOORS_MOON_HINTS

/* Move the object list into the padding between the actors and room mesh. */
PATCH_VROM 0x02d65000 + 0x28
.int 0x0b030000
.int 0x03000194
PATCH_END

PATCH_VROM 0x02d65000 + 0x194
.short 0x0271, 0x027a, OBJECT_KANBAN
PATCH_END

PATCH_GROUP_END
