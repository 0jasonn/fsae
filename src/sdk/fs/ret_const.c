#include "global.h"
#include "types.h"
#include "sdk/fs/ret_const_api.h"

// Returns 4 when arg is 1, otherwise 0x102 (the second argument is in r1).
u32 FSi_EmptyArchiveProc(u32 unused, u32 arg) {
    if (arg == 1) {
        return 4;
    }
    return 0x102;
}

// Returns 4.
u32 FSi_EmptyReadCallback(void) {
    return 4;
}

// Returns 4.
u32 FSi_EmptyWriteCallback(void) {
    return 4;
}
