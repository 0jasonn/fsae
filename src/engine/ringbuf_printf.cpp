#include "engine/functions.h"
#include "engine/stream_api.h"
#include "global.h"
#include "types.h"
#include "game/ringbuf_printf.h"
#include "sdk/msl/msl_file.h"

// RingBuf_Printf(fmt, ...) (RingBuf_Printf): formats fmt and the arguments after it into stdout through
// Sub_CallChecked. The output mutex is held for the whole call. Task_LockDepth counts the nested calls of the owning
// thread, and Task_LockOwnerTag holds that thread's id. Returns -1 when the stream is not writable.
s32 RingBuf_Printf(const char *fmt, ...) {
    s32 result;

    if (fwide(&__files[1], -1) >= 0) {
        return -1;
    }
    if (OS_TryLockMutex(&Task_LockMutex[3]) == 0) {
        Task_LockOwnerTag[3] = OSi_ThreadInfo.current->id;
        Task_LockDepth[3] = 1;
    } else {
        if (Task_LockOwnerTag[3] == OSi_ThreadInfo.current->id) {
            Task_LockDepth[3] += 1;
        } else {
            OS_LockMutex(&Task_LockMutex[3]);
            Task_LockOwnerTag[3] = OSi_ThreadInfo.current->id;
            Task_LockDepth[3] = 1;
        }
    }
    result = __pformatter((void *)Sub_CallChecked, &__files[1], (const u8 *)fmt, (u8 *)(((u32)&fmt) & ~3) + 4, 0);
    Task_LockDepth[3] -= 1;
    if (Task_LockDepth[3] == 0) {
        OS_UnlockMutex(&Task_LockMutex[3]);
    }
    return result;
}
