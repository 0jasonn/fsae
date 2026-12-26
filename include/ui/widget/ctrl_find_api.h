#ifndef UI_WIDGET_CTRL_FIND_API_H
#define UI_WIDGET_CTRL_FIND_API_H

// Functions defined in src/engine/ctrl_find*.cpp.

#include "engine/entity.h"

extern "C" {
// Look a file of the menu archives up by its path and store its unpacked data in *out. Return the file, 0 on failure.
void *MenuFile_getCellBank(void *out, const void *path);
void *MenuFile_getAnimBank(void *out, const void *path);
void *MenuFile_getCharacterData(void *out, const void *path);
void *MenuFile_getPaletteData(void *out, const void *path);
void *MenuFile_getScreenData(void *out, const void *path);
}

#endif
