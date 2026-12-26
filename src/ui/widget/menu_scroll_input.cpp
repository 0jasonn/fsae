#include "ui/widget/menu.h"

// Provisional scroll-state fields: viewport height at 0x0e, current offset at 0x1c,
// lower edge at 0x1e, range bounds at 0x20/0x22, and target offset at 0x24.
s32 MenuList_scrollByKeys(void *object, u8 up, u8 down) {
    MenuList *state = (MenuList *)object;
    s32 extent;

    if (state->layout != 0 && state->drawnTop < state->drawnBottom) {
        extent = Menu_CountItems(state);
        if (extent > state->viewHeight) {
            if (up != 0) {
                s32 target = state->viewTop - 4;
                if (target <= 0) {
                    target = 0;
                }
                state->targetTop = target;
            } else if (down != 0) {
                s32 max = state->viewBottom + 4;
                if (extent <= max) {
                    max = extent;
                }
                state->targetTop = max - state->viewHeight;
            }
        }
    }
    return state->viewTop != state->targetTop;
}
