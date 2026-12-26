#ifndef ENGINE_MENU_INIT_H
#define ENGINE_MENU_INIT_H

#include "engine/functions.h"
#include "ui/widget/menu.h"
#include "ui/widget/uiobj_init.h"

void Menu_ClearPair(u32 *pair);
void Menu_ClearList(MenuList *list);
void Menu_ClearCells(TouchFilter *cells);

extern "C" {
u8 *Menu_InitState(u8 *self);
}

#endif
