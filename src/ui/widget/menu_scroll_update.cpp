#include "types.h"
#include "engine/functions.h"
#include "ui/widget/menu.h"
#include "ui/widget/menu_scroll_delta.h"

// Moves the list towards its target (unk_24) and, once the scroll position has moved 0x20 pixels past the drawn
// position (unk_26), advances the drawn position and reports that it changed
s32 MenuList_updateScroll(void *obj, u8 *changed) {
    MenuList *list = (MenuList *)obj;
    s32 result = 0;

    if (list->unk_24 != list->unk_1c) {
        result = func_020be5a4(list, (s16)(list->unk_24 - list->unk_1c));
        if (result != 0) {
            if (list->unk_28 != 0) {
                list->unk_28 = 0;
                list->unk_26 = list->unk_1c;
                *changed = 1;
            } else {
                s32 difference = list->unk_1c - list->unk_26;
                s32 distance = difference < 0 ? -difference : difference;
                if (distance >= 0x20) {
                    list->unk_26 += (s16)(difference > 0 ? 0x20 : -0x20);
                    *changed = 1;
                }
            }
        }
    }
    return result;
}
