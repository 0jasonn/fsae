#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ui_element.h"

// rect_group_slot: function ItemsPanel_setExtraChild (0x020b9d30), provisional name.

// ItemsPanel_setExtraChild(self, index, value) (0x020b9d30, provisional name): stores value in the pointer array at
// index + count + 5 (the sum is taken as 16 bits)
extern "C" void ItemsPanel_setExtraChild(ItemsPanel *self, s32 index, void *value);
void ItemsPanel_setExtraChild(ItemsPanel *self, s32 index, void *value) {
    u16 slot;

    slot = self->rowCount + 1;
    slot += 4;
    self->children[index + slot] = (UIElement *)value;
}
