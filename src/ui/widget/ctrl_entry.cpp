#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ctrl_draw.h"

// ctrl_entry: function ManualTocPanel_getChapterRow (0x020b9fac), provisional name.

// ManualTocPanel_getChapterRow(list, index) (0x020b9fac, provisional name): returns the title of chapter index of list, or
// ctrlEmptyItemText when it is empty, and whether the chapter has sub pages
CtrlItemEntry ManualTocPanel_getChapterRow(void *list, s16 index) {
    TocChapter *item = ((TocChapterList *)list)->items + index;
    CtrlItemEntry entry;

    entry.obj = item->title;
    if (*(u16 *)entry.obj == 0) {
        entry.obj = ctrlEmptyItemText;
    }
    entry.flag = (item->count != 0) ? 1 : 0;
    return entry;
}
