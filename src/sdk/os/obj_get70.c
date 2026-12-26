#include "sdk/os/os_thread.h"

u32 OS_GetThreadPriority(const OsThread *thread) {
    return thread->priority;
}
