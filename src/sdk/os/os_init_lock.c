#include "types.h"
#include "sdk/os/os_lock.h"
#include "sdk/os/os_sync_pxi.h"
#include "sdk/mi/mi_memory.h"

// Runs once: marks all lock IDs free, clears the shared lock area, sets the ownership bits in EXMEMCNT and synchronizes
// with the ARM7 twice.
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
    MIi_CpuClear32(0, lockArea + 4, 0x28);
    *(volatile u16 *)0x04000204 |= 0x800;
    *(volatile u16 *)0x04000204 |= 0x80;
    OSi_SyncWithOtherProc(0, (OsSyncWork *)(lockArea + 0x10));
    OSi_SyncWithOtherProc(1, (OsSyncWork *)(lockArea + 0x10));
}
