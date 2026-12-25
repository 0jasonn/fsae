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
u32 OSi_InitCommon(u32 a, u32 b, u32 c, u32 d) {
    static BOOL initialized; // .bss 0x02129b90

    Engine_Relay0201a070();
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
        OS_STARTUP_BLOCK.unk_00 = 0xffff;
        OS_STARTUP_BLOCK.unk_02 = 0xff;
        OS_STARTUP_BLOCK.unk_03 = 0xff;
        OS_STARTUP_BLOCK.unk_04 = 0xff;
        OS_STARTUP_BLOCK.flag0 = 0;
        OS_STARTUP_BLOCK.flag1 = 0;
        OS_STARTUP_BLOCK.unk_06 = 0xffff;
        OS_STARTUP_BLOCK.unk_08 = 0xffffffff;
    }
    CARD_Init();
    func_0201556c();
    SCFG_Init();
    PMi_InitSend();
    OSi_WaitVCount0();
    OSi_InitPrevTitleId();
}
