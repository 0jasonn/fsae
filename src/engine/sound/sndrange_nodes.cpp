#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndheap_exp.h"

extern "C" void LinkList_Remove(void *list, void *node);
extern "C" void *SndRangeTree_ParentList(u8 *node);

// Removes a node from the child list that holds it (the list is found through the node's range tree position).
extern "C" void SndRangeTree_Remove(u8 *node);
void SndRangeTree_Remove(u8 *node) {
    LinkList_Remove(SndRangeTree_ParentList(node), node);
}

// Reads the region covered by a block: from the block minus its alignment padding to the end of its payload.
void SndRangeTree_DecodeBounds(ExpHeapRegion *out, ExpHeapBlock *block) {
    u16 offset;
    u32 base;

    offset = (block->attribute >> 8) & 0x7f;
    base = (u32)(block + 1);
    out->start = (u8 *)block - offset;
    out->end = (u8 *)(block->size + base);
}

// Unlinks a block from a list. Returns the previous block.
ExpHeapBlock *SndRangeTree_UnlinkChild(ExpHeapBlockList *list, ExpHeapBlock *block) {
    ExpHeapBlock *prev;
    ExpHeapBlock *next;

    prev = block->prev;
    next = block->next;
    if (prev != 0) {
        prev->next = next;
    } else {
        list->head = next;
    }
    if (next != 0) {
        next->prev = prev;
    } else {
        list->tail = prev;
    }
    return prev;
}

// Links a block after prev in the list (at the head when prev is null). Returns the block.
ExpHeapBlock *SndRangeTree_InsertChild(ExpHeapBlockList *list, ExpHeapBlock *block, ExpHeapBlock *prev) {
    ExpHeapBlock *next;

    block->prev = prev;
    if (prev != 0) {
        next = prev->next;
        prev->next = block;
    } else {
        next = list->head;
        list->head = block;
    }
    block->next = next;
    if (next != 0) {
        next->prev = block;
    } else {
        list->tail = block;
    }
    return block;
}

// Initialises a block that covers the region, with the given signature and no links. Returns the block.
ExpHeapBlock *SndRangeTree_InitNode(ExpHeapRegion *region, u16 signature) {
    ExpHeapBlock *block;
    u8 *end;

    block = (ExpHeapBlock *)region->start;
    end = region->end;
    block->signature = signature;
    block->attribute = 0;
    block->size = end - (u8 *)(block + 1);
    block->prev = 0;
    block->next = 0;
    return block;
}
