#include "global.h"
#include "types.h"
#include "sdk/fatfs/fatfs.h"
#include "sdk/os/os_interrupts.h"
#pragma optimization_level 2

// Returns a request buffer for command: the one this thread registered for an asynchronous call (flags 2), otherwise
// the shared buffer after locking its mutex. Also notes it in the thread's waiter entry.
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
    for (candidate = FATFSi_Work.registered; candidate != NULL; candidate = candidate->nextRegistered) {
        if (candidate->threadHandle == thread) {
            candidate->threadHandle = 0;
            request = candidate;
            candidate->flags = 2;
            break;
        }
    }
    OS_RestoreInterrupts(irqState);
    if (request == NULL) {
        OS_LockMutex(&FATFSi_Work.mutex);
        request = FATFSi_Work.commandBuffer;
        request->flags = 0;
    }
    irqStateWaiters = OS_DisableInterrupts();
    thread = FATFSi_GetThreadHandle();
    for (waiter = FATFSi_Work.waiters; waiter != NULL; waiter = waiter->next) {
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
