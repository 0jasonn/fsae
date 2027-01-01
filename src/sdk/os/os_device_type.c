#include "global.h"
#include "types.h"
#include "sdk/os/device_flags_api.h"
#include "sdk/os/os_boot.h"

// Device type per boot type
static const u32 sDeviceTypes[] = {0, 0x20000, 0x4000, 0x40000, 0x8000};

// Returns the device type for the boot type.
u32 OSi_DetectDeviceType(void) {
    return sDeviceTypes[OS_GetBootType()];
}

// Returns TRUE if the console type marks an emulator.
BOOL OS_IsRunOnEmulator(void) {
    if ((OS_GetConsoleType() & 0x10000000) != 0) {
        return TRUE;
    }
    return FALSE;
}
