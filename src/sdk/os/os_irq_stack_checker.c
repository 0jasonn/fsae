#include "global.h"
#include "types.h"
#include "sdk/os/os_arena.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_irq_state.h"

// Writes the two stack-overflow check words: one at the top of the IRQ stack area (DTCM + 0x3f7c) and one at the bottom of
// the IRQ stack (DTCM + 0x3f80 - IRQ stack size).
void OS_SetIrqStackChecker(void) {
    u32 dtcm = (u32)&SDK_AUTOLOAD_DTCM_START;
    *(u32 *)(dtcm + 0x3f7c) = 0xfddb597d;
    *(u32 *)(dtcm + 0x3f80 - (u32)SDK_IRQ_STACKSIZE) = 0x7bf9dd5b;
}
