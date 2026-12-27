#include "sdk/os/os_thread.h"

// Returns the priority of the thread.
u32 OS_GetThreadPriority(const OsThread *thread) {
    return thread->priority;
}
