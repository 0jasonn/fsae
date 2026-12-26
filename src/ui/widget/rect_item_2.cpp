#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_item.h"
#include "ui/widget/tile_file_header.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ui_element.h"

// rect_item_2: functions TocChapter_init (0x020b8a5c), TocChapter_allocSubTitles (0x020b8b68), TocChapter_allocSubPageNames (0x020b8bb4), TocChapterList_clear
// (0x020b8c00), TocChapterList_release (0x020b8c10), TocChapterList_freeItems (0x020b8c2c) TocChapterList_load (0x020b8c78) and
// TocChapterList_parse (0x020b8cbc).

extern "C" void TocChapter_release(TocChapter *self, void *holder);

static inline void *ChunkString(const TextChunk *chunk, s32 index) {
    return (u8 *)chunk->offsets + chunk->offsets[index];
}

// TocChapter_init(item, record, names, texts, holder) (0x020b8a5c, provisional name): builds an item from its page record: the three header strings and the name and text pointers of its entries
void TocChapter_init(TocChapter *item, TextItemRecord *record, const TextChunk *names, const TextChunk *texts,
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
    item->subPageNames = TocChapter_allocSubPageNames(holder, item->count);
    item->subTitles = TocChapter_allocSubTitles(holder, item->count);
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

// TocChapter_allocSubTitles(holder, count) (0x020b8b68, provisional name): allocates count pointers (at least one) from
// the heap of holder and clears them. Returns NULL when the allocation fails.
void **TocChapter_allocSubTitles(void *holder, s32 count) {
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

// TocChapter_allocSubPageNames(holder, count) (0x020b8bb4, provisional name): the same code as TocChapter_allocSubTitles
void **TocChapter_allocSubPageNames(void *holder, s32 count) {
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

// TocChapterList_clear(self) (0x020b8c00, provisional name)
extern "C" void TocChapterList_clear(TocChapterList *self);
void TocChapterList_clear(TocChapterList *self) {
    self->items = NULL;
    self->count = 0;
}

// TocChapterList_release(self, holder) (0x020b8c10, provisional name): frees the items of the span (tail call)
extern "C" void TocChapterList_freeItems(void *holder, TocChapter *items, s32 count);
extern "C" void TocChapterList_release(TocChapterList *self, void *holder);
void TocChapterList_release(TocChapterList *self, void *holder) {
    TocChapterList_freeItems(holder, self->items, self->count);
}

// TocChapterList_freeItems(holder, items, count) (0x020b8c2c, provisional name): releases the blocks of each item, then the
// array itself. Does nothing when items is NULL.
void TocChapterList_freeItems(void *holder, TocChapter *items, s32 count) {
    u32 i;

    if (items == NULL) {
        return;
    }
    for (i = 0; i < (u32)count; i++) {
        TocChapter_release(&items[i], holder);
    }
    Heap_VirtualFree(*(void **)holder, items);
}

// TocChapterList_load(self, arg, obj, value) (0x020b8c78, provisional name): calls slot 3 of obj with the tag
// 'cmtn' and arg, and when that returns a value, forwards it to TocChapterList_parse with value
extern "C" s32 TocChapterList_parse(TocChapterList *self, void *result, s32 value);
extern "C" s32 TocChapterList_load(TocChapterList *self, void *arg, void *obj, s32 value);
s32 TocChapterList_load(TocChapterList *self, void *arg, void *obj, s32 value) {
    s32 result;

    result = ((s32 (*)(void *, s32, void *))(((void **)(*(void **)obj))[3]))(obj, 0x6e746d63, arg);
    if (result == 0) {
        return 0;
    }
    return TocChapterList_parse(self, (void *)result, value);
}

static inline u32 BlockTag(const s8 *tag) {
    return (tag[0] << 24) | (tag[1] << 16) | (tag[2] << 8) | tag[3];
}

// TocChapterList_parse(self, result, holder) (0x020b8cbc, provisional name): builds the items of the span from the blocks of its 'NTMC' file
// (version 2.0): the item names ('nap1'), the texts ('txp1') and one page record per item ('mtc1')
s32 TocChapterList_parse(TocChapterList *self, void *result, s32 holder) {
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
            self->items = TocChapterList_allocItems((void *)holder, self->count);
            for (j = 0; j < self->count; j++) {
                TocChapter_init(&self->items[j], &((TextItemRecord *)block->offsets)[j], names, texts, (void *)holder);
            }
            break;
        }
        }
        block = (TextChunk *)((u8 *)block + block->size);
    }
    return 1;
}
