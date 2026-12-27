#ifndef ENGINE_SOUND_SNDHEAP_EXP_H
#define ENGINE_SOUND_SNDHEAP_EXP_H

#include "types.h"
#include "engine/sound/sndlink.h"

// Header of a block of the expandable heap: signature 'FR' (free) or 'UD' (used), the attribute halfword (group id,
// alignment padding, allocation direction), size of the payload and the list links.
typedef struct ExpHeapBlock {
    u16 signature;
    u16 attribute; // group id (bits 0-7), alignment padding (bits 8-14), allocation direction (bit 15)
    u32 size;
    struct ExpHeapBlock *prev;
    struct ExpHeapBlock *next;
} ExpHeapBlock;

typedef struct ExpHeapBlockList {
    ExpHeapBlock *head;
    ExpHeapBlock *tail;
} ExpHeapBlockList;

typedef struct ExpHeapRegion {
    u8 *start;
    u8 *end;
} ExpHeapRegion;

// Bookkeeping of the expandable heap, at +0x24 of the heap head.
typedef struct ExpHeapInfo {
    ExpHeapBlockList freeList;
    ExpHeapBlockList usedList;
    u16 groupId;
    u16 feature;
} ExpHeapInfo;

// Heap of any kind: the head (SndHeap_InitHead) and the bookkeeping of the expandable heap
typedef struct ExpHeap {
    u32 signature;
    SndLink link;       // 0x04: in the child list of the heap that contains this one
    SndList childList;  // 0x0c: heaps inside this one
    u8 *start;
    u8 *end;
    u32 attribute;
    ExpHeapInfo info;
} ExpHeap;

// State of a frame heap that can be restored (SndHeap_ResetHigh moves the high end of all of them)
typedef struct FrameHeapState {
    u32 unk_00;
    u8 *low;                     // 0x04
    u8 *high;                    // 0x08
    struct FrameHeapState *next; // 0x0c
} FrameHeapState;

// Heap that hands out memory from both ends of its range (signature 'FRMH')
typedef struct FrameHeap {
    u32 signature;
    SndLink link;
    SndList childList;
    u8 *start;     // 0x18
    u8 *end;       // 0x1c
    u32 attribute; // 0x20
    u8 *low;       // 0x24: end of the memory taken from the start of the range
    u8 *high;      // 0x28: begin of the memory taken from its end
    FrameHeapState *states; // 0x2c: chain of saved states
} FrameHeap;

// Pool of blocks of one size (SndHeapPool_Alloc)
typedef struct SndHeapPool {
    u32 signature;
    SndLink link;
    SndList childList;
    u8 *start;       // 0x18
    u8 *end;         // 0x1c
    u32 attribute;   // 0x20: bit 0: clear the blocks
    void *freeList;  // 0x24: first free block, each points to the next
    u32 blockSize;   // 0x28
} SndHeapPool;

extern "C" {
// Range nodes (sndrange_nodes.cpp)
void SndRangeTree_DecodeBounds(ExpHeapRegion *out, ExpHeapBlock *block);
ExpHeapBlock *SndRangeTree_UnlinkChild(ExpHeapBlockList *list, ExpHeapBlock *block);
ExpHeapBlock *SndRangeTree_InsertChild(ExpHeapBlockList *list, ExpHeapBlock *block, ExpHeapBlock *prev);
ExpHeapBlock *SndRangeTree_InitNode(ExpHeapRegion *region, u16 signature);
// Sets up the head common to every heap kind (sndrange.cpp)
void SndHeap_InitHead(void *obj, u32 tag, void *start, void *end, u16 flag);
// Expandable heap (sndheap_exp_create.cpp, sndheap_exp_alloc.cpp)
void *SndHeap_InitExp(u8 *start, u8 *end, u16 flag);
void *SndHeap_InitRegion(u32 *heap, u32 a, u16 b);
void *ExpHeap_AllocUsedBlock(ExpHeapInfo *info, ExpHeapBlock *freeBlock, u8 *block, u32 size, u16 direction);
void *ExpHeap_AllocLow(ExpHeap *heap, u32 size, s32 align);
void *ExpHeap_AllocHigh(ExpHeap *heap, u32 size, s32 align);
BOOL ExpHeap_FreeRegion(ExpHeapInfo *info, ExpHeapRegion *region);
}

#endif
