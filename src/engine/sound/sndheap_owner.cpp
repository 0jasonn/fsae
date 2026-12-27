#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_owner_api.h"
#include "sdk/os/os_arena.h"
#include "engine/sound/sndheap_exp.h"

extern "C" {
void *NNS_FndAllocFromExpHeapEx(u32 *heap, u32 size, s32 flag);
void NNS_FndFreeToExpHeap(u32 *heap, u8 *block);
void *NNS_FndAllocFromFrmHeapEx(u32 heap, u32 size, u32 flag);
void *NNS_FndAllocFromUnitHeap(u32 heap, u32 size);
void *NNS_FndFreeToUnitHeap(u32 heap);
}

// The owner keeps the heap at +4 and an allocation flag at +8 (for the OS heap calls: the heap id at +4 and the arena
// at +8) (the owner itself is passed in r0).
// Allocates from the owner's heap with its flag.
void *Allocator_AllocForExpHeap(u32 *owner, u32 size) {
    return NNS_FndAllocFromExpHeapEx((u32 *)owner[1], size, owner[2]);
}

// Frees a block of the owner's heap.
void Allocator_FreeForExpHeap(u32 *owner, u8 *block) {
    NNS_FndFreeToExpHeap((u32 *)owner[1], block);
}

// Reserves size bytes at the owner's heap with its flag (through NNS_FndAllocFromFrmHeapEx).
void *Allocator_AllocForFrmHeap(u32 *owner, u32 size) {
    return NNS_FndAllocFromFrmHeapEx(owner[1], size, owner[2]);
}

// Empty hook (no work).
void Allocator_FreeForFrmHeap(void) {
}

// Reserves size bytes when the heap at the owner has room for them (through NNS_FndAllocFromUnitHeap), otherwise returns 0.
void *Allocator_AllocForUnitHeap(u32 *owner, u32 size) {
    u32 *heap;

    heap = (u32 *)owner[1];
    if (size > ((UnitHeap *)heap)->blockSize) {
        return 0;
    }
    return NNS_FndAllocFromUnitHeap((u32)heap, size);
}

// Resets the owner's heap (through NNS_FndFreeToUnitHeap).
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
