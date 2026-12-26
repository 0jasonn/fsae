#include "types.h"

extern "C" void (*__msl_constraint_handler)(void *, void *, s32);
extern void Stub_02008138(void);

// The callers pass three arguments and discard the result. Parameter types are provisional.
// The name __msl_runtime_constraint_violation_s is provisional.
extern "C" void __msl_runtime_constraint_violation_s(void *a, void *b, s32 c) {
    if (__msl_constraint_handler != NULL) {
        __msl_constraint_handler(a, b, c);
    } else {
        Stub_02008138();
    }
}
