#include "types.h"
#include "engine/functions.h"
#include "ui/widget/menu.h"
#include "ui/widget/menu_scroll_delta.h"

// Moves the list towards its target (targetTop) and, once the scroll position has moved 0x20 pixels past the drawn
// position (tickTop), advances the drawn position and reports that it changed
s32 MenuList_updateScroll(void *obj, u8 *changed) {
    MenuList *list = (MenuList *)obj;
    s32 result = 0;

    if (list->targetTop != list->viewTop) {
        result = MenuList_scrollBy(list, (s16)(list->targetTop - list->viewTop));
        if (result != 0) {
            if (list->scrollStarted != 0) {
                list->scrollStarted = 0;
                list->tickTop = list->viewTop;
                *changed = 1;
            } else {
                s32 difference = list->viewTop - list->tickTop;
                s32 distance = difference < 0 ? -difference : difference;
                if (distance >= 0x20) {
                    list->tickTop += (s16)(difference > 0 ? 0x20 : -0x20);
                    *changed = 1;
                }
            }
        }
    }
    return result;
}
