#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_linear_api.h"
#include "engine/sound/sndheap_exp.h"
#include "ui/widget/menu.h"

// The frame heap and the unit heap of the NITRO-System foundation library (NNS_Fnd); the sound heap is built on the
// frame heap. A frame heap (FrameHeap) takes memory from both ends: low is the end of what is taken from the start,
// high the begin of what is taken from the end.

extern "C" void *FrameHeap_AllocLow(u32 *heap, u32 size, u32 align);
extern "C" void *FrameHeap_AllocHigh(u32 *heap, u32 size, u32 align);

// FrameHeap_FreeLow (0x020c2838, provisional name): frees what was taken from the low end, and forgets the saved
// states.
void FrameHeap_FreeLow(u32 *heap) {
    ((FrameHeap *)heap)->low = ((FrameHeap *)heap)->start;
    ((FrameHeap *)heap)->states = NULL;
}

// FrameHeap_FreeHigh (0x020c284c, provisional name): frees what was taken from the high end, in the saved states too.
void FrameHeap_FreeHigh(u32 *heap) {
    FrameHeapState *node;

    node = ((FrameHeap *)heap)->states;
    if (node != 0) {
        do {
            node->high = ((FrameHeap *)heap)->end;
            node = node->next;
        } while (node != 0);
    }
    ((FrameHeap *)heap)->high = ((FrameHeap *)heap)->end;
}

// NNS_FndCreateFrmHeapEx: aligns the region [base, base + size) to 4 bytes at both ends and initialises it through
// FrameHeap_Init. Returns 0 when the region is empty or smaller than 0x30 bytes.
extern "C" void *NNS_FndCreateFrmHeapEx(u32 base, u32 size, u16 b);
void *NNS_FndCreateFrmHeapEx(u32 base, u32 size, u16 b) {
    u32 start;
    u32 end;

    end = size + base;
    start = base + 3;
    end &= ~3;
    start &= ~3;
    if (start > end || end - start < 0x30) {
        return 0;
    }
    return FrameHeap_Init((u32 *)start, end, b);
}

// NNS_FndDestroyFrmHeap (0x020c28b0): takes the heap out of the heap list. The sound heap code calls it with one
// argument; the four arguments are only passed on because the original is a tail call.
extern "C" void NNS_FndDestroyFrmHeap(s32 a, s32 b, s32 c, s32 d);
void NNS_FndDestroyFrmHeap(s32 a, s32 b, s32 c, s32 d) {
    NNSi_FndFinalizeHeap(a, b, c, d);
}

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

// NNS_FndFreeToFrmHeap (0x020c28f0): frees everything taken from the low end (bit 0 of flags) and from the high end
// (bit 1).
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

// NNS_FndAllocFromUnitHeap (0x020c2934): takes a free block, or 0 when there is none. The block is cleared when
// attribute bit 0 of the heap is set.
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

// NNS_FndFreeToUnitHeap (0x020c2974): puts a block back in front of the free list.
extern "C" void NNS_FndFreeToUnitHeap(u32 *heap, void *block);
void NNS_FndFreeToUnitHeap(u32 *heap, void *block) {
    *(void **)block = ((UnitHeap *)heap)->freeList;
    ((UnitHeap *)heap)->freeList = block;
}
