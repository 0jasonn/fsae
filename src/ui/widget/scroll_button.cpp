#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/heap_vcall.h"
#include "ui/widget/menu.h"
#include "ui/widget/res_player_pool.h"
#include "ui/widget/ui_element.h"

// ScrollButton of the manual viewer's widget library (ui/widget/ui_element.h): the pair of buttons that scroll the page
// (child 0 scrolls down, child 1 up).

// ScrollButton_findHit(items, count, pos) (0x020b8398, provisional name): index of the first item that UIElement_hitTest
// accepts at pos, or -1 when none does
s32 ScrollButton_findHit(void **items, s32 count, s16 *pos) {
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

ScrollButton::ScrollButton() : pressedIndex(-1), contentHeight(0), viewHeight(0), scrollY(0) {}

// The x position and the cell index of each button
typedef struct ScrollButtonParam {
    s16 x;
    u16 cell;
} ScrollButtonParam;
static const ScrollButtonParam scrollButtonParams[2] = {{0x19, 6}, {-25, 5}};

// ScrollButton_setup(self, holder, owner, pos, value) (0x020b8440, provisional name): creates the two children
// (ObjButton_create), gives each its geometry from scrollButtonParams and the value of ResPlayerPool_add, sets the group items
// from pos and the fixed size 0x65 x 0x14, then stores value at +0x1e
void ScrollButton_setup(ScrollButton *self, void *holder, void *owner, s16 *pos, s16 value) {
    void *items[2];
    s16 childPos[2];
    s16 childSize[2];
    s16 groupPos[2];
    s16 groupSize[2];
    void *child;
    s32 geomValue;
    s32 i;

    for (i = 0; i < 2; i++) {
        child = ObjButton_create(holder);
        childSize[0] = 0x33;
        childSize[1] = 0x14;
        childPos[1] = 0;
        childPos[0] = scrollButtonParams[i].x;
        geomValue = ResPlayerPool_add(owner, scrollButtonParams[i].cell);
        ObjButton_setup(child, childPos, childSize, geomValue);
        items[i] = child;
    }
    groupSize[0] = 0x65;
    groupSize[1] = 0x14;
    groupPos[0] = pos[0];
    groupPos[1] = pos[1];
    UIPanel_setChildren(self, holder, items, 2, groupPos, groupSize);
    self->viewHeight = value;
}

// Creates an ObjButton.
void *ObjButton_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, sizeof(ObjButton));
    if (obj != NULL) {
        return new (obj) ObjButton();
    }
    return NULL;
}

// ScrollButton_handleInput(obj, event, input) (0x020b8554, provisional name): tracks the pressed item. While the pen is down
// the event reports which of the two items it is on; the release clears the hit flag. Returns TRUE when it was handled.
s32 ScrollButton_handleInput(void *obj, MenuEventB *event, const MenuInput *input) {
    ScrollButton *self = (ScrollButton *)obj;
    BOOL ret = FALSE;
    s32 index;

    if (self->bits.hidden) {
        return ret;
    }
    event->kind = 0;
    if (input->touching) {
        if (input->pressed) {
            s16 searchPos[2];
            searchPos[0] = input->x;
            searchPos[1] = input->y;
            index = ScrollButton_findHit((void **)self->children, self->childCount, searchPos);
            if (index != -1) {
                ret = TRUE;
                if (!self->children[index]->bits.disabled) {
                    self->pressedIndex = index;
                }
            }
        }
        if (self->pressedIndex != -1) {
            ret = TRUE;
            if (!self->children[self->pressedIndex]->bits.disabled) {
                s16 testPos[2];
                testPos[0] = input->x;
                testPos[1] = input->y;
                UIElement_updatePressed(self->children[self->pressedIndex], testPos);
                if (self->children[self->pressedIndex]->bits.pressed) {
                    event->kind = 1;
                    event->a = (self->pressedIndex == 1);
                    event->b = (self->pressedIndex == 0);
                }
            }
        }
    } else {
        if (input->released && self->pressedIndex != -1) {
            self->children[self->pressedIndex]->bits.pressed = FALSE;
            self->pressedIndex = -1;
            ret = TRUE;
        }
    }
    return ret;
}

// ScrollButton_setPressed(self, first, second) (0x020b86b8, provisional name): the hit bit of child 1 is set from first
// and the hit bit of child 0 from second (bit 0 of each argument)
void ScrollButton_setPressed(ScrollButton *self, u8 first, u8 second) {
    UIElement *child;

    child = self->children[1];
    child->bits.pressed = first;
    child = self->children[0];
    child->bits.pressed = second;
}

// ScrollButton_setScroll(self, value) (0x020b86f4, provisional name): stores value at +0x20, then the unk_bit1 bit of
// child 1 is set when value is not positive and the one of child 0 when value + value at +0x1e is at least the limit
void ScrollButton_setScroll(ScrollButton *self, s32 value) {
    UIElement *child;

    self->scrollY = value;
    child = self->children[1];
    child->bits.disabled = (self->scrollY <= 0);
    child = self->children[0];
    child->bits.disabled = (self->scrollY + self->viewHeight >= self->contentHeight);
}

// ScrollButton_countDown(self) (0x020b8760, provisional name): counts down both children (child 1 first)
void ScrollButton_countDown(ScrollButton *self) {
    ObjButton_countDown(self->children[1]);
    ObjButton_countDown(self->children[0]);
}
