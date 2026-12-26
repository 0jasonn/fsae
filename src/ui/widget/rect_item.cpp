#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_item.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ui_element.h"

// rect_item: functions ScrollIndicator_setHeight (0x020b88dc), ScrollIndicator_setScroll (0x020b895c),
// ScrollIndicator_updateArrows (0x020b8964), TocChapter_clear (0x020b89e4), TocChapter_release (0x020b8a04),
// TocChapter_freeSubTitles (0x020b8a2c) and TocChapter_freeSubPageNames (0x020b8a44), all matching.

extern "C" void UIStatic_advance(UIStatic *self, void *arg);

// ScrollIndicator_setHeight(self, value) (0x020b88dc, provisional name): the first child moves to -value / 2 + 6 and
// the second to value - value / 2 - 6 (both through the offset slot of the child)
extern "C" void ScrollIndicator_setHeight(ScrollIndicator *self, s32 value);
void ScrollIndicator_setHeight(ScrollIndicator *self, s32 value) {
    s16 offsets[2];
    s16 pos[2];
    s32 i;
    UIElement *child;

    offsets[0] = -value / 2 + 6;
    offsets[1] = value - value / 2 - 6;
    for (i = 0; i < 2; i++) {
        pos[0] = self->children[i]->offsetX;
        pos[1] = offsets[i];
        self->children[i]->setOffset((const CtrlPos16 *)pos);
    }
}

// ScrollIndicator_setScroll(self, value) (0x020b895c, provisional name)
extern "C" void ScrollIndicator_setScroll(ScrollIndicator *self, s16 value);
void ScrollIndicator_setScroll(ScrollIndicator *self, s16 value) {
    self->scrollY = value;
}

// ScrollIndicator_updateArrows(self, arg) (0x020b8964, provisional name): updates both children with arg, then sets
// the enable flag of the first child from value > 0 and of the second from value + offset < limit
extern "C" void ScrollIndicator_updateArrows(ScrollIndicator *self, void *arg);
void ScrollIndicator_updateArrows(ScrollIndicator *self, void *arg) {
    UIElement *child0;
    UIElement *child1;

    UIStatic_advance((UIStatic *)self->children[0], arg);
    UIStatic_advance((UIStatic *)self->children[1], arg);
    s32 flag;

    flag = (self->scrollY > 0) ? 1 : 0;
    self->children[0]->setEnabled(flag);
    flag = (self->scrollY + self->viewHeight < self->contentHeight) ? 1 : 0;
    self->children[1]->setEnabled(flag);
}

// TocChapter_clear(self) (0x020b89e4, provisional name): all pointers and the count to zero
extern "C" void TocChapter_clear(TocChapter *self);
void TocChapter_clear(TocChapter *self) {
    self->pageName = NULL;
    self->title = NULL;
    self->heading = NULL;
    self->subPageNames = NULL;
    self->subTitles = NULL;
    self->count = 0;
}

// TocChapter_release(self, holder) (0x020b8a04, provisional name): frees both pointer arrays of the item
extern "C" void TocChapter_release(TocChapter *self, void *holder);
void TocChapter_release(TocChapter *self, void *holder) {
    TocChapter_freeSubPageNames(holder, self->subPageNames);
    TocChapter_freeSubTitles(holder, self->subTitles);
}

// TocChapter_freeSubTitles(holder, block) (0x020b8a2c, provisional name): frees block when it is not NULL
void TocChapter_freeSubTitles(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    Heap_VirtualFree(*(void **)holder, block);
}

// TocChapter_freeSubPageNames(holder, block) (0x020b8a44, provisional name): the same code as TocChapter_freeSubTitles
void TocChapter_freeSubPageNames(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    Heap_VirtualFree(*(void **)holder, block);
}
