#include "sdk/card/card.h"
#include "sdk/card/card_task.h"
#include "sdk/os/os_interrupts.h"

// Compares the current card id with the one the boot ROM recorded; a mismatch
// means the card was pulled out.
void CARDi_CheckPulledOutCore(u32 romId) {
    volatile u32 bootId = *(volatile u32 *)0x02fffc00;

    if (romId != bootId) {
        u32 enabled = OS_DisableInterrupts();
        CARDi_PulledOutCallback(0xe, 0x11, 0);
        OS_RestoreInterrupts(enabled);
    }
}
