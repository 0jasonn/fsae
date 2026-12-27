#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "ui/widget/ctrl_free_virtual_api.h"

// Ends the pending reset: when sub+0x39c is set, the object at 0x370 is reset and the flag is cleared.
void Menu_Reset(MenuWork *menu) {
    void *self;
    NTPGLayout *pending;

    pending = menu->sub.pageLayout;
    if (pending == NULL) {
        return;
    }
    self = menu;
    Page_delete(&self, pending);
    menu->sub.pageLayout = NULL;
    Menu_SetActive(&menu->sub.list, 0);
}
