#include "ui/widget/ctrl_select.h"

// Refresh the second slider after the first slider's selected item changes.
void func_020bb148(void *selfv) {
    CtrlSelectObj *self = (CtrlSelectObj *)selfv;
    s32 count = 0;
    s32 reset = 0;
    s16 index = self->sliderA->index;

    if (index != -1) {
        CtrlRingItem *item = self->itemList->items + index;
        count = item->count;
        if (count && !item->unk_00) {
            reset = 1;
        }
    }
    Slider_setupItems(self->sliderB, count);
    Ctrl_drawVisibleItems(self);
    if (reset) {
        Ctrl_setSliderIndexB(self, 0);
    }
}
