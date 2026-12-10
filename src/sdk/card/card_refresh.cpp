#include "sdk/card/card_task.h"
#include "sdk/os/os_sleep_api.h"
#include "sdk/os/engine_halfc_api.h"

extern "C" void CARDi_RefreshRom(u32 mask) {
    if (!(CARDi_ReadRomStatusCore() & mask)) {
        return;
    }
    CARDi_RefreshRomCore();
    if (CARDi_ReadRomStatusCore() & 0x20) {
        return;
    }
    do {
        if (data_02129928 && Engine_ReadHalfC()) {
            Os_SleepAlarm(1);
        }
    } while (!(CARDi_ReadRomStatusCore() & 0x20));
}
