#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_item.h"
#include "ui/widget/tile_file_header.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ui_element.h"
#include "ui/widget/uiobj_create.h"

// The data of the manual's table of contents: TocChapter and TocChapterList (ui/widget/rect_item.h), built from the
// blocks of the 'NTMC' file. The hit search of ManualTocPanel lies in the same ROM range.

extern "C" void TocChapter_release(TocChapter *self, void *holder);

// TocChapter_clear(self) (0x020b89e4, provisional name): all pointers and the count to zero
void TocChapter_clear(TocChapter *self) {
    self->pageName = NULL;
    self->title = NULL;
    self->heading = NULL;
    self->subPageNames = NULL;
    self->subTitles = NULL;
    self->count = 0;
}

// TocChapter_release(self, holder) (0x020b8a04, provisional name): frees both pointer arrays of the item
void TocChapter_release(TocChapter *self, void *holder) {
    TocChapter_freeSubPageNames(holder, self->subPageNames);
    TocChapter_freeSubTitles(holder, self->subTitles);
}

// TocChapter_freeSubTitles(holder, block) (0x020b8a2c, provisional name): frees block when it is not NULL
void TocChapter_freeSubTitles(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

// TocChapter_freeSubPageNames(holder, block) (0x020b8a44, provisional name): the same code as TocChapter_freeSubTitles
void TocChapter_freeSubPageNames(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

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

    array = (void **)NNS_FndAllocFromAllocator(*(void **)holder, (count == 0 ? 1 : count) << 2);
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

    array = (void **)NNS_FndAllocFromAllocator(*(void **)holder, (count == 0 ? 1 : count) << 2);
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

// Makes the list empty without freeing anything and returns it. (Provisional name.)
void *TocChapterList_clear(void *selfv) {
    TocChapterList *self = (TocChapterList *)selfv;

    self->items = NULL;
    self->count = 0;
    return self;
}

extern "C" void TocChapterList_freeItems(void *holder, TocChapter *items, s32 count);
extern "C" void TocChapterList_release(TocChapterList *self, void *holder);
// Frees the chapters of the list.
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
    NNS_FndFreeToAllocator(*(void **)holder, items);
}

extern "C" s32 TocChapterList_parse(TocChapterList *self, void *result, s32 value);
// Looks up the 'ntmc' file name of source and parses it into the list. Returns 0 when it is missing or not valid.
s32 TocChapterList_load(TocChapterList *self, const char *name, ResourceAccessor *source, void *holder) {
    s32 result;

    result = (s32)source->find(0x6e746d63, name);
    if (result == 0) {
        return 0;
    }
    return TocChapterList_parse(self, (void *)result, (s32)holder);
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

// TocChapterList_allocItems(holder, count) (0x020b8e28, provisional name): allocates count items (at least one) from the heap
// of holder, clears each one and returns the array, or NULL when the allocation fails
TocChapter *TocChapterList_allocItems(void *holder, u32 count) {
    TocChapter *items;
    u32 i;
    u32 n;

    n = (count == 0) ? 1 : count;
    items = (TocChapter *)NNS_FndAllocFromAllocator(*(void **)holder, n * 0x18);
    if (items == NULL) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        TocChapter *item = &items[i];
        if (item != NULL) {
            TocChapter_clear(item);
        }
    }
    return items;
}

// ManualTocPanel_findHitButton(items, count, pos) (0x020b8e88, provisional name): index of the first item that UIElement_hitTest
// accepts at pos, or -1 when none does (the same code as ScrollButton_findHit)
s32 ManualTocPanel_findHitButton(void **items, s32 count, s16 *pos) {
    s16 point[2];
    s16 i;

    for (i = 0; i < count; i++) {
        point[0] = pos[0];
        point[1] = pos[1];
        if (UIElement_hitTest(items[i], point) != FALSE) {
            return i;
        }
    }
    return -1;
}

// TocChapter_getFirstSubPage(self) (0x020b8ef8, provisional name): index of the first page of a chapter: -1, the page of the chapter
// itself, when it has one, otherwise 0, the first sub page
extern "C" s32 TocChapter_getFirstSubPage(TocChapter *self);
s32 TocChapter_getFirstSubPage(TocChapter *self) {
    s32 status = 0;
    if (self->pageName != NULL) {
        status = -1;
    }
    return status;
}
