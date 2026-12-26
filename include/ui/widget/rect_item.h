#ifndef UI_WIDGET_RECT_ITEM_H
#define UI_WIDGET_RECT_ITEM_H

#include "engine/entity.h"

// Item of a RectObjPair group (stride 0x18): three pointers, two heap blocks and a count
typedef struct RectItem {
    void *pageName;      // 0x00
    void *title;      // 0x04
    void *heading;      // 0x08
    void **subPageNames;   // 0x0c: pointer array, freed by RectItem_releaseBlocks
    void **subTitles;   // 0x10: pointer array, freed by RectItem_releaseBlocks
    u16 count;        // 0x14
} RectItem;

extern "C" {
RectItem *RectItem_allocArray(void *holder, u32 count);
void **RectItem_allocPtrArray(void *holder, s32 count);
void **RectItem_allocPtrArray2(void *holder, s32 count);
void RectItem_freeBlock(void *holder, void *block);
void RectItem_freeBlock2(void *holder, void *block);
}

// A string table chunk of the menu text resource ('nap1' item names, 'txp1' texts): the strings are found through the
// offsets, which count from the start of the offset table
typedef struct TextChunk {
    u32 tag;
    u32 size;
    u16 count;
    u16 pad;
    u32 offsets[1];    // 0x0c
} TextChunk;

// One page record of the 'mtc1' chunk
typedef struct TextItemRecord {
    u16 nameIndex;     // 0x00: 0xffff for none
    u16 titleIndex;    // 0x02
    u16 helpIndex;     // 0x04
    u16 count;         // 0x06
    u16 firstName;     // 0x08
    u16 firstText;     // 0x0a
} TextItemRecord;

extern "C" void RectItem_init(RectItem *item, TextItemRecord *record, const TextChunk *names, const TextChunk *texts,
                              void *holder);

#endif
