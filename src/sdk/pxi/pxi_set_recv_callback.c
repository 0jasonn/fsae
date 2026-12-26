#include "global.h"
#include "types.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/pxi/pxi_fifo.h"

// Installs (or removes, with a null callback) the receive callback of a PXI tag and sets or clears the tag's bit in the
// ARM9 callback mask shared with the ARM7.
void PXI_SetFifoRecvCallback(u32 tag, PxiFifoCallbackFn callback) {
    u32 irq = OS_DisableInterrupts();
    PxiSharedWork *work = PXI_SHARED_WORK;

    FifoRecvCallbackTable[tag] = callback;
    if (callback != 0) {
        work->callbackMask[0] = work->callbackMask[0] | (1 << tag);
    } else {
        work->callbackMask[0] = work->callbackMask[0] & ~(1 << tag);
    }
    OS_RestoreInterrupts(irq);
}
