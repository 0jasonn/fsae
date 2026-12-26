#include "ui/widget/ctrl_select.h"
#include "ui/widget/ctrl_flags.h"
void CtrlSelect_updateMoveFlags(void *ptr) {
    CtrlSelectObj *self = (CtrlSelectObj *)ptr;
    s32 flag = 0, flagFirst = 0;
    s32 index = self->sliderA->index;
    if (index >= 0) {
        CtrlRingItemList *list = self->itemList;
        s32 indexB = self->sliderB->index;
        CtrlRingItem *item = &list->items[index];
        if ((index + 1 < list->count) || (indexB + 1 < item->count)) {
            flag = 1;
        }
        flagFirst = flag;
        if (index > 0 || indexB > RectSlot_status(item)) {
            flag = 1;
        } else {
            flag = 0;
        }
    }
    Ctrl_setFlagBits1((CtrlBits *)self, flag, flagFirst);
}
