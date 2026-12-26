#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// 0x18-byte entry of the cursor table pointed to by the word at menu+0x348 (provisional layout).
typedef struct MenuCursorEntry {
    /* 00 */ u32 pageName;
    /* 04 */ u8 unk_04[4];
    /* 08 */ u32 heading;
    /* 0c */ u32 *subPageNames;
    /* 10 */ u8 unk_10[8];
} MenuCursorEntry;

// Looks up the cell at (row, column) of the cursor table, packs the cell as (row + 1) << 16 | (column + 1), and
// updates the cursor state of the menu sub-object. The data passed to Menu_SwitchPage is the table value for the
// column, or the entry's own value when the column is -1.
void Menu_SetCursorPos(MenuWork *menu) {
    s32 row;
    s32 column;
    u32 packed;
    MenuCursorEntry *entry;
    u32 *table;
    const void *data;
    s32 moved;

    row = ManualTocPanel_getSelectedChapter(menu->listCtrl);
    column = ManualTocPanel_getSelectedSubPage(menu->listCtrl);
    entry = (MenuCursorEntry *)((u8 *)*(void **)*(void **)((u8 *)menu + 0x348) + (s16)row * 0x18);
    if (column == -1) {
        data = (const void *)entry->pageName;
    } else {
        table = entry->subPageNames;
        data = (const void *)table[ManualTocPanel_getSelectedSubPage(menu->listCtrl)];
    }
    packed = (u32)(row + 1) << 16 | (u32)(column + 1);
    moved = (s32)menu->sub.pageId > (s32)packed;
    Menu_SwitchPage(menu, data, menu->sub.resources + (0x500 - 0x3f8), moved);
    PageHeaderPanel_setText(menu->titleBar, entry->heading, (u16)row);
    menu->sub.pageId = packed;
}

void Menu_Begin(MenuWork *menu) {
    s32 position;

    Menu_SwitchPage(menu, menuGuidePageName, menu->sub.resources, 1);
    position = Menu_GetPosition(&menu->sub.list);
    PageHeaderPanel_setText(menu->titleBar, position, 0xffff);
    menu->sub.pageId = 0;
}
