#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/heap_vcall.h"
#include "ui/widget/res_player_pool.h"
#include "ui/widget/ui_element.h"

// ScrollIndicator of the manual viewer's widget library (ui/widget/ui_element.h): the two arrows beside a scrolled
// page.

ScrollIndicator::ScrollIndicator() : contentHeight(0), viewHeight(0), scrollY(0) {}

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
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, sizeof(UIStatic));
    if (obj != NULL) {
        return new (obj) UIStatic();
    }
    return NULL;
}

// ScrollIndicator_setHeight(self, value) (0x020b88dc, provisional name): the first child moves to -value / 2 + 6 and
// the second to value - value / 2 - 6 (both through the offset slot of the child)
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
        self->children[i]->setOffset((CtrlPos16 *)pos);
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
