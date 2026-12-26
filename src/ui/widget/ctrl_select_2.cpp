#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_select.h"
#include "ui/widget/menu.h"

// ctrl_select: function ManualTocPanel_selectNext (0x020bb56c), provisional name ManualTocPanel_selectNext. Moves the selection to the
// next item: first the second slider inside the current item, then the list slider to the next item.

// ManualTocPanel_selectNext(self) (0x020bb56c, provisional name): returns 0 when the flag at +0xad is set or nothing could
// move, 5 when the second slider moved, 4 when the list slider moved to the next item (and the item was selected).
// The pool entry 2 or 5 is then acquired, with 10 stored at +0x18 of the object at +0x74 when something moved.
s32 ManualTocPanel_selectNext(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    TocChapter *item;
    s32 result = 0;
    s32 index;

    if (self->isListOpen != 0) {
        return result;
    }
    index = self->chapters->selectedIndex;
    if (index == -1 || (item = self->itemList->items + index)->count == 0 ||
        self->subPages->selectedIndex + 1 >= item->count) {
        if ((s32)self->itemList->count > (s16)(index + 1)) {
            ManualTocPanel_selectChapter(self, (s16)(index + 1));
            ManualTocPanel_moveCursor(self, 0);
            result = 4;
        }
    } else {
        ManualTocPanel_selectSubPage(self, (s16)(self->subPages->selectedIndex + 1));
        result = 5;
    }
    if (result != 0) {
        ManualTocPanel_setGuideShown(self, 0);
        ManualTocPanel_updatePrevNext(self);
        self->nextButton->pressTimer = 10;
        Menu_AcquirePoolEntry(self->soundPool, 2, 0x80);
    } else {
        Menu_AcquirePoolEntry(self->soundPool, 5, 0x80);
    }
    return result;
}
