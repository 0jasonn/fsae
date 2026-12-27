#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_archive.h"

// Clears a file handle before use.
void FS_InitFile(FSFile *file) {
    u32 zero = 0;
    file->arc = (FSArchive *)zero;
    file->prop = (FSFileProperty *)zero;
    file->next = (FSFile *)zero;
    file->queue.tail = (OsThread *)zero;
    file->queue.head = (OsThread *)zero;
    file->stat = (u32)file->arc | 0x2300;
    file->argument = (void *)zero;
    file->error = zero;
}
