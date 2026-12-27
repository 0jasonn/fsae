#include "global.h"
#include "types.h"
#include "sdk/fatfs/fatfs.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_thread.h"

// Adds (enable non-zero) or removes the waiter entry of the calling thread, which receives the results of its commands.
void FATFS_RegisterResultBuffer(FatfsWaiter *waiter, s32 enable) {
    u32 irqState;
    FatfsWaiter *previous;
    FatfsWaiter *current;

    irqState = OS_DisableInterrupts();
    if (enable != 0) {
        waiter->next = FATFSi_Work.waiters;
        waiter->thread = (u32)OSi_ThreadInfo.current;
        waiter->request = NULL;
        waiter->result = 0;
        FATFSi_Work.waiters = waiter;
    } else {
        previous = (FatfsWaiter *)&FATFSi_Work.waiters;
        for (current = FATFSi_Work.waiters; current != NULL; current = current->next) {
            if (current == waiter) {
                previous->next = current->next;
                break;
            }
            previous = current;
        }
    }
    OS_RestoreInterrupts(irqState);
}
