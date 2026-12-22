#include "engine/functions.h"
#include "engine/sound/sndheap_exp.h"

// Allocates from the low end: takes the best (or first) free block that fits size after aligning its payload.
void *func_020c2440(ExpHeap *heap, u32 size, s32 align) {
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
    return func_020c22d4(&heap->info, found, foundMem, size, 0);
}

// Allocates from the high end, scanning the free list from the tail.
void *func_020c24f4(ExpHeap *heap, u32 size, s32 align) {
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
    return func_020c22d4(&heap->info, found, foundMem, size, 1);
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
BOOL func_020c25a4(ExpHeapInfo *info, ExpHeapRegion *region) {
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
