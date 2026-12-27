#include "engine/functions.h"
#include "global.h"
#include "types.h"

// Returns the absolute value. (Provisional name.)
s32 abs_s32(s32 value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}
