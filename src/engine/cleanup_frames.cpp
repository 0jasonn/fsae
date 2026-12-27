#pragma exceptions on

#include "sdk/runtime/cxx_exception.h"
#include "engine/record_cursor.h"

// Array construction and destruction, including compiler-generated catch landing pads.
void __cxa_vec_ctor(void *array, s32 count, u32 size, void *ctor, void *dtor) {
    typedef void (*Callback)(u32);
    Callback construct = (Callback)ctor;
    u32 start = (u32)array;
    if (!construct) return;
    if (dtor) {
        u32 cursor = start;
        try {
            while (count != 0) {
                construct(cursor);
                cursor += size;
                --count;
            }
        } catch (...) {
            __cxa_vec_partial_cleanup(start, cursor, size, (Callback)dtor);
            throw;
        }
    } else {
        while (count != 0) {
            construct(start);
            start += size;
            --count;
        }
    }
}

// Destroys count elements of step bytes from last to first; a destructor that throws leads to CallHook_0200c55c.
extern "C" void __cxa_vec_cleanup(void *array, s32 count, u32 step, void *dtor) {
    typedef void (*Callback)(u32);
    Callback callback = (Callback)dtor;
    if (callback) {
        u32 cursor = (u32)array + count * step;
        try {
            while (count != 0) {
                cursor -= step;
                callback(cursor);
                --count;
            }
        } catch (...) {
            CallHook_0200c55c();
        }
    }
}
