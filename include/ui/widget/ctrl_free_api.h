#ifndef UI_WIDGET_CTRL_FREE_API_H
#define UI_WIDGET_CTRL_FREE_API_H

// Functions defined in src/engine/ctrl_free*.cpp.

#include "engine/entity.h"

extern "C" {
void ResPlayerPool_delete(void *holder, void *block);
void TocChapterList_delete(void *holder, void *block);
}

#endif
