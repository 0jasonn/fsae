#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_exp.h"

// Creates a heap over the region [base, base + size) with both ends aligned to 4 bytes. Returns 0 when the region is
// empty or too small for a heap (0x4c bytes at least).
extern "C" void *SndHeap_Create(u32 base, u32 size, s32 tag);
void *SndHeap_Create(u32 base, u32 size, s32 tag) {
    u32 start;
    u32 end;

    end = size + base;
    start = base + 3;
    end &= ~3;
    start &= ~3;
    if (start > end || end - start < 0x4c) {
        return 0;
    }
    return func_020c2264((u8 *)start, (u8 *)end, tag);
}

// Allocates from the heap: a zero flag takes the block from the low end, a negative flag from the high end (its
// magnitude is passed on). Sizes are rounded up to 4 bytes; a zero size becomes 1 byte.
extern "C" void *SndHeap_Allocate(u32 *heap, u32 size, s32 flag);
void *SndHeap_Allocate(u32 *heap, u32 size, s32 flag) {
    if (size == 0) {
        size = 1;
    }
    size = (size + 3) & ~3;
    if (flag >= 0) {
        return func_020c2440((ExpHeap *)heap, size, flag);
    }
    return func_020c24f4((ExpHeap *)heap, size, -flag);
}

// Frees a block given its user pointer: the block header is 0x10 bytes before it. The block's bounds are decoded
// and the block goes back to the free list at +0x2c, then merged into the list at +0x24.
extern "C" void SndHeap_Free(u32 *heap, u8 *block);
void SndHeap_Free(u32 *heap, u8 *block) {
    ExpHeapBlock *node;
    ExpHeapRegion bounds;

    node = (ExpHeapBlock *)block - 1;
    SndRangeTree_DecodeBounds(&bounds, node);
    SndRangeTree_UnlinkChild(&((ExpHeap *)heap)->info.usedList, node);
    func_020c25a4(&((ExpHeap *)heap)->info, &bounds);
}

// Initialises a region through func_020c2120 (tag 'HMRF'), then copies the bounds at +0x18 and +0x1c into the words at
// +0x24 and +0x28 and clears the word at +0x2c. Returns the heap.
extern "C" void *SndHeap_InitRegion(u32 *heap, u32 a, u32 b);
void *SndHeap_InitRegion(u32 *heap, u32 a, u32 b) {
    func_020c2120(heap, 0x46524d48, (u8 *)heap + 0x30, (void *)a, b);
    heap[9] = heap[6];
    heap[10] = heap[7];
    heap[11] = 0;
    return heap;
}

// Takes size bytes from the low end of the heap at alignment align. Returns the block start, or 0 when it does not fit.
// When the flag word before the heap has bit 0 set, the taken bytes are cleared with zeros.
extern "C" void *SndHeap_AllocLow(u32 *heap, u32 size, u32 align);
void *SndHeap_AllocLow(u32 *heap, u32 size, u32 align) {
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
        OSi_CpuClear32(0, (void *)heap[0], cleared);
    }
    heap[0] = next;
    return (void *)start;
}

// Takes size bytes from the high end of the heap at alignment align. Returns the block start, or 0 when it would
// overlap the low end. Clears the taken bytes the same way as SndHeap_AllocLow.
extern "C" void *SndHeap_AllocHigh(u32 *heap, u32 size, u32 align);
void *SndHeap_AllocHigh(u32 *heap, u32 size, u32 align) {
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
        OSi_CpuClear32(0, (void *)start, cleared);
    }
    heap[1] = start;
    return (void *)start;
}
