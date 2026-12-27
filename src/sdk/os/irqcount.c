#include "global.h"
#include "types.h"
#include "sdk/os/irqcount_api.h"
#include "sdk/os/os_halt_api.h"
#include "sdk/os/os_thread.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/card/card_task.h"

// Scheduler disable count (osThreadState.busy): Acquire takes a slot while the count is below 0xffffffff, release gives
// one back while it is not zero; both return the old count.

void Os_EnableIrqAndHalt(void) {
    OS_EnableInterrupts();
    for (;;) {
        OS_Halt();
    }
}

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

void OS_SetThreadDestructor(void *obj, u32 value) {
    ((OsThread *)obj)->exitHook = (void (*)(u32))value;
}
