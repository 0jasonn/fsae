#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_linear_api.h"
#include "engine/sound/sndheap_exp.h"

// Linear heaps (FrameHeap): low is the end of the memory taken from the start, high the begin of what is taken from the end.
extern "C" void *SndHeap_AllocLow(u32 *heap, u32 size, u32 align);
extern "C" void *SndHeap_AllocHigh(u32 *heap, u32 size, u32 align);

// SndHeap_Rewind: moves the low cursor back to the region start and clears the first word of the high chain.
void SndHeap_Rewind(u32 *heap) {
    ((FrameHeap *)heap)->low = ((FrameHeap *)heap)->start;
    ((FrameHeap *)heap)->states = NULL;
}

// SndHeap_ResetHigh: points the prev word of every node in the high chain at the region end, then sets the high cursor to
// the region end.
void SndHeap_ResetHigh(u32 *heap) {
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

// SndHeap_InitLinear: aligns the region [base, base + size) to 4 bytes at both ends and initialises it through
// SndHeap_InitRegion. Returns 0 when the region is empty or smaller than 0x30 bytes.
extern "C" void *SndHeap_InitLinear(u32 base, u32 size, u16 b);
void *SndHeap_InitLinear(u32 base, u32 size, u16 b) {
    u32 start;
    u32 end;

    end = size + base;
    start = base + 3;
    end &= ~3;
    start &= ~3;
    if (start > end || end - start < 0x30) {
        return 0;
    }
    return SndHeap_InitRegion((u32 *)start, end, b);
}

