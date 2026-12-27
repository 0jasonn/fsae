#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/lobby_ptrarray_api.h"

// lobby_ptrarray.cpp: function Page_allocPtrArray (0x020b51c8), matching.

// Page_allocPtrArray(owner, count) (0x020b51c8, provisional name): allocates count pointers (at least one) from the
// allocator of owner and clears them. Returns NULL when the allocation fails.
void **Page_allocPtrArray(void *owner, s32 count) {
    void **array;
    void **slot;
    u32 i;

    array = (void **)NNS_FndAllocFromAllocator(*(void **)owner, (count == 0 ? 1 : count) << 2);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            *slot = NULL;
        }
    }
    return array;
}
