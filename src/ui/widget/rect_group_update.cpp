#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_links.h"
#include "ui/widget/ui_element.h"

// rect_group_update: function ItemsPanel_showArrows (0x020b9688), provisional name.

// ItemsPanel_showArrows(self) (0x020b9688, provisional name): calls slot 4 of the first two items with the flag (count
// >= 2), then calls slot 4 of the items 2 and 3 with the same flag and sets bit 1 of their flags
extern "C" void ItemsPanel_showArrows(ItemsPanel *self);
void ItemsPanel_showArrows(ItemsPanel *self) {
    s32 flag;
    u16 i;

    i = 0;
    flag = self->pageCount >= 2;
    for (; i < 2; i++) {
        self->children[i]->setEnabled(flag);
    }
    for (i = 0; i < 2; i++) {
        self->children[i + 2]->setEnabled(flag);
        self->children[i + 2]->flags |= 2;
    }
}
