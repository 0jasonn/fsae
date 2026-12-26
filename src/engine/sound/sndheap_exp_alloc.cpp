#include "engine/functions.h"
#include "sdk/mi/mi_memory.h"
#include "types.h"
#include "engine/sound/sndheap_exp.h"

static inline void FillAllocMemory(ExpHeap *heap, void *mem, u32 size) {
    if ((u16)(heap->attribute & 0xff) & 1) {
        MIi_CpuClear32(0, mem, size);
    }
}

#pragma opt_propagation off
// ExpHeap_AllocUsedBlock (0x020c22d4, provisional name): cuts size bytes at block out of the free block freeBlock and
// links them into the used list.
void *ExpHeap_AllocUsedBlock(ExpHeapInfo *info, ExpHeapBlock *freeBlock, u8 *block, u32 size, u16 direction) {
    ExpHeapRegion top;
    ExpHeapRegion bottom;
    ExpHeapBlock *prev;
    ExpHeapRegion used;
    ExpHeapBlock *usedBlock;
    u8 *header;

    SndRangeTree_DecodeBounds(&top, freeBlock);
    bottom.end = top.end;
    bottom.start = (u8 *)(size + (u32)block);
    header = block - 0x10;
    top.end = header;
    prev = SndRangeTree_UnlinkChild(&info->freeList, freeBlock);
    if ((u32)(top.end - top.start) < 0x14) {
        top.end = top.start;
    } else {
        prev = SndRangeTree_InsertChild(&info->freeList, SndRangeTree_InitNode(&top, 0x4652), prev);
    }
    if ((u32)(bottom.end - bottom.start) < 0x14) {
        bottom.start = bottom.end;
    } else {
        SndRangeTree_InsertChild(&info->freeList, SndRangeTree_InitNode(&bottom, 0x4652), prev);
    }
    FillAllocMemory((ExpHeap *)((u8 *)info - 0x24), top.end, bottom.start - top.end);
    used.start = header;
    used.end = bottom.start;
    usedBlock = SndRangeTree_InitNode(&used, 0x5544);
    {
        u32 attr;
        u16 offset;
        int gid;

        attr = usedBlock->attribute;
        attr = (attr & ~0x8000) | ((direction & 1) << 15);
        usedBlock->attribute = attr;
        offset = (u8 *)usedBlock - top.end;
        attr &= ~0x7f00;
        usedBlock->attribute = attr;
        attr = usedBlock->attribute | ((offset & 0x7f) << 8);
        usedBlock->attribute = attr;
        gid = (u8)info->groupId;
        usedBlock->attribute = (attr & ~0xff) | (gid & 0xff);
    }
    SndRangeTree_InsertChild(&info->usedList, usedBlock, info->usedList.tail);
    return block;
}
#pragma opt_propagation reset

// Allocates from the low end: takes the best (or first) free block that fits size after aligning its payload.
void *ExpHeap_AllocLow(ExpHeap *heap, u32 size, s32 align) {
    ExpHeapBlock *block;
    BOOL firstFit = (u16)(heap->info.feature & 1) == 0;
    ExpHeapBlock *found = 0;
    u32 foundSize = 0xffffffff;
    u8 *foundMem = 0;

    for (block = heap->info.freeList.head; block != 0; block = block->next) {
        u8 *mem = (u8 *)block + 0x10;
        u8 *aligned = (u8 *)(((align - 1) + (u32)mem) & ~(align - 1));
        u32 offset = aligned - mem;

        if (block->size >= size + offset && foundSize > block->size) {
            found = block;
            foundSize = block->size;
            foundMem = aligned;
            if (firstFit || foundSize == size) {
                break;
            }
        }
    }
    if (found == 0) {
        return 0;
    }
    return ExpHeap_AllocUsedBlock(&heap->info, found, foundMem, size, 0);
}

// Allocates from the high end, scanning the free list from the tail.
void *ExpHeap_AllocHigh(ExpHeap *heap, u32 size, s32 align) {
    ExpHeapBlock *block;
    BOOL firstFit = (u16)(heap->info.feature & 1) == 0;
    ExpHeapBlock *found = 0;
    u32 foundSize = 0xffffffff;
    u8 *foundMem = 0;

    for (block = heap->info.freeList.tail; block != 0; block = block->prev) {
        u8 *mem = (u8 *)block + 0x10;
        u8 *memEnd = (u8 *)(block->size + (u32)mem);
        u8 *aligned = (u8 *)((u32)(memEnd - size) & ~(align - 1));

        if ((s32)(aligned - mem) >= 0 && foundSize > block->size) {
            found = block;
            foundSize = block->size;
            foundMem = aligned;
            if (firstFit || foundSize == size) {
                break;
            }
        }
    }
    if (found == 0) {
        return 0;
    }
    return ExpHeap_AllocUsedBlock(&heap->info, found, foundMem, size, 1);
}

// The address just past a block's payload.
static inline u8 *GetBlockEnd(ExpHeapBlock *block) {
    return (u8 *)(block->size + (u32)(block + 1));
}

// Finds the last free block below the region; a free block starting at the region's end is absorbed into freeRegion.
static inline ExpHeapBlock *FindPrevFree(ExpHeapInfo *info, const ExpHeapRegion *region, ExpHeapRegion *freeRegion) {
    ExpHeapBlock *prevFree = 0;
    ExpHeapBlock *block;

    for (block = info->freeList.head; block != 0; block = block->next) {
        if ((u8 *)block < region->start) {
            prevFree = block;
            continue;
        }
        if ((u8 *)block == region->end) {
            freeRegion->end = GetBlockEnd(block);
            SndRangeTree_UnlinkChild(&info->freeList, block);
        }
        break;
    }
    return prevFree;
}

// Returns a region to the free list, merging it with the adjacent free blocks.
BOOL ExpHeap_FreeRegion(ExpHeapInfo *info, ExpHeapRegion *region) {
    ExpHeapRegion freeRegion = *region;
    ExpHeapBlock *prevFree;

    prevFree = FindPrevFree(info, region, &freeRegion);
    if (prevFree != 0 && GetBlockEnd(prevFree) == region->start) {
        freeRegion.start = (u8 *)prevFree;
        prevFree = SndRangeTree_UnlinkChild(&info->freeList, prevFree);
    }
    if ((u32)(freeRegion.end - freeRegion.start) < 0x10) {
        return FALSE;
    }
    SndRangeTree_InsertChild(&info->freeList, SndRangeTree_InitNode(&freeRegion, 0x4652), prevFree);
    return TRUE;
}
