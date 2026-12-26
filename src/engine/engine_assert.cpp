#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/task_state_api.h"

extern "C" void Engine_AssertFail(u32 a, u32 b, u32 c, u32 d);
extern const char assertFailFormat[];

// Prints the message at assertFailFormat with the four values through RingBuf_Printf, then calls Task_Start.
void Engine_AssertFail(u32 a, u32 b, u32 c, u32 d) {
    RingBuf_Printf(assertFailFormat, a, b, c, d);
    Task_Start();
}
