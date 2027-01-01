#include "global.h"
#include "types.h"
#include "sdk/os/device_flags_api.h"

// Device flags, -1 until the first query; the word in front of them has no reader left
typedef struct DeviceFlags {
    u32 unk_00;
    u32 flags;
} DeviceFlags;

static DeviceFlags OSi_ConsoleTypeCache = {0xffffffff, 0xffffffff};

// OS_GetConsoleType() (0x02017f64): on the first call sets the flags to 0x1800004 and ors in the detected device type;
// returns the flags.
u32 OS_GetConsoleType(void) {
    if (OSi_ConsoleTypeCache.flags != 0xffffffff) {
        return OSi_ConsoleTypeCache.flags;
    }
    OSi_ConsoleTypeCache.flags = 0x1800004;
    return OSi_ConsoleTypeCache.flags |= OSi_DetectDeviceType();
}
