#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_linear_api.h"
#include "engine/sound/sndheap_exp.h"

// Linear heaps (FrameHeap): low is the end of the memory taken from the start, high the begin of what is taken from the end.
extern "C" void *FrameHeap_AllocLow(u32 *heap, u32 size, u32 align);
extern "C" void *FrameHeap_AllocHigh(u32 *heap, u32 size, u32 align);

// FrameHeap_FreeLow: moves the low cursor back to the region start and clears the first word of the high chain.
void FrameHeap_FreeLow(u32 *heap) {
    ((FrameHeap *)heap)->low = ((FrameHeap *)heap)->start;
    ((FrameHeap *)heap)->states = NULL;
}

// FrameHeap_FreeHigh: points the prev word of every node in the high chain at the region end, then sets the high cursor to
// the region end.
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

