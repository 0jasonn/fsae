#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask_hblank.h"
#include "sdk/os/os_irq_state.h"

// HBlank handler of the subtask code: reads VCOUNT, then sets bit 1 of the IRQ check flag word (DTCM + 0x3ff8).
void subtask_hblank_irq(void) {
    u32 base = (u32)&SDK_AUTOLOAD_DTCM_START + 0x3000;
    u16 vcount;

    vcount = *(volatile u16 *)0x04000006;
    *(volatile u32 *)(base + 0xff8) |= 2;
}
