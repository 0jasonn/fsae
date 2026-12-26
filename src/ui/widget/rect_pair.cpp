#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ui_element.h"

// rect_pair: functions ScrollButton_setPressed (0x020b86b8), ScrollButton_setScroll (0x020b86f4) and
// ScrollButton_countDown (0x020b8760). Child 0 scrolls down and child 1 up.

extern "C" void ObjButton_countDown(void *self);

// ScrollButton_setPressed(self, first, second) (0x020b86b8, provisional name): the hit bit of child 1 is set from first
// and the hit bit of child 0 from second (bit 0 of each argument)
extern "C" void ScrollButton_setPressed(ScrollButton *self, u8 first, u8 second);
void ScrollButton_setPressed(ScrollButton *self, u8 first, u8 second) {
    UIElement *child;

    child = self->children[1];
    child->bits.pressed = first;
    child = self->children[0];
    child->bits.pressed = second;
}

// ScrollButton_setScroll(self, value) (0x020b86f4, provisional name): stores value at +0x20, then the unk_bit1 bit of
// child 1 is set when value is not positive and the one of child 0 when value + value at +0x1e is at least the limit
extern "C" void ScrollButton_setScroll(ScrollButton *self, s32 value);
void ScrollButton_setScroll(ScrollButton *self, s32 value) {
    UIElement *child;

    self->scrollY = value;
    child = self->children[1];
    child->bits.disabled = (self->scrollY <= 0);
    child = self->children[0];
    child->bits.disabled = (self->scrollY + self->viewHeight >= self->contentHeight);
}

// ScrollButton_countDown(self) (0x020b8760, provisional name): counts down both children (child 1 first)
extern "C" void ScrollButton_countDown(ScrollButton *self);
void ScrollButton_countDown(ScrollButton *self) {
    ObjButton_countDown(self->children[1]);
    ObjButton_countDown(self->children[0]);
}
