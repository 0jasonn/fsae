#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// Functions in this file (provisional names, role not confirmed):
//   MenuList_getPageName (MenuList_getPageName)

// MenuList_getPageName (0x020be9e4): the name of the page that the list shows
s32 MenuList_getPageName(MenuList *list) {
    return (s32)list->layout->name;
}
