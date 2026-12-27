#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/free_wrap_api.h"

// Frees block; NULL is ignored.
void operator delete(void *block) {
    if (block == NULL) {
        return;
    }
    FreeIfSet_02005628(block);
}
