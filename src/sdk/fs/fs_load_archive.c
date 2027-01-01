#include "global.h"
#include "types.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/card/card.h"

// Interface of an archive in the format of the card ROM, by command number
const FSArchiveVtbl fsRomArchiveInterface = {{
    FSi_ROMFAT_ReadFile, FSi_ROMFAT_WriteFile,
    FSi_ROMFAT_SeekDirectory, FSi_ROMFAT_ReadDirectory,
    FSi_ROMFAT_FindPath, FSi_ROMFAT_GetPath,
    FSi_ROMFAT_OpenFileFast, FSi_ROMFAT_OpenFileDirect,
    FSi_ROMFAT_CloseFile, FSi_ROMFAT_Activate,
    FSi_ROMFAT_Idle, FSi_ROMFAT_Suspend,
    FSi_ROMFAT_Resume, FSi_ROMFAT_OpenFile,
    FSi_ROMFAT_SeekFile, FSi_ROMFAT_GetFileLength,
    FSi_ROMFAT_GetFilePosition, NULL,
    FSi_ROMFAT_Unmount, FSi_ROMFAT_GetArchiveCaps,
    NULL, NULL,
    NULL, FSi_ROMFAT_GetPathInfo,
    NULL, NULL,
    NULL, NULL,
    FSi_ROMFAT_GetArchiveResource, NULL,
    NULL, NULL,
    FSi_ROMFAT_OpenDirectory, FSi_ROMFAT_CloseDirectory,
}};

// Mounts a ROM-format archive at base with the given table positions; NULL access functions mean memory copies. Returns
// 1.
s32 FS_LoadArchive(FSArchive *arc, u32 base, u32 fat, u32 fatSize, u32 fnt, u32 fntSize, FSArchiveAccessFunc read,
                   FSArchiveAccessFunc write) {
    arc->ownContext.base = base;
    arc->ownContext.t.fatSize = fatSize;
    arc->ownContext.t.fntSize = fntSize;
    arc->ownContext.t.fnt = fnt;
    arc->ownContext.t.fntOriginal = fnt;
    arc->ownContext.t.fat = fat;
    arc->ownContext.read = read ? read : FSi_ReadMemCallback;
    arc->ownContext.write = write ? write : (FSArchiveAccessFunc)FSi_WriteMemCallback;
    arc->ownContext.t.loadedTables = NULL;
    arc->ownContext.t.fatOriginal = fat;
    return FS_MountArchive(arc, &arc->ownContext, &fsRomArchiveInterface);
}
