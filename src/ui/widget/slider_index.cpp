#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/slider_index_api.h"
#include "ui/widget/ui_element.h"

// TODO(headers): declared in ui/widget/slider.h, which this file cannot include (its types clash with the
// ones used here); see the header restructure report.
extern "C" void ItemsPanel_markSelectedRow(void *self, s32 selected);

// TODO(headers): this declaration of ItemsPanel_showArrows differs from the shared one;
// see the header restructure report.
extern "C" void ItemsPanel_showArrows(void *self);
// TODO(headers): this declaration of ItemsPanel_setPage differs from the shared one; see the header restructure report.
extern "C" void ItemsPanel_setPage(void *self, s16 position);
// TODO(headers): this declaration of ItemsPanel_scrollToPage differs from the shared one;
// see the header restructure report.
extern "C" s32 ItemsPanel_scrollToPage(void *self, s16 position);

// ItemsPanel setup and selection helpers (0x020b9380 through 0x020b94ac); names and record types are provisional.

// Set the item count, reset the page and selection state, and initialize each visible row.
void ItemsPanel_setItemCount(void *selfv, s32 value) {
    ItemsPanel *self = (ItemsPanel *)selfv;
    s32 i;

    self->itemCount = value;
    self->pageCount = (s16)_s32_div_f(self->itemCount + self->rowCount - 1, self->rowCount);
    ItemsPanel_showArrows(self);
    ItemsPanel_setPage(self, 0);
    self->selectedIndex = -1;
    self->heldChild = -1;
    for (i = 0; i < (u16)(self->rowCount + 1); i++) {
        self->rows[i]->selected = 0;
        self->rows[i]->setEnabled(0);
    }
}

// ItemsPanel_select(self, value) (0x020b9424, provisional name): returns 0 when value is already the index and the flag is
// set; otherwise sets the flag, updates both sides through ItemsPanel_markSelectedRow around the new index and returns 1
s32 ItemsPanel_select(void *selfv, s32 value) {
    ItemsPanel *self = (ItemsPanel *)selfv;
    if (self->selectedIndex == value) {
        if (self->enabled != 0) {
            return 0;
        }
    }
    self->enabled = 1;
    ItemsPanel_markSelectedRow(self, 0);
    self->selectedIndex = value;
    ItemsPanel_markSelectedRow(self, 1);
    return 1;
}

// ItemsPanel_showSelected(self) (0x020b9478, provisional name): returns 0 while the index is -1, otherwise sets the
// position from the index divided by the count
s32 ItemsPanel_showSelected(void *selfv) {
    ItemsPanel *self = (ItemsPanel *)selfv;
    if (self->selectedIndex == -1) {
        return 0;
    }
    return ItemsPanel_scrollToPage(self, (s16)_s32_div_f(self->selectedIndex, self->rowCount));
}
