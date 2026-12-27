#ifndef UI_WIDGET_MENU_RELEASE_H
#define UI_WIDGET_MENU_RELEASE_H

// Menu cleanup helpers near 0x020bc6c4 (provisional names).

#include "engine/functions.h"
#include "ui/widget/menu.h"

extern "C" {
MenuWork *Menu_releaseBlocks(MenuWork *menu);
}

// Subobject cleanup entry points (C++ linkage: the original names are mangled; defined in menu_list.cpp and menu_pool.cpp).
void Menu_Reset(MenuWork *menu);
void Menu_NoOp(void);
void Menu_NoOp2(void);

#endif
