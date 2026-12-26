#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_select.h"
#include "ui/widget/menu.h"

static inline TocChapter *Ctrl_itemAt(ManualTocPanel *self, s16 index) {
    return &self->itemList->items[index];
}

#pragma opt_common_subs off

// ManualTocPanel_selectPrev (0x020bb450, provisional name): the counterpart of ManualTocPanel_selectNext. Returns 0 when the
// flag at +0xad is set or the list slider is before the first item. Otherwise it moves the second slider back inside
// the current item when that is possible, else it moves the list slider to the previous item (setting the second
// slider to its last entry and selecting it). It returns 5 when something moved (pool entry 2 is acquired and 10 is
// stored at +0x18 of the object at +0x70), otherwise 0 (pool entry 5 is acquired).
s32 ManualTocPanel_selectPrev(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    TocChapter *item;
    TocChapter *prev;
    s32 result = 0;
    s32 index;
    s32 sliderBIndex;
    s16 prevIndex;

    if (self->isListOpen != 0) {
        return result;
    }
    index = self->chapters->selectedIndex;
    if (index >= 0) {
        item = self->itemList->items + index;
        sliderBIndex = self->subPages->selectedIndex;
        if (item->count == 0 || sliderBIndex == TocChapter_getFirstSubPage(item)) {
            if (index <= 0) {
                goto done;
            }
            prevIndex = (s16)(index - 1);
            ManualTocPanel_selectChapter(self, prevIndex);
            prev = Ctrl_itemAt(self, prevIndex);
            if (prev->count != 0) {
                ManualTocPanel_selectSubPage(self, (s16)(prev->count - 1));
            }
            ManualTocPanel_moveCursor(self, 0);
        } else {
            ManualTocPanel_selectSubPage(self, (s16)(sliderBIndex - 1));
        }
        result = 5;
    }
done:
    if (result != 0) {
        ManualTocPanel_setGuideShown(self, 0);
        ManualTocPanel_updatePrevNext(self);
        self->prevButton->pressTimer = 10;
        Menu_AcquirePoolEntry(self->soundPool, 2, 0x80);
    } else {
        Menu_AcquirePoolEntry(self->soundPool, 5, 0x80);
    }
    return result;
}

#pragma opt_common_subs reset
