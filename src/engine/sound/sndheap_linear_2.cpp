#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_linear_api.h"
#include "engine/sound/sndheap_exp.h"

extern "C" void *FrameHeap_AllocLow(u32 *heap, u32 size, u32 align);
extern "C" void *FrameHeap_AllocHigh(u32 *heap, u32 size, u32 align);

// NNS_FndAllocFromFrmHeapEx: reserves size bytes from the linear heap (a zero size becomes 1 byte, the size is rounded up to 4).
// A flag of zero or more takes the block from the low cursor with that alignment, a negative flag from the high cursor.
extern "C" void *NNS_FndAllocFromFrmHeapEx(u32 *heap, u32 size, s32 flag);
void *NNS_FndAllocFromFrmHeapEx(u32 *heap, u32 size, s32 flag) {
    if (size == 0) {
        size = 1;
    }
    size = (size + 3) & ~3;
    if (flag >= 0) {
        return FrameHeap_AllocLow((u32 *)&((FrameHeap *)heap)->low, size, flag);
    }
    return FrameHeap_AllocHigh((u32 *)&((FrameHeap *)heap)->low, size, -flag);
}

// NNS_FndFreeToFrmHeap: bit 0 of flags rewinds the low cursor, bit 1 resets the high cursor.
void NNS_FndFreeToFrmHeap(u32 *heap, u32 flags) {
    if (flags & 1) {
        FrameHeap_FreeLow(heap);
    }
    if (flags & 2) {
        FrameHeap_FreeHigh(heap);
    }
}

// UnitHeap_PopBlock: takes the first block of a free list whose next word is at +0; returns the block or 0.
void *UnitHeap_PopBlock(void **head) {
    void *block;

    block = *head;
    if (block != 0) {
        *head = *(void **)block;
    }
    return block;
}

// NNS_FndAllocFromUnitHeap: pops a block from the pool at heap+0x24. When the flag word has bit 0 set the block is cleared with
// zeros over the pool block size (heap+0x28).
extern "C" void *NNS_FndAllocFromUnitHeap(u32 *heap);
void *NNS_FndAllocFromUnitHeap(u32 *heap) {
    void *block;
    u32 blockSize;

    block = UnitHeap_PopBlock(&((UnitHeap *)heap)->freeList);
    if (block != 0) {
        blockSize = ((UnitHeap *)heap)->blockSize;
        if ((u8)((UnitHeap *)heap)->attribute & 1) {
            MIi_CpuClear32(0, block, blockSize);
        }
    }
    return block;
}

// NNS_FndFreeToUnitHeap: links block at the front of the pool at heap+0x24.
extern "C" void NNS_FndFreeToUnitHeap(u32 *heap, void *block);
void NNS_FndFreeToUnitHeap(u32 *heap, void *block) {
    *(void **)block = ((UnitHeap *)heap)->freeList;
    ((UnitHeap *)heap)->freeList = block;
}
