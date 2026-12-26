#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_scroll.h"

static inline BOOL HasSelection(const ItemsPanel *pane) { return pane->selectedIndex != -1 && pane->enabled; }
static inline BOOL IsSelected(const ItemsPanel *pane, s32 item) {
    return HasSelection(pane) && item == pane->selectedIndex;
}

// ItemsPanel_stepScroll (0x020b9df0): one step of the list scroll animation. Moves the scroll offset up to 0xc pixels towards its
// target, then places the row panels, marks the selected one and redraws the rows that show a new item. The rows are 0x17
// pixels high. Returns 0 when the list is already at its target.
s32 ItemsPanel_stepScroll(ItemsPanel *self, CtrlItemEntry (*getter)(void *, s16), void *itemList) {
    if (self->scrollY == self->scrollTargetY) {
        return 0;
    }
    s16 next;
    if (self->scrollY < self->scrollTargetY) {
        next = self->scrollY + 0xc;
        self->scrollY = self->scrollTargetY < next ? self->scrollTargetY : next;
    } else {
        next = self->scrollY - 0xc;
        self->scrollY = self->scrollTargetY > next ? self->scrollTargetY : next;
    }
    s32 base = self->scrollY / 23;
    for (s32 i = 0; i < self->getRowTotal(); i++) {
        s16 item = base + i;
        BOOL visible = item < self->itemCount;
        s32 slot = item % self->getRowTotal();
        self->rows[slot]->setEnabled(visible);
        if (visible) {
            const CtrlPos16 &rowPos = self->rows[slot]->getOffset();
            s16 y = item * 0x17 - self->scrollY;
            CtrlPos16 pos = {rowPos.x, rowPos.y};
            pos.y = y;
            self->rows[slot]->setOffset(&pos);
            self->rows[slot]->selected = IsSelected(self, item);
            if (item != self->rowItems[slot]) {
                ItemsPanel_drawChapterRow(self, getter(itemList, item), item);
            }
        }
    }
    return 1;
}
