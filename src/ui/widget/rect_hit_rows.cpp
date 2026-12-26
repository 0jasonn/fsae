#include "types.h"
#include "engine/functions.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/slider.h"

// Slider_findHitChild(self, pos) (0x020b9d58): index of the first of the slider's children (step + 5) that RectObj_hitTest accepts at
// pos, or -1 when none does. Same loop as RectObjList_findHit. The const self matters for the order of the items load.
s32 Slider_findHitChild(const Slider *self, s16 *pos) {
    s16 point[2];
    s16 i;

    for (i = 0; i < (u16)((u16)(self->step + 1) + 4); i++) {
        point[0] = pos[0];
        point[1] = pos[1];
        if (RectObj_hitTest(self->children[i], point) != FALSE) {
            return i;
        }
    }
    return -1;
}
