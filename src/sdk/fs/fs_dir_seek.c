#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"

// Moves a directory handle to the start of the directory with id entryId.
s32 FSi_SeekDirDirect(FSFile *file, u32 entryId) {
    file->command.b.half.lo = entryId;
    file->command.a.arc = file->arc;
    file->command.b.half.hi = 0;
    file->command.c.word = 0;
    return FSi_TranslateCommand(file, 2, 1);
}
