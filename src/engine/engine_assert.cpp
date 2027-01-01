#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/task_state_api.h"

extern "C" void Engine_AssertFail(u32 a, u32 b, u32 c, u32 d);

// Prints the assertion message with the four values through RingBuf_Printf, then calls abort.
void Engine_AssertFail(u32 a, u32 b, u32 c, u32 d) {
    RingBuf_Printf("Assertion (%s) failed in \"%s\", function \"%s\", line %d\n", a, b, c, d);
    abort();
}
