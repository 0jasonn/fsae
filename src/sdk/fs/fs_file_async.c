#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_open.h"

// Queues a read of up to length bytes, cut at the end of the file, and returns the length queued.
s32 FS_ReadFileAsync(FSFile *file, void *buffer, s32 length) {
    u32 fileLength;
    u32 position;
    FSFileCommand *command;

    if (FSi_GetFilePositionIfProc(file, &position) != 0 && FSi_GetFileLengthIfProc(file, &fileLength) != 0) {
        if (position + length > fileLength) {
            length = fileLength - position;
        }
    }
    command = &file->command;
    file->argument = command;
    command->a.buffer = buffer;
    command->b.word = length;
    FSi_SendCommand(file, 0, 0);
    return length;
}

// Queues a write of up to size bytes, cut at the end of the file, and returns the length queued.
s32 FS_WriteFileAsync(FSFile *file, const void *buffer, u32 size) {
    u32 fileLength;
    u32 position;
    FSFileCommand *command;

    if (FSi_GetFilePositionIfProc(file, &position) != 0 && FSi_GetFileLengthIfProc(file, &fileLength) != 0) {
        if (position + size > fileLength) {
            size = fileLength - position;
        }
    }
    command = &file->command;
    file->argument = command;
    command->a.source = buffer;
    command->b.word = size;
    FSi_SendCommand(file, 1, 0);
    return size;
}
