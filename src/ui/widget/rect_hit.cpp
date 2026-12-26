#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/ui_element.h"

// rect_hit: function ScrollButton_findHit (0x020b8398), matching.

// ScrollButton_findHit(items, count, pos) (0x020b8398, provisional name): index of the first item that UIElement_hitTest
// accepts at pos, or -1 when none does
s32 ScrollButton_findHit(void **items, s32 count, s16 *pos) {
    s16 point[2];
    s16 i;

    for (i = 0; i < count; i++) {
        point[0] = pos[0];
        point[1] = pos[1];
        if (UIElement_hitTest(items[i], point) != FALSE) {
            return i;
        }
    }
    return -1;
}

