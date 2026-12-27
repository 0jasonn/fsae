#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"

// Closes an open file; returns TRUE on success.
s32 FS_CloseFile(FSFile *file) {
    return FSi_SendCommand(file, 8, 1);
}

// Gives the file a seek cache buffer of length bytes; returns TRUE on success.
s32 FS_SetSeekCache(FSFile *file, void *buffer, u32 length) {
    u32 args[2];

    file->argument = args;
    args[0] = (u32)buffer;
    args[1] = length;
    return FSi_SendCommand(file, 0x22, 1);
}
