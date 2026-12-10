#include "global.h"
#include "types.h"
#include "sdk/os/os_wrap_api.h"
#include "sdk/os/os_boot.h"

// Tail call to OSi_InitCommon.
u32 Os_InitCommonWrap(u32 a, u32 b, u32 c, u32 d) {
    return OSi_InitCommon(a, b, c, d);
}
