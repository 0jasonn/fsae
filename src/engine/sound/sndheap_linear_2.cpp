#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_linear_api.h"
#include "engine/sound/sndheap_exp.h"

extern "C" void *SndHeap_AllocLow(u32 *heap, u32 size, u32 align);
extern "C" void *SndHeap_AllocHigh(u32 *heap, u32 size, u32 align);

// SndHeap_ReserveLinear: reserves size bytes from the linear heap (a zero size becomes 1 byte, the size is rounded up to 4).
// A flag of zero or more takes the block from the low cursor with that alignment, a negative flag from the high cursor.
extern "C" void *SndHeap_ReserveLinear(u32 *heap, u32 size, s32 flag);
void *SndHeap_ReserveLinear(u32 *heap, u32 size, s32 flag) {
    if (size == 0) {
        size = 1;
    }
    size = (size + 3) & ~3;
    if (flag >= 0) {
        return SndHeap_AllocLow((u32 *)&((FrameHeap *)heap)->low, size, flag);
    }
    return SndHeap_AllocHigh((u32 *)&((FrameHeap *)heap)->low, size, -flag);
}

// SndHeap_ResetFlags: bit 0 of flags rewinds the low cursor, bit 1 resets the high cursor.
void SndHeap_ResetFlags(u32 *heap, u32 flags) {
    if (flags & 1) {
        SndHeap_Rewind(heap);
    }
    if (flags & 2) {
        SndHeap_ResetHigh(heap);
    }
}

// SndHeapPool_Pop: takes the first block of a free list whose next word is at +0; returns the block or 0.
void *SndHeapPool_Pop(void **head) {
    void *block;

    block = *head;
    if (block != 0) {
        *head = *(void **)block;
    }
    return block;
}

// SndHeapPool_Alloc: pops a block from the pool at heap+0x24. When the flag word has bit 0 set the block is cleared with
// zeros over the pool block size (heap+0x28).
extern "C" void *SndHeapPool_Alloc(u32 *heap);
void *SndHeapPool_Alloc(u32 *heap) {
    void *block;
    u32 blockSize;

    block = SndHeapPool_Pop(&((SndHeapPool *)heap)->freeList);
    if (block != 0) {
        blockSize = ((SndHeapPool *)heap)->blockSize;
        if ((u8)((SndHeapPool *)heap)->attribute & 1) {
            MIi_CpuClear32(0, block, blockSize);
        }
    }
    return block;
}

// SndHeapPool_Push: links block at the front of the pool at heap+0x24.
extern "C" void SndHeapPool_Push(u32 *heap, void *block);
void SndHeapPool_Push(u32 *heap, void *block) {
    *(void **)block = ((SndHeapPool *)heap)->freeList;
    ((SndHeapPool *)heap)->freeList = block;
}
