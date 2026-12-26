#include "types.h"
#include "engine/functions.h"
#include "ui/widget/ctrl_scroll.h"
#include "ui/widget/ctrl_draw.h"

// Item list of one page (0x18 bytes): the strings and their count
typedef struct CtrlListItems {
    u8 unk_00[0x10];
    const u16 **texts;     // 0x10
    u16 count;             // 0x14
    u8 unk_16[2];
} CtrlListItems;

typedef struct CtrlListTable {
    CtrlListItems *entries;
} CtrlListTable;

typedef struct CtrlListObj {
    u8 unk_00[0x14];
    CtrlListTable *table;  // 0x14
    u8 unk_18[0x44];
    CtrlPanel *slider;     // 0x5c: its selectedIndex picks the page
    CtrlPanel *panel;      // 0x60: list pane; the s16 at +0x22 is the first item shown
} CtrlListObj;

static inline u16 MinU16(u16 a, u16 b) {
    return a > b ? b : a;
}

// Ctrl_drawVisibleItems(self) (0x020bb080, provisional name): collects the visible items of the selected page and draws them into the list pane's rows
void Ctrl_drawVisibleItems(void *self) {
    CtrlListObj *obj = (CtrlListObj *)self;
    CtrlItemEntry rows[7];
    s32 count = 0;
    s16 start = 0;
    CtrlListItems *items = NULL;
    s32 index = obj->slider->selectedIndex;
    s32 i;

    if (index != -1) {
        CtrlPanel *panel = obj->panel;
        items = &obj->table->entries[(s16)index];
        start = *(s16 *)&panel->unk_22;
        count = MinU16(items->count - start, panel->rowCount + 1);
    }
    for (i = 0; i < count; i++) {
        rows[i].obj = (void *)items->texts[start + i];
        if (*(const u16 *)rows[i].obj == 0) {
            rows[i].obj = ctrlEmptyItemText;
        }
        rows[i].flag = 0;
    }
    Ctrl_drawListRows(obj->panel, rows, count, start);
}
