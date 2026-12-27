#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_open.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/mi/mi_memory.h"

// Directory access of the FS library: open, close and read a directory (FS_OpenDirectory, FS_CloseDirectory,
// FS_ReadDirectory).

// Opens the directory at path with mode; returns TRUE on success.
s32 FS_OpenDirectory(FSFile *dir, const char *path, u32 mode) {
    u32 resolved;
    u8 buffer[0x118];
    FsOpenArgs args;
    FSArchive *arc;
    s32 result;

    result = 0;
    resolved = 0;
    arc = FSi_ResolvePath(path, &resolved, buffer);
    if (arc != NULL) {
        FS_InitFile(dir);
        dir->argument = &args;
        dir->arc = arc;
        args.resolved = resolved;
        args.buffer = buffer;
        args.mode = mode;
        if (FSi_SendCommand(dir, 0x20, 1) != 0) {
            result = 1;
        } else {
            dir->arc = NULL;
        }
    }
    return result;
}

// Closes an open directory; returns TRUE on success.
s32 FS_CloseDirectory(FSFile *dir) {
    s32 result = 0;

    if (FSi_SendCommand(dir, 0x21, 1)) {
        result = 1;
    }
    return result;
}

// Reads the next entry of the directory into entry; returns TRUE if there was one.
s32 FS_ReadDirectory(FSFile *dir, FsDirectoryEntryInfo *entry) {
    FsDirectoryEntryInfo *argument;
    s32 result;

    result = 0;
    dir->argument = &argument;
    argument = entry;
    MI_CpuFill8(entry, 0, 4);
    entry->id = -1;
    if (FSi_SendCommand(dir, 3, 1) != 0) {
        result = 1;
    }
    return result;
}
