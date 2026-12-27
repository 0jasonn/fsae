#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_owner_api.h"
#include "sdk/os/os_arena.h"
#include "engine/sound/sndheap_exp.h"
#include "ui/widget/menu.h"
#include "engine/heap_vcall.h"

// The allocator interface of the NITRO-System foundation library (NNS_Fnd): the alloc and free functions of the
// allocators over an expanded, frame, unit and operating system heap, and the calls through an allocator. An allocator
// keeps its heap at +4 and an allocation flag at +8 (for the OS heap calls: the heap id at +4 and the arena at +8).

extern "C" {
void *NNS_FndAllocFromExpHeapEx(u32 *heap, u32 size, s32 flag);
void NNS_FndFreeToExpHeap(u32 *heap, u8 *block);
void *NNS_FndAllocFromFrmHeapEx(u32 heap, u32 size, u32 flag);
void *NNS_FndAllocFromUnitHeap(u32 heap, u32 size);
void *NNS_FndFreeToUnitHeap(u32 heap);
}

// Allocates size bytes from the owner's expanded heap with its flag.
void *Allocator_AllocForExpHeap(u32 *owner, u32 size) {
    return NNS_FndAllocFromExpHeapEx((u32 *)owner[1], size, owner[2]);
}

// Frees a block of the owner's heap.
void Allocator_FreeForExpHeap(u32 *owner, u8 *block) {
    NNS_FndFreeToExpHeap((u32 *)owner[1], block);
}

// Allocates from the owner's frame heap with its alignment (NNS_FndAllocFromFrmHeapEx).
void *Allocator_AllocForFrmHeap(u32 *owner, u32 size) {
    return NNS_FndAllocFromFrmHeapEx(owner[1], size, owner[2]);
}

// The free function of a frame heap does nothing: its blocks are only freed together.
void Allocator_FreeForFrmHeap(void) {
}

// Takes a block of the owner's unit heap (NNS_FndAllocFromUnitHeap), or 0 when size does not fit in one.
void *Allocator_AllocForUnitHeap(u32 *owner, u32 size) {
    u32 *heap;

    heap = (u32 *)owner[1];
    if (size > ((UnitHeap *)heap)->blockSize) {
        return 0;
    }
    return NNS_FndAllocFromUnitHeap((u32)heap, size);
}

// Gives a block back to the owner's unit heap (NNS_FndFreeToUnitHeap).
void *Allocator_FreeForUnitHeap(u32 *owner) {
    return NNS_FndFreeToUnitHeap(owner[1]);
}

// Allocates from the operating system heap of the owner (OS_AllocFromHeap).
void *Allocator_AllocForSDKHeap(u32 *owner, u32 size) {
    return OS_AllocFromHeap(owner[2], owner[1], size);
}

// Returns a block to the operating system heap of the owner (OS_FreeToHeap).
void Allocator_FreeForSDKHeap(u32 *owner, u32 block) {
    OS_FreeToHeap(owner[2], owner[1], (void *)block);
}

// NNS_FndAllocFromAllocator: allocates size bytes through the alloc function of an allocator.
void *NNS_FndAllocFromAllocator(void *heap, s32 size) {
    return (void *)((MenuChecker *)heap)->Check(size);
}

// NNS_FndFreeToAllocator: frees a block through the free function of an allocator.
void NNS_FndFreeToAllocator(void *heap, void *block) {
    void **vtable;

    vtable = *(void ***)heap;
    ((void (*)(void *, void *))vtable[1])(heap, block);
}
