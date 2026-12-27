#include "global.h"
#include "types.h"
#include "sdk/fatfs/fatfs.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/card/card.h"
#include "sdk/os/dc_cache.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_thread.h"

// The registered-list loop needs `FatfsRequest *volatile *link` (reloads *link in test, body and increment), node =
// *link read once in the body, and the declaration order irqState, waiter, plink, handled, link, node.

// Handles a finished request: stores the result in the waiting thread's entry, then calls the callback of a registered
// buffer, or else queues it as pending and wakes the threads waiting for the shared buffer.
#pragma optimization_level 2
#pragma opt_common_subs off
void FATFSi_NotifyRequestCompletion(FatfsRequest *request) {
    int irqState;
    FatfsWaiter *waiter;
    FatfsRequest **plink;
    s32 handled;
    FatfsRequest *volatile *link;
    FatfsRequest *node;

    irqState = OS_DisableInterrupts();
    DC_InvalidateRange(request, 0x800);
    handled = 0;
    FATFSi_Work.lastResult = request->result;
    for (waiter = FATFSi_Work.waiters; waiter != NULL; waiter = waiter->next) {
        if (waiter->request == request) {
            waiter->request = NULL;
            waiter->result = request->result;
            break;
        }
    }
    for (link = &FATFSi_Work.registered; *link != NULL; link = &(*link)->nextRegistered) {
        node = *link;
        if (node == request) {
            *link = node->nextRegistered;
            if (node->callback != NULL) {
                node->callback(node);
            }
            handled = 1;
            break;
        }
    }
    if (handled == 0) {
        for (plink = &FATFSi_Work.pending; *plink != NULL; plink = &(*plink)->next) {
        }
        *plink = request;
        request->next = NULL;
        if (request == FATFSi_Work.commandBuffer) {
            OS_WakeupThread(&FATFSi_Work.wakeQueue);
        }
    }
    OS_RestoreInterrupts(irqState);
}

