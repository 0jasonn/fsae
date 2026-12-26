#include "sdk/os/os_boot.h"

s32 OS_IsAvailableWireless(void) {
    return OSi_IsAvailableWireless_arm9i();
}

s32 OS_IsForceDisableWireless(void) {
    return OSi_IsForceDisableWireless_arm9i();
}
