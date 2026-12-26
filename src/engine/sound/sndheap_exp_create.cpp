#include "engine/functions.h"
#include "engine/sound/sndheap_exp.h"

// Initialises an expandable heap over [start, end): the whole area becomes one free block.
void *SndHeap_InitExp(u8 *start, u8 *end, u16 flag) {
    ExpHeap *heap = (ExpHeap *)start;
    ExpHeapInfo *info = &heap->info;
    ExpHeapRegion region;
    ExpHeapBlock *block;

    SndHeap_InitHead(heap, 0x45585048, info + 1, end, flag);
    info->groupId = 0;
    info->feature = 0;
    info->feature = info->feature & ~1;
    region.start = heap->start;
    region.end = heap->end;
    block = SndRangeTree_InitNode(&region, 0x4652);
    info->freeList.head = block;
    info->freeList.tail = block;
    info->usedList.head = 0;
    info->usedList.tail = 0;
    return heap;
}
