#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_archive.h"

// Sets the length of the open file; returns the error code (0 on success).
s32 FS_SetFileLength(FSFile *file, u32 length) {
    u32 arg;

    file->argument = &arg;
    arg = length;
    FSi_SendCommand(file, 0x1f, 1);
    return file->error;
}

// Opens a byte range of arc as a file: the third and fourth arguments are its start and end offsets, the fifth its file
// id. Returns TRUE on success.
s32 FS_OpenFileDirect(FSFile *file, FSArchive *arc, u32 bottom, u32 id, u32 top) {
    u32 args[4];

    file->arc = arc;
    file->argument = args;
    args[1] = bottom;
    args[0] = top;
    args[2] = id;
    args[3] = 0;
    return FSi_SendCommand(file, 7, 1);
}
