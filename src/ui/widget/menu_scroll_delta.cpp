#include "ui/widget/menu_scroll_delta.h"

// Provisional scroll-state fields follow MenuList; each requested step is clamped to 64 pixels.
extern "C" s32 MenuList_scrollBy(MenuList *list, s32 delta) {
    s32 changed = 0;

    if (list->active != 0 && list->drawnTop < list->drawnBottom) {
        s32 count = Menu_CountItems(list);
        if (count > list->viewHeight) {
            if (delta < 0) {
                s32 step = delta < -0x40 ? -0x40 : delta;
                s32 start = list->drawnTop + step;
                if (start <= 0)
                    start = 0;
                list->viewTop = start;
                if (list->viewTop != list->drawnTop) {
                    list->viewBottom = list->viewTop + list->viewHeight;
                    changed = 1;
                }
            }

            if (delta > 0) {
                s32 step = delta > 0x40 ? 0x40 : delta;
                s32 end = list->drawnBottom + step;
                if (count <= end)
                    end = count;
                list->viewBottom = end;
                if (list->viewBottom != list->drawnBottom) {
                    list->viewTop = list->viewBottom - list->viewHeight;
                    changed = 1;
                }
            }
        }
    }

    return changed;
}
