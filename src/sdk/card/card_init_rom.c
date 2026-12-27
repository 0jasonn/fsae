#include "sdk/card/card_task.h"
#include "sdk/os/os_lock.h"

// Selects the CPU ROM reader; when booted from a card, reads the 0x88-byte signature of the own ROM if the header gives
// its offset; then calls CARDi_CheckRomHashArena.
void CARDi_InitRom(void) {
    cardRomState.readFunction = CARDi_ReadRomWithCPU;
    if (OS_GetBootType() == 1 && *(u32 *)((u8 *)CARD_GetOwnRomHeader() + 0x80) != 0) {
        u16 lockId = OS_GetLockID();
        CARD_LockRom(lockId);
        CARDi_ReadRomWithCPU(0, CARDi_OwnSignature, *(u32 *)((u8 *)CARD_GetOwnRomHeader() + 0x80), 0x88);
        CARD_UnlockRom(lockId);
        OS_ReleaseLockID(lockId);
    }
    CARDi_CheckRomHashArena();
}
