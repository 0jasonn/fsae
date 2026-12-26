#ifndef ENGINE_PACKED_SET_API_H
#define ENGINE_PACKED_SET_API_H

// Functions defined in src/engine/packed_set*.cpp.

#include "engine/entity.h"

extern "C" {
void ResourceAccessor_ctor(void *self);
void ResourceAccessor_baseDtor(void *self);
void ResourceVariant_toString(void *self, s32 value);
void ResourceType_toString(void *self, u32 value);
}

#endif
