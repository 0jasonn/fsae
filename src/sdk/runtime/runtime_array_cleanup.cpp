#pragma exceptions on

#include "sdk/runtime/cxx_exception.h"
#include "engine/record_cursor.h"

// The original runtime retains these landing pads with an empty exception table.
extern "C" void __cxa_vec_partial_cleanup(u32 start, u32 end, u32 step, void (*callback)(u32)) {
    try {
        while (end > start) {
            end -= step;
            callback(end);
        }
    } catch (...) {
        CallHook_0200c55c();
    }
}
