#include "global.h"
#include "types.h"
#include "sdk/card/card.h"
#include "sdk/os/os_boot.h"
#include "sdk/os/os_lock.h"
#include "sdk/fs/fs_path.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/fs/ret_const_api.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/card/card.h"
#include "sdk/init/init_halt.h"

// Registers the "rom" archive and mounts the card ROM file system on boot type 1, otherwise lets FSi_OverrideRomArchive
// do it. Mounts an empty archive if neither did, and makes "rom:" the current directory.
void FSi_InitRomArchive(u32 dmaNo) {
    FsCardHeaderTables *headerFat;
    FsCardHeaderTables *headerFnt;
    s32 mounted;

    CARD_Init();
    fsRomState.dmaNo = dmaNo;
    fsRomState.lockId = OS_GetLockID();
    FS_InitArchive(&fsRomArchive);
    FS_RegisterArchiveName(&fsRomArchive, fsStrRomArchiveName, 3);
    if (OS_GetBootType() == 1) {
        headerFnt = (FsCardHeaderTables *)CARD_GetOwnRomHeader();
        headerFat = (FsCardHeaderTables *)CARD_GetOwnRomHeader();
        FS_SetArchiveProc(&fsRomArchive, (void *)FsRom_Command, 0x682);
        if (headerFnt->fntOffset != 0xffffffff && headerFnt->fntOffset != 0 && headerFat->fatOffset != 0xffffffff &&
            headerFat->fatOffset != 0) {
            FS_LoadArchive(&fsRomArchive, 0, headerFat->fatOffset, headerFat->fatSize, headerFnt->fntOffset,
                           headerFnt->fntSize, FSi_ReadRomCallback, NULL);
        }
    } else {
        FSi_OverrideRomArchive(&fsRomArchive);
    }
    mounted = (fsRomArchive.flag & 2) != 0;
    if (!mounted) {
        FS_SetArchiveProc(&fsRomArchive, (void *)FSi_EmptyArchiveProc, 0xffffffff);
        FS_LoadArchive(&fsRomArchive, 0, 0, 0, 0, 0, (FSArchiveAccessFunc)FSi_EmptyReadCallback, (FSArchiveAccessFunc)FSi_EmptyWriteCallback);
    }
    FS_SetCurrentDirectory(fsStrRomRootPath);
}
