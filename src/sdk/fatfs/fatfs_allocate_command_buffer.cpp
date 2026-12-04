#include "global.h"
#include "types.h"
#include "sdk/fatfs/fatfs.h"
#include "sdk/os/os_interrupts.h"
#pragma optimization_level 2

FatfsRequest *FATFSi_AllocateCommandBuffer(u32 command) {
    FatfsWaiter *waiter;
    u32 irqState;
    u32 irqStateWaiters;
    FatfsRequest *candidate;
    u32 thread;
    FatfsRequest *request;

    request = NULL;
    irqState = OS_DisableInterrupts();
    thread = FATFSi_GetThreadHandle();
    for (candidate = data_021277e0.registered; candidate != NULL; candidate = candidate->nextRegistered) {
        if (candidate->threadHandle == thread) {
            candidate->threadHandle = 0;
            request = candidate;
            candidate->flags = 2;
            break;
        }
    }
    OS_RestoreInterrupts(irqState);
    if (request == NULL) {
        OS_LockMutexFromWToR(&data_021277e0.mutex);
        request = data_021277e0.commandBuffer;
        request->flags = 0;
    }
    irqStateWaiters = OS_DisableInterrupts();
    thread = FATFSi_GetThreadHandle();
    for (waiter = data_021277e0.waiters; waiter != NULL; waiter = waiter->next) {
        if (waiter->thread == thread) {
            waiter->request = request;
            break;
        }
    }
    OS_RestoreInterrupts(irqStateWaiters);
    request->command = command;
    request->result = 2;
    request->next = NULL;
    return request;
}
