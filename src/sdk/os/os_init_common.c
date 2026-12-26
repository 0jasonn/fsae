#include "types.h"
#include "sdk/os/os_init.h"
#include "sdk/os/os_boot.h"
#include "sdk/os/os_arena.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_exception.h"
#include "sdk/os/os_reset.h"
#include "sdk/os/os_valarm.h"
#include "sdk/os/os_vram_exclusive.h"
#include "sdk/os/dc_cache.h"
#include "sdk/os/os_lock.h"
#include "sdk/os/os_thread.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/scfg/scfg.h"
#include "sdk/card/card.h"
#include "sdk/pm/pm.h"

// OSi_InitCommon (0x0201853c): runs the library initialisers in order; the first call also resets the start-up block. The
// static flag cannot be reached through the block pointer, so mwcc reads the bit field byte before the flag is stored.
void OSi_InitCommon(void) {
    static BOOL initialized; // .bss 0x02129b90

    PXI_Init();
    OS_InitArena();
    OS_InitLock();
    OS_InitArenaEx();
    OS_InitIrqTable();
    OS_SetIrqStackChecker();
    OS_InitException();
    MI_Init();
    OS_InitVAlarm();
    OSi_InitVramExclusive();
    OS_InitThread();
    OS_InitReset();
    if (!initialized) {
        initialized = TRUE;
        OS_STARTUP_BLOCK.moduleId = 0xffff;
        OS_STARTUP_BLOCK.exLsiId0 = 0xff;
        OS_STARTUP_BLOCK.exLsiId1 = 0xff;
        OS_STARTUP_BLOCK.exLsiId2 = 0xff;
        OS_STARTUP_BLOCK.isAgbCartridge = 0;
        OS_STARTUP_BLOCK.detectPull = 0;
        OS_STARTUP_BLOCK.makerCode = 0xffff;
        OS_STARTUP_BLOCK.gameCode = 0xffffffff;
    }
    CARD_Init();
    MI_InitWramManager();
    SCFG_Init();
    PM_Init();
    OSi_WaitVCount0();
    OSi_InitPrevTitleId();
}
