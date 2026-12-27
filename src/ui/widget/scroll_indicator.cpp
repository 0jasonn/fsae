#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_create.h"
#include "ui/widget/rect_links.h"
#include "ui/widget/res_player_pool.h"
#include "ui/widget/rect_create_2.h"
#include "ui/widget/rect_item.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ui_element.h"

// ScrollIndicator of the manual viewer's widget library (ui/widget/ui_element.h): the two arrows beside a scrolled
// page. The create helper of UIStatic (the arrows are UIStatic elements) and the functions that clear and release one
// TocChapter lie in the same ROM range.
//
// The create helpers allocate the record from the heap in the first word of holder, return NULL when the allocation
// fails and otherwise return the object initialised in place. The explicit null-return block after the call is what
// keeps the compiler from folding the check into a conditional move.

extern u8 scrollIndicatorVtable[];

// Constructs a ScrollIndicator: a UIPanel with its own vtable and zero scroll values. Returns self.
void *ScrollIndicator_init(ScrollIndicator *self) {
    UIPanel_init((void *)self);
    *(void **)self = scrollIndicatorVtable;
    self->contentHeight = 0;
    self->viewHeight = 0;
    self->scrollY = 0;
    return self;
}

// ScrollIndicator_setup(self, holder, owner, pos, value, offset, widths) (0x020b87b4, provisional name): creates two
// UIStatic children (UIStatic_create) with the position (0, 0) and the size (0xd, 8), gives each the value of
// ResPlayerPool_add (owner, widths[i]), sets the group items from pos and the size (0xd, value), calls
// ScrollIndicator_setHeight with value, stores offset at +0x1c and 8 into both halfwords at +0x20
void ScrollIndicator_setup(ScrollIndicator *self, void *holder, void *owner, s16 *pos, s16 value, s16 offset,
                                   const u16 *widths) {
    void *items[2];
    s16 childPos[2];
    s16 childSize[2];
    s16 groupPos[2];
    s16 groupSize[2];
    void *child;
    s32 geomValue;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        child = UIStatic_create(holder);
        childSize[0] = 0xd;
        childSize[1] = 8;
        childPos[0] = 0;
        childPos[1] = 0;
        geomValue = ResPlayerPool_add(owner, widths[i]);
        UIStatic_setup(child, childPos, childSize, geomValue);
        items[i] = child;
    }
    groupSize[0] = 0xd;
    groupSize[1] = value;
    groupPos[0] = pos[0];
    groupPos[1] = pos[1];
    UIPanel_setChildren(self, holder, items, 2, groupPos, groupSize);
    ScrollIndicator_setHeight(self, value);
    self->viewHeight = offset;
    for (j = 0; j < 2; j++) {
        self->unk_20[j] = 8;
    }
}

// Creates a UIStatic.
void *UIStatic_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x1c);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return UIStatic_initCopy(obj);
null:
    return NULL;
}

extern "C" void UIStatic_advance(UIStatic *self, void *arg);

// ScrollIndicator_setHeight(self, value) (0x020b88dc, provisional name): the first child moves to -value / 2 + 6 and
// the second to value - value / 2 - 6 (both through the offset slot of the child)
extern "C" void ScrollIndicator_setHeight(void *selfv, s32 value);
void ScrollIndicator_setHeight(void *selfv, s32 value) {
    ScrollIndicator *self = (ScrollIndicator *)selfv;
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

// Stores the scroll position that decides which arrows are enabled. (Provisional name.)
void ScrollIndicator_setScroll(ScrollIndicator *self, s16 value) {
    self->scrollY = value;
}

// ScrollIndicator_updateArrows(self, arg) (0x020b8964, provisional name): updates both children with arg, then sets
// the enable flag of the first child from value > 0 and of the second from value + offset < limit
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
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

// TocChapter_freeSubPageNames(holder, block) (0x020b8a44, provisional name): the same code as TocChapter_freeSubTitles
void TocChapter_freeSubPageNames(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)holder, block);
}
