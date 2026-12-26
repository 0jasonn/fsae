#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_obj_view.h"
#include "ui/widget/rect_item.h"
#include "ui/widget/tile_file_header.h"
#include "engine/heap_vcall.h"

// rect_item_2: functions RectItem_init (0x020b8a5c), RectItem_allocPtrArray (0x020b8b68), RectItem_allocPtrArray2 (0x020b8bb4), RectSpan_clear
// (0x020b8c00), RectSpan_freeItems (0x020b8c10), RectItem_freeArray (0x020b8c2c) RectSpan_callAndMore (0x020b8c78) and
// RectSpan_loadItems (0x020b8cbc).

// Span of items: the array and its count (count at +4)
typedef struct RectSpan {
    RectItem *items;   // 0x00
    u16 count;         // 0x04
} RectSpan;

extern "C" void RectItem_releaseBlocks(RectItem *self, void *holder);

static inline void *ChunkString(const TextChunk *chunk, s32 index) {
    return (u8 *)chunk->offsets + chunk->offsets[index];
}

// RectItem_init(item, record, names, texts, holder) (0x020b8a5c, provisional name): builds an item from its page record: the three header strings and the name and text pointers of its entries
void RectItem_init(RectItem *item, TextItemRecord *record, const TextChunk *names, const TextChunk *texts,
                   void *holder) {
    s32 index;
    s32 i;

    item->pageName = record->nameIndex != 0xffff ? ChunkString(names, record->nameIndex) : NULL;
    {
        u16 title = record->titleIndex;
        u16 help = record->helpIndex;
        u16 count = record->count;
        item->count = count;
        item->title = ChunkString(texts, title);
        item->heading = ChunkString(texts, help);
    }
    item->subPageNames = RectItem_allocPtrArray2(holder, item->count);
    item->subTitles = RectItem_allocPtrArray(holder, item->count);
    index = record->firstName;
    for (i = 0; i < item->count; i++) {
        item->subPageNames[i] = ChunkString(names, index);
        index++;
    }
    index = record->firstText;
    for (i = 0; i < item->count; i++) {
        item->subTitles[i] = ChunkString(texts, index);
        index++;
    }
}

// RectItem_allocPtrArray(holder, count) (0x020b8b68, provisional name): allocates count pointers (at least one) from
// the heap of holder and clears them. Returns NULL when the allocation fails.
void **RectItem_allocPtrArray(void *holder, s32 count) {
    void **array;
    void **slot;
    u32 i;

    array = (void **)Heap_VirtualAlloc(*(void **)holder, (count == 0 ? 1 : count) << 2);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            *slot = NULL;
        }
    }
    return array;
}

// RectItem_allocPtrArray2(holder, count) (0x020b8bb4, provisional name): the same code as RectItem_allocPtrArray
void **RectItem_allocPtrArray2(void *holder, s32 count) {
    void **array;
    void **slot;
    u32 i;

    array = (void **)Heap_VirtualAlloc(*(void **)holder, (count == 0 ? 1 : count) << 2);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            *slot = NULL;
        }
    }
    return array;
}

// RectSpan_clear(self) (0x020b8c00, provisional name)
extern "C" void RectSpan_clear(RectSpan *self);
void RectSpan_clear(RectSpan *self) {
    self->items = NULL;
    self->count = 0;
}

// RectSpan_freeItems(self, holder) (0x020b8c10, provisional name): frees the items of the span (tail call)
extern "C" void RectItem_freeArray(void *holder, RectItem *items, s32 count);
extern "C" void RectSpan_freeItems(RectSpan *self, void *holder);
void RectSpan_freeItems(RectSpan *self, void *holder) {
    RectItem_freeArray(holder, self->items, self->count);
}

// RectItem_freeArray(holder, items, count) (0x020b8c2c, provisional name): releases the blocks of each item, then the
// array itself. Does nothing when items is NULL.
void RectItem_freeArray(void *holder, RectItem *items, s32 count) {
    u32 i;

    if (items == NULL) {
        return;
    }
    for (i = 0; i < (u32)count; i++) {
        RectItem_releaseBlocks(&items[i], holder);
    }
    Heap_VirtualFree(*(void **)holder, items);
}

// RectSpan_callAndMore(self, arg, obj, value) (0x020b8c78, provisional name): calls slot 3 of obj with the tag
// 'cmtn' and arg, and when that returns a value, forwards it to RectSpan_loadItems with value
extern "C" s32 RectSpan_loadItems(RectSpan *self, void *result, s32 value);
extern "C" s32 RectSpan_callAndMore(RectSpan *self, void *arg, void *obj, s32 value);
s32 RectSpan_callAndMore(RectSpan *self, void *arg, void *obj, s32 value) {
    s32 result;

    result = ((s32 (*)(void *, s32, void *))(((void **)(*(void **)obj))[3]))(obj, 0x6e746d63, arg);
    if (result == 0) {
        return 0;
    }
    return RectSpan_loadItems(self, (void *)result, value);
}

static inline u32 BlockTag(const s8 *tag) {
    return (tag[0] << 24) | (tag[1] << 16) | (tag[2] << 8) | tag[3];
}

// RectSpan_loadItems(self, result, holder) (0x020b8cbc, provisional name): builds the items of the span from the blocks of its 'NTMC' file
// (version 2.0): the item names ('nap1'), the texts ('txp1') and one page record per item ('mtc1')
s32 RectSpan_loadItems(RectSpan *self, void *result, s32 holder) {
    TextChunk *names;
    NTFileHeader *header;
    s32 i;
    TextChunk *texts;
    TextChunk *block;
    s32 j;

    header = (NTFileHeader *)result;
    if (NTFileHeader_check(header, 0x4e544d43) == FALSE) {
        return 0;
    }
    {
        u16 major = (header->version >> 8) & 0xff;
        u16 minor = header->version & 0xff;
        if (major != 2 || minor != 0) {
            return 0;
        }
    }
    names = NULL;
    texts = NULL;
    block = (TextChunk *)((u8 *)header + header->headerSize);
    for (i = 0; i < header->blockCount; i++) {
        switch (BlockTag((const s8 *)&block->tag)) {
        case 0x74787031:
            texts = block;
            break;
        case 0x6e617031:
            names = block;
            break;
        case 0x6d746331: {
            self->count = block->count;
            self->items = RectItem_allocArray((void *)holder, self->count);
            for (j = 0; j < self->count; j++) {
                RectItem_init(&self->items[j], &((TextItemRecord *)block->offsets)[j], names, texts, (void *)holder);
            }
            break;
        }
        }
        block = (TextChunk *)((u8 *)block + block->size);
    }
    return 1;
}
