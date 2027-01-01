#include "engine/functions.h"
#include "sdk/mi/mi_uncompress.h"
#include "global.h"
#include "engine/allocator_hooks.h"

// Small wrappers that pass their arguments on, most of them as tail calls. WirelessAllocator::deallocate is kept under
// its plain symbol name.

// Frees block unless it is NULL.
void WirelessAllocator_deallocate(void *allocator, void *block) {
    if (block != NULL) {
        GlobalFree(block);
    }
}

// Passes its last two arguments to EL_GetGlobalAdr and returns the block.
void *ElGlobalAdrThunk(void *unused, u32 size, u32 align) {
    return ((void *(*)(u32, u32))EL_GetGlobalAdr)(size, align);
}

// Decompresses the block b to a with MI_UncompressLZ16 (arguments swapped).
void CallbackForJpeg(void *a, void *b) {
    ((void (*)(const void *, void *))MI_UncompressLZ16)(b, a);
}

// Allocator callbacks handed to the wireless manager by main().
WirelessAllocatorHooks wirelessAllocatorHooks = {ElGlobalAdrThunk, WirelessAllocator_deallocate};
