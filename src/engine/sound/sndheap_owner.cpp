#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_owner_api.h"
#include "sdk/os/os_arena.h"
#include "engine/sound/sndheap_exp.h"

extern "C" {
void *SndHeap_Allocate(u32 *heap, u32 size, s32 flag);
void SndHeap_Free(u32 *heap, u8 *block);
void *SndHeap_ReserveLinear(u32 heap, u32 size, u32 flag);
void *SndHeapPool_Alloc(u32 heap, u32 size);
void *SndHeapPool_Push(u32 heap);
}

// The owner keeps the heap at +4 and an allocation flag at +8 (for the OS heap calls: the heap id at +4 and the arena
// at +8) (the owner itself is passed in r0).
// Allocates from the owner's heap with its flag.
void *SndHeapOwner_Allocate(u32 *owner, u32 size) {
    return SndHeap_Allocate((u32 *)owner[1], size, owner[2]);
}

// Frees a block of the owner's heap.
void SndHeapOwner_Free(u32 *owner, u8 *block) {
    SndHeap_Free((u32 *)owner[1], block);
}

// Reserves size bytes at the owner's heap with its flag (through SndHeap_ReserveLinear).
void *SndHeapOwner_Reserve(u32 *owner, u32 size) {
    return SndHeap_ReserveLinear(owner[1], size, owner[2]);
}

// Empty hook (no work).
void SndHeapOwner_NoOp(void) {
}

// Reserves size bytes when the heap at the owner has room for them (through SndHeapPool_Alloc), otherwise returns 0.
void *SndHeapOwner_TryReserve(u32 *owner, u32 size) {
    u32 *heap;

    heap = (u32 *)owner[1];
    if (size > ((SndHeapPool *)heap)->blockSize) {
        return 0;
    }
    return SndHeapPool_Alloc((u32)heap, size);
}

// Resets the owner's heap (through SndHeapPool_Push).
void *SndHeapOwner_Reset(u32 *owner) {
    return SndHeapPool_Push(owner[1]);
}

// Allocates from the operating system heap of the owner (OS_AllocFromHeap).
void *SndHeapOwner_AllocFromHeap(u32 *owner, u32 size) {
    return OS_AllocFromHeap(owner[2], owner[1], size);
}

// Returns a block to the operating system heap of the owner (OS_FreeToHeap).
void SndHeapOwner_FreeToHeap(u32 *owner, u32 block) {
    OS_FreeToHeap(owner[2], owner[1], (void *)block);
}
