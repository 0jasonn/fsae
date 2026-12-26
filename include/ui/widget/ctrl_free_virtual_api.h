#ifndef UI_WIDGET_CTRL_FREE_VIRTUAL_API_H
#define UI_WIDGET_CTRL_FREE_VIRTUAL_API_H

// Functions defined in src/engine/ctrl_free_virtual*.cpp.

#include "engine/entity.h"

extern "C" {
void ScrollIndicator_delete(void *holder, void *block);
void Page_delete(void *holder, void *block);
}

#endif
