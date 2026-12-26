#include "sdk/card/card_task.h"
#include "sdk/os/os_sleep_api.h"
#include "sdk/os/engine_halfc_api.h"

void CARDi_RefreshRom(u32 mask) {
    if (!(CARDi_ReadRomStatusCore() & mask)) {
        return;
    }
    CARDi_RefreshRomCore();
    if (CARDi_ReadRomStatusCore() & 0x20) {
        return;
    }
    do {
        if (OSi_IsThreadInitialized && OS_IsAlarmAvailable()) {
            OS_Sleep(1);
        }
    } while (!(CARDi_ReadRomStatusCore() & 0x20));
}
