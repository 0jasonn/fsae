#include "types.h"
#include "engine/functions.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/slider.h"

// ItemsPanel_findHit(self, pos) (0x020b9d58): index of the first of the slider's children (step + 5) that UIElement_hitTest accepts at
// pos, or -1 when none does. Same loop as ScrollButton_findHit. The const self matters for the order of the items load.
s32 ItemsPanel_findHit(const ItemsPanel *self, s16 *pos) {
    s16 point[2];
    s16 i;

    for (i = 0; i < (u16)((u16)(self->rowCount + 1) + 4); i++) {
        point[0] = pos[0];
        point[1] = pos[1];
        if (UIElement_hitTest(self->children[i], point) != FALSE) {
            return i;
        }
    }
    return -1;
}
