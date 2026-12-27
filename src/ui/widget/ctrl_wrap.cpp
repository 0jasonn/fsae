#include "engine/functions.h"
#include "engine/oam_ring.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_wrap_api.h"
#include "ui/widget/res_player_pool.h"

// Small wrappers of the manual viewer: OAM flush of a resource player pool, a display control constant and the VBlank
// wait.

// ResPlayerPool_flush(self) (0x020bc36c, provisional name): OamRing_Flush and then OamRing_Clear on the OAM ring of the pool
void ResPlayerPool_flush(void *self) {
    ResPlayerPool *pool = (ResPlayerPool *)self;
    OamRing_Flush((OamRing *)pool->oamRing);
    OamRing_Clear((OamRing *)pool->oamRing);
}

// Returns 0x100010, the display control bits of the OBJ mapping mode. (Provisional name.)
u32 Ctrl_getConst(void) {
    return 0x100010;
}

// Waits for the VBlank interrupt. (Provisional name.)
void Ctrl_waitVBlank(void) {
    OS_WaitVBlankIntr();
}
