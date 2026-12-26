#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "ui/widget/ctrl_free_virtual_api.h"

// Ends the pending reset: when sub+0x39c is set, the object at 0x370 is reset and the flag is cleared.
void Menu_Reset(MenuWork *menu) {
    void *self;
    s32 pending;

    pending = menu->sub.pageLayout;
    if (pending == 0) {
        return;
    }
    self = menu;
    Page_delete(&self, (void *)pending);
    menu->sub.pageLayout = 0;
    Menu_SetActive(&menu->sub.list, 0);
}
