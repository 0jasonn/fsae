#include "engine/functions.h"
#include "global.h"
#include "ui/widget/ctrl_items.h"
#include "ui/widget/ctrl_draw.h"


// ManualTocPanel_drawChapters (0x020bafb4): builds the visible entries of the item list (from the slider's first index,
// at most visible + 1 of them, each with its first child or ctrlEmptyItemText and a flag) and refreshes slider A with them.
void ManualTocPanel_drawChapters(void *self) {
    CtrlItemEntry entries[7];
    s32 i;
    u16 n;
    s32 first;
    ItemsPanel *slider;
    TocChapter *item;

    n = 0;
    first = 0;
    if (((ManualTocPanel *)self)->itemList->count != 0) {
        slider = ((ManualTocPanel *)self)->chapters;
        first = slider->firstItem;
        u16 vis = slider->rowCount;
        u16 limit = (u16)(vis + 1);
        u16 remain = (u16)(((ManualTocPanel *)self)->itemList->count - first);
        n = limit;
        if (remain <= limit) {
            n = remain;
        }
    }
    for (i = 0; i < n; i++) {
        item = &((ManualTocPanel *)self)->itemList->items[first + i];
        entries[i].obj = item->title;
        if (*(u16 *)entries[i].obj == 0) {
            entries[i].obj = ctrlEmptyItemText;
        }
        entries[i].flag = (item->count != 0) ? 1 : 0;
    }
    ItemsPanel_drawChapterRows(((ManualTocPanel *)self)->chapters, entries, n, first);
}
