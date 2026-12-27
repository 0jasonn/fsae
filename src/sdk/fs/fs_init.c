#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_rom.h"

// Loads the file tables of the ROM archive into mem (calls FS_LoadArchiveTables). (Provisional name.)
u32 FS_LoadTable(void *mem, u32 size) {
    return FS_LoadArchiveTables(&fsRomArchive, mem, size);
}

// Initializes the file system once: the FAT driver, the ROM archive (read with DMA channel dmaNo) and the overlay
// information.
void FS_Init(u32 dmaNo) {
    if (fsInitState.fsInitialised != 0) {
        return;
    }
    fsInitState.fsInitialised = 1;
    FS_InitFatDriver();
    FSi_InitRomArchive(dmaNo);
    FSi_InitOverlay();
}
