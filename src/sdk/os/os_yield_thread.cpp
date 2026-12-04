#include "global.h"
#include "types.h"
#include "sdk/os/os_thread.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_switch_api.h"

// Moves the running thread behind the last thread of the same priority in the scheduler list and switches.
void OS_YieldThread(void) {
    OsThread *currentPrev;
    s32 sameCount;
    OsThread *thread;
    u32 priority;
    OsSchedBlock *sched;
    OsThread *last;
    OsThread *previous;
    u32 irq;
    OsThread *current;

    currentPrev = 0;
    last = 0;
    sameCount = 0;
    sched = &data_0212991c;
    current = sched->current;
    irq = OS_DisableInterrupts();
    thread = sched->list;
    previous = 0;
    if (thread != 0) {
        priority = current->priority;
        do {
            if (thread == current) {
                currentPrev = previous;
            }
            if (priority == thread->priority) {
                last = thread;
                sameCount++;
            }
            previous = thread;
            thread = thread->next;
        } while (thread != 0);
    }
    if (sameCount <= 1 || last == current) {
        OS_RestoreInterrupts(irq);
        return;
    }
    if (currentPrev == 0) {
        data_0212991c.list = current->next;
    } else {
        currentPrev->next = current->next;
    }
    current->next = last->next;
    last->next = current;
    Os_ThreadSwitch();
    OS_RestoreInterrupts(irq);
}
