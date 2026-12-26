#ifndef UI_WIDGET_RECT_ITEM_H
#define UI_WIDGET_RECT_ITEM_H

#include "engine/entity.h"

// One chapter of the manual (stride 0x18), made from a page record of the 'mtc1' chunk
typedef struct TocChapter {
    void *pageName;      // 0x00: page of the chapter itself, NULL when it only has sub pages
    void *title;      // 0x04: text, the first u16 is 0 when it is empty
    void *heading;      // 0x08
    void **subPageNames;   // 0x0c: pointer array, freed by TocChapter_release
    void **subTitles;   // 0x10: pointer array, freed by TocChapter_release
    u16 count;        // 0x14: number of sub pages
} TocChapter;

extern "C" {
TocChapter *TocChapterList_allocItems(void *holder, u32 count);
void **TocChapter_allocSubTitles(void *holder, s32 count);
void **TocChapter_allocSubPageNames(void *holder, s32 count);
void TocChapter_freeSubTitles(void *holder, void *block);
void TocChapter_freeSubPageNames(void *holder, void *block);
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

extern "C" void TocChapter_init(TocChapter *item, TextItemRecord *record, const TextChunk *names, const TextChunk *texts,
                              void *holder);

extern "C" void TocChapter_clear(TocChapter *self);

#endif
