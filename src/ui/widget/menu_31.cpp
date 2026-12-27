#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// Shows the page selected in the table of contents: the sub page, or the page of the chapter itself when no sub page is
// selected. Its id is (chapter + 1) << 16 | (sub page + 1).
void Menu_SetCursorPos(MenuWork *menu) {
    s32 row;
    s32 column;
    u32 packed;
    TocChapter *entry;
    void **table;
    const void *data;
    s32 moved;

    row = ManualTocPanel_getSelectedChapter(menu->listCtrl);
    column = ManualTocPanel_getSelectedSubPage(menu->listCtrl);
    entry = &menu->itemList->items[(s16)row];
    if (column == -1) {
        data = entry->pageName;
    } else {
        table = entry->subPageNames;
        data = table[ManualTocPanel_getSelectedSubPage(menu->listCtrl)];
    }
    packed = (u32)(row + 1) << 16 | (u32)(column + 1);
    moved = (s32)menu->sub.pageId > (s32)packed;
    Menu_SwitchPage(menu, data, &menu->sub.manualResources, moved);
    PageHeaderPanel_setText(menu->titleBar, (s32)entry->heading, (u16)row);
    menu->sub.pageId = packed;
}

void Menu_Begin(MenuWork *menu) {
    s32 position;

    Menu_SwitchPage(menu, menuGuidePageName, &menu->sub.commonResources, 1);
    position = MenuList_getPageName(&menu->sub.list);
    PageHeaderPanel_setText(menu->titleBar, position, 0xffff);
    menu->sub.pageId = 0;
}
