#include "engine/functions.h"
#include "global.h"
#include "types.h"

// Small functions of the manual viewer's widget library.

// ResPlayerPool_release() (0x020bc1fc, provisional name): does nothing
extern "C" void ResPlayerPool_release(void);
void ResPlayerPool_release(void) {
}
