#include "global.h"
#include "types.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_halt_api.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/pm/pm.h"

// Requests power off until the request is accepted, then stops all DMA and halts for good.
void PM_ForceToPowerOff(void) {
    while (PMi_ForceToPowerOff() != 0) {
        OS_SpinWaitSysCycles(0x51d23);
    }
    OS_DisableInterrupts();
    MI_StopAllDma();
    MI_StopAllNDma();
    while (1) {
        OS_Halt();
    }
}
