#ifndef ENGINE_SOUND_SNDHEAP_EXP_H
#define ENGINE_SOUND_SNDHEAP_EXP_H

#include "types.h"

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

typedef struct ExpHeap {
    u32 signature;
    u8 unk_04[0x18 - 0x04];
    u8 *start;
    u8 *end;
    u32 attribute;
    ExpHeapInfo info;
} ExpHeap;

extern "C" {
// Range nodes (sndrange_nodes.cpp)
void SndRangeTree_DecodeBounds(ExpHeapRegion *out, ExpHeapBlock *block);
ExpHeapBlock *SndRangeTree_UnlinkChild(ExpHeapBlockList *list, ExpHeapBlock *block);
ExpHeapBlock *SndRangeTree_InsertChild(ExpHeapBlockList *list, ExpHeapBlock *block, ExpHeapBlock *prev);
ExpHeapBlock *SndRangeTree_InitNode(ExpHeapRegion *region, u16 signature);
// Sets up the head common to every heap kind (sndrange.cpp)
void SndHeap_InitHead(void *obj, u32 tag, void *start, void *end, u16 flag);
// Expandable heap (sndheap_exp_create.cpp, sndheap_exp_alloc.cpp); func_020c22d4 is not decompiled yet
void *func_020c2264(u8 *start, u8 *end, u16 flag);
void *SndHeap_InitRegion(u32 *heap, u32 a, u16 b);
void *func_020c22d4(ExpHeapInfo *info, ExpHeapBlock *freeBlock, u8 *block, u32 size, u16 direction);
void *func_020c2440(ExpHeap *heap, u32 size, s32 align);
void *func_020c24f4(ExpHeap *heap, u32 size, s32 align);
BOOL func_020c25a4(ExpHeapInfo *info, ExpHeapRegion *region);
}

#endif
