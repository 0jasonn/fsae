#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "ui/widget/ctrl_select.h"
#include "ui/widget/ctrl_flags.h"

// TODO(headers): this declaration of ManualTocPanel_tryToggleGuide differs from the shared one; see the header restructure report.
extern "C" s32 ManualTocPanel_tryToggleGuide(void *obj, u8 *out);
// TODO(headers): this declaration of ManualTocPanel_toggleList differs from the shared one; see the header restructure report.
extern "C" s32 ManualTocPanel_toggleList(void *obj);

// Functions in this file (provisional names, role not confirmed):
//   Menu_DispatchKeys (Menu_DispatchKeys)

// Menu_DispatchKeys (0x020bd968): dispatches the key bits of the input word at sub+0x3a0 (0x20, 0x10, 0x04, 0x01,
// 0x08) to the menu actions. Returns 1 when an action ran, 0 when nothing was done.
s32 Menu_DispatchKeys(MenuWork *menu) {
    u8 step;
    s32 result;
    u16 keys;

    if (ManualTocPanel_isMoving(menu->listCtrl) != 0) {
        return 0;
    }
    result = 0;
    keys = *(u16 *)((u8 *)menu + 0x403a0);
    if (keys & 0x20) {
        if (ManualTocPanel_selectPrev(menu->listCtrl) != 0) {
            Menu_SetCursorPos(menu);
            result = 1;
        }
    } else if (keys & 0x10) {
        if (ManualTocPanel_selectNext(menu->listCtrl) != 0) {
            Menu_SetCursorPos(menu);
            result = 1;
        }
    } else if (keys & 0x4) {
        result = ManualTocPanel_tryToggleGuide(menu->listCtrl, &step);
        if (result != 0) {
            Menu_Step(menu, step);
        }
    } else if (keys & 0x1) {
        Menu_UpdateView(menu, ManualTocPanel_toggleList(menu->listCtrl));
        result = 1;
    } else if (keys & 0x8) {
        Menu_Finish(menu);
        result = 1;
    }
    return result;
}

// Steps the menu: a nonzero flag starts the menu sequence, otherwise the object at 0x358 is asked and an error
// result (-1) is returned as is. (The original returns the register left by Menu_Begin, so this is void.)
void Menu_Step(MenuWork *menu, s32 flag) {
    s32 result;

    if (flag != 0) {
        Menu_Begin(menu);
        return;
    }
    result = ManualTocPanel_getSelectedChapter(menu->listCtrl);
    if (result == -1) {
        return;
    }
    Menu_SetCursorPos(menu);
}

// Marks the menu as finished (the flag at sub+0x621) and tells the object at 0x358.
void Menu_Finish(MenuWork *menu) {
    ManualTocPanel_pressCloseButton(menu->listCtrl);
    menu->sub.isFinished = 1;
}

// Copies the three table pointers into the menu and points the sub-object at them.
void Menu_SetTable(MenuWork *menu, void *const *table) {
    s32 i;

    for (i = 0; i < 3; i++) {
        menu->textSources[i] = table[i];
    }
    menu->sub.list.textSources = menu->textSources;
}

// Clears video memory before the menu starts. The caller's menu argument is unused here.
void Menu_ClearVram(MenuWork *menu) {
    GX_SetBankForLCDC(0x1ff);
    MIi_CpuClearFast(0, (void *)0x6800000, 0xa4000);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(0xc0, (void *)0x7000000, 0x400);
    MIi_CpuClearFast(0, (void *)0x5000000, 0x400);
    MIi_CpuClearFast(0xc0, (void *)0x7000400, 0x400);
    MIi_CpuClearFast(0, (void *)0x5000400, 0x400);
}
