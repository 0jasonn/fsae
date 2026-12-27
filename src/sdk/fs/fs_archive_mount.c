#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"

// Returns the archive name, which is stored in place up to 3 characters and behind a pointer when longer.
const char *FS_GetArchiveName(FSArchive *arc) {
    if (arc->name.ptr[3] != 0) {
        return arc->name.longName;
    }
    return (const char *)arc;
}

// Attaches the context and command table to the archive, sends it the mount command and marks it mounted; returns 1.
s32 FS_MountArchive(FSArchive *arc, FSArchiveContext *context, const FSArchiveVtbl *vtbl) {
    FSFile file;

    arc->context = context;
    arc->vtbl = vtbl;
    FS_InitFile(&file);
    file.arc = arc;
    FSi_InvokeArchiveCommand(&file, 0x11);
    arc->flag |= 2;
    return 1;
}
