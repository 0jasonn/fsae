#ifndef ENGINE_PACKED_RESET_API_H
#define ENGINE_PACKED_RESET_API_H

// Functions defined in src/engine/packed_reset*.cpp.

#include "engine/entity.h"

extern "C" {
void *ArcResourceAccessor_deletingDtor(void *self);
void *ArcResourceAccessor_dtor(void *self);
}

#endif
