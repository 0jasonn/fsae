#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ui_element.h"

// ctrl_setlist: function ManualTocPanel_setChapters (0x020ba948), provisional name.

extern "C" void ManualTocPanel_selectChapter(void *self, s32 value);

// ManualTocPanel_setChapters(self, list) (0x020ba948, provisional name): stores list at +0x14, sets up slider A for its count, then
// resets slider A to index 0 and calls ManualTocPanel_moveCursor when the list is not empty, otherwise calls ManualTocPanel_setupSubPages; finally
// calls ManualTocPanel_updatePrevNext
extern "C" void ManualTocPanel_setChapters(void *selfv, TocChapterList *list);
void ManualTocPanel_setChapters(void *selfv, TocChapterList *list) {
    ManualTocPanel *self = (ManualTocPanel *)selfv;

    self->itemList = list;
    ItemsPanel_setItemCount(self->chapters, list->count);
    ManualTocPanel_drawChapters(self);
    if (self->itemList->count != 0) {
        ManualTocPanel_selectChapter(self, 0);
        ManualTocPanel_moveCursor(self, 1);
    } else {
        ManualTocPanel_setupSubPages(self);
    }
    ManualTocPanel_updatePrevNext(self);
}
