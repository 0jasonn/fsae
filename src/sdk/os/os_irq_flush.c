#include "global.h"
#include "types.h"
#include "sdk/os/os_irq_flush_api.h"
#include "sdk/os/os_switch_api.h"
#include "sdk/os/os_interrupts.h"

// Switches to the highest priority ready thread, with interrupts disabled.
void OS_RescheduleThread(void) {
    u32 state;

    state = OS_DisableInterrupts();
    Os_ThreadSwitch();
    OS_RestoreInterrupts(state);
}
