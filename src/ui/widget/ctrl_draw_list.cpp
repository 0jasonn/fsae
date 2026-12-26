#include "types.h"
#include "engine/functions.h"
#include "ui/widget/ctrl_scroll.h"
#include "ui/widget/ctrl_draw.h"

static inline u16 MinU16(u16 a, u16 b) {
    return a > b ? b : a;
}

// ManualTocPanel_drawSubPages(self) (0x020bb080, provisional name): collects the visible items of the selected page and draws them into the list pane's rows
void ManualTocPanel_drawSubPages(void *self) {
    ManualTocPanel *obj = (ManualTocPanel *)self;
    CtrlItemEntry rows[7];
    s32 count = 0;
    s16 start = 0;
    TocChapter *items = NULL;
    s32 index = obj->chapters->selectedIndex;
    s32 i;

    if (index != -1) {
        ItemsPanel *panel = obj->subPages;
        items = &obj->itemList->items[(s16)index];
        start = panel->firstItem;
        count = MinU16(items->count - start, panel->rowCount + 1);
    }
    for (i = 0; i < count; i++) {
        rows[i].obj = (void *)items->subTitles[start + i];
        if (*(const u16 *)rows[i].obj == 0) {
            rows[i].obj = ctrlEmptyItemText;
        }
        rows[i].flag = 0;
    }
    ItemsPanel_drawSubPageRows(obj->subPages, rows, count, start);
}
