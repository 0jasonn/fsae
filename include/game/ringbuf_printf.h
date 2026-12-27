#ifndef GAME_RINGBUF_PRINTF_H
#define GAME_RINGBUF_PRINTF_H

// Declarations used by src/engine/ringbuf_printf.cpp.
#include "types.h"
#include "global.h"
#include "sdk/os/os_mutex.h"
#include "sdk/os/os_thread.h"

#ifdef __cplusplus
extern "C" {
#endif
s32 RingBuf_Printf(const char *fmt, ...);              // RingBuf_Printf
s32 fwide(void *stream, s32 mode); // query or establish the stream orientation
s32 __pformatter(void *writer, void *ctx, const u8 *fmt, void *args, s32 flags);   // vprintf core; shared header lacks the fifth parameter
#ifdef __cplusplus
}
#endif

extern u32 Task_LockOwnerTag[9]; // owner thread id of each lock region
extern u32 Task_LockDepth[9];    // nesting count of each lock region
extern OsMutex Task_LockMutex[]; // one mutex per lock region of the C library (0 atexit, 3 stdout, 7 signals)

#endif
