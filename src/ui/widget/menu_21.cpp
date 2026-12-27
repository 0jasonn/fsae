#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "ui/widget/uiobj_create.h"

// Functions in this file (provisional names, role not confirmed):
//   Menu_Init (Menu_Init)

// Menu_Init (0x020be0c4): stores the result of TocChapterList_create in the menu and runs the setup calls; begins the menu
// when ManualTocPanel_getSelectedChapter reports -1, otherwise runs Menu_SetCursorPos.
void Menu_Init(MenuWork *menu) {
    MenuWork *ref;
    TocChapterList *list;

    ref = menu;
    list = (TocChapterList *)TocChapterList_create(&ref);
    menu->itemList = list;
    TocChapterList_load(list, menuManualListName, &menu->sub.manualResources, &ref);
    ManualTocPanel_setChapters(menu->listCtrl, menu->itemList);
    if (ManualTocPanel_getSelectedChapter(menu->listCtrl) != -1) {
        Menu_SetCursorPos(menu);
    } else {
        Menu_Begin(menu);
    }
}

