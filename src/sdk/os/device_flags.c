#include "global.h"
#include "types.h"
#include "sdk/os/device_flags_api.h"

// Device flags at OSi_ConsoleTypeCache (+4): -1 until the first query.
typedef struct DeviceFlags {
    u32 unk_00;
    u32 flags;
} DeviceFlags;

extern DeviceFlags OSi_ConsoleTypeCache;

// OS_GetConsoleType() (0x02017f64): on the first call sets the flags to 0x1800004 and ors in the detected device type;
// returns the flags.
u32 OS_GetConsoleType(void) {
    if (OSi_ConsoleTypeCache.flags != 0xffffffff) {
        return OSi_ConsoleTypeCache.flags;
    }
    OSi_ConsoleTypeCache.flags = 0x1800004;
    return OSi_ConsoleTypeCache.flags |= OSi_DetectDeviceType();
}
