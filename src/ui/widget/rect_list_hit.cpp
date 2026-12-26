#include "types.h"
#include "ui/widget/ctrl_touch.h"
#include "ui/widget/menu.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/ui_element.h"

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
