#include "global.h"
#include "types.h"
#include "sdk/os/os_thread.h"
#include "sdk/os/irqcount_api.h"
#include "sdk/os/os_irq_flush_api.h"
#include "sdk/os/os_thread_exit_api.h"
#include "sdk/os/os_mutex.h"
#include "sdk/os/os_terminate.h"


// Os_ExitCurrentThread() (0x02017a00): takes the current thread off its queues and mutexes, marks it as state 2, wakes the threads
// joined to it and terminates the thread for good.
void Os_ExitCurrentThread(void) {
    OsThread *thread;

    thread = *osThreadState.curHolder;
    OS_DisableScheduler();
    OSi_UnlockAllMutex(thread);
    if (thread->link != NULL) {
        OSi_RemoveSpecifiedLinkFromQueue(thread->link, thread);
    }
    OSi_RemoveThreadFromList(thread);
    thread->state = 2;
    OS_WakeupThread(&thread->joinQueue);
    OS_EnableScheduler();
    OS_RescheduleThread();
    OS_Terminate();
}
