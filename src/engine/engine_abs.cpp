#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/engine_abs_api.h"

// Returns the absolute value.
s32 AbsS32(s32 value) {
    return value < 0 ? -value : value;
}
