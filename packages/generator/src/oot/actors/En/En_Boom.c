#include <combo.h>
#include <combo/custom.h>

void EnBoom_DrawFlightMesh(GraphicsContext* gfx)
{
    void* object = NULL;
    if (comboHasEquipmentOverride(CUSTOM_OBJECT_ID_EQ_BOOMERANG_FLIGHT))
        object = comboGetObject(CUSTOM_OBJECT_ID_EQ_BOOMERANG_FLIGHT);

    OPEN_DISPS(gfx);
    if (object)
    {
        gSPSegment(POLY_OPA_DISP++, 0x0a, object);
        gSPDisplayList(POLY_OPA_DISP++, CUSTOM_OBJECT_EQ_BOOMERANG_FLIGHT_0);
    }
    else
    {
        gSPDisplayList(POLY_OPA_DISP++, 0x0400c808);
    }
    CLOSE_DISPS();
}
