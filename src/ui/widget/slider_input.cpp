#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/menu.h"
#include "ui/widget/slider.h"
#include "ui/widget/slider_index_api.h"
#include "ui/widget/rect_links.h"

// number of rows in the ring
static inline u16 Slider_getRingSize(const ItemsPanel *slider) { return *(volatile const u16 *)&slider->rowCount + 1; }
// whether the pen was last over the child (UIElement_updatePressed)
static inline BOOL Child_isPressed(const UIElement *child) { return child->bits.pressed; }

// ItemsPanel_handleInput (0x020b94ac, provisional name): one frame of pen input. A tap picks the child under the pen (the two
// arrows and the two page buttons are only picked when enabled); lifting on an arrow steps the position, lifting on a
// visible row selects it. Returns nonzero when a child was involved.
s32 ItemsPanel_handleInput(ItemsPanel *self, SliderEvent *event, const MenuInput *input) {
    s32 ret;
    s32 idx;
    s32 sel;
    s16 newPos;
    s16 pos[2];
    s16 hitPos[2];
    UIElement *child;

    ret = 0;
    event->select = 0;
    event->cancel = 0;
    event->back = 0;
    event->moved = 0;
    event->wrapped = 0;
    if (self->bits.hidden != 0 || self->scrollY != self->scrollTargetY) {
        return 0;
    }
    if (input->touching != 0) {
        if (input->pressed != 0) {
            pos[0] = input->x;
            pos[1] = input->y;
            idx = ItemsPanel_findHit(self, pos);
            if (idx != -1) {
                child = self->children[idx];
                ret = 1;
                if (child->bits.disabled == 0) {
                    self->heldChild = idx;
                    event->wrapped = 1;
                    event->moved = 1;
                } else if (idx < 2 || idx >= 4) {
                    event->moved = 1;
                }
            }
        }
        if (self->heldChild != -1) {
            hitPos[0] = input->x;
            hitPos[1] = input->y;
            ret = 1;
            UIElement_updatePressed(self->children[self->heldChild], hitPos);
        }
    } else {
        if (input->released != 0) {
            sel = self->heldChild;
            if (sel != -1) {
                self->heldChild = -1;
                child = self->children[sel];
                ret = 1;
                if (Child_isPressed(child)) {
                    child->bits.pressed = 0;
                    if (sel < 2) {
                        if (sel == 0) {
                            newPos = self->page - 1;
                        } else {
                            newPos = self->page + 1;
                        }
                        event->select = ItemsPanel_scrollToPage(self, (s16)newPos);
                    } else if (sel >= 4) {
                        s32 ringSize = Slider_getRingSize(self);
                        s32 first = self->firstItem;

                        event->back = 1;
                        idx = (sel - 4 + ringSize - (first % ringSize)) % ringSize;
                        event->cancel = ItemsPanel_select(self, (s16)(first + idx));
                    }
                }
            }
        }
    }
    return ret;
}
