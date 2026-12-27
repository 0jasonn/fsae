#include "types.h"
#include "engine/functions.h"
#include "global.h"

// Runtime constraint handling of the C library: the violation report and the default handler, which does nothing.

extern "C" void (*__msl_constraint_handler)(void *, void *, s32);
extern void ConstraintHandler_Default(void);

// The callers pass three arguments and discard the result. Parameter types are provisional.
// The name __msl_runtime_constraint_violation_s is provisional.
extern "C" void __msl_runtime_constraint_violation_s(void *a, void *b, s32 c) {
    if (__msl_constraint_handler != NULL) {
        __msl_constraint_handler(a, b, c);
    } else {
        ConstraintHandler_Default();
    }
}

// Empty function (dsd name ConstraintHandler_Default): returns at once.
void ConstraintHandler_Default(void) {
}
