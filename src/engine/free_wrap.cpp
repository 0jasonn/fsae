#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/engine_free_api.h"
#include "engine/free_wrap_api.h"

// Frees block to the system heap unless it is NULL.
void FreeIfSet_02005628(void *block) {
    if (block == NULL) {
        return;
    }
    FreeToSystemHeap(block);
}
