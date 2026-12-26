#include "ui/widget/ctrl_select.h"
#include "ui/widget/ctrl_flags.h"
void ManualTocPanel_updatePrevNext(void *ptr) {
    ManualTocPanel *self = (ManualTocPanel *)ptr;
    s32 flag = 0, flagFirst = 0;
    s32 index = self->chapters->selectedIndex;
    if (index >= 0) {
        TocChapterList *list = self->itemList;
        s32 indexB = self->subPages->selectedIndex;
        TocChapter *item = &list->items[index];
        if ((index + 1 < list->count) || (indexB + 1 < item->count)) {
            flag = 1;
        }
        flagFirst = flag;
        if (index > 0 || indexB > TocChapter_getFirstSubPage(item)) {
            flag = 1;
        } else {
            flag = 0;
        }
    }
    ManualTocPanel_enablePrevNext(self, flag, flagFirst);
}
