#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// TODO(headers): this declaration of TocChapterList_create differs from the shared one (ui/widget/uiobj_create.h returns
// void *); see the header restructure report.
extern "C" s32 TocChapterList_create(void *ref);
// TODO(headers): this declaration of TocChapterList_load differs from the shared one;
// see the header restructure report.
extern "C" void TocChapterList_load(s32 value, void *data, void *obj, void *ref);
// TODO(headers): this declaration of ManualTocPanel_setChapters differs from the shared one; see the header restructure report.
extern "C" void ManualTocPanel_setChapters(void *obj, s32 value);

// Functions in this file (provisional names, role not confirmed):
//   Menu_Init (Menu_Init)

// Menu_Init (0x020be0c4): stores the result of TocChapterList_create in the menu and runs the setup calls; begins the menu
// when ManualTocPanel_getSelectedChapter reports -1, otherwise runs Menu_SetCursorPos.
void Menu_Init(MenuWork *menu) {
    MenuWork *ref;
    s32 value;

    ref = menu;
    value = TocChapterList_create(&ref);
    *(s32 *)((u8 *)menu + 0x348) = value;
    TocChapterList_load(value, menuManualListName, (u8 *)menu + 0x40500, &ref);
    ManualTocPanel_setChapters(menu->listCtrl, *(s32 *)((u8 *)menu + 0x348));
    if (ManualTocPanel_getSelectedChapter(menu->listCtrl) != -1) {
        Menu_SetCursorPos(menu);
    } else {
        Menu_Begin(menu);
    }
}

