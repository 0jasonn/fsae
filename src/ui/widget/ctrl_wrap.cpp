#include "engine/functions.h"
#include "engine/oam_ring.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_wrap_api.h"
#include "ui/widget/res_player_pool.h"

// ctrl_wrap: functions ResPlayerPool_flush (0x020bc36c), Ctrl_getConst (0x020bc390) and Ctrl_waitVBlank (0x020bc39c),
// provisional names.

// ResPlayerPool_flush(self) (0x020bc36c, provisional name): OamRing_Flush and then OamRing_Clear on the OAM ring of the pool
void ResPlayerPool_flush(void *self) {
    ResPlayerPool *pool = (ResPlayerPool *)self;
    OamRing_Flush((OamRing *)pool->oamRing);
    OamRing_Clear((OamRing *)pool->oamRing);
}

// Ctrl_getConst() (0x020bc390, provisional name): the constant 0x100010
u32 Ctrl_getConst(void) {
    return 0x100010;
}

// Ctrl_waitVBlank() (0x020bc39c, provisional name): OS_WaitVBlankIntr
void Ctrl_waitVBlank(void) {
    OS_WaitVBlankIntr();
}
