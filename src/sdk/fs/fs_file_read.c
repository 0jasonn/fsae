#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"

// 'length' is reused as the result variable, which keeps the result in its register.

// Reads up to length bytes and returns the count read, or -1 if the command failed with error 5 or 6.
s32 FS_ReadFile(FSFile *file, void *buffer, s32 length) {
    struct {
        void *buffer;
        s32 length;
    } args;

    file->argument = &args;
    args.buffer = buffer;
    args.length = length;
    if (FSi_SendCommand(file, 0, 1) != 0) {
        length = args.length;
    } else {
        length = -1;
        if ((u32)(file->error - 5) > 1) {
            length = args.length;
        }
    }
    return length;
}
