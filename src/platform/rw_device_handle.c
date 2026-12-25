/* RenderWare device-block accessor: retail 00401450 (`_rwDeviceGetHandle`, decomp
 * src/rw/basky.c). That unit is a sky2 unit, excluded by design, so the port cannot
 * compile the original. Without a definition the trap stub returns 0, RwEngineOpen
 * skips EngineOpen, REGISTER never fills the open device, and RwEngineSetVideoMode
 * calls through a NULL fpSystem. The device block itself is the retail static at
 * EN_DATA_rwDeviceTable (EN_DATA_rwDeviceTable), which the GL device layer (src/render/p4gl_device.c) serves. */
#include "ps2e/game_addrs.h"
#include <stdint.h>

#include "p4pc/gmem.h"

void *EN_rwDeviceGetHandle(void)
{
    return P4_G2H(EN_DATA_rwDeviceTable); /* EN_DATA_rwDeviceTable */
}
