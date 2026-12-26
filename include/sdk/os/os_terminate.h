#ifndef SDK_OS_OS_TERMINATE_H
#define SDK_OS_OS_TERMINATE_H

// TwlSDK OS_Terminate: shuts the system down (callback, FAT unmount, PXI notification) and halts.
#include "types.h"

// OSi_TerminateState: termination hook and state.
typedef struct OsTerminateState {
    void *callbackArg;            // 0x00
    void (*callback)(void *);     // 0x04: one-shot hook run before the shutdown
    u32 terminating;              // 0x08: set once the shutdown has started
} OsTerminateState;

extern OsTerminateState OSi_TerminateState;

#ifdef __cplusplus
extern "C" {
#endif
void OS_Terminate(void);
#ifdef __cplusplus
}
#endif

#endif
