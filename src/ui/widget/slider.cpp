#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/slider.h"
#include "ui/widget/slider_index_api.h"
#include "ui/widget/ui_element.h"

// slider: functions ItemsPanel_setPage (0x020b9720), ItemsPanel_scrollToPage (0x020b9740) and ItemsPanel_updateArrows
// (0x020b97d4), all matching. The slider keeps two children at +0x14 (see rect_pair.cpp for the child layout).

extern "C" void ItemsPanel_updateArrows(ItemsPanel *self);

// ItemsPanel_setPage(self, position) (0x020b9720, provisional name): stores the position, scales it by the step and
// updates the child flags
extern "C" void ItemsPanel_setPage(ItemsPanel *self, s16 position);
void ItemsPanel_setPage(ItemsPanel *self, s16 position) {
    self->page = position;
    self->firstItem = self->page * self->rowCount;
    ItemsPanel_updateArrows(self);
}

// ItemsPanel_scrollToPage(self, position) (0x020b9740, provisional name): returns 0 when the position is unchanged,
// otherwise sets it and stores the position times 0x17 in +0x3a, returning 1
s32 ItemsPanel_scrollToPage(ItemsPanel *self, s16 position) {
    if (self->page == position) {
        return 0;
    }
    ItemsPanel_setPage(self, position);
    self->scrollTargetY = self->firstItem * 0x17;
    return 1;
}

// Provisional name. Set the selected item's row flag while it lies in the visible window.
void ItemsPanel_markSelectedRow(void *selfv, s32 selected) {
    ItemsPanel *self = (ItemsPanel *)selfv;
    s32 firstIndex;
    s32 slot;

    if (self->selectedIndex == -1 || self->enabled == 0) {
        return;
    }
    firstIndex = self->firstItem;
    if (self->selectedIndex < firstIndex) {
        return;
    }
    if (self->selectedIndex >= firstIndex + self->rowCount) {
        return;
    }
    slot = self->selectedIndex % (u16)(*(volatile u16 *)&self->rowCount + 1);
    self->rows[slot]->selected = selected;
}

// slider: functions ItemsPanel_setPage (0x020b9720), ItemsPanel_scrollToPage (0x020b9740) and ItemsPanel_updateArrows
// (0x020b97d4), all matching. The slider keeps two children at +0x14 (see rect_pair.cpp for the child layout).

// ItemsPanel_updateArrows(self) (0x020b97d4, provisional name): does nothing when count is 1 or less; otherwise the bit
// unk_bit1 of child 0 is set when position <= 0 and that of child 1 when position + 1 >= count
void ItemsPanel_updateArrows(ItemsPanel *self) {
    UIElement *child;

    if (self->pageCount <= 1) {
        return;
    }
    child = self->children[0];
    child->bits.disabled = (self->page <= 0);
    child = self->children[1];
    child->bits.disabled = (self->page + 1 >= self->pageCount);
}
