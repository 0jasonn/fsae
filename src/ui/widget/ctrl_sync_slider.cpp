#include "ui/widget/ctrl_select.h"

// Refresh the second slider after the first slider's selected item changes.
void ManualTocPanel_setupSubPages(void *selfv) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;
    s32 count = 0;
    s32 reset = 0;
    s16 index = self->chapters->selectedIndex;

    if (index != -1) {
        TocChapter *item = self->itemList->items + index;
        count = item->count;
        if (count && !item->pageName) {
            reset = 1;
        }
    }
    ItemsPanel_setItemCount(self->subPages, count);
    ManualTocPanel_drawSubPages(self);
    if (reset) {
        ManualTocPanel_selectSubPage(self, 0);
    }
}
