#ifndef SDK_OS_OS_THREAD_EXIT_API_H
#define SDK_OS_OS_THREAD_EXIT_API_H

// Functions defined in src/engine/os_thread_exit*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
void Os_ExitCurrentThread(void);
#ifdef __cplusplus
}
#endif

#endif
