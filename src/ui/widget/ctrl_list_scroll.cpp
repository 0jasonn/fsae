#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_scroll.h"

static inline BOOL HasSelection(const CtrlPanel *pane) { return pane->selectedIndex != -1 && pane->enabled; }
static inline BOOL IsSelected(const CtrlPanel *pane, s32 item) {
    return HasSelection(pane) && item == pane->selectedIndex;
}

// Ctrl_stepListScroll (0x020b9df0): one step of the list scroll animation. Moves the scroll offset up to 0xc pixels towards its
// target, then places the row panels, marks the selected one and redraws the rows that show a new item. The rows are 0x17
// pixels high. Returns 0 when the list is already at its target.
s32 Ctrl_stepListScroll(CtrlPanel *self, CtrlItemEntry (*getter)(void *, s16), void *itemList) {
    if (self->rangeCurrent == self->rangeTarget) {
        return 0;
    }
    s16 next;
    if (self->rangeCurrent < self->rangeTarget) {
        next = self->rangeCurrent + 0xc;
        self->rangeCurrent = self->rangeTarget < next ? self->rangeTarget : next;
    } else {
        next = self->rangeCurrent - 0xc;
        self->rangeCurrent = self->rangeTarget > next ? self->rangeTarget : next;
    }
    s32 base = self->rangeCurrent / 23;
    for (s32 i = 0; i < self->getRowTotal(); i++) {
        s16 item = base + i;
        BOOL visible = item < self->itemCount;
        s32 slot = item % self->getRowTotal();
        self->rows[slot]->setSelected(visible);
        if (visible) {
            const CtrlPos16 &rowPos = self->rows[slot]->getPos();
            s16 y = item * 0x17 - self->rangeCurrent;
            CtrlPos16 pos = {rowPos.x, rowPos.y};
            pos.y = y;
            self->rows[slot]->setPos(&pos);
            self->rows[slot]->highlight = IsSelected(self, item);
            if (item != self->rowItem[slot]) {
                Ctrl_drawListRow(self, getter(itemList, item), item);
            }
        }
    }
    return 1;
}
