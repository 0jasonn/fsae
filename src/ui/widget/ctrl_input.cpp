#include "types.h"
#include "ui/widget/rect_list.h"
#include "engine/functions.h"
#include "ui/widget/menu.h"
#include "ui/widget/ctrl_select.h"
#include "ui/widget/ctrl_touch.h"
#include "ui/widget/ctrl_flags.h"
#include "ui/widget/slider.h"

// Ctrl_handleInput (0x020ba9a4, provisional name): input handling of the list control. A touch on the list, the two sliders and their
// buttons are tried in turn; the event tells what was chosen. Returns nonzero when the input was used.
#pragma opt_dead_assignments off
s32 Ctrl_handleInput(void *obj, MenuEvent *event, MenuInput *input) {
    CtrlSelectObj *self = (CtrlSelectObj *)obj;
    SliderEvent events[2];
    MenuEvent touch;
    s16 pos[2];
    s32 handled;
    s32 i;

    event->kind = 0;
    event->value = 0;
    if (self->flags10.disabled || Ctrl_isReady(self) != 0) {
        return 0;
    }
    events[0].select = 0;
    events[0].cancel = 0;
    events[0].back = 0;
    events[1].select = 0;
    events[1].cancel = 0;
    events[1].back = 0;
    handled = Ctrl_handleTouch((CtrlTouchObj *)self, (CtrlTouchResult *)&touch, (const CtrlTouchState *)input);
    if (handled != 0) {
        event->kind = touch.kind;
        event->value = touch.value;
    } else {
        for (i = 0; i < 2; i++) {
            if (Slider_handleInput(((Slider **)&self->sliderA)[i], &events[i], input)) {
                handled = 1;
                if (events[i].moved) {
                    Menu_AcquirePoolEntry(self->pool, events[i].wrapped ? 0 : 5, 0x80);
                }
            }
        }
        if (handled != 0) {
            if (events[0].select) {
                Ctrl_selectCurrentItem(self, 1);
                Menu_AcquirePoolEntry(self->pool, 3, 0x80);
            } else if (events[1].select) {
                Ctrl_drawVisibleItems(self);
                Menu_AcquirePoolEntry(self->pool, 3, 0x80);
            } else if (events[0].cancel) {
                RectFlagPair_setFlag(self, 0);
                Ctrl_selectCurrentItem(self, 0);
                Ctrl_setupSliderB(self);
                CtrlSelect_updateMoveFlags(self);
                event->kind = 4;
                Menu_AcquirePoolEntry(self->pool, 2, 0x80);
            } else if (events[1].cancel) {
                RectFlagPair_setFlag(self, 0);
                CtrlSelect_updateMoveFlags(self);
                event->kind = 5;
                Menu_AcquirePoolEntry(self->pool, 2, 0x80);
            } else if (events[0].back) {
                CtrlRingItem *item;
                RectFlagPair_setFlag(self, 0);
                item = &self->itemList->items[self->sliderA->index];
                if (item->count != 0) {
                    Ctrl_selectCurrentItem(self, 0);
                    s32 status = RectSlot_status(item);
                    if (status != self->sliderB->index) {
                        Ctrl_setupSliderB(self);
                        CtrlSelect_updateMoveFlags(self);
                        event->kind = 4;
                        Menu_AcquirePoolEntry(self->pool, 2, 0x80);
                    }
                } else {
                    Menu_AcquirePoolEntry(self->pool, 1, 0x80);
                }
            } else if (events[1].back) {
                Menu_AcquirePoolEntry(self->pool, 1, 0x80);
            }
        } else {
            if (input->pressed || input->released) {
                s16 x = input->x;
                s16 y = input->y;
                pos[0] = x;
                pos[1] = y;
                if (RectObj_hitTest(self->subA, pos)) {
                    handled = 1;
                }
            }
        }
    }
    return handled;
}
#pragma opt_dead_assignments reset
