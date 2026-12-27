#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// Functions in this file (provisional names, role not confirmed):
//   Menu_GetPosition (Menu_GetPosition)

// Menu_GetPosition (0x020be9e4): the name of the page that the list shows
s32 Menu_GetPosition(MenuList *list) {
    return (s32)list->layout->name;
}
