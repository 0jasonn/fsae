#include "types.h"
#include "sdk/os/os_lock.h"
#include "sdk/os/os_sync_pxi.h"
#include "sdk/mi/mi_memory.h"

// OS_InitLock of the SDK: marks every lock ID free, clears the shared lock area, takes the cartridge and card bus to
// this processor (EXMEMCNT) and synchronises with the other processor twice. Runs once.

void OS_InitLock(void) {
    static BOOL initialized; // .bss 0x02129918
    u32 *lockArea;

    if (initialized != 0) {
        return;
    }
    initialized = 1;
    lockArea = (u32 *)0x02ffffb0;
    lockArea[0] = 0xffffffff;
    lockArea[1] = 0xffff0000;
    OSi_CpuClear32(0, lockArea + 4, 0x28);
    *(volatile u16 *)0x04000204 |= 0x800;
    *(volatile u16 *)0x04000204 |= 0x80;
    OSi_SyncWithOtherProc(0, (OsSyncWork *)(lockArea + 0x10));
    OSi_SyncWithOtherProc(1, (OsSyncWork *)(lockArea + 0x10));
}
