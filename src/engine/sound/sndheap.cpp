#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_exp.h"

// Creates a heap over the region [base, base + size) with both ends aligned to 4 bytes. Returns 0 when the region is
// empty or too small for a heap (0x4c bytes at least).
extern "C" void *NNS_FndCreateExpHeapEx(u32 base, u32 size, u16 tag);
void *NNS_FndCreateExpHeapEx(u32 base, u32 size, u16 tag) {
    u32 start;
    u32 end;

    end = size + base;
    start = base + 3;
    end &= ~3;
    start &= ~3;
    if (start > end || end - start < 0x4c) {
        return 0;
    }
    return ExpHeap_Init((u8 *)start, (u8 *)end, tag);
}

// Allocates from the heap: a zero flag takes the block from the low end, a negative flag from the high end (its
// magnitude is passed on). Sizes are rounded up to 4 bytes; a zero size becomes 1 byte.
extern "C" void *NNS_FndAllocFromExpHeapEx(u32 *heap, u32 size, s32 flag);
void *NNS_FndAllocFromExpHeapEx(u32 *heap, u32 size, s32 flag) {
    if (size == 0) {
        size = 1;
    }
    size = (size + 3) & ~3;
    if (flag >= 0) {
        return ExpHeap_AllocLow((ExpHeap *)heap, size, flag);
    }
    return ExpHeap_AllocHigh((ExpHeap *)heap, size, -flag);
}

// Frees a block given its user pointer: the block header is 0x10 bytes before it. The block's bounds are decoded
// and the block goes back to the free list at +0x2c, then merged into the list at +0x24.
extern "C" void NNS_FndFreeToExpHeap(u32 *heap, u8 *block);
void NNS_FndFreeToExpHeap(u32 *heap, u8 *block) {
    ExpHeapBlock *node;
    ExpHeapRegion bounds;

    node = (ExpHeapBlock *)block - 1;
    ExpHeap_GetBlockRegion(&bounds, node);
    ExpHeap_RemoveBlock(&((ExpHeap *)heap)->info.usedList, node);
    ExpHeap_FreeRegion(&((ExpHeap *)heap)->info, &bounds);
}

// Initialises a region through NNSi_FndInitHeapHead (tag 'HMRF'), then sets both ends of the free memory
// to the bounds of the range. Returns the heap.
void *FrameHeap_Init(u32 *heap, u32 a, u16 b) {
    FrameHeap *frame = (FrameHeap *)heap;

    NNSi_FndInitHeapHead(frame, 0x46524d48, frame + 1, (void *)a, b);
    frame->low = frame->start;
    frame->high = frame->end;
    frame->states = NULL;
    return frame;
}

// Takes size bytes from the low end of the heap at alignment align. Returns the block start, or 0 when it does not fit.
// When the flag word before the heap has bit 0 set, the taken bytes are cleared with zeros.
extern "C" void *FrameHeap_AllocLow(u32 *heap, u32 size, u32 align);
void *FrameHeap_AllocLow(u32 *heap, u32 size, u32 align) {
    u32 start;
    u32 next;
    u32 cleared;
    u8 flags;

    start = ((align - 1) + heap[0]) & ~(align - 1);
    next = size + start;
    if (next > heap[1]) {
        return 0;
    }
    cleared = next - heap[0];
    flags = heap[-1] & 0xff;
    if (flags & 1) {
        MIi_CpuClear32(0, (void *)heap[0], cleared);
    }
    heap[0] = next;
    return (void *)start;
}

// Takes size bytes from the high end of the heap at alignment align. Returns the block start, or 0 when it would
// overlap the low end. Clears the taken bytes the same way as FrameHeap_AllocLow.
extern "C" void *FrameHeap_AllocHigh(u32 *heap, u32 size, u32 align);
void *FrameHeap_AllocHigh(u32 *heap, u32 size, u32 align) {
    u32 start;
    u32 cleared;
    u8 flags;

    start = (heap[1] - size) & ~(align - 1);
    if (start < heap[0]) {
        return 0;
    }
    cleared = heap[1] - start;
    flags = heap[-1] & 0xff;
    if (flags & 1) {
        MIi_CpuClear32(0, (void *)start, cleared);
    }
    heap[1] = start;
    return (void *)start;
}
