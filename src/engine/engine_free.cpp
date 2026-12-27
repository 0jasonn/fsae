#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/engine_free_api.h"
#include "sdk/os/os_arena.h"

// Frees block to the current heap of the main arena (OS_FreeToHeap(0, -1)).
void FreeToSystemHeap(void *block) {
    OS_FreeToHeap(0, -1, block);
}
