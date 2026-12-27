#include "global.h"
#include "types.h"
#include "sdk/os/device_flags_api.h"
#include "sdk/os/os_boot.h"

extern u32 OSi_DeviceTypeTable[5]; // device type per boot type

// Returns the device type for the boot type.
u32 OSi_DetectDeviceType(void) {
    return OSi_DeviceTypeTable[OS_GetBootType()];
}

// Returns TRUE if the console type marks an emulator.
BOOL OS_IsRunOnEmulator(void) {
    if ((OS_GetConsoleType() & 0x10000000) != 0) {
        return TRUE;
    }
    return FALSE;
}
