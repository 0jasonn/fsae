#include "global.h"
#include "types.h"
#include "sdk/os/os_reset.h"
#include "sdk/os/os_kind_terminate_api.h"
#include "sdk/pxi/pxi_fifo.h"

// Runs once: waits for the ARM7 side of PXI tag 12 and registers the function that handles its requests.
void OS_InitReset(void) {
    if (OSi_IsResetInitialized != 0) {
        return;
    }
    OSi_IsResetInitialized = 1;
    PXI_Init();
    while (!PXI_IsCallbackReady(12, 1)) {
    }
    PXI_SetFifoRecvCallback(12, (PxiFifoCallbackFn)Os_TerminateByKind);
}
