#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/task_state_api.h"
#include "sdk/msl/msl_file.h"
#include "engine/stub_api.h"
#include "game/ringbuf_printf.h"
#include "engine/chain.h"

// State of the C library exit functions (bss).
typedef struct MslExitState {
    void (*consoleExit)(void); // 0x00: run and cleared by __exit
    void (*stdioExit)(void);   // 0x04: run and cleared by exit unless the program is aborting
    s32 atexitCount;           // 0x08: functions registered in __atexit_funcs
    u32 aborting;              // 0x0c: set by abort
} MslExitState;

extern MslExitState mslExitState;
extern "C" void (*const __atexit_funcs[])(void);


// Raises SIGABRT and exits with status 1.
void abort(void) {
    raise(1);
    mslExitState.aborting = 1;
    exit(1);
}

// Unless the program is aborting, runs the destructor chain and the stdio exit function; then ends with __exit.
void exit(s32 flag) {
    if (mslExitState.aborting == 0) {
        __destroy_global_chain();
        if (mslExitState.stdioExit != NULL) {
            mslExitState.stdioExit();
            mslExitState.stdioExit = NULL;
        }
    }
    __exit(flag);
}

// Takes lock region 0 (recursive for the owning thread), runs the atexit functions from the last one back, releases the
// lock, runs the console exit function and flushes all streams.
void __exit(s32 flag) {
    if (OS_TryLockMutex(&Task_LockMutex[0]) == 0) {
        Task_LockOwnerTag[0] = OSi_ThreadInfo.current->id;
        Task_LockDepth[0] = 1;
    } else {
        if (Task_LockOwnerTag[0] == OSi_ThreadInfo.current->id) {
            Task_LockDepth[0] += 1;
        } else {
            OS_LockMutex(&Task_LockMutex[0]);
            Task_LockOwnerTag[0] = OSi_ThreadInfo.current->id;
            Task_LockDepth[0] = 1;
        }
    }
    while (mslExitState.atexitCount > 0) {
        __atexit_funcs[--mslExitState.atexitCount]();
    }
    Task_LockDepth[0] -= 1;
    if (Task_LockDepth[0] == 0) {
        OS_UnlockMutex(&Task_LockMutex[0]);
    }
    if (mslExitState.consoleExit != NULL) {
        mslExitState.consoleExit();
        mslExitState.consoleExit = NULL;
    }
    fflush(NULL);
    Forward_0200b10c();
}
