#include "engine/functions.h"
#include "sdk/card/card_task.h"
#include "sdk/os/os_lock.h"

void CARDi_InitRom(void) {
    data_0217e004.readFunction = CARDi_ReadRomWithCPU;
    if (OS_GetBootType() == 1 && *(u32 *)((u8 *)CARD_GetOwnRomHeader() + 0x80) != 0) {
        u16 lockId = OS_GetLockID();
        CARD_LockRom(lockId);
        CARDi_ReadRomWithCPU(0, data_0217e030, *(u32 *)((u8 *)CARD_GetOwnRomHeader() + 0x80), 0x88);
        G3C_Direct1(lockId);
        OS_ReleaseLockID(lockId);
    }
    func_0218aa9c();
}
