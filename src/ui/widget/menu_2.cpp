#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// Forward to the sub-screen and main-screen BG3 writers.

void Menu_Bg3WriteA(void *source, s32 offset, s32 size) {
    GXS_LoadBG3Scr(source, offset, size);
}

void Menu_Bg3WriteB(void *source, s32 offset, s32 size) {
    GX_LoadBG3Scr(source, offset, size);
}

// Handles one input request: the event kind picks an action, then pressed sets the state and released clears it.
s32 Menu_HandleInput(MenuWork *menu, MenuInput *input) {
    MenuEvent event;
    s32 handled;

    handled = ManualTocPanel_handleInput(menu->listCtrl, &event, input);
    if (handled != 0) {
        switch (event.kind) {
        case 1:
            Menu_Finish(menu);
            break;
        case 2:
            Menu_UpdateView(menu, event.value == 1);
            break;
        case 3:
            Menu_Step(menu, event.value == 1);
            break;
        case 4:
        case 5:
            Menu_SetCursorPos(menu);
            break;
        }
        if (input->pressed != 0) {
            menu->sub.state = 2;
        }
    }
    if (input->released != 0) {
        menu->sub.state = 0;
        handled = 1;
    }
    return handled;
}

// Second input handler: kind 0 with pressed starts the timer block at 0xfc, kind 1 sets the active state, and released clears it.
s32 Menu_HandleInputB(MenuWork *menu, MenuInput *input) {
    MenuEventB event;
    s32 handled;

    if (menu->scrollButtons == NULL) {
        return 0;
    }
    handled = 0;
    if (ScrollButton_handleInput(menu->scrollButtons, &event, input) != 0) {
        handled = 1;
        switch (event.kind) {
        case 1:
            if (menu->sub.state != 1) {
                menu->sub.list.scrollStarted = 1;
                menu->sub.state = 1;
            }
            MenuList_scrollByKeys(&menu->sub.list, event.a, event.b);
            break;
        case 0:
            if (input->pressed != 0) {
                Menu_AcquirePoolEntry(menu->soundPool, 5, 0x80);
            }
            break;
        }
        if (input->released != 0) {
            menu->sub.state = 0;
        }
    }
    return handled;
}
