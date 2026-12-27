#include "global.h"
#include "types.h"
#include "sdk/fs/fs_rom.h"

// Read function of a mounted SRL archive: reads relative to the archive base with CARD_ReadRomHashImage.
s32 FSi_ReadSRLCallback(FSArchive *arc, void *dst, u32 src, u32 length) {
    CARD_ReadRomHashImage(FS_GetArchiveBase(arc), dst, src, length);
    return 0;
}
