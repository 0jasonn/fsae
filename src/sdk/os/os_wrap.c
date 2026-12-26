#include "global.h"
#include "types.h"
#include "sdk/os/os_wrap_api.h"
#include "sdk/os/os_boot.h"

// Tail call to OSi_InitCommon.
void OS_Init(void) {
    OSi_InitCommon();
}
