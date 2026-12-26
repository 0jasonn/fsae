#ifndef UI_WIDGET_MENU_UPDATE_BACKGROUNDS_H
#define UI_WIDGET_MENU_UPDATE_BACKGROUNDS_H

#include "engine/entity.h"
#include "ui/widget/menu.h"

typedef void (*MenuSpanCallback)(void *dst, s32 offset, s32 size);

extern "C" {
void Menu_UpdateBackgrounds(MenuWork *menu, s32 a);
void MenuList_writeRows(void *owner, const s16 *pos, MenuSpanCallback writeSpan);
}

#endif
