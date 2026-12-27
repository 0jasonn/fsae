#include "global.h"
#include "types.h"
#include "sdk/fs/fs_rom.h"

// Reports no capability flags.
s32 FSi_ROMFAT_GetArchiveCaps(FSArchive *arc, u32 *caps) {
    *caps = 0;
    return 0;
}
