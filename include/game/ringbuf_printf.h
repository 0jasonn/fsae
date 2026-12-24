#ifndef GAME_RINGBUF_PRINTF_H
#define GAME_RINGBUF_PRINTF_H

// Declarations used by src/wip/A/ringbuf_printf.cpp.
#include "types.h"
#include "global.h"
#include "sdk/os/os_mutex.h"
#include "sdk/os/os_thread.h"

// data_02127420 (0x60 bytes): the mutex that guards the output stream; the rest is not used by the decompiled code.
typedef struct RingBufOutputLock {
    OsMutex mutex;   // 0x00
    u8 unk_18[0x48]; // 0x18
} RingBufOutputLock;

#ifdef __cplusplus
extern "C" {
#endif
s32 RingBuf_Printf(const char *fmt, ...);              // RingBuf_Printf
s32 func_020083d0(void *stream, s32 mode); // query or establish the stream orientation
s32 func_02007638(void *writer, void *ctx, const u8 *fmt, void *args, s32 flags);   // vprintf core; shared header lacks the fifth parameter
#ifdef __cplusplus
}
#endif

extern u8 data_020df628[];      // output stream written by RingBuf_Printf
extern RingBufOutputLock data_02127420;
extern u32 Task_LockOwnerTag[9]; // owner thread id of each lock region
extern u32 Task_LockDepth[9];    // nesting count of each lock region
extern OsMutex Task_LockMutex;   // mutex of lock region 0

#endif
