#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"
#include "sdk/fatfs/fatfs.h"

// Initializes the FAT driver the first time it is called.
void FS_InitFatDriver(void) {
    if (fsInitState.fatInitialised != 0) {
        return;
    }
    fsInitState.fatInitialised = 1;
    FSi_InitFatDriver_arm9i();
}
