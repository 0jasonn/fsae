#include "sdk/runtime/runtime_math.h"

// Floating-point environment set-up (_fp_init), empty with software floating point. The crt0 entry point (Entry) calls
// it right before the start-up hook and the static initializers, as TwlSDK's crt0 _start does.
void _fp_init(void) {
}
