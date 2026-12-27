#include "sdk/card/card_task.h"

// PXI receive function of the CARD tag (11): when error is set, clears flag 0x20 and wakes the thread waiting for it.
void CARDi_OnFifoRecv(u32 fifo, u32 data, s32 error) {
    if (fifo != 11) {
        return;
    }
    if (error == 0) {
        return;
    }
    cardi_common.flags &= ~0x20;
    OS_WakeupThreadDirect((OsThread *)cardi_common.waitingThread);
}
