#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/fs_dirfile_api.h"
#include "sdk/fs/obj_get24_api.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"
#include "engine/narc_mount.h"

extern "C" u32 Fs_UnmountArchiveWrap(u32 archive);

// Fs_ReleaseArchive (Fs_ReleaseArchive, provisional name): unmounts the archive. When the unmount succeeds it runs
// FS_ReleaseArchiveName on the archive and returns 1, otherwise 0.
s32 Fs_ReleaseArchive(void *archive) {
    if (Fs_UnmountArchiveWrap((u32)archive) == 0) {
        return 0;
    }
    FS_ReleaseArchiveName((FSArchive *)archive);
    return 1;
}

// Fs_GetDirFileOffset (Fs_GetDirFileOffset, provisional name): looks up the directory path. When it is found, returns the base
// offset of the directory (word at +0x64 of the directory) plus the field at +0x24 of the file handle; returns 0 otherwise.
void *Fs_GetDirFileOffset(const void *path) {
    FSFile file;
    NarcArchive *archive;
    s32 offset;
    s32 fieldOffset;

    offset = 0;
    FS_InitFile(&file);
    if (FS_FindDir(&file, (const char *)path)) {
        archive = (NarcArchive *)file.arc;
        fieldOffset = FS_GetFileImageTop(&file);
        offset = (s32)archive->image + fieldOffset;
        FS_CloseFile(&file);
    }
    return (void *)offset;
}
