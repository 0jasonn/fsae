#include "engine/functions.h"
#include "sdk/mi/mi_uncompress.h"
#include "global.h"

// Small wrappers that pass their arguments on, most of them as tail calls. WirelessAllocator::deallocate is kept under
// its plain symbol name.

// Frees block unless it is NULL.
void WirelessAllocator_deallocate(void *allocator, void *block) {
    if (block != NULL) {
        GlobalFree(block);
    }
}

// Passes its last two arguments to EL_GetGlobalAdr and returns the block.
void *ElGlobalAdrThunk(void *unused, u32 offset, u32 size) {
    return ((void *(*)(u32, u32))EL_GetGlobalAdr)(offset, size);
}

// Decompresses the block b to a with MI_UncompressLZ16 (arguments swapped).
void CallbackForJpeg(void *a, void *b) {
    ((void (*)(const void *, void *))MI_UncompressLZ16)(b, a);
}
