#include "global.h"
#include "types.h"
#include "sdk/os/os_halt_api.h"
#include "sdk/os/os_interrupts.h"

// Disables interrupts and halts the CPU for good.
void Os_DisableIrqAndHalt(void) {
    OS_DisableInterrupts();
    for (;;) {
        OS_Halt();
    }
}
