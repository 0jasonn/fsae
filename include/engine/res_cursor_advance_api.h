#ifndef ENGINE_RES_CURSOR_ADVANCE_API_H
#define ENGINE_RES_CURSOR_ADVANCE_API_H

// Functions defined in src/engine/res_cursor.cpp.

#include "types.h"
#include "engine/res_anim.h"

extern "C" {
void ResCursor_Advance(ResAnimCursor *cursor);
}

#endif
