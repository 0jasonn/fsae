#include "global.h"
#include "types.h"
#include "sdk/os/irqcount_api.h"
#include "sdk/os/os_halt_api.h"
#include "sdk/os/os_thread.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/card/card_task.h"

// Enables interrupts and halts the CPU for good.
void Os_EnableIrqAndHalt(void) {
    OS_EnableInterrupts();
    for (;;) {
        OS_Halt();
    }
}

// Raises the scheduler disable count and returns the old count.
u32 OS_DisableScheduler(void) {
    u32 state = OS_DisableInterrupts();
    u32 old;
    if (osThreadState.busy < 0xffffffff) {
        old = osThreadState.busy;
        osThreadState.busy = old + 1;
    }
    OS_RestoreInterrupts(state);
    return old;
}

// Lowers the scheduler disable count, if it is not 0, and returns the old count.
u32 OS_EnableScheduler(void) {
    u32 state = OS_DisableInterrupts();
    u32 old = 0;
    if (osThreadState.busy != 0) {
        old = osThreadState.busy;
        osThreadState.busy = old - 1;
    }
    OS_RestoreInterrupts(state);
    return old;
}

// Sets the function that is run when the thread exits.
void OS_SetThreadDestructor(void *obj, u32 value) {
    ((OsThread *)obj)->exitHook = (void (*)(u32))value;
}
