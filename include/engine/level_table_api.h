#ifndef ENGINE_LEVEL_TABLE_API_H
#define ENGINE_LEVEL_TABLE_API_H

// Functions defined in src/engine/level_table*.cpp.

#include "engine/entity.h"

extern "C" {
void *DrawInfo_getFont(void *self, u32 fontSize);
}

#endif
