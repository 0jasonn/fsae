#ifndef ENGINE_LEVEL_TABLE_API_H
#define ENGINE_LEVEL_TABLE_API_H

// Functions defined in src/engine/level_table*.cpp.

#include "engine/entity.h"

extern "C" {
void *ResourceAccessor_deletingDtor(void *self);
void *DrawInfo_getFont(void *self, u32 fontSize);
void ResourceAccessor_dtor(void *self);
}

#endif
