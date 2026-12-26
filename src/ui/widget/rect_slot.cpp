#include "engine/functions.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/rect_item.h"
#include "engine/heap_vcall.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_slot_api.h"
#include "ui/widget/ui_element.h"

// TODO(headers): this declaration of TocChapter_clear differs from the shared one; see the header restructure report.
extern "C" void TocChapter_clear(void *self);
// TODO(headers): this declaration of UIPanel_init differs from the shared one; see the header restructure report.
extern "C" void *UIPanel_init(void *self);

// rect_slot: functions TocChapterList_allocItems (0x020b8e28), ManualTocPanel_findHitButton (0x020b8e88), TocChapter_getFirstSubPage (0x020b8ef8)
// and ItemsPanel_init (0x020b8f0c), provisional names.

extern u8 itemsPanelVtable[];

// TocChapterList_allocItems(holder, count) (0x020b8e28, provisional name): allocates count items (at least one) from the heap
// of holder, clears each one and returns the array, or NULL when the allocation fails
TocChapter *TocChapterList_allocItems(void *holder, u32 count) {
    TocChapter *items;
    u32 i;
    u32 n;

    n = (count == 0) ? 1 : count;
    items = (TocChapter *)Heap_VirtualAlloc(*(void **)holder, n * 0x18);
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

// ItemsPanel_init(self) (0x020b8f0c, provisional name): UIPanel_init, then the vtable itemsPanelVtable, the offsets
// and flags of the slot (the two -1 halfwords at +0x2a and +0x2c, the byte at +0x3c set to 1). Returns self.
extern "C" void *ItemsPanel_init(ItemsPanel *self);
void *ItemsPanel_init(ItemsPanel *self) {
    UIPanel_init(self);
    *(void **)self = itemsPanelVtable;
    self->textSources = NULL;
    self->itemCount = 0;
    self->firstItem = 0;
    self->rowCount = 0;
    self->page = 0;
    self->pageCount = 0;
    self->selectedIndex = -1;
    self->heldChild = -1;
    self->rows = 0;
    self->scrollY = 0;
    self->scrollTargetY = 0;
    self->enabled = 1;
    return self;
}
