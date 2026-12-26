#include "engine/functions.h"
#include "ui/widget/menu_direction_input.h"
#include "ui/widget/menu.h"
#include "ui/widget/ctrl_flags.h"

extern "C" {
void ScrollButton_setPressed(void *obj, u8 first, u8 second);
}

// Handle pressed or held vertical-scroll input; state names follow the provisional menu model.
extern "C" s32 Menu_HandleScrollKeys(MenuWork *menu) {
    u8 up;
    u8 down;
    s32 handled;
    s32 state;
    u16 keys;

    if (ManualTocPanel_isMoving(menu->listCtrl) != 0) {
        return 0;
    }

    state = menu->sub.state;
    up = 0;
    down = up;
    handled = up;
    if (state == 0) {
        keys = menu->sub.keys.pressed;
        if (keys & 0x40) {
            up = 1;
        } else if (keys & 0x80) {
            down = 1;
        }
        if (up != 0 || down != 0) {
            if (MenuList_scrollByKeys(&menu->sub.list, up, down) != 0) {
                menu->sub.state = 4;
                handled = 1;
                ScrollButton_setPressed(menu->scrollButtons, up, down);
                menu->sub.list.scrollStarted = 1;
            } else {
                Menu_AcquirePoolEntry((u8 *)menu + 0xfc, 5, 0x80);
            }
        }
    } else if (state == 4) {
        keys = menu->sub.keys.held;
        if (keys & 0x40) {
            up = 1;
        } else if (keys & 0x80) {
            down = 1;
        }
        if (up != 0 || down != 0) {
            handled = 1;
            MenuList_scrollByKeys(&menu->sub.list, up, down);
        } else {
            menu->sub.state = 0;
            ScrollButton_setPressed(menu->scrollButtons, 0, 0);
        }
    }
    return handled;
}
