// Matching note: fatfsCommandMemory is const-qualified so mwcc hoists the pointer's address and keeps the read after the first store; `head = tail = NULL` is OS_InitThreadQueue's form.
#include "global.h"
#include "types.h"
#include "sdk/fatfs/fatfs.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/os/os_interrupts.h"
#pragma optimization_level 2

// Sets up the request mutex, queue and two command buffers, waits for the ARM7 side of PXI tag 0x14 and registers the
// reply callback.
void FATFSi_InitRequest(void) {
    OS_InitMutex(&FATFSi_Work.mutex);
    FATFSi_Work.wakeQueue.head = FATFSi_Work.wakeQueue.tail = NULL;
    FATFSi_Work.commandBuffer = fatfsCommandMemory;
    FATFSi_Work.emergencyBuffer = (FatfsRequest *)((u8 *)fatfsCommandMemory + 0x800);
    FATFSi_Work.pending = NULL;
    PXI_Init();
    while (PXI_IsCallbackReady(0x14, 1) == 0) {
        OS_SpinWaitSysCycles(0x32);
    }
    PXI_SetFifoRecvCallback(0x14, FATFSi_PXICallback);
}
