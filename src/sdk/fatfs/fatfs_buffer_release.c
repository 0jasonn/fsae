#include "global.h"
#include "types.h"
#include "sdk/fatfs/fatfs.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/card/card.h"
#include "sdk/os/dc_cache.h"
#include "sdk/os/os_interrupts.h"

// Like FATFSi_AllocateCommandBuffer, but in IRQ mode returns the emergency buffer, which needs no lock.
FatfsRequest *FATFSi_AllocateEmergencyCommandBuffer(u32 command) {
    FatfsRequest *request;

    if (OS_GetProcMode() != 0x12) {
        return FATFSi_AllocateCommandBuffer(command);
    }
    request = FATFSi_Work.emergencyBuffer;
    request->command = command;
    request->result = 2;
    request->next = NULL;
    request->flags = 0;
    return request;
}

// Unlocks the mutex if request is the shared command buffer.
void FATFSi_FreeCommandBuffer(FatfsRequest *request) {
    if (request == FATFSi_Work.commandBuffer) {
        OS_UnlockMutex(&FATFSi_Work.mutex);
    }
}
